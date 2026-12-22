#include <Arduino.h>
#include <NoWire.h>
#include <math.h>

static float target_speed = 50.0f;
static bool motor_enabled = true;

void setup() {
    Serial.begin(115200);

    // Register application-specific commands with typed parameter schemas
    nowire::NoWire.commands().onCommand(
        "SPEED", "Set or get target motor speed", "Motion",
        {nowire::CommandParam::number("speed", "Target RPM (omit to query)")
             .withDefault("50")
             .withRange(-500.0f, 500.0f)
             .optional()},
        [](const char*, const char* args) {
            if (args && strlen(args) > 0) {
                target_speed = atof(args);
                Log.info("Speed updated to %.1f", target_speed);
                char msg[64];
                snprintf(msg, sizeof(msg), "Speed set to %.1f", target_speed);
                return nowire::CommandResponse::success(msg);
            }
            char msg[64];
            snprintf(msg, sizeof(msg), "Current speed: %.1f", target_speed);
            return nowire::CommandResponse::success(msg);
        });

    nowire::NoWire.commands().onCommand(
        "MOVE", "Move to X/Y coordinates at a given feedrate", "Motion",
        {nowire::CommandParam::number("x", "Target X position (mm)").withDefault("0"),
         nowire::CommandParam::number("y", "Target Y position (mm)").withDefault("0"),
         nowire::CommandParam::integer("feedrate", "Feedrate (mm/s)")
             .withDefault("120")
             .withRange(1.0f, 1000.0f)
             .optional(),
         nowire::CommandParam::boolean("relative", "Use relative coordinates")
             .withDefault("false")
             .optional()},
        [](const char*, const char* args) {
            float x = 0.0f;
            float y = 0.0f;
            int feedrate = 120;
            char rel_str[16] = "false";
            int parsed = sscanf(args, "%f %f %d %15s", &x, &y, &feedrate, rel_str);
            if (parsed < 2) {
                return nowire::CommandResponse::error("Expected at least x and y coordinates");
            }
            bool relative = (strcmp(rel_str, "true") == 0 || strcmp(rel_str, "1") == 0);
            char msg[96];
            snprintf(msg, sizeof(msg), "Moving %s to (%.2f, %.2f) @ %d mm/s",
                     relative ? "relative" : "absolute", x, y, feedrate);
            Log.info("%s", msg);
            return nowire::CommandResponse::success(msg);
        });

    nowire::NoWire.commands().onCommand(
        "TOGGLE_MOTOR", "Toggle motor power on/off", "Motion", {},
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
