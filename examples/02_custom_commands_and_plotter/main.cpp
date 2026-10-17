#include <Arduino.h>
#include <NoWire.h>
#include <math.h>

static float target_speed = 50.0f;
static bool motor_enabled = true;

void setup() {
    Serial.begin(115200);

    // Register application-specific commands (accessible via HTTP, WebSocket, & Telnet)
    nowire::NoWire.commands().onCommand("SPEED", "Set or get motor speed (e.g. SPEED 120)",
        [](const char*, const char* args) {
            if (args && strlen(args) > 0) {
                target_speed = atof(args);
                Log.info("Speed updated to %.1f", target_speed);
                return nowire::CommandResponse::success();
            }
            char msg[64];
            snprintf(msg, sizeof(msg), "Current speed: %.1f", target_speed);
            return nowire::CommandResponse::success(msg);
        });

    nowire::NoWire.commands().onCommand("TOGGLE_MOTOR", "Toggle motor power on/off",
        [](const char*, const char*) {
            motor_enabled = !motor_enabled;
            Log.warn("Motor power is now: %s", motor_enabled ? "ENABLED" : "DISABLED");
            return nowire::CommandResponse::success(motor_enabled ? "Motor ON" : "Motor OFF");
        });

    // Fallback for custom motion / G-Code parsing
    nowire::NoWire.commands().onFallback(
        [](const char* cmd, const char* args) {
            if (cmd[0] == 'G' || cmd[0] == 'g') {
                Log.info("Executing G-Code: %s %s", cmd, args);
                return nowire::CommandResponse::success("G-Code dispatched");
            }
            return nowire::CommandResponse::error("Unknown command");
        });

    nowire::StaticConfig config;
    config.default_hostname = "motor-controller";
    nowire::NoWire.begin(config);
}

void loop() {
    nowire::NoWire.loop();

    // Stream live telemetry to the Web Dashboard Plotter at 10 Hz
    static uint32_t last_plot_ms = 0;
    if (millis() - last_plot_ms >= 100) {
        last_plot_ms = millis();
        float t = millis() / 1000.0f;
        float wave = sinf(t * 2.0f) * target_speed;
        float cos_wave = cosf(t * 2.0f) * (target_speed * 0.7f);

        // Structured telemetry: automatically graphed by web/index.html
        Log.plot("velocity", wave);
        Log.plot("torque", cos_wave);
    }
}
