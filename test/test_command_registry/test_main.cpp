#include <stdio.h>
#include <string.h>
#include <unity.h>
#include "nowire/command_registry.hpp"

using namespace nowire;

void test_command_registration_and_dispatch() {
    CommandRegistry reg;
    bool ping_called = false;

    bool registered =
        reg.onCommand("PING", "Replies PONG", [&ping_called](const char* cmd, const char* args) {
            (void)cmd;
            (void)args;
            ping_called = true;
            return CommandResponse::success("PONG");
        });

    TEST_ASSERT_TRUE(registered);
    TEST_ASSERT_EQUAL(1, reg.count());

    CommandResponse res = reg.dispatchLine("ping");
    TEST_ASSERT_TRUE(ping_called);
    TEST_ASSERT_TRUE(res.ok);
    TEST_ASSERT_EQUAL_STRING("PONG", res.message);
}

void test_command_arguments() {
    CommandRegistry reg;
    char received_args[64] = {0};

    reg.onCommand("SET", "Set a parameter", [&received_args](const char* cmd, const char* args) {
        (void)cmd;
        snprintf(received_args, sizeof(received_args), "%s", args);
        return CommandResponse::success();
    });

    CommandResponse res = reg.dispatchLine("  SET   speed 120.5  ");
    TEST_ASSERT_TRUE(res.ok);
    TEST_ASSERT_EQUAL_STRING("speed 120.5  ", received_args);
}

void test_command_parameter_schemas_and_category() {
    CommandRegistry reg;

    bool ok = reg.onCommand(
        "MOVE", "Move actuator to coordinates", "Motion",
        {CommandParam::number("x", "X coordinate").withDefault("0").withRange(-100.0f, 100.0f),
         CommandParam::integer("feedrate", "Speed mm/s").withDefault("120").withMin(1.0f).optional(),
         CommandParam::boolean("relative", "Relative mode").withDefault("false").optional(),
         CommandParam::choice("mode", "FAST, NORMAL, PRECISE", "Motion profile")
             .withDefault("NORMAL")
             .optional()},
        [](const char*, const char* args) { return CommandResponse::success(args); });

    TEST_ASSERT_TRUE(ok);
    TEST_ASSERT_EQUAL(1, reg.count());

    const CommandEntry& entry = reg.entries()[0];
    TEST_ASSERT_EQUAL_STRING("MOVE", entry.name);
    TEST_ASSERT_EQUAL_STRING("Motion", entry.category);
    TEST_ASSERT_EQUAL(4, entry.param_count);

    TEST_ASSERT_EQUAL_STRING("x", entry.params[0].name);
    TEST_ASSERT_EQUAL(ParamType::kFloat, entry.params[0].type);
    TEST_ASSERT_TRUE(entry.params[0].required);
    TEST_ASSERT_TRUE(entry.params[0].has_min);
    TEST_ASSERT_TRUE(entry.params[0].has_max);
    TEST_ASSERT_EQUAL_FLOAT(-100.0f, entry.params[0].min_value);
    TEST_ASSERT_EQUAL_FLOAT(100.0f, entry.params[0].max_value);

    TEST_ASSERT_EQUAL_STRING("feedrate", entry.params[1].name);
    TEST_ASSERT_EQUAL(ParamType::kInt, entry.params[1].type);
    TEST_ASSERT_FALSE(entry.params[1].required);
    TEST_ASSERT_TRUE(entry.params[1].has_min);
    TEST_ASSERT_FALSE(entry.params[1].has_max);

    TEST_ASSERT_EQUAL_STRING("relative", entry.params[2].name);
    TEST_ASSERT_EQUAL(ParamType::kBool, entry.params[2].type);
    TEST_ASSERT_EQUAL_STRING("false", entry.params[2].default_value);

    TEST_ASSERT_EQUAL_STRING("mode", entry.params[3].name);
    TEST_ASSERT_EQUAL(ParamType::kEnum, entry.params[3].type);
    TEST_ASSERT_EQUAL_STRING("NORMAL", entry.params[3].default_value);
}

