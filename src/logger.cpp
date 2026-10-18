#include "nowire/logger.hpp"
#include <stdio.h>
#include <string.h>

#if defined(ARDUINO)
#include <Arduino.h>
#include "nowire/hal/platform.hpp"
#else
#include <chrono>
namespace {
uint64_t getHostUptimeMs() {
    using namespace std::chrono;
    static auto start = steady_clock::now();
    return duration_cast<milliseconds>(steady_clock::now() - start).count();
}
}  // namespace
#endif

namespace nowire {

namespace {
uint64_t currentUptimeMs() {
#if defined(ARDUINO)
    return hal::Platform::getUptimeMs();
#else
    return getHostUptimeMs();
#endif
}
}  // namespace

size_t Logger::formatLogPrefix(char* dest, size_t max_len, char tag, uint64_t uptime_ms) {
    if (!dest || max_len == 0) {
        return 0;
    }
    int written = snprintf(dest, max_len, "[%c] [%lu] ", tag, static_cast<unsigned long>(uptime_ms));
    if (written < 0) {
        return 0;
    }
    return static_cast<size_t>(written) < max_len ? static_cast<size_t>(written) : max_len - 1;
}

size_t Logger::formatPlotJson(char* dest, size_t max_len, uint64_t uptime_ms,
                             const char* key, float value) {
    if (!dest || max_len == 0 || !key) {
        return 0;
    }
    int written = snprintf(dest, max_len, "@plot:{\"t\":%lu,\"k\":\"%s\",\"v\":%.4f}\n",
                           static_cast<unsigned long>(uptime_ms), key, value);
    if (written < 0) {
        return 0;
    }
    return static_cast<size_t>(written) < max_len ? static_cast<size_t>(written) : max_len - 1;
}

size_t Logger::formatPlotJson(char* dest, size_t max_len, uint64_t uptime_ms,
                             const char* key, int32_t value) {
    if (!dest || max_len == 0 || !key) {
        return 0;
    }
    int written = snprintf(dest, max_len, "@plot:{\"t\":%lu,\"k\":\"%s\",\"v\":%ld}\n",
                           static_cast<unsigned long>(uptime_ms), key, static_cast<long>(value));
    if (written < 0) {
        return 0;
    }
    return static_cast<size_t>(written) < max_len ? static_cast<size_t>(written) : max_len - 1;
}

void Logger::configure(const TransportFlags& flags, bool wifi_logging_enabled, LogLevel level) {
    serial_enabled_ = flags.serial;
    wifi_enabled_ = wifi_logging_enabled;
    level_ = level;
}

bool Logger::registerSink(ILogSink* sink) {
    if (!sink || sink_count_ >= kMaxSinks) {
        return false;
    }
    sinks_[sink_count_++] = sink;
    return true;
}

size_t Logger::write(uint8_t byte) {
    return write(&byte, 1);
}

#if defined(ESP32)
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
static SemaphoreHandle_t s_log_mutex = nullptr;
#endif

size_t Logger::write(const uint8_t* buffer, size_t size) {
    if (!buffer || size == 0) {
        return 0;
    }

#if defined(ESP32)
    if (!s_log_mutex) {
        s_log_mutex = xSemaphoreCreateMutex();
    }
    if (s_log_mutex) {
        xSemaphoreTake(s_log_mutex, portMAX_DELAY);
    }
#endif

#if defined(ARDUINO)
    if (serial_enabled_) {
        Serial.write(buffer, size);
    }
#else
    if (serial_enabled_) {
        fwrite(buffer, 1, size, stdout);
        fflush(stdout);
    }
#endif

    for (size_t i = 0; i < sink_count_; ++i) {
        ILogSink* sink = sinks_[i];
        if (!sink) {
            continue;
        }
        if (sink->isNetworkSink() && !wifi_enabled_) {
            continue;
        }
        if (sink->isActive()) {
            sink->writeBytes(buffer, size);
        }
    }

#if defined(ESP32)
    if (s_log_mutex) {
        xSemaphoreGive(s_log_mutex);
    }
#endif

    return size;
}

void Logger::vlog(LogLevel msg_level, char tag, const char* fmt, va_list args) {
    if (level_ == LogLevel::kNone || msg_level > level_ || !fmt) {
        return;
    }

    char line_buf[256];
    uint64_t uptime = currentUptimeMs();
    size_t prefix_len = formatLogPrefix(line_buf, sizeof(line_buf), tag, uptime);

    int body_len = vsnprintf(line_buf + prefix_len, sizeof(line_buf) - prefix_len, fmt, args);
    if (body_len < 0) {
        return;
    }

    size_t total_len = prefix_len + static_cast<size_t>(body_len);
    if (total_len >= sizeof(line_buf) - 2) {
        total_len = sizeof(line_buf) - 3;
    }

    // Append newline if not present
    if (total_len == 0 || line_buf[total_len - 1] != '\n') {
        line_buf[total_len++] = '\n';
        line_buf[total_len] = '\0';
    }

    write(reinterpret_cast<const uint8_t*>(line_buf), total_len);
}

void Logger::debug(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vlog(LogLevel::kDebug, 'D', fmt, args);
    va_end(args);
}

void Logger::info(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vlog(LogLevel::kInfo, 'I', fmt, args);
    va_end(args);
}

void Logger::warn(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vlog(LogLevel::kWarn, 'W', fmt, args);
    va_end(args);
}

void Logger::error(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vlog(LogLevel::kError, 'E', fmt, args);
    va_end(args);
}

void Logger::plot(const char* series_name, float value) {
    if (!series_name) {
        return;
    }
    char buf[128];
    uint64_t uptime = currentUptimeMs();
    size_t len = formatPlotJson(buf, sizeof(buf), uptime, series_name, value);
    if (len > 0) {
        write(reinterpret_cast<const uint8_t*>(buf), len);
    }
}

void Logger::plot(const char* series_name, int32_t value) {
    if (!series_name) {
        return;
    }
    char buf[128];
    uint64_t uptime = currentUptimeMs();
    size_t len = formatPlotJson(buf, sizeof(buf), uptime, series_name, value);
    if (len > 0) {
        write(reinterpret_cast<const uint8_t*>(buf), len);
    }
}

}  // namespace nowire
