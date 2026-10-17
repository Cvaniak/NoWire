#pragma once

#include <stdint.h>
#include <functional>
#include "nowire/command_registry.hpp"
#include "nowire/config.hpp"
#include "nowire/ota_manager.hpp"

#if defined(ESP32)
#include <WebServer.h>
using HttpServerType = WebServer;
#elif defined(ESP8266)
#include <ESP8266WebServer.h>
using HttpServerType = ESP8266WebServer;
#endif

namespace nowire {

using ActionCallback = std::function<void()>;

class HttpApiServer {
public:
    explicit HttpApiServer(uint16_t port = 80);
    ~HttpApiServer() = default;

    void setDependencies(const StaticConfig* static_cfg,
                         PersistedSettings* settings,
                         CommandRegistry* commands,
                         OtaManager* ota,
                         ActionCallback on_reboot_requested,
                         ActionCallback on_reset_wifi_requested);

    void begin();
    void loop();

private:
#if defined(ARDUINO)
    void sendCorsHeaders();
    bool checkAuth();

    void handleRoot();
    void handleInfo();
    void handleSettings();
    void handleReboot();
    void handleResetWifi();
    void handleCmd();
    void handleUpdateEnd();
    void handleUpdateUpload();
    void handleNotFound();

    HttpServerType server_;
#endif

    const StaticConfig* static_cfg_ = nullptr;
    PersistedSettings* settings_ = nullptr;
    CommandRegistry* commands_ = nullptr;
    OtaManager* ota_ = nullptr;
    ActionCallback on_reboot_requested_ = nullptr;
    ActionCallback on_reset_wifi_requested_ = nullptr;
};

}  // namespace nowire
