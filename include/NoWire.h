#pragma once

#include "nowire/config.hpp"
#include "nowire/command_registry.hpp"
#include "nowire/logger.hpp"
#include "nowire/engine.hpp"

#if defined(ARDUINO)
#include "nowire/hal/platform.hpp"
#include "nowire/hal/storage.hpp"
#endif

// Convenience macro for user projects
#define Log nowire::NoWire.log()
