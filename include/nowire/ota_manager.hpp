#pragma once

#include <stdint.h>
#include <stddef.h>
#include "nowire/config.hpp"

#if defined(ESP32)
#include <ArduinoOTA.h>
#include <Update.h>
#elif defined(ESP8266)
#include <ArduinoOTA.h>
#include <Updater.h>
#ifndef UPDATE_SIZE_UNKNOWN
#define UPDATE_SIZE_UNKNOWN ((size_t)-1)
#endif
#endif

namespace nowire {

class OtaManager {
public:
    void begin(const StaticConfig& static_cfg, const PersistedSettings& settings);
    void loop();

    // Browser .bin firmware update streaming methods
    bool beginHttpUpdate(size_t total_size);
    size_t writeHttpChunk(const uint8_t* data, size_t len);
    bool endHttpUpdate();
    bool isUpdateSuccessful() const {
        return update_success_;
    }
    const char* lastError() const {
        return error_msg_;
    }

private:
    char error_msg_[64] = {0};
    bool update_success_ = false;
};

}  // namespace nowire
