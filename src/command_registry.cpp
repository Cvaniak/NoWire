#include "nowire/command_registry.hpp"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

namespace nowire {

CommandResponse CommandResponse::success(const char* msg) {
    CommandResponse res;
    res.ok = true;
    if (msg) {
        snprintf(res.message, sizeof(res.message), "%s", msg);
    } else {
        snprintf(res.message, sizeof(res.message), "OK");
    }
    return res;
}

CommandResponse CommandResponse::error(const char* msg) {
    CommandResponse res;
    res.ok = false;
    if (msg) {
        snprintf(res.message, sizeof(res.message), "%s", msg);
    } else {
        snprintf(res.message, sizeof(res.message), "ERROR");
    }
    return res;
}

bool CommandRegistry::stringEqualsIgnoreCase(const char* a, const char* b) {
    if (!a || !b) {
        return false;
    }
    while (*a && *b) {
        if (tolower(static_cast<unsigned char>(*a)) != tolower(static_cast<unsigned char>(*b))) {
            return false;
        }
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

bool CommandRegistry::onCommand(const char* name, const char* description,
                                CommandHandler handler) {
    if (!name || !handler || count_ >= kMaxCommands) {
        return false;
    }
    // Check if duplicate
    for (size_t i = 0; i < count_; ++i) {
        if (stringEqualsIgnoreCase(entries_[i].name, name)) {
            entries_[i].description = description;
            entries_[i].handler = handler;
            return true;
        }
    }
    entries_[count_] = {name, description, handler};
    ++count_;
    return true;
}

void CommandRegistry::onFallback(CommandHandler fallback_handler) {
    fallback_ = fallback_handler;
}

CommandResponse CommandRegistry::dispatchLine(const char* raw_line) const {
    if (!raw_line) {
        return CommandResponse::error("Empty command line");
    }

    // Skip leading whitespace
    while (*raw_line && isspace(static_cast<unsigned char>(*raw_line))) {
        ++raw_line;
    }
    if (*raw_line == '\0') {
        return CommandResponse::success("Empty line");
    }

    // Extract first token (command name)
    char cmd_token[32] = {0};
    size_t i = 0;
    while (*raw_line && !isspace(static_cast<unsigned char>(*raw_line)) &&
           i < sizeof(cmd_token) - 1) {
        cmd_token[i++] = *raw_line++;
    }
    cmd_token[i] = '\0';

    // Skip whitespace between cmd and args
    while (*raw_line && isspace(static_cast<unsigned char>(*raw_line))) {
        ++raw_line;
    }
    const char* args = raw_line;

    // Match against registered commands
    for (size_t j = 0; j < count_; ++j) {
        if (stringEqualsIgnoreCase(entries_[j].name, cmd_token)) {
            if (entries_[j].handler) {
                return entries_[j].handler(cmd_token, args);
            }
        }
    }

    // Fall back if defined (e.g. raw GCode or unknown command handler)
    if (fallback_) {
        return fallback_(cmd_token, args);
    }

    char err[128];
    snprintf(err, sizeof(err), "Unknown command: %s", cmd_token);
    return CommandResponse::error(err);
}

}  // namespace nowire
