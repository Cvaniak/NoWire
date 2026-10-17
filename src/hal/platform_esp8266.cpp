#if defined(ESP8266)

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <stdio.h>
#include <string.h>
#include "nowire/hal/platform.hpp"

namespace nowire {
namespace hal {

const char* Platform::getChipModel() {
    return "ESP8266";
}

const char* Platform::getSdkVersion() {
    static char v[32] = {0};
    if (v[0] == '\0') {
        String ver = ESP.getCoreVersion();
        snprintf(v, sizeof(v), "%s", ver.c_str());
    }
    return v;
}

uint32_t Platform::getCpuFreqMhz() {
    return ESP.getCpuFreqMHz();
}

uint32_t Platform::getFreeHeapBytes() {
    return ESP.getFreeHeap();
}

uint32_t Platform::getFlashSizeBytes() {
    return ESP.getFlashChipRealSize();
}

uint64_t Platform::getUptimeMs() {
    return static_cast<uint64_t>(millis());
}

void Platform::getMacAddress(char* buffer, size_t max_len) {
    if (!buffer || max_len == 0) {
        return;
    }
    String mac = WiFi.macAddress();
    snprintf(buffer, max_len, "%s", mac.c_str());
}

void Platform::restartChip() {
    ESP.restart();
}

void Platform::fillSystemInfo(SystemInfo& info) {
    info.chip_model = getChipModel();
    info.sdk_version = getSdkVersion();
    info.cpu_freq_mhz = getCpuFreqMhz();
    info.free_heap_bytes = getFreeHeapBytes();
    info.flash_size_bytes = getFlashSizeBytes();
    info.uptime_ms = getUptimeMs();
    info.wifi_rssi_dbm = WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0;
    snprintf(info.ip_address, sizeof(info.ip_address), "%s",
             WiFi.localIP().toString().c_str());
    getMacAddress(info.mac_address, sizeof(info.mac_address));
}

}  // namespace hal
}  // namespace nowire

#endif  // defined(ESP8266)
