#include "nowire/engine.hpp"

#if defined(ARDUINO)

#include <Arduino.h>
#include <stdio.h>
#include <string.h>
#include "nowire/hal/platform.hpp"
#include "nowire/hal/storage.hpp"

namespace nowire {

NoWireEngine NoWire;

void NoWireEngine::begin(const StaticConfig& config) {
    static_cfg_ = config;

    hal::Storage::init();
    hal::Storage::loadSettings(static_cfg_, settings_);

    // Configure logger
    logger_.configure(static_cfg_.transports, settings_.wifi_logging_enabled, settings_.log_level);
    if (static_cfg_.transports.telnet) {
        telnet_.setCommandRegistry(&commands_);
        logger_.registerSink(&telnet_);
    }
    if (static_cfg_.transports.websocket) {
        websocket_.setCommandRegistry(&commands_);
        logger_.registerSink(&websocket_);
    }

    // Register built-in commands
    commands_.onCommand("REBOOT", "Reboots the device", "System", {},
                        [this](const char*, const char*) {
                            scheduleReboot(500);
                            return CommandResponse::success("Reboot scheduled");
                        });

    commands_.onCommand("STATUS", "Prints system status", "System", {},
                        [this](const char*, const char*) {
                            char status_msg[128];
                            snprintf(status_msg, sizeof(status_msg),
                                     "Heap: %lu B, RSSI: %d dBm, IP: %s",
                                     static_cast<unsigned long>(hal::Platform::getFreeHeapBytes()),
                                     wifi_.rssi(), wifi_.ipAddress());
                            return CommandResponse::success(status_msg);
                        });

    commands_.onCommand(
        "LOGLEVEL", "Set or query log verbosity level", "System",
        {CommandParam::choice("level", "NONE,ERROR,WARN,INFO,DEBUG",
                              "Log verbosity (leave empty to query)")
             .withDefault("INFO")
             .optional()},
        [this](const char*, const char* args) {
            if (!args || strlen(args) == 0) {
                return CommandResponse::success(logLevelToString(logger_.level()));
            }
            LogLevel lvl = logLevelFromString(args);
            logger_.setLevel(lvl);
            settings_.log_level = lvl;
            hal::Storage::saveSettings(settings_);
            return CommandResponse::success(logLevelToString(lvl));
        });

    // Setup HTTP REST API dependencies
    http_.setDependencies(
        &static_cfg_, &settings_, &commands_, &ota_,
        [this]() { scheduleReboot(500); },
        [this]() { factoryResetWifi(); });

    wifi_.onStateChange([this](WifiState state) {
        if (state == WifiState::kConnected) {
            startNetworkServices();
        }
    });

    // Connect to Wi-Fi or launch captive portal
    wifi_.begin(static_cfg_, &settings_);

    // If already connected during begin()
    if (wifi_.isConnected()) {
        startNetworkServices();
    }
}

void NoWireEngine::startNetworkServices() {
    if (services_started_) {
        return;
    }
    services_started_ = true;

    if (static_cfg_.transports.telnet) {
        telnet_.begin();
    }
    if (static_cfg_.transports.websocket) {
        websocket_.begin();
    }
    http_.begin();
    ota_.begin(static_cfg_, settings_);

    logger_.info("NoWire started on http://%s (mDNS: %s.local)",
                 wifi_.ipAddress(), settings_.hostname);
}

void NoWireEngine::loop() {
    wifi_.loop();

    if (wifi_.isConnected()) {
        if (!services_started_) {
            startNetworkServices();
        }
        if (static_cfg_.transports.telnet) {
            telnet_.loop();
        }
        if (static_cfg_.transports.websocket) {
            websocket_.loop();
        }
        http_.loop();
        ota_.loop();
    }

    handlePendingActions();
}

void NoWireEngine::scheduleReboot(uint32_t delay_ms) {
    reboot_pending_ = true;
    reboot_at_ms_ = millis() + delay_ms;
}

void NoWireEngine::factoryResetWifi() {
    wifi_.resetWifiSettings();
    scheduleReboot(500);
}

void NoWireEngine::startConfigPortal() {
    wifi_.startPortal();
}

bool NoWireEngine::isWifiConnected() const {
    return wifi_.isConnected();
}

const char* NoWireEngine::ipAddress() const {
    return wifi_.ipAddress();
}

void NoWireEngine::handlePendingActions() {
    if (reboot_pending_ && millis() >= reboot_at_ms_) {
        reboot_pending_ = false;
        hal::Platform::restartChip();
    }
}

}  // namespace nowire

#endif  // defined(ARDUINO)
