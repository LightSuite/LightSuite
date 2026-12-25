#pragma once

#include <string>
#include <utility>
#include <vector>

// Minimal, strict JSON reader (RFC 8259 subset with full string/number grammar)
// used by the release metadata parser. Win32-free.
namespace core {

struct JsonValue {
    enum class Type { Null, Bool, Number, String, Array, Object };

    Type type = Type::Null;
    bool boolean = false;
    double number = 0.0;
    std::string string;
    std::vector<JsonValue> array;
    std::vector<std::pair<std::string, JsonValue>> object;

    // Object member lookup; returns nullptr when absent or not an object.
    const JsonValue* find(const std::string& key) const;
};

bool parse_json(const std::string& text, JsonValue& out);
std::wstring utf8_to_wide(const std::string& text);

} // namespace core
