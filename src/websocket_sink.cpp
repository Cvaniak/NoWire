#include "nowire/websocket_sink.hpp"

#if defined(ARDUINO)

#include <stdio.h>
#include <string.h>

namespace nowire {

WebSocketSink::WebSocketSink(uint16_t port) : server_(port), port_(port) {}

void WebSocketSink::begin() {
#if defined(ESP32)
    if (!mutex_) {
        mutex_ = xSemaphoreCreateRecursiveMutex();
    }
#endif
    server_.begin();
    server_.enableHeartbeat(15000, 4000, 2);
    server_.onEvent([this](uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
        onWebSocketEvent(num, type, payload, length);
    });
}

void WebSocketSink::loop() {
#if defined(ESP32)
    if (mutex_) {
        xSemaphoreTakeRecursive(mutex_, portMAX_DELAY);
    }
#endif
    server_.loop();
#if defined(ESP32)
    if (mutex_) {
        xSemaphoreGiveRecursive(mutex_);
    }
#endif
}

void WebSocketSink::onWebSocketEvent(uint8_t num, WStype_t type, uint8_t* payload, size_t length) {
#if defined(ESP32)
    if (mutex_) {
        xSemaphoreTakeRecursive(mutex_, portMAX_DELAY);
    }
#endif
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
                char reply[320];
                size_t pos = static_cast<size_t>(snprintf(
                    reply, sizeof(reply), "{\"ok\":%s,\"message\":\"", res.ok ? "true" : "false"));
                CommandRegistry::writeEscapedJsonString(res.message, [&](const char* s) {
                    if (!s || pos >= sizeof(reply) - 3) {
                        return;
                    }
                    size_t slen = strlen(s);
                    size_t avail = sizeof(reply) - 3 - pos;
                    size_t n = slen < avail ? slen : avail;
                    memcpy(reply + pos, s, n);
                    pos += n;
                });
                reply[pos++] = '\"';
                reply[pos++] = '}';
                reply[pos] = '\0';
                server_.sendTXT(num, reply);
            }
            break;
        }

        default:
            break;
    }
#if defined(ESP32)
    if (mutex_) {
        xSemaphoreGiveRecursive(mutex_);
    }
#endif
}

void WebSocketSink::writeBytes(const uint8_t* data, size_t len) {
#if defined(ESP32)
    if (mutex_) {
        xSemaphoreTakeRecursive(mutex_, portMAX_DELAY);
    }
#endif
    if (active_clients_ > 0 && data && len > 0) {
        server_.broadcastTXT(data, len);
    }
#if defined(ESP32)
    if (mutex_) {
        xSemaphoreGiveRecursive(mutex_);
    }
#endif
}

bool WebSocketSink::isActive() const {
    return active_clients_ > 0;
}

}  // namespace nowire

#endif  // defined(ARDUINO)
