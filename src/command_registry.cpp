#include "nowire/command_registry.hpp"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <utility>

namespace nowire {

const char* paramTypeToString(ParamType type) {
    switch (type) {
        case ParamType::kString:
            return "string";
        case ParamType::kInt:
            return "int";
        case ParamType::kFloat:
            return "float";
        case ParamType::kBool:
            return "bool";
        case ParamType::kEnum:
            return "enum";
    }
    return "string";
}

CommandParam CommandParam::string(const char* param_name, const char* desc) {
    CommandParam p;
    p.name = param_name;
    p.type = ParamType::kString;
    p.description = desc;
    return p;
}

CommandParam CommandParam::integer(const char* param_name, const char* desc) {
    CommandParam p;
    p.name = param_name;
    p.type = ParamType::kInt;
    p.description = desc;
    return p;
}

CommandParam CommandParam::number(const char* param_name, const char* desc) {
    CommandParam p;
    p.name = param_name;
    p.type = ParamType::kFloat;
    p.description = desc;
    return p;
}

CommandParam CommandParam::boolean(const char* param_name, const char* desc) {
    CommandParam p;
    p.name = param_name;
    p.type = ParamType::kBool;
    p.description = desc;
    p.default_value = "false";
    return p;
}

CommandParam CommandParam::choice(const char* param_name, const char* options_csv,
                                  const char* desc) {
    CommandParam p;
    p.name = param_name;
    p.type = ParamType::kEnum;
    p.options = options_csv;
    p.description = desc;
    return p;
}

CommandParam& CommandParam::withDefault(const char* value) {
    default_value = value;
    return *this;
}

CommandParam& CommandParam::optional() {
    required = false;
    return *this;
}

CommandParam& CommandParam::withMin(float min_val) {
    has_min = true;
    min_value = min_val;
    return *this;
}

CommandParam& CommandParam::withMax(float max_val) {
    has_max = true;
    max_value = max_val;
    return *this;
}

CommandParam& CommandParam::withRange(float min_val, float max_val) {
    has_min = true;
    has_max = true;
    min_value = min_val;
    max_value = max_val;
    return *this;
}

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

bool CommandRegistry::onCommand(const char* name, const char* description, CommandHandler handler) {
    return onCommand(name, description, nullptr, {}, std::move(handler));
}

bool CommandRegistry::onCommand(const char* name, const char* description,
                                std::initializer_list<CommandParam> params,
                                CommandHandler handler) {
    return onCommand(name, description, nullptr, params, std::move(handler));
}

bool CommandRegistry::onCommand(const char* name, const char* description, const char* category,
                                std::initializer_list<CommandParam> params,
                                CommandHandler handler) {
    if (!name || !handler) {
        return false;
    }

    CommandEntry* target = nullptr;
    for (size_t i = 0; i < count_; ++i) {
        if (stringEqualsIgnoreCase(entries_[i].name, name)) {
            target = &entries_[i];
            break;
        }
    }

    if (!target) {
        if (count_ >= kMaxCommands) {
            return false;
        }
        target = &entries_[count_];
        ++count_;
    }

    target->name = name;
    target->description = description;
    target->category = category;
    target->handler = std::move(handler);
    target->param_count = 0;

    for (const CommandParam& p : params) {
        if (target->param_count >= CommandEntry::kMaxParams) {
            break;
        }
        if (p.name && p.name[0] != '\0') {
            target->params[target->param_count] = p;
            ++target->param_count;
        }
    }

    return true;
}

void CommandRegistry::onFallback(CommandHandler fallback_handler) {
    fallback_ = std::move(fallback_handler);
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

void CommandRegistry::writeEscapedJsonString(const char* src, const JsonWriteFn& write) {
    if (!write || !src) {
        return;
    }
    char chunk[64];
    size_t len = 0;
    auto flush = [&]() {
        if (len > 0) {
            chunk[len] = '\0';
            write(chunk);
            len = 0;
        }
    };

    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(src); *p != '\0'; ++p) {
        unsigned char c = *p;
        const char* esc = nullptr;
        char unicode_esc[7];
        switch (c) {
            case '\"':
                esc = "\\\"";
                break;
            case '\\':
                esc = "\\\\";
                break;
            case '\b':
                esc = "\\b";
                break;
            case '\f':
                esc = "\\f";
                break;
            case '\n':
                esc = "\\n";
                break;
            case '\r':
                esc = "\\r";
                break;
            case '\t':
                esc = "\\t";
                break;
            default:
                if (c < 0x20) {
                    snprintf(unicode_esc, sizeof(unicode_esc), "\\u%04x", static_cast<unsigned>(c));
                    esc = unicode_esc;
                }
                break;
        }

        if (esc) {
            flush();
            write(esc);
        } else {
            chunk[len++] = static_cast<char>(c);
            if (len >= sizeof(chunk) - 1) {
                flush();
            }
        }
    }
    flush();
}

void CommandRegistry::writeCommandsJson(const JsonWriteFn& write) const {
    if (!write) {
        return;
    }

    write("[");
    for (size_t i = 0; i < count_; ++i) {
        if (i > 0) {
            write(",");
        }
        const CommandEntry& entry = entries_[i];
        write("{\"name\":\"");
        writeEscapedJsonString(entry.name ? entry.name : "", write);
        write("\",\"desc\":\"");
        writeEscapedJsonString(entry.description ? entry.description : "", write);
        write("\"");

        if (entry.category && entry.category[0] != '\0') {
            write(",\"category\":\"");
            writeEscapedJsonString(entry.category, write);
            write("\"");
        }

        write(",\"params\":[");
        for (size_t j = 0; j < entry.param_count; ++j) {
            if (j > 0) {
                write(",");
            }
            const CommandParam& p = entry.params[j];
            write("{\"name\":\"");
            writeEscapedJsonString(p.name ? p.name : "", write);
            write("\",\"type\":\"");
            write(paramTypeToString(p.type));
            write("\",\"required\":");
            write(p.required ? "true" : "false");

            if (p.default_value) {
                write(",\"default\":\"");
                writeEscapedJsonString(p.default_value, write);
                write("\"");
            }
            if (p.description && p.description[0] != '\0') {
                write(",\"desc\":\"");
                writeEscapedJsonString(p.description, write);
                write("\"");
            }
            if (p.has_min && isfinite(p.min_value)) {
                char num_buf[32];
                snprintf(num_buf, sizeof(num_buf), ",\"min\":%g",
                         static_cast<double>(p.min_value));
                write(num_buf);
            }
            if (p.has_max && isfinite(p.max_value)) {
                char num_buf[32];
                snprintf(num_buf, sizeof(num_buf), ",\"max\":%g",
                         static_cast<double>(p.max_value));
                write(num_buf);
            }
            if (p.type == ParamType::kEnum && p.options && p.options[0] != '\0') {
                write(",\"options\":[");
                const char* cur = p.options;
                bool first_opt = true;
                while (*cur != '\0') {
                    const char* comma = strchr(cur, ',');
                    const char* seg_end = comma ? comma : cur + strlen(cur);
                    const char* start = cur;
                    while (start < seg_end && isspace(static_cast<unsigned char>(*start))) {
                        ++start;
                    }
                    const char* end = seg_end;
                    while (end > start && isspace(static_cast<unsigned char>(*(end - 1)))) {
                        --end;
                    }
                    if (end > start) {
                        char opt_buf[64];
                        size_t opt_len = static_cast<size_t>(end - start);
                        if (opt_len >= sizeof(opt_buf)) {
                            opt_len = sizeof(opt_buf) - 1;
                        }
                        memcpy(opt_buf, start, opt_len);
                        opt_buf[opt_len] = '\0';
                        if (!first_opt) {
                            write(",");
                        }
                        write("\"");
                        writeEscapedJsonString(opt_buf, write);
                        write("\"");
                        first_opt = false;
                    }
                    cur = comma ? comma + 1 : seg_end;
                }
                write("]");
            }
            write("}");
        }
        write("]}");
    }
    write("]");
}

size_t CommandRegistry::formatCommandsJson(char* buf, size_t buf_size) const {
    if (!buf || buf_size == 0) {
        return 0;
    }
    size_t offset = 0;
    buf[0] = '\0';
    writeCommandsJson([&](const char* str) {
        if (!str || offset >= buf_size - 1) {
            return;
        }
        size_t slen = strlen(str);
        size_t avail = buf_size - 1 - offset;
        size_t to_copy = slen < avail ? slen : avail;
        memcpy(buf + offset, str, to_copy);
        offset += to_copy;
        buf[offset] = '\0';
    });
    return offset;
}

}  // namespace nowire
