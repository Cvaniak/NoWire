#pragma once

#include <stdint.h>
#include "nowire/command_registry.hpp"
#include "nowire/logger.hpp"

#if defined(ESP32)
#include <WiFiServer.h>
#include <WiFiClient.h>
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#endif

namespace nowire {

class TelnetSink final : public ILogSink {
public:
    explicit TelnetSink(uint16_t port = 23);
    ~TelnetSink() override;

    void setCommandRegistry(CommandRegistry* registry) {
        commands_ = registry;
    }

    void begin() override;
    void loop() override;
    void writeBytes(const uint8_t* data, size_t len) override;
    bool isActive() const override;
    bool isNetworkSink() const override {
        return true;
    }

private:
    uint16_t port_;
    CommandRegistry* commands_ = nullptr;

#if defined(ARDUINO)
    WiFiServer server_;
    mutable WiFiClient client_;
#endif
    bool client_connected_ = false;

    char line_buf_[128] = {0};
    size_t line_len_ = 0;
};

}  // namespace nowire
