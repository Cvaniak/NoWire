#pragma once

#include <stdint.h>
#include "nowire/command_registry.hpp"
#include "nowire/logger.hpp"

#if defined(ARDUINO)
#include <WebSocketsServer.h>
#endif

#if defined(ESP32)
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#endif

namespace nowire {

class WebSocketSink final : public ILogSink {
public:
    explicit WebSocketSink(uint16_t port = 81);
    ~WebSocketSink() override = default;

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

    uint16_t port() const {
        return port_;
    }

private:
#if defined(ARDUINO)
    void onWebSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length);

    WebSocketsServer server_;
#endif
#if defined(ESP32)
    SemaphoreHandle_t mutex_ = nullptr;
#endif
    uint16_t port_;
    CommandRegistry* commands_ = nullptr;
    size_t active_clients_ = 0;
};

}  // namespace nowire

