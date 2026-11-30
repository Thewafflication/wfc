#include "json.hpp"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace wfc::debugger {

namespace {

const Json& null_value() {
    static const Json value;
    return value;
}

void append_utf8(std::string& out, const unsigned long code) {
    if (code < 0x80U) {
        out.push_back(static_cast<char>(code));
    } else if (code < 0x800U) {
        out.push_back(static_cast<char>(0xC0U | (code >> 6U)));
        out.push_back(static_cast<char>(0x80U | (code & 0x3FU)));
    } else if (code < 0x10000U) {
        out.push_back(static_cast<char>(0xE0U | (code >> 12U)));
        out.push_back(static_cast<char>(0x80U | ((code >> 6U) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | (code & 0x3FU)));
    } else {
        out.push_back(static_cast<char>(0xF0U | (code >> 18U)));
        out.push_back(static_cast<char>(0x80U | ((code >> 12U) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | ((code >> 6U) & 0x3FU)));
        out.push_back(static_cast<char>(0x80U | (code & 0x3FU)));
    }
}

void dump_string(std::string& out, const std::string& text) {
    out.push_back('"');
    for (const char ch : text) {
        switch (ch) {
            case '"':
                out += "\\\"";
                break;
            case '\\':
                out += "\\\\";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                if (static_cast<unsigned char>(ch) < 0x20U) {
                    char escaped[8];
                    std::snprintf(escaped, sizeof escaped, "\\u%04x",
                                  static_cast<unsigned>(ch));
                    out += escaped;
                } else {
                    out.push_back(ch);
                }
        }
    }
    out.push_back('"');
}

class Parser final {
public:
    explicit Parser(std::string_view text) : text_(text) {}

    std::optional<Json> document() {
        auto value = parse_value();
        skip_space();
        if (!value.has_value() || at_ != text_.size()) {
            return std::nullopt;
        }
        return value;
    }

private:
    void skip_space() {
        while (at_ < text_.size() &&
               (text_[at_] == ' ' || text_[at_] == '\t' || text_[at_] == '\n' ||
                text_[at_] == '\r')) {
            ++at_;
        }
    }

    bool literal(const std::string_view word) {
        if (text_.substr(at_, word.size()) == word) {
            at_ += word.size();
            return true;
        }
        return false;
    }

    std::optional<std::string> parse_string() {
        if (at_ >= text_.size() || text_[at_] != '"') {
            return std::nullopt;
        }
        ++at_;
        std::string out;
        while (at_ < text_.size()) {
            const char ch = text_[at_++];
            if (ch == '"') {
                return out;
            }
            if (ch != '\\') {
                out.push_back(ch);
                continue;
            }
            if (at_ >= text_.size()) {
                return std::nullopt;
            }
            const char escape = text_[at_++];
            switch (escape) {
                case '"':
                case '\\':
                case '/':
                    out.push_back(escape);
                    break;
                case 'b':
                    out.push_back('\b');
                    break;
                case 'f':
                    out.push_back('\f');
                    break;
                case 'n':
                    out.push_back('\n');
                    break;
                case 'r':
                    out.push_back('\r');
                    break;
                case 't':
                    out.push_back('\t');
                    break;
                case 'u': {
                    auto code = hex4();
                    if (!code.has_value()) {
                        return std::nullopt;
                    }
                    if (*code >= 0xD800U && *code < 0xDC00U && literal("\\u")) {
                        const auto low = hex4();
                        if (!low.has_value()) {
                            return std::nullopt;
                        }
                        *code = 0x10000U + ((*code - 0xD800U) << 10U) +
                                (*low - 0xDC00U);
                    }
                    append_utf8(out, *code);
                    break;
                }
                default:
                    return std::nullopt;
            }
        }
        return std::nullopt;
    }

    std::optional<unsigned long> hex4() {
        if (at_ + 4U > text_.size()) {
            return std::nullopt;
        }
        unsigned long code = 0;
        for (int i = 0; i < 4; ++i) {
            const char ch = text_[at_++];
            code <<= 4U;
            if (ch >= '0' && ch <= '9') {
                code |= static_cast<unsigned long>(ch - '0');
            } else if (ch >= 'a' && ch <= 'f') {
                code |= static_cast<unsigned long>(ch - 'a' + 10);
            } else if (ch >= 'A' && ch <= 'F') {
                code |= static_cast<unsigned long>(ch - 'A' + 10);
            } else {
                return std::nullopt;
            }
        }
        return code;
    }

    std::optional<Json> parse_value() {
        if (++depth_ > 200) {
            return std::nullopt;
        }
        skip_space();
        std::optional<Json> result;
        if (at_ >= text_.size()) {
            result = std::nullopt;
        } else if (text_[at_] == '{') {
            ++at_;
            Json object = Json::object();
            skip_space();
            if (at_ < text_.size() && text_[at_] == '}') {
                ++at_;
                result = std::move(object);
            } else {
                while (true) {
                    skip_space();
                    auto key = parse_string();
                    skip_space();
                    if (!key.has_value() || !literal(":")) {
                        break;
                    }
                    auto value = parse_value();
                    if (!value.has_value()) {
                        break;
                    }
                    object.set(std::move(*key), std::move(*value));
                    skip_space();
                    if (literal(",")) {
                        continue;
                    }
                    if (literal("}")) {
                        result = std::move(object);
                    }
                    break;
                }
            }
        } else if (text_[at_] == '[') {
            ++at_;
            Json array = Json::array();
            skip_space();
            if (at_ < text_.size() && text_[at_] == ']') {
                ++at_;
                result = std::move(array);
            } else {
                while (true) {
                    auto value = parse_value();
                    if (!value.has_value()) {
                        break;
                    }
                    array.push(std::move(*value));
                    skip_space();
                    if (literal(",")) {
                        continue;
                    }
                    if (literal("]")) {
                        result = std::move(array);
                    }
                    break;
                }
            }
        } else if (text_[at_] == '"') {
            if (auto text = parse_string()) {
                result = Json(std::move(*text));
            }
        } else if (literal("true")) {
            result = Json(true);
        } else if (literal("false")) {
            result = Json(false);
        } else if (literal("null")) {
            result = Json(nullptr);
        } else {
            const auto start = at_;
            while (at_ < text_.size() &&
                   (std::isdigit(static_cast<unsigned char>(text_[at_])) != 0 ||
                    text_[at_] == '-' || text_[at_] == '+' ||
                    text_[at_] == '.' || text_[at_] == 'e' ||
                    text_[at_] == 'E')) {
                ++at_;
            }
            if (at_ > start) {
                const std::string number(text_.substr(start, at_ - start));
                char* end = nullptr;
                const double value = std::strtod(number.c_str(), &end);
                if (end != nullptr && *end == '\0') {
                    result = Json(value);
                }
            }
        }
        --depth_;
        return result;
    }

    std::string_view text_;
    std::size_t at_{};
    int depth_{};
};

}  // namespace

const std::string& Json::as_string() const {
    static const std::string empty;
    return kind_ == Kind::string ? string_ : empty;
}

const std::vector<Json>& Json::items() const {
    static const std::vector<Json> empty;
    return kind_ == Kind::array ? items_ : empty;
}

std::size_t Json::size() const {
    return kind_ == Kind::array    ? items_.size()
           : kind_ == Kind::object ? members_.size()
                                   : 0;
}

const Json& Json::operator[](const std::string_view key) const {
    if (kind_ == Kind::object) {
        for (const auto& [name, value] : members_) {
            if (name == key) {
                return value;
            }
        }
    }
    return null_value();
}

Json& Json::set(std::string key, Json value) {
    kind_ = Kind::object;
    for (auto& [name, existing] : members_) {
        if (name == key) {
            existing = std::move(value);
            return *this;
        }
    }
    members_.emplace_back(std::move(key), std::move(value));
    return *this;
}

Json& Json::push(Json value) {
    kind_ = Kind::array;
    items_.push_back(std::move(value));
    return *this;
}

std::string Json::dump() const {
    std::string out;
    switch (kind_) {
        case Kind::null:
            out = "null";
            break;
        case Kind::boolean:
            out = boolean_ ? "true" : "false";
            break;
        case Kind::number: {
            if (std::isfinite(number_) && std::floor(number_) == number_ &&
                std::fabs(number_) < 9.0e15) {
                out = std::to_string(static_cast<long long>(number_));
            } else {
                char text[32];
                std::snprintf(text, sizeof text, "%.17g", number_);
                out = text;
            }
            break;
        }
        case Kind::string:
            dump_string(out, string_);
            break;
        case Kind::array: {
            out.push_back('[');
            for (std::size_t i = 0; i < items_.size(); ++i) {
                if (i != 0) {
                    out.push_back(',');
                }
                out += items_[i].dump();
            }
            out.push_back(']');
            break;
        }
        case Kind::object: {
            out.push_back('{');
            for (std::size_t i = 0; i < members_.size(); ++i) {
                if (i != 0) {
                    out.push_back(',');
                }
                dump_string(out, members_[i].first);
                out.push_back(':');
                out += members_[i].second.dump();
            }
            out.push_back('}');
            break;
        }
    }
    return out;
}

std::optional<Json> Json::parse(const std::string_view text) {
    return Parser(text).document();
}

}  // namespace wfc::debugger
