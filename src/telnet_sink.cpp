#include "nowire/telnet_sink.hpp"

#if defined(ARDUINO)

namespace nowire {

TelnetSink::TelnetSink(uint16_t port) : port_(port), server_(port) {}

TelnetSink::~TelnetSink() {
    if (client_ && client_.connected()) {
        client_.stop();
    }
}

void TelnetSink::begin() {
    server_.begin();
    server_.setNoDelay(true);
}

void TelnetSink::loop() {
    if (server_.hasClient()) {
        if (!client_ || !client_.connected()) {
            if (client_) {
                client_.stop();
            }
            client_ = server_.available();
            client_.print("\r\n=== Connected to NoWire Telnet Console ===\r\n> ");
        } else {
            WiFiClient extra = server_.available();
            extra.stop();
        }
    }

    if (client_ && client_.connected() && client_.available()) {
        while (client_.available()) {
            char c = static_cast<char>(client_.read());
            if (c == '\r') {
                continue;
            }
            if (c == '\n') {
                line_buf_[line_len_] = '\0';
                if (line_len_ > 0 && commands_) {
                    CommandResponse res = commands_->dispatchLine(line_buf_);
                    client_.print(res.ok ? "[OK] " : "[ERR] ");
                    client_.println(res.message);
                }
                line_len_ = 0;
            } else if (line_len_ < sizeof(line_buf_) - 1) {
                line_buf_[line_len_++] = c;
            }
        }
    }
    client_connected_ = (client_ && client_.connected());
}

void TelnetSink::writeBytes(const uint8_t* data, size_t len) {
    if (client_connected_) {
        client_.write(data, len);
    }
}

bool TelnetSink::isActive() const {
    return client_connected_;
}

}  // namespace nowire

#endif  // defined(ARDUINO)
