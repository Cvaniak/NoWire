#include "nowire/wifi_controller.hpp"

#if defined(ARDUINO)

#include <stdio.h>
#include <string.h>
#include "nowire/hal/platform.hpp"
#include "nowire/hal/storage.hpp"

namespace nowire {

void WifiController::begin(const StaticConfig& static_cfg, PersistedSettings* settings) {
    static_cfg_ = static_cfg;
    settings_ = settings;

#if defined(ESP32)
    WiFi.setSleep(false);
#endif
    WiFi.mode(WIFI_STA);

    if (settings_ && settings_->ssid[0] != '\0') {
        if (!tryConnectSavedCredentials()) {
            startPortal();
        }
    } else {
        startPortal();
    }
}

void WifiController::transitionTo(WifiState new_state) {
    if (state_ == new_state) {
        return;
    }
    state_ = new_state;
    if (state_callback_) {
        state_callback_(state_);
    }
}

bool WifiController::tryConnectSavedCredentials() {
    if (!settings_ || settings_->ssid[0] == '\0') {
        return false;
    }

    transitionTo(WifiState::kConnecting);

#if defined(ESP32)
    WiFi.setHostname(settings_->hostname);
#elif defined(ESP8266)
    WiFi.hostname(settings_->hostname);
#endif

    WiFi.begin(settings_->ssid, settings_->password);

    uint32_t start_ms = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - start_ms < 8000)) {
        delay(100);
    }

    if (WiFi.status() == WL_CONNECTED) {
        transitionTo(WifiState::kConnected);
        setupMdns();
        return true;
    }

    return false;
}

void WifiController::setupMdns() {
    if (!settings_ || settings_->hostname[0] == '\0') {
        return;
    }
    if (MDNS.begin(settings_->hostname)) {
        MDNS.addService("http", "tcp", static_cfg_.http_port);
        MDNS.addService("nowire", "tcp", static_cfg_.http_port);
    }
}

void WifiController::startPortal() {
    transitionTo(WifiState::kPortalActive);

    WiFiManager wm;
    wm.setConfigPortalTimeout(static_cfg_.portal_timeout_sec);

    char host_val[33] = {0};
    char ota_val[33] = {0};
    if (settings_) {
        snprintf(host_val, sizeof(host_val), "%s", settings_->hostname);
        snprintf(ota_val, sizeof(ota_val), "%s", settings_->ota_password);
    }

    WiFiManagerParameter p_host("host", "Device Hostname", host_val, 32);
    WiFiManagerParameter p_ota("ota_pass", "OTA Password (optional)", ota_val, 32);
    const char* log_attr = (settings_ && settings_->wifi_logging_enabled)
                               ? "type=\"checkbox\" checked"
                               : "type=\"checkbox\"";
    WiFiManagerParameter p_log("log_wifi", "Enable Wi-Fi Logging on Boot", "T", 2, log_attr);

    wm.addParameter(&p_host);
    wm.addParameter(&p_ota);
    wm.addParameter(&p_log);

    // Custom portal styling & buttons
    const char* extra_html =
        "<hr/><div style='text-align:center;margin:15px 0;'>"
        "<form action='/reboot' method='POST' style='display:inline;'><button "
        "type='submit' style='background:#f44336;'>Reboot Device</button></form>"
        "</div>";
    wm.setCustomHeadElement("<meta name='viewport' content='width=device-width, initial-scale=1'>");
    wm.setCustomMenuHTML(extra_html);

    wm.setWebServerCallback([&wm]() {
        if (wm.server) {
            wm.server->on("/reboot", [&wm]() {
                wm.server->send(200, "text/plain", "Rebooting device...");
                delay(500);
                hal::Platform::restartChip();
            });
        }
    });

    char ap_ssid[48];
    snprintf(ap_ssid, sizeof(ap_ssid), "%s-Setup",
             (settings_ && settings_->hostname[0] != '\0') ? settings_->hostname : "NoWire");

    bool success = wm.autoConnect(ap_ssid);

    if (success) {
        if (settings_) {
            String new_ssid = WiFi.SSID();
            String new_pass = WiFi.psk();
            if (new_ssid.length() > 0) {
                snprintf(settings_->ssid, sizeof(settings_->ssid), "%s", new_ssid.c_str());
                snprintf(settings_->password, sizeof(settings_->password), "%s", new_pass.c_str());
            }
            if (strlen(p_host.getValue()) > 0) {
                snprintf(settings_->hostname, sizeof(settings_->hostname), "%s", p_host.getValue());
            }
            snprintf(settings_->ota_password, sizeof(settings_->ota_password), "%s", p_ota.getValue());

            // Checkbox returns "T" if checked
            settings_->wifi_logging_enabled = (strncmp(p_log.getValue(), "T", 1) == 0);

            hal::Storage::saveSettings(*settings_);
        }
        transitionTo(WifiState::kConnected);
        setupMdns();
    } else {
        transitionTo(WifiState::kDisconnected);
        last_reconnect_attempt_ms_ = millis();
    }
}

void WifiController::loop() {
#if defined(ESP8266)
    MDNS.update();
#endif

    if (state_ == WifiState::kConnected) {
        if (WiFi.status() != WL_CONNECTED) {
            transitionTo(WifiState::kDisconnected);
            last_reconnect_attempt_ms_ = millis();
            failed_reconnect_count_ = 0;
        }
    } else if (state_ == WifiState::kDisconnected) {
        if (WiFi.status() == WL_CONNECTED) {
            transitionTo(WifiState::kConnected);
            failed_reconnect_count_ = 0;
            setupMdns();
            return;
        }

        uint32_t now = millis();
        if (now - last_reconnect_attempt_ms_ >= static_cfg_.reconnect_interval_ms) {
            last_reconnect_attempt_ms_ = now;
            ++failed_reconnect_count_;
            if (failed_reconnect_count_ > static_cfg_.max_reconnect_attempts) {
                startPortal();
            } else {
                WiFi.reconnect();
            }
        }
    }
}

bool WifiController::isConnected() const {
    return state_ == WifiState::kConnected && WiFi.status() == WL_CONNECTED;
}

void WifiController::resetWifiSettings() {
    WiFi.disconnect(true, true);
    if (settings_) {
        settings_->ssid[0] = '\0';
        settings_->password[0] = '\0';
    }
    hal::Storage::clearWifiCredentials();
}

const char* WifiController::ipAddress() const {
    if (WiFi.status() == WL_CONNECTED) {
        String ip = WiFi.localIP().toString();
        // Const cast to fill ip_buf_ safely
        char* buf = const_cast<char*>(ip_buf_);
        snprintf(buf, sizeof(ip_buf_), "%s", ip.c_str());
        return ip_buf_;
    }
    return "0.0.0.0";
}

int8_t WifiController::rssi() const {
    return WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0;
}

}  // namespace nowire

#endif  // defined(ARDUINO)
