#pragma once

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "nowire/config.hpp"

#if defined(ARDUINO)
#include <Print.h>
#else
namespace nowire {
class MockPrint {
public:
    virtual ~MockPrint() = default;
    virtual size_t write(uint8_t byte) = 0;
    virtual size_t write(const uint8_t* buffer, size_t size) {
        size_t n = 0;
        while (size--) {
            if (write(*buffer++)) {
                ++n;
            } else {
                break;
            }
        }
        return n;
    }
    size_t print(const char* s) {
        if (!s) return 0;
        return write(reinterpret_cast<const uint8_t*>(s), strlen(s));
    }
    size_t println(const char* s) {
        size_t n = print(s);
        n += print("\r\n");
        return n;
    }
};
}  // namespace nowire
using Print = nowire::MockPrint;
#endif

namespace nowire {

class ILogSink {
public:
    virtual ~ILogSink() = default;
    virtual void begin() = 0;
    virtual void loop() = 0;
    virtual void writeBytes(const uint8_t* data, size_t len) = 0;
    virtual bool isActive() const = 0;
    virtual bool isNetworkSink() const {
        return true;
    }
};

class Logger final : public Print {
public:
    void configure(const TransportFlags& flags, bool wifi_logging_enabled, LogLevel level);
    bool registerSink(ILogSink* sink);

    size_t write(uint8_t byte) override;
    size_t write(const uint8_t* buffer, size_t size) override;

    void debug(const char* fmt, ...) __attribute__((format(printf, 2, 3)));
    void info(const char* fmt, ...) __attribute__((format(printf, 2, 3)));
    void warn(const char* fmt, ...) __attribute__((format(printf, 2, 3)));
    void error(const char* fmt, ...) __attribute__((format(printf, 2, 3)));

    void plot(const char* series_name, float value);
    void plot(const char* series_name, int32_t value);

    void setLevel(LogLevel level) {
        level_ = level;
    }
    LogLevel level() const {
        return level_;
    }

    void setWifiLoggingEnabled(bool enabled) {
        wifi_enabled_ = enabled;
    }
    bool isWifiLoggingEnabled() const {
        return wifi_enabled_;
    }

    void setSerialEnabled(bool enabled) {
        serial_enabled_ = enabled;
    }
    bool isSerialEnabled() const {
        return serial_enabled_;
    }

    // Helper to format log level prefix: "[I] [12345] "
    static size_t formatLogPrefix(char* dest, size_t max_len, char tag, uint64_t uptime_ms);

    // Helper to format plot JSON: "@plot:{"t":12345,"k":"speed","v":42.50}\n"
    static size_t formatPlotJson(char* dest, size_t max_len, uint64_t uptime_ms,
                                 const char* key, float value);
    static size_t formatPlotJson(char* dest, size_t max_len, uint64_t uptime_ms,
                                 const char* key, int32_t value);

private:
    void vlog(LogLevel msg_level, char tag, const char* fmt, va_list args);

    static constexpr size_t kMaxSinks = 4;
    ILogSink* sinks_[kMaxSinks] = {nullptr};
    size_t sink_count_ = 0;
    LogLevel level_ = LogLevel::kInfo;
    bool serial_enabled_ = true;
    bool wifi_enabled_ = true;
};

}  // namespace nowire
