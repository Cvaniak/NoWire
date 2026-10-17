#include <stdio.h>
#include <string.h>
#include <unity.h>
#include "nowire/logger.hpp"

using namespace nowire;

class TestSink : public ILogSink {
public:
    char last_buffer[512] = {0};
    size_t last_len = 0;
    size_t call_count = 0;
    bool active = true;
    bool network = true;

    void begin() override {}
    void loop() override {}
    void writeBytes(const uint8_t* data, size_t len) override {
        ++call_count;
        if (len < sizeof(last_buffer)) {
            memcpy(last_buffer, data, len);
            last_buffer[len] = '\0';
            last_len = len;
        }
    }
    bool isActive() const override {
        return active;
    }
    bool isNetworkSink() const override {
        return network;
    }
};

void test_log_prefix_formatting() {
    char buf[64];
    size_t len = Logger::formatLogPrefix(buf, sizeof(buf), 'I', 12345);
    TEST_ASSERT_GREATER_THAN(0, len);
    TEST_ASSERT_EQUAL_STRING("[I] [12345] ", buf);
}

void test_plot_json_formatting() {
    char buf[128];
    size_t len = Logger::formatPlotJson(buf, sizeof(buf), 5000, "temp", 23.5000f);
    TEST_ASSERT_GREATER_THAN(0, len);
    TEST_ASSERT_EQUAL_STRING("@plot:{\"t\":5000,\"k\":\"temp\",\"v\":23.5000}\n", buf);

    size_t len_int = Logger::formatPlotJson(buf, sizeof(buf), 6000, "steps", static_cast<int32_t>(1000));
    TEST_ASSERT_GREATER_THAN(0, len_int);
    TEST_ASSERT_EQUAL_STRING("@plot:{\"t\":6000,\"k\":\"steps\",\"v\":1000}\n", buf);
}

void test_log_level_filtering() {
    Logger log;
    TestSink sink;
    log.setSerialEnabled(false);
    log.registerSink(&sink);

    // Set level to INFO: debug should be ignored
    log.setLevel(LogLevel::kInfo);
    sink.call_count = 0;
    log.debug("This is a debug message %d", 1);
    TEST_ASSERT_EQUAL(0, sink.call_count);

    // Info should be recorded
    log.info("Hello world");
    TEST_ASSERT_EQUAL(1, sink.call_count);
    TEST_ASSERT_NOT_NULL(strstr(sink.last_buffer, "[I]"));
    TEST_ASSERT_NOT_NULL(strstr(sink.last_buffer, "Hello world\n"));

    // Warn should be recorded
    log.warn("Warning alert");
    TEST_ASSERT_EQUAL(2, sink.call_count);
    TEST_ASSERT_NOT_NULL(strstr(sink.last_buffer, "[W]"));
    TEST_ASSERT_NOT_NULL(strstr(sink.last_buffer, "Warning alert\n"));
}

void test_wifi_logging_toggle() {
    Logger log;
    TestSink net_sink;
    net_sink.network = true;
    log.setSerialEnabled(false);
    log.registerSink(&net_sink);

    log.setWifiLoggingEnabled(false);
    net_sink.call_count = 0;
    log.info("Message while wifi logging disabled");
    TEST_ASSERT_EQUAL(0, net_sink.call_count);

    log.setWifiLoggingEnabled(true);
    log.info("Message after wifi logging enabled");
    TEST_ASSERT_EQUAL(1, net_sink.call_count);
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_log_prefix_formatting);
    RUN_TEST(test_plot_json_formatting);
    RUN_TEST(test_log_level_filtering);
    RUN_TEST(test_wifi_logging_toggle);
    return UNITY_END();
}
