#pragma once

#include "nowire/config.hpp"

namespace nowire {
namespace hal {

class Storage {
public:
    static bool init();
    static bool loadSettings(const StaticConfig& defaults, PersistedSettings& out);
    static bool saveSettings(const PersistedSettings& in);
    static bool clearWifiCredentials();
    static bool clearAll();
};

}  // namespace hal
}  // namespace nowire
