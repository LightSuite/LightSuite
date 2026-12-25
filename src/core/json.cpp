#include "json.h"

#include <cstddef>

namespace core {

namespace {

constexpr int kMaxDepth = 64;

void append_utf8(std::string& out, unsigned int cp) {
    if (cp <= 0x7F) {
        out.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

int hex_digit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

class JsonParser {
public:
    explicit JsonParser(const std::string& text) : text_(text) {}

    bool parse(JsonValue& out) {
        skip_ws();
        if (!parse_value(out, 0)) return false;
        skip_ws();
        return pos_ == text_.size();
    }

private:
    const std::string& text_;
    size_t pos_ = 0;

    bool eof() const { return pos_ >= text_.size(); }
    char peek() const { return text_[pos_]; }

    void skip_ws() {
        while (!eof()) {
            const char c = text_[pos_];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
                ++pos_;
            } else {
                break;
            }
        }
    }

    bool consume_literal(const char* literal) {
        size_t i = 0;
        while (literal[i] != '\0') {
            if (pos_ + i >= text_.size() || text_[pos_ + i] != literal[i]) return false;
            ++i;
        }
        pos_ += i;
        return true;
    }

    bool parse_value(JsonValue& out, int depth) {
        if (depth > kMaxDepth || eof()) return false;
        switch (peek()) {
        case '{':
            return parse_object(out, depth);
        case '[':
            return parse_array(out, depth);
        case '"':
            out = JsonValue();
            out.type = JsonValue::Type::String;
            return parse_string(out.string);
        case 't':
            if (!consume_literal("true")) return false;
            out = JsonValue();
            out.type = JsonValue::Type::Bool;
            out.boolean = true;
            return true;
        case 'f':
            if (!consume_literal("false")) return false;
            out = JsonValue();
            out.type = JsonValue::Type::Bool;
            out.boolean = false;
            return true;
        case 'n':
            if (!consume_literal("null")) return false;
            out = JsonValue();
            return true;
        default:
            if (peek() == '-' || (peek() >= '0' && peek() <= '9')) {
                out = JsonValue();
                out.type = JsonValue::Type::Number;
                return parse_number(out.number);
            }
            return false;
        }
    }

    bool parse_array(JsonValue& out, int depth) {
        out = JsonValue();
        out.type = JsonValue::Type::Array;
        ++pos_; // '['
        skip_ws();
        if (!eof() && peek() == ']') {
            ++pos_;
            return true;
        }
        for (;;) {
            JsonValue item;
            skip_ws();
            if (!parse_value(item, depth + 1)) return false;
            out.array.push_back(std::move(item));
            skip_ws();
            if (eof()) return false;
            if (peek() == ',') {
                ++pos_;
                continue;
            }
            if (peek() == ']') {
                ++pos_;
                return true;
            }
            return false;
        }
    }

    bool parse_object(JsonValue& out, int depth) {
        out = JsonValue();
        out.type = JsonValue::Type::Object;
        ++pos_; // '{'
        skip_ws();
        if (!eof() && peek() == '}') {
            ++pos_;
            return true;
        }
        for (;;) {
            skip_ws();
            if (eof() || peek() != '"') return false;
            std::string key;
            if (!parse_string(key)) return false;
            skip_ws();
            if (eof() || peek() != ':') return false;
            ++pos_;
            skip_ws();
            JsonValue value;
            if (!parse_value(value, depth + 1)) return false;
            out.object.emplace_back(std::move(key), std::move(value));
            skip_ws();
            if (eof()) return false;
            if (peek() == ',') {
                ++pos_;
                continue;
            }
            if (peek() == '}') {
                ++pos_;
                return true;
            }
            return false;
        }
    }

    bool parse_hex4(unsigned int& out) {
        if (pos_ + 4 > text_.size()) return false;
        unsigned int value = 0;
        for (int i = 0; i < 4; ++i) {
            const int digit = hex_digit(text_[pos_ + i]);
            if (digit < 0) return false;
            value = (value << 4) | static_cast<unsigned int>(digit);
        }
        pos_ += 4;
        out = value;
        return true;
    }

    bool parse_string(std::string& out) {
        if (eof() || peek() != '"') return false;
        ++pos_;
        out.clear();
        while (!eof()) {
            const unsigned char c = static_cast<unsigned char>(text_[pos_++]);
            if (c == '"') return true;
            if (c < 0x20) return false;
            if (c != '\\') {
                out.push_back(static_cast<char>(c));
                continue;
            }
            if (eof()) return false;
            const char esc = text_[pos_++];
            switch (esc) {
            case '"': out.push_back('"'); break;
            case '\\': out.push_back('\\'); break;
            case '/': out.push_back('/'); break;
            case 'b': out.push_back('\b'); break;
            case 'f': out.push_back('\f'); break;
            case 'n': out.push_back('\n'); break;
            case 'r': out.push_back('\r'); break;
            case 't': out.push_back('\t'); break;
            case 'u': {
                unsigned int cp = 0;
                if (!parse_hex4(cp)) return false;
                if (cp >= 0xD800 && cp <= 0xDBFF) {
                    const size_t saved = pos_;
                    unsigned int low = 0;
                    if (pos_ + 1 < text_.size() && text_[pos_] == '\\' && text_[pos_ + 1] == 'u') {
                        pos_ += 2;
                        if (parse_hex4(low) && low >= 0xDC00 && low <= 0xDFFF) {
                            cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                        } else {
                            pos_ = saved;
                            low = 0;
                        }
                    }
                    if (low == 0) cp = 0xFFFD;
                } else if (cp >= 0xDC00 && cp <= 0xDFFF) {
                    cp = 0xFFFD;
                }
                append_utf8(out, cp);
                break;
            }
            default:
                return false;
            }
        }
        return false;
    }

    bool parse_number(double& out) {
        const size_t start = pos_;
        bool negative = false;
        if (peek() == '-') {
            negative = true;
            ++pos_;
        }
        if (eof()) return false;
        double value = 0.0;
        int digits = 0;
        int frac_digits = 0;
        if (peek() == '0') {
            ++pos_;
            ++digits;
            if (!eof() && peek() >= '0' && peek() <= '9') return false;
        } else if (peek() >= '1' && peek() <= '9') {
            while (!eof() && peek() >= '0' && peek() <= '9') {
                value = value * 10.0 + (peek() - '0');
                ++pos_;
                ++digits;
            }
        } else {
            return false;
        }
        if (!eof() && peek() == '.') {
            ++pos_;
            if (eof() || peek() < '0' || peek() > '9') return false;
            while (!eof() && peek() >= '0' && peek() <= '9') {
                value = value * 10.0 + (peek() - '0');
                ++pos_;
                ++frac_digits;
                ++digits;
            }
        }
        if (digits == 0) return false;
        int exponent = 0;
        if (!eof() && (peek() == 'e' || peek() == 'E')) {
            ++pos_;
            bool exp_negative = false;
            if (!eof() && (peek() == '+' || peek() == '-')) {
                exp_negative = peek() == '-';
                ++pos_;
            }
            if (eof() || peek() < '0' || peek() > '9') return false;
            while (!eof() && peek() >= '0' && peek() <= '9') {
                if (exponent < 10000) exponent = exponent * 10 + (peek() - '0');
                ++pos_;
            }
            if (exp_negative) exponent = -exponent;
        }
        exponent -= frac_digits;
        if (exponent > 308) {
            value = 1e308;
        } else if (exponent < -308) {
            value = 0.0;
        } else {
            while (exponent > 0) {
                value *= 10.0;
                --exponent;
            }
            while (exponent < 0) {
                value /= 10.0;
                ++exponent;
            }
        }
        if (value == 0.0 && pos_ == start) return false;
        out = negative ? -value : value;
        return true;
    }
};

bool decode_utf8(const std::string& text, size_t& pos, unsigned int& cp) {
    const size_t len = text.size();
    const unsigned char b0 = static_cast<unsigned char>(text[pos]);
    if (b0 < 0x80) {
        cp = b0;
        pos += 1;
        return true;
    }
    int count = 0;
    unsigned int value = 0;
    unsigned int minimum = 0;
    if (b0 >= 0xC2 && b0 <= 0xDF) {
        count = 1;
        value = b0 & 0x1F;
        minimum = 0x80;
    } else if (b0 >= 0xE0 && b0 <= 0xEF) {
        count = 2;
        value = b0 & 0x0F;
        minimum = 0x800;
    } else if (b0 >= 0xF0 && b0 <= 0xF4) {
        count = 3;
        value = b0 & 0x07;
        minimum = 0x10000;
    } else {
        return false;
    }
    if (pos + static_cast<size_t>(count) >= len) return false;
    for (int i = 1; i <= count; ++i) {
        const unsigned char b = static_cast<unsigned char>(text[pos + static_cast<size_t>(i)]);
        if ((b & 0xC0) != 0x80) return false;
        value = (value << 6) | (b & 0x3F);
    }
    if (value < minimum || value > 0x10FFFF || (value >= 0xD800 && value <= 0xDFFF)) return false;
    cp = value;
    pos += static_cast<size_t>(count) + 1;
    return true;
}

} // namespace

const JsonValue* JsonValue::find(const std::string& key) const {
    if (type != Type::Object) return nullptr;
    for (const auto& entry : object) {
        if (entry.first == key) return &entry.second;
    }
    return nullptr;
}

bool parse_json(const std::string& text, JsonValue& out) {
    JsonParser parser(text);
    return parser.parse(out);
}

std::wstring utf8_to_wide(const std::string& text) {
    std::wstring out;
    out.reserve(text.size());
    size_t pos = 0;
    while (pos < text.size()) {
        size_t probe = pos;
        unsigned int cp = 0;
        if (!decode_utf8(text, probe, cp)) {
            out.push_back(static_cast<wchar_t>(0xFFFD));
            ++pos;
            continue;
        }
        pos = probe;
        if (cp <= 0xFFFF) {
            out.push_back(static_cast<wchar_t>(cp));
        } else {
            const unsigned int adjusted = cp - 0x10000;
            out.push_back(static_cast<wchar_t>(0xD800 + (adjusted >> 10)));
            out.push_back(static_cast<wchar_t>(0xDC00 + (adjusted & 0x3FF)));
        }
    }
    return out;
}

} // namespace core