void test_commands_json_serialization_and_escaping() {
    CommandRegistry reg;

    reg.onCommand("PING", "Echo \"quoted\" \\ text", "System", {},
                  [](const char*, const char*) { return CommandResponse::success("PONG"); });

    reg.onCommand(
        "LOGLEVEL", "Set log level", "System",
        {CommandParam::choice("level", "NONE, ERROR, INFO", "Log verbosity")
             .withDefault("INFO")
             .optional()},
        [](const char*, const char*) { return CommandResponse::success(); });

    char json_buf[1024] = {0};
    size_t written = reg.formatCommandsJson(json_buf, sizeof(json_buf));
    TEST_ASSERT_GREATER_THAN(0, written);

    TEST_ASSERT_NOT_NULL(strstr(json_buf, "\"name\":\"PING\""));
    TEST_ASSERT_NOT_NULL(strstr(json_buf, "\"desc\":\"Echo \\\"quoted\\\" \\\\ text\""));
    TEST_ASSERT_NOT_NULL(strstr(json_buf, "\"category\":\"System\""));
    TEST_ASSERT_NOT_NULL(strstr(json_buf, "\"params\":[]"));
    TEST_ASSERT_NOT_NULL(strstr(json_buf, "\"name\":\"LOGLEVEL\""));
    TEST_ASSERT_NOT_NULL(strstr(json_buf, "\"type\":\"enum\""));
    TEST_ASSERT_NOT_NULL(strstr(json_buf, "\"required\":false"));
    TEST_ASSERT_NOT_NULL(strstr(json_buf, "\"default\":\"INFO\""));
    TEST_ASSERT_NOT_NULL(strstr(json_buf, "\"options\":[\"NONE\",\"ERROR\",\"INFO\"]"));
}

void test_duplicate_command_updates_metadata() {
    CommandRegistry reg;
    reg.onCommand("SPEED", "Old desc",
                  [](const char*, const char*) { return CommandResponse::success("old"); });
    reg.onCommand("speed", "New desc", "Motion", {CommandParam::number("rpm")},
                  [](const char*, const char*) { return CommandResponse::success("new"); });

    TEST_ASSERT_EQUAL(1, reg.count());
    TEST_ASSERT_EQUAL_STRING("New desc", reg.entries()[0].description);
    TEST_ASSERT_EQUAL_STRING("Motion", reg.entries()[0].category);
    TEST_ASSERT_EQUAL(1, reg.entries()[0].param_count);

    CommandResponse res = reg.dispatchLine("SPEED 100");
    TEST_ASSERT_TRUE(res.ok);
    TEST_ASSERT_EQUAL_STRING("new", res.message);
}

void test_fallback_handler() {
    CommandRegistry reg;
    bool fallback_called = false;

    reg.onFallback([&fallback_called](const char* cmd, const char* args) {
        (void)args;
        if (strcmp(cmd, "G0") == 0) {
            fallback_called = true;
            return CommandResponse::success("GCode handled");
        }
        return CommandResponse::error("Unknown GCode");
    });

    CommandResponse res = reg.dispatchLine("G0 X10 Y20");
    TEST_ASSERT_TRUE(fallback_called);
    TEST_ASSERT_TRUE(res.ok);
    TEST_ASSERT_EQUAL_STRING("GCode handled", res.message);

    CommandResponse res2 = reg.dispatchLine("UNKNOWN_CMD");
    TEST_ASSERT_FALSE(res2.ok);
}

void test_unknown_command_without_fallback() {
    CommandRegistry reg;
    CommandResponse res = reg.dispatchLine("FOOBAR");
    TEST_ASSERT_FALSE(res.ok);
    TEST_ASSERT_EQUAL_STRING("Unknown command: FOOBAR", res.message);
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_command_registration_and_dispatch);
    RUN_TEST(test_command_arguments);
    RUN_TEST(test_command_parameter_schemas_and_category);
    RUN_TEST(test_commands_json_serialization_and_escaping);
    RUN_TEST(test_duplicate_command_updates_metadata);
    RUN_TEST(test_fallback_handler);
    RUN_TEST(test_unknown_command_without_fallback);
    return UNITY_END();
}
