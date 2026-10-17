#if defined(ESP8266)

#include <Arduino.h>
#include <Preferences.h>
#include <string.h>
#include "nowire/hal/storage.hpp"

namespace nowire {
namespace hal {

namespace {
constexpr const char* kNamespace = "nowire";
constexpr const char* kKeySsid = "ssid";
constexpr const char* kKeyPass = "pass";
constexpr const char* kKeyHost = "host";
constexpr const char* kKeyOtaPass = "ota_pass";
constexpr const char* kKeyLogWifi = "log_wifi";
constexpr const char* kKeyLogLevel = "log_level";
}  // namespace

bool Storage::init() {
    return true;
}

bool Storage::loadSettings(const StaticConfig& defaults, PersistedSettings& out) {
    Preferences prefs;
    if (!prefs.begin(kNamespace, true)) {
        return false;
    }

    String ssid = prefs.getString(kKeySsid, "");
    String pass = prefs.getString(kKeyPass, "");
    String host = prefs.getString(kKeyHost, defaults.default_hostname);
    String ota_pass = prefs.getString(kKeyOtaPass, "");
    bool log_wifi = prefs.getBool(kKeyLogWifi, true);
    uint8_t level_val = prefs.getUChar(kKeyLogLevel, static_cast<uint8_t>(defaults.default_log_level));

    prefs.end();

    snprintf(out.ssid, sizeof(out.ssid), "%s", ssid.c_str());
    snprintf(out.password, sizeof(out.password), "%s", pass.c_str());
    snprintf(out.hostname, sizeof(out.hostname), "%s", host.c_str());
    snprintf(out.ota_password, sizeof(out.ota_password), "%s", ota_pass.c_str());
    out.wifi_logging_enabled = log_wifi;
    out.log_level = static_cast<LogLevel>(level_val);

    return true;
}

bool Storage::saveSettings(const PersistedSettings& in) {
    Preferences prefs;
    if (!prefs.begin(kNamespace, false)) {
        return false;
    }

    prefs.putString(kKeySsid, in.ssid);
    prefs.putString(kKeyPass, in.password);
    prefs.putString(kKeyHost, in.hostname);
    prefs.putString(kKeyOtaPass, in.ota_password);
    prefs.putBool(kKeyLogWifi, in.wifi_logging_enabled);
    prefs.putUChar(kKeyLogLevel, static_cast<uint8_t>(in.log_level));

    prefs.end();
    return true;
}

bool Storage::clearWifiCredentials() {
    Preferences prefs;
    if (!prefs.begin(kNamespace, false)) {
        return false;
    }
    prefs.remove(kKeySsid);
    prefs.remove(kKeyPass);
    prefs.end();
    return true;
}

bool Storage::clearAll() {
    Preferences prefs;
    if (!prefs.begin(kNamespace, false)) {
        return false;
    }
    prefs.clear();
    prefs.end();
    return true;
}

}  // namespace hal
}  // namespace nowire

#endif  // defined(ESP8266)
