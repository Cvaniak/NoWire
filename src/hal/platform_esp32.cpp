#if defined(ESP32)

#include <Arduino.h>
#include <WiFi.h>
#include <esp_idf_version.h>
#include <stdio.h>
#include <string.h>
#include "nowire/hal/platform.hpp"

namespace nowire {
namespace hal {

const char* Platform::getChipModel() {
#if defined(CONFIG_IDF_TARGET_ESP32S3)
    return "ESP32-S3";
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
    return "ESP32-C3";
#elif defined(CONFIG_IDF_TARGET_ESP32S2)
    return "ESP32-S2";
#elif defined(CONFIG_IDF_TARGET_ESP32C6)
    return "ESP32-C6";
#elif defined(CONFIG_IDF_TARGET_ESP32)
    return "ESP32";
#else
    return ESP.getChipModel();
#endif
}

const char* Platform::getSdkVersion() {
    return esp_get_idf_version();
}

uint32_t Platform::getCpuFreqMhz() {
    return ESP.getCpuFreqMHz();
}

uint32_t Platform::getFreeHeapBytes() {
    return ESP.getFreeHeap();
}

uint32_t Platform::getFlashSizeBytes() {
    return ESP.getFlashChipSize();
}

uint64_t Platform::getUptimeMs() {
    return static_cast<uint64_t>(esp_timer_get_time() / 1000ULL);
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

#endif  // defined(ESP32)
