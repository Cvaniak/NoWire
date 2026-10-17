#pragma once

#include <stddef.h>
#include <functional>

namespace nowire {

struct CommandResponse {
    bool ok = true;
    char message[128] = "OK";

    static CommandResponse success(const char* msg = "OK");
    static CommandResponse error(const char* msg);
};

using CommandHandler = std::function<CommandResponse(const char* cmd, const char* args)>;

struct CommandEntry {
    const char* name = nullptr;
    const char* description = nullptr;
    CommandHandler handler = nullptr;

    CommandEntry() = default;
    CommandEntry(const char* n, const char* d, CommandHandler h)
        : name(n), description(d), handler(std::move(h)) {}
};

class CommandRegistry {
public:
    static constexpr size_t kMaxCommands = 16;

    bool onCommand(const char* name, const char* description, CommandHandler handler);
    void onFallback(CommandHandler fallback_handler);

    CommandResponse dispatchLine(const char* raw_line) const;

    const CommandEntry* entries() const {
        return entries_;
    }
    size_t count() const {
        return count_;
    }

private:
    static bool stringEqualsIgnoreCase(const char* a, const char* b);

    CommandEntry entries_[kMaxCommands]{};
    size_t count_ = 0;
    CommandHandler fallback_ = nullptr;
};

}  // namespace nowire
