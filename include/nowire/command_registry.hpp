#pragma once

#include <stddef.h>
#include <stdint.h>
#include <functional>
#include <initializer_list>

namespace nowire {

struct CommandResponse {
    bool ok = true;
    char message[128] = "OK";

    static CommandResponse success(const char* msg = "OK");
    static CommandResponse error(const char* msg);
};

using CommandHandler = std::function<CommandResponse(const char* cmd, const char* args)>;
using JsonWriteFn = std::function<void(const char* str)>;

enum class ParamType : uint8_t {
    kString = 0,
    kInt = 1,
    kFloat = 2,
    kBool = 3,
    kEnum = 4,
};

const char* paramTypeToString(ParamType type);

struct CommandParam {
    const char* name = nullptr;
    ParamType type = ParamType::kString;
    const char* description = nullptr;
    const char* default_value = nullptr;
    const char* options = nullptr;  // Comma-separated choices for kEnum
    bool required = true;
    bool has_min = false;
    bool has_max = false;
    float min_value = 0.0f;
    float max_value = 0.0f;

    static CommandParam string(const char* param_name, const char* desc = nullptr);
    static CommandParam integer(const char* param_name, const char* desc = nullptr);
    static CommandParam number(const char* param_name, const char* desc = nullptr);
    static CommandParam boolean(const char* param_name, const char* desc = nullptr);
    static CommandParam choice(const char* param_name, const char* options_csv,
                               const char* desc = nullptr);

    CommandParam& withDefault(const char* value);
    CommandParam& optional();
    CommandParam& withMin(float min_val);
    CommandParam& withMax(float max_val);
    CommandParam& withRange(float min_val, float max_val);
};

struct CommandEntry {
    static constexpr size_t kMaxParams = 8;

    const char* name = nullptr;
    const char* description = nullptr;
    const char* category = nullptr;
    CommandParam params[kMaxParams]{};
    size_t param_count = 0;
    CommandHandler handler = nullptr;

    CommandEntry() = default;
    CommandEntry(const char* n, const char* d, CommandHandler h, const char* cat = nullptr)
        : name(n), description(d), category(cat), handler(std::move(h)) {}
};

class CommandRegistry {
public:
    static constexpr size_t kMaxCommands = 32;

    bool onCommand(const char* name, const char* description, CommandHandler handler);
    bool onCommand(const char* name, const char* description,
                   std::initializer_list<CommandParam> params, CommandHandler handler);
    bool onCommand(const char* name, const char* description, const char* category,
                   std::initializer_list<CommandParam> params, CommandHandler handler);
    void onFallback(CommandHandler fallback_handler);

    CommandResponse dispatchLine(const char* raw_line) const;

    const CommandEntry* entries() const {
        return entries_;
    }
    size_t count() const {
        return count_;
    }

    static void writeEscapedJsonString(const char* src, const JsonWriteFn& write);
    void writeCommandsJson(const JsonWriteFn& write) const;
    size_t formatCommandsJson(char* buf, size_t buf_size) const;

private:
    static bool stringEqualsIgnoreCase(const char* a, const char* b);

    CommandEntry entries_[kMaxCommands]{};
    size_t count_ = 0;
    CommandHandler fallback_ = nullptr;
};

}  // namespace nowire
