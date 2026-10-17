#include <Arduino.h>
#include <NoWire.h>

void setup() {
    Serial.begin(115200);

    nowire::StaticConfig config;
    config.default_hostname = "nowire-demo";
    config.firmware_version = "1.0.0";

    // Starts Wi-Fi, WiFiManager portal if needed, REST API, Telnet, WebSocket, and OTA
    nowire::NoWire.begin(config);
}

void loop() {
    nowire::NoWire.loop();

    static uint32_t last_print = 0;
    if (millis() - last_print > 5000) {
        last_print = millis();
        Log.info("Device heartbeat - IP: %s", nowire::NoWire.ipAddress());
    }
}
