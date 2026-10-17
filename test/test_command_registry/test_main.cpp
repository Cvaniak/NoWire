#include <stdio.h>
#include <string.h>
#include <unity.h>
#include "nowire/command_registry.hpp"

using namespace nowire;

void test_command_registration_and_dispatch() {
    CommandRegistry reg;
    bool ping_called = false;

    bool registered = reg.onCommand("PING", "Replies PONG",
        [&ping_called](const char* cmd, const char* args) {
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

    reg.onCommand("SET", "Set a parameter",
        [&received_args](const char* cmd, const char* args) {
            (void)cmd;
            snprintf(received_args, sizeof(received_args), "%s", args);
            return CommandResponse::success();
        });

    CommandResponse res = reg.dispatchLine("  SET   speed 120.5  ");
    TEST_ASSERT_TRUE(res.ok);
    TEST_ASSERT_EQUAL_STRING("speed 120.5  ", received_args);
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
    RUN_TEST(test_fallback_handler);
    RUN_TEST(test_unknown_command_without_fallback);
    return UNITY_END();
}
