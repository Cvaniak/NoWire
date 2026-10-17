#pragma once

#include <stdint.h>
#include "nowire/config.hpp"

namespace nowire {
namespace hal {

class Platform {
public:
    static const char* getChipModel();
    static const char* getSdkVersion();
    static uint32_t getCpuFreqMhz();
    static uint32_t getFreeHeapBytes();
    static uint32_t getFlashSizeBytes();
    static uint64_t getUptimeMs();
    static void getMacAddress(char* buffer, size_t max_len);
    static void restartChip();
    static void fillSystemInfo(SystemInfo& info);
};

}  // namespace hal
}  // namespace nowire
