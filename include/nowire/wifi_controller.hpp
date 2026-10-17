#pragma once

#include <stdint.h>
#include <functional>
#include "nowire/config.hpp"

#if defined(ESP32)
#include <WiFi.h>
#include <ESPmDNS.h>
#include <WiFiManager.h>
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <WiFiManager.h>
#endif

namespace nowire {

enum class WifiState : uint8_t {
    kDisconnected,
    kConnecting,
    kConnected,
    kPortalActive,
};

using WifiStateCallback = std::function<void(WifiState new_state)>;

class WifiController {
public:
    void begin(const StaticConfig& static_cfg, PersistedSettings* settings);
    void loop();

    bool isConnected() const;
    WifiState state() const {
        return state_;
    }

    void onStateChange(WifiStateCallback callback) {
        state_callback_ = callback;
    }

    void startPortal();
    void resetWifiSettings();

    const char* ipAddress() const;
    int8_t rssi() const;

private:
    void transitionTo(WifiState new_state);
    bool tryConnectSavedCredentials();
    void setupMdns();
    void configurePortalParameters(WiFiManager& wm);

    StaticConfig static_cfg_{};
    PersistedSettings* settings_ = nullptr;
    WifiState state_ = WifiState::kDisconnected;
    WifiStateCallback state_callback_ = nullptr;

    uint32_t last_reconnect_attempt_ms_ = 0;
    uint8_t failed_reconnect_count_ = 0;
    char ip_buf_[16] = {0};
};

}  // namespace nowire
