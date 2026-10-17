#include "nowire/websocket_sink.hpp"

#if defined(ARDUINO)

#include <stdio.h>
#include <string.h>

namespace nowire {

WebSocketSink::WebSocketSink(uint16_t port) : server_(port), port_(port) {}

void WebSocketSink::begin() {
    server_.begin();
    server_.onEvent([this](uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
        onWebSocketEvent(num, type, payload, length);
    });
}

void WebSocketSink::loop() {
    server_.loop();
}

void WebSocketSink::onWebSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
    switch (type) {
        case WStype_CONNECTED:
            ++active_clients_;
            break;

        case WStype_DISCONNECTED:
            if (active_clients_ > 0) {
                --active_clients_;
            }
            break;

        case WStype_TEXT: {
            if (length == 0 || !payload) {
                break;
            }
            char line_buf[128];
            size_t copy_len = length < sizeof(line_buf) - 1 ? length : sizeof(line_buf) - 1;
            memcpy(line_buf, payload, copy_len);
            line_buf[copy_len] = '\0';

            if (commands_) {
                CommandResponse res = commands_->dispatchLine(line_buf);
                char reply[256];
                snprintf(reply, sizeof(reply), "{\"ok\":%s,\"message\":\"%s\"}",
                         res.ok ? "true" : "false", res.message);
                server_.sendTXT(num, reply);
            }
            break;
        }

        default:
            break;
    }
}

void WebSocketSink::writeBytes(const uint8_t* data, size_t len) {
    if (active_clients_ > 0 && data && len > 0) {
        server_.broadcastTXT(data, len);
    }
}

bool WebSocketSink::isActive() const {
    return active_clients_ > 0;
}

}  // namespace nowire

#endif  // defined(ARDUINO)
