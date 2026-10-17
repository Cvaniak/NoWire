#include "nowire/ota_manager.hpp"

#if defined(ARDUINO)

#include <stdio.h>
#include <string.h>

namespace nowire {

void OtaManager::begin(const StaticConfig& static_cfg, const PersistedSettings& settings) {
    ArduinoOTA.setPort(static_cfg.ota_port);
    ArduinoOTA.setHostname(settings.hostname);

    if (settings.ota_password[0] != '\0') {
        ArduinoOTA.setPassword(settings.ota_password);
    }

    ArduinoOTA.onStart([]() {
        // Prepare before flashing (e.g. pause background interrupts if needed)
    });

    ArduinoOTA.begin();
}

void OtaManager::loop() {
    ArduinoOTA.handle();
}

bool OtaManager::beginHttpUpdate(size_t total_size) {
    error_msg_[0] = '\0';
    update_success_ = false;

    size_t size = (total_size > 0) ? total_size : UPDATE_SIZE_UNKNOWN;
#if defined(ESP32)
    if (!Update.begin(size, U_FLASH)) {
        snprintf(error_msg_, sizeof(error_msg_), "Update.begin failed (code %d)", Update.getError());
        return false;
    }
#elif defined(ESP8266)
    if (!Update.begin(size, U_FLASH)) {
        snprintf(error_msg_, sizeof(error_msg_), "Update.begin failed (code %d)", Update.getError());
        return false;
    }
#endif
    return true;
}

size_t OtaManager::writeHttpChunk(const uint8_t* data, size_t len) {
    if (!data || len == 0) {
        return 0;
    }
    size_t written = Update.write(const_cast<uint8_t*>(data), len);
    if (written != len) {
#if defined(ESP32)
        snprintf(error_msg_, sizeof(error_msg_), "Write error: %d/%zu written", Update.getError(), len);
#elif defined(ESP8266)
        snprintf(error_msg_, sizeof(error_msg_), "Write error: %d/%zu written", Update.getError(), len);
#endif
    }
    return written;
}

bool OtaManager::endHttpUpdate() {
    if (Update.end(true)) {
        update_success_ = true;
        return true;
    }
    snprintf(error_msg_, sizeof(error_msg_), "Update.end failed (code %d)", Update.getError());
    update_success_ = false;
    return false;
}

}  // namespace nowire

#endif  // defined(ARDUINO)
