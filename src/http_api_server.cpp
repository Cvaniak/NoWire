#include "nowire/http_api_server.hpp"

#if defined(ARDUINO)

#include <stdio.h>
#include <string.h>
#include "nowire/hal/platform.hpp"
#include "nowire/hal/storage.hpp"
#include "nowire/web_minimal.hpp"

namespace nowire {

HttpApiServer::HttpApiServer(uint16_t port) : server_(port) {}

void HttpApiServer::setDependencies(const StaticConfig* static_cfg,
                                   PersistedSettings* settings,
                                   CommandRegistry* commands,
                                   OtaManager* ota,
                                   ActionCallback on_reboot_requested,
                                   ActionCallback on_reset_wifi_requested) {
    static_cfg_ = static_cfg;
    settings_ = settings;
    commands_ = commands;
    ota_ = ota;
    on_reboot_requested_ = on_reboot_requested;
    on_reset_wifi_requested_ = on_reset_wifi_requested;
}

void HttpApiServer::begin() {
    server_.on("/", HTTP_GET, [this]() { handleRoot(); });
    server_.on("/favicon.ico", HTTP_GET, [this]() {
        sendCorsHeaders();
        server_.send(204);
    });
    server_.on("/api/info", HTTP_GET, [this]() { handleInfo(); });
    server_.on("/api/settings", HTTP_POST, [this]() { handleSettings(); });
    server_.on("/api/reboot", HTTP_POST, [this]() { handleReboot(); });
    server_.on("/api/reset-wifi", HTTP_POST, [this]() { handleResetWifi(); });
    server_.on("/api/cmd", HTTP_POST, [this]() { handleCmd(); });

    server_.on(
        "/api/update", HTTP_POST, [this]() { handleUpdateEnd(); },
        [this]() { handleUpdateUpload(); });

    server_.onNotFound([this]() { handleNotFound(); });

    server_.begin();
}

void HttpApiServer::loop() {
    server_.handleClient();
}

void HttpApiServer::sendCorsHeaders() {
    server_.sendHeader("Access-Control-Allow-Origin", "*");
    server_.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    server_.sendHeader("Access-Control-Allow-Headers", "Content-Type, Authorization, X-Requested-With");
    server_.sendHeader("Access-Control-Allow-Private-Network", "true");
}

bool HttpApiServer::checkAuth() {
    if (!settings_ || settings_->ota_password[0] == '\0') {
        return true;
    }
    if (!server_.authenticate("admin", settings_->ota_password)) {
        server_.requestAuthentication();
        return false;
    }
    return true;
}

void HttpApiServer::handleRoot() {
    sendCorsHeaders();

    SystemInfo info{};
    hal::Platform::fillSystemInfo(info);

    String page = FPSTR(kMinimalHtmlTemplate);
    const char* host = (settings_ && settings_->hostname[0] != '\0') ? settings_->hostname : "NoWire";
    page.replace("%HOSTNAME%", host);
    page.replace("%CHIP%", info.chip_model);
    page.replace("%IP%", info.ip_address);

    char uptime_str[32];
    uint32_t sec = static_cast<uint32_t>(info.uptime_ms / 1000);
    snprintf(uptime_str, sizeof(uptime_str), "%luh %lum %lus",
             static_cast<unsigned long>(sec / 3600),
             static_cast<unsigned long>((sec % 3600) / 60),
             static_cast<unsigned long>(sec % 60));
    page.replace("%UPTIME%", uptime_str);

    char heap_str[16];
    snprintf(heap_str, sizeof(heap_str), "%lu", static_cast<unsigned long>(info.free_heap_bytes));
    page.replace("%HEAP%", heap_str);

    char rssi_str[16];
    snprintf(rssi_str, sizeof(rssi_str), "%d", info.wifi_rssi_dbm);
    page.replace("%RSSI%", rssi_str);

    bool wifi_log = settings_ ? settings_->wifi_logging_enabled : true;
    page.replace("%WIFI_LOG%", wifi_log ? "Enabled" : "Disabled");
    page.replace("%TOGGLE_LOG_VAL%", wifi_log ? "0" : "1");
    page.replace("%TOGGLE_LOG_TXT%", wifi_log ? "Disable Wi-Fi Logging" : "Enable Wi-Fi Logging");

    const char* dash_url = static_cfg_ ? static_cfg_->dashboard_url : "https://cvaniak.github.io/NoWire/";
    page.replace("%DASHBOARD_URL%", dash_url);

    char ws_port_str[8];
    snprintf(ws_port_str, sizeof(ws_port_str), "%u", static_cfg_ ? static_cfg_->websocket_port : 81);
    page.replace("%WS_PORT%", ws_port_str);

    server_.send(200, "text/html", page);
}

void HttpApiServer::handleInfo() {
    sendCorsHeaders();

    SystemInfo info{};
    hal::Platform::fillSystemInfo(info);

    char json[1024];
    size_t offset = snprintf(
        json, sizeof(json),
        "{\"chip_model\":\"%s\",\"sdk_version\":\"%s\",\"firmware_version\":\"%s\","
        "\"hostname\":\"%s\",\"cpu_freq_mhz\":%lu,\"free_heap\":%lu,\"flash_size\":%lu,"
        "\"uptime_ms\":%llu,\"rssi\":%d,\"ip\":\"%s\",\"mac\":\"%s\",\"wifi_logging\":%s,"
        "\"ota_auth\":%s,\"commands\":[",
        info.chip_model, info.sdk_version,
        static_cfg_ ? static_cfg_->firmware_version : "0.1.0",
        settings_ ? settings_->hostname : "",
        static_cast<unsigned long>(info.cpu_freq_mhz),
        static_cast<unsigned long>(info.free_heap_bytes),
        static_cast<unsigned long>(info.flash_size_bytes),
        static_cast<unsigned long long>(info.uptime_ms),
        info.wifi_rssi_dbm, info.ip_address, info.mac_address,
        (settings_ && settings_->wifi_logging_enabled) ? "true" : "false",
        (settings_ && settings_->ota_password[0] != '\0') ? "true" : "false");

    if (commands_) {
        const CommandEntry* entries = commands_->entries();
        size_t count = commands_->count();
        for (size_t i = 0; i < count; ++i) {
            char cmd_item[128];
            snprintf(cmd_item, sizeof(cmd_item), "%s{\"name\":\"%s\",\"desc\":\"%s\"}",
                     i > 0 ? "," : "", entries[i].name ? entries[i].name : "",
                     entries[i].description ? entries[i].description : "");
            if (offset + strlen(cmd_item) < sizeof(json) - 10) {
                strcat(json, cmd_item);
                offset += strlen(cmd_item);
            }
        }
    }
    strcat(json, "]}");

    server_.send(200, "application/json", json);
}

void HttpApiServer::handleSettings() {
    sendCorsHeaders();
    if (!checkAuth()) {
        return;
    }

    if (!settings_) {
        server_.send(500, "application/json", "{\"ok\":false,\"message\":\"No settings\"}");
        return;
    }

    bool modified = false;

    if (server_.hasArg("hostname")) {
        String h = server_.arg("hostname");
        if (h.length() > 0) {
            snprintf(settings_->hostname, sizeof(settings_->hostname), "%s", h.c_str());
            modified = true;
        }
    }

    if (server_.hasArg("wifi_logging")) {
        String val = server_.arg("wifi_logging");
        settings_->wifi_logging_enabled = (val == "1" || val == "true" || val == "T");
        modified = true;
    }

    if (server_.hasArg("ota_password")) {
        String p = server_.arg("ota_password");
        snprintf(settings_->ota_password, sizeof(settings_->ota_password), "%s", p.c_str());
        modified = true;
    }

    if (modified) {
        hal::Storage::saveSettings(*settings_);
    }

    if (server_.hasHeader("Accept") && server_.header("Accept").indexOf("application/json") >= 0) {
        server_.send(200, "application/json", "{\"ok\":true,\"message\":\"Settings saved\"}");
    } else {
        server_.sendHeader("Location", "/");
        server_.send(303, "text/plain", "Redirecting...");
    }
}

void HttpApiServer::handleReboot() {
    sendCorsHeaders();
    if (!checkAuth()) {
        return;
    }
    server_.send(200, "application/json", "{\"ok\":true,\"message\":\"Rebooting chip\"}");
    if (on_reboot_requested_) {
        on_reboot_requested_();
    }
}

void HttpApiServer::handleResetWifi() {
    sendCorsHeaders();
    if (!checkAuth()) {
        return;
    }
    server_.send(200, "application/json", "{\"ok\":true,\"message\":\"Wi-Fi credentials cleared\"}");
    if (on_reset_wifi_requested_) {
        on_reset_wifi_requested_();
    }
}

void HttpApiServer::handleCmd() {
    sendCorsHeaders();
    if (!checkAuth()) {
        return;
    }

    String line;
    if (server_.hasArg("cmd")) {
        line = server_.arg("cmd");
    } else if (server_.hasArg("plain")) {
        line = server_.arg("plain");
        int idx = line.indexOf("\"command\":");
        if (idx < 0) {
            idx = line.indexOf("\"cmd\":");
        }
        if (idx >= 0) {
            int start = line.indexOf(':', idx) + 1;
            while (start < line.length() && (line[start] == ' ' || line[start] == '\"')) {
                start++;
            }
            int end = line.indexOf('\"', start);
            if (end > start) {
                line = line.substring(start, end);
            }
        }
    }

    line.trim();

    if (line.length() == 0) {
        server_.send(400, "application/json", "{\"ok\":false,\"message\":\"Missing cmd body\"}");
        return;
    }

    if (!commands_) {
        server_.send(500, "application/json", "{\"ok\":false,\"message\":\"No command registry\"}");
        return;
    }

    CommandResponse res = commands_->dispatchLine(line.c_str());
    char out[256];
    snprintf(out, sizeof(out), "{\"ok\":%s,\"message\":\"%s\"}", res.ok ? "true" : "false", res.message);
    server_.send(200, "application/json", out);
}

void HttpApiServer::handleUpdateUpload() {
    if (!checkAuth()) {
        return;
    }
    if (!ota_) {
        return;
    }

    HTTPUpload& upload = server_.upload();
    if (upload.status == UPLOAD_FILE_START) {
        ota_->beginHttpUpdate(0);
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        ota_->writeHttpChunk(upload.buf, upload.currentSize);
    } else if (upload.status == UPLOAD_FILE_END) {
        ota_->endHttpUpdate();
    }
}

void HttpApiServer::handleUpdateEnd() {
    sendCorsHeaders();
    if (!ota_) {
        server_.send(500, "text/plain", "OTA not configured");
        return;
    }

    if (ota_->isUpdateSuccessful()) {
        server_.send(200, "text/plain", "Update successful! Rebooting...");
        if (on_reboot_requested_) {
            on_reboot_requested_();
        }
    } else {
        server_.send(500, "text/plain", ota_->lastError());
    }
}

void HttpApiServer::handleNotFound() {
    sendCorsHeaders();
    if (server_.method() == HTTP_OPTIONS) {
        server_.send(204);
        return;
    }
    server_.send(404, "text/plain", "Not Found");
}

}  // namespace nowire

#endif  // defined(ARDUINO)
