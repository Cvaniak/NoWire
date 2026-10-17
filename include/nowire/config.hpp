#pragma once

#include <stddef.h>
#include <stdint.h>

namespace nowire {

enum class LogLevel : uint8_t {
    kNone = 0,
    kError = 1,
    kWarn = 2,
    kInfo = 3,
    kDebug = 4,
};

inline const char* logLevelToString(LogLevel level) {
    switch (level) {
        case LogLevel::kError:
            return "ERROR";
        case LogLevel::kWarn:
            return "WARN";
        case LogLevel::kInfo:
            return "INFO";
        case LogLevel::kDebug:
            return "DEBUG";
        case LogLevel::kNone:
        default:
            return "NONE";
    }
}

inline LogLevel logLevelFromString(const char* str) {
    if (!str) {
        return LogLevel::kInfo;
    }
    if (str[0] == 'E' || str[0] == 'e') {
        return LogLevel::kError;
    }
    if (str[0] == 'W' || str[0] == 'w') {
        return LogLevel::kWarn;
    }
    if (str[0] == 'I' || str[0] == 'i') {
        return LogLevel::kInfo;
    }
    if (str[0] == 'D' || str[0] == 'd') {
        return LogLevel::kDebug;
    }
    if (str[0] == 'N' || str[0] == 'n') {
        return LogLevel::kNone;
    }
    return LogLevel::kInfo;
}

struct TransportFlags {
    bool serial = true;
    bool telnet = true;     // Port 23 built-in TCP server
    bool websocket = true;  // Port 81 WebSocket server
};

struct StaticConfig {
    const char* default_hostname = "esp-device";
    const char* firmware_version = "0.1.0";
    const char* dashboard_url = "https://cvaniak.github.io/NoWire/";
    uint16_t http_port = 80;
    uint16_t telnet_port = 23;
    uint16_t websocket_port = 81;
    uint16_t ota_port = 3232;
    uint16_t portal_timeout_sec = 180;
    uint32_t reconnect_interval_ms = 10000;
    uint8_t max_reconnect_attempts = 6;
    TransportFlags transports{};
    LogLevel default_log_level = LogLevel::kInfo;
};

struct PersistedSettings {
    char ssid[33] = {0};
    char password[65] = {0};
    char hostname[33] = "esp-device";
    char ota_password[33] = {0};       // Empty string = open by default
    bool wifi_logging_enabled = true;  // Enables Telnet + WebSocket sinks on boot
    LogLevel log_level = LogLevel::kInfo;
};

struct SystemInfo {
    const char* chip_model = "Unknown";
    const char* sdk_version = "Unknown";
    const char* firmware_version = "0.1.0";
    const char* hostname = "";
    uint32_t cpu_freq_mhz = 0;
    uint32_t free_heap_bytes = 0;
    uint32_t flash_size_bytes = 0;
    uint64_t uptime_ms = 0;
    int8_t wifi_rssi_dbm = 0;
    char ip_address[16] = {0};
    char mac_address[18] = {0};
    bool wifi_logging_enabled = true;
    bool ota_password_set = false;
};

}  // namespace nowire
