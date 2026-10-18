#pragma once

#include <stdint.h>
#include "nowire/command_registry.hpp"
#include "nowire/config.hpp"
#include "nowire/logger.hpp"

#if defined(ARDUINO)
#include "nowire/http_api_server.hpp"
#include "nowire/ota_manager.hpp"
#include "nowire/telnet_sink.hpp"
#include "nowire/websocket_sink.hpp"
#include "nowire/wifi_controller.hpp"
#endif

namespace nowire {

class NoWireEngine {
public:
    void begin(const StaticConfig& config = StaticConfig{});
    void loop();

    Logger& log() {
        return logger_;
    }
    CommandRegistry& commands() {
        return commands_;
    }
    const PersistedSettings& settings() const {
        return settings_;
    }

    void scheduleReboot(uint32_t delay_ms = 500);
    void factoryResetWifi();
    void startConfigPortal();

    bool isWifiConnected() const;
    const char* ipAddress() const;

private:
    void handlePendingActions();
    void startNetworkServices();

    bool services_started_ = false;
    StaticConfig static_cfg_{};
    PersistedSettings settings_{};
    Logger logger_{};
    CommandRegistry commands_{};

#if defined(ARDUINO)
    WifiController wifi_{};
    OtaManager ota_{};
    HttpApiServer http_{};
    TelnetSink telnet_{};
    WebSocketSink websocket_{};
#endif

    bool reboot_pending_ = false;
    uint32_t reboot_at_ms_ = 0;
};

// Global facade instance for easy setup: NoWire.begin();
extern NoWireEngine NoWire;

}  // namespace nowire
