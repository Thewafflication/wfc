// Patterns of the RegExp object for std::regex: what VBScript takes as plain
// text (`a{x}`, a `]` by itself, `\x4`) is escaped, and a bad pattern has the
// error number of VBScript.

#include "regex_pattern.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace wfc::detail {

namespace {

constexpr std::string_view kHexDigits = "0123456789abcdef";

[[nodiscard]] int hex_value(const char c) {
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    return c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}

[[nodiscard]] bool is_digit(const char c) {
    return c >= '0' && c <= '9';
}

class Translator final {
public:
    explicit Translator(const std::string_view pattern) : in_(pattern) {}

    [[nodiscard]] RegexPattern run() {
        while (out_.error == 0 && at_ < in_.size()) {
            item();
        }
        if (out_.error == 0 && !open_.empty()) {
            out_.error = 5020;
        }
        return std::move(out_);
    }

private:
    struct Group final {
        std::size_t start{};   // in the output
        std::size_t number{};  // 0: it captures nothing
        bool assertion{};      // (?= or (?!
    };

    void item() {
        const char c = in_[at_];
        switch (c) {
            case '(':
                open_group();
                return;
            case ')':
                if (open_.empty()) {
                    out_.error = 5017;
                    return;
                }
                ++at_;
                out_.text += ')';
                atom(open_.back().start, open_.back().assertion);
                open_.pop_back();
                return;
            case '|':
            case '^':
            case '$':
                ++at_;
                out_.text += c;
                repeatable_ = false;
                return;
            case '*':
            case '+':
            case '?':
                ++at_;
                repeat(std::string(1U, c));
                return;
            case '{':
                if (!counted()) {
                    ++at_;
                    literal('{');
                }
                return;
            case '[':
                set();
                return;
            case '\\':
                escape();
                return;
            case '.':
                ++at_;
                atom(out_.text.size(), false);
                out_.text += "[^\\n]";  // a carriage return too
                return;
            default:
                character();
                return;
        }
    }

    // A character of the text, all of its bytes.
    void character() {
        const std::size_t start = out_.text.size();
        const auto found = member();
        if (found.has_value()) {
            out_.text +=
                found->code < 0x80U ? found->text : "(?:" + found->text + ")";
            atom(start, false);
        }
    }

    void open_group() {
        Group group{out_.text.size(), 0U, false};
        ++at_;
        out_.text += '(';
        if (at_ < in_.size() && in_[at_] == '?') {
            const char kind = at_ + 1U < in_.size() ? in_[at_ + 1U] : '\0';
            if (kind != ':' && kind != '=' && kind != '!') {
                out_.error = 5017;
                return;
            }
            at_ += 2U;
            out_.text += '?';
            out_.text += kind;
            group.assertion = kind != ':';
        } else {
            group.number = ++groups_;
        }
        open_.push_back(group);
        repeatable_ = false;
    }

    // What a quantifier would repeat starts at `start` of the output.
    void atom(const std::size_t start, const bool assertion) {
        atom_ = start;
        assertion_ = assertion;
        repeatable_ = true;
    }

    void repeat(const std::string& quantifier) {
        if (!repeatable_) {
            out_.error = 5018;
            return;
        }
        if (assertion_) {
            // std::regex repeats a group only.
            out_.text.insert(atom_, "(?:");
            out_.text += ')';
        }
        out_.text += quantifier;
        if (at_ < in_.size() && in_[at_] == '?') {
            ++at_;
            out_.text += '?';
        }
        repeatable_ = false;
    }

    // `{n}`, `{n,}` and `{n,m}`; anything else is plain text.
    [[nodiscard]] bool counted() {
        std::size_t at = at_ + 1U;
        const auto number = [&]() -> std::optional<std::uint64_t> {
            const std::size_t first = at;
            std::uint64_t value = 0;
            while (at < in_.size() && is_digit(in_[at])) {
                if (value < 1'000'000'000U) {
                    value =
                        value * 10U + static_cast<std::uint64_t>(in_[at] - '0');
                }
                ++at;
            }
            return at == first ? std::nullopt : std::optional{value};
        };
        const auto least = number();
        if (!least.has_value()) {
            return false;
        }
        std::optional<std::uint64_t> most = least;
        if (at < in_.size() && in_[at] == ',') {
            ++at;
            most = number();
        }
        if (at >= in_.size() || in_[at] != '}') {
            return false;
        }
        const std::string text(in_.substr(at_, at + 1U - at_));
        at_ = at + 1U;
        if (repeatable_ && most.has_value() && *most < *least) {
            out_.error = 5017;
            return true;
        }
        repeat(text);
        return true;
    }

    // A character by its code, which stands for itself.
    void put(const std::uint32_t code) {
        const char c = static_cast<char>(code);
        if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') || code >= 0x80U) {
            out_.text += c;
            return;
        }
        out_.text += "\\x";
        out_.text += kHexDigits[(code >> 4U) & 0xFU];
        out_.text += kHexDigits[code & 0xFU];
    }

    void literal(const std::uint32_t code) {
        atom(out_.text.size(), false);
        if (code < 0x100U) {
            put(code);
            return;
        }
        out_.text += "(?:";
        encode(code);
        out_.text += ')';
    }

    // The bytes of a character of the text, which is UTF-8.
    void encode(const std::uint32_t code) {
        if (code >= 0x800U) {
            put(0xE0U | (code >> 12U));
            put(0x80U | ((code >> 6U) & 0x3FU));
        } else {
            put(0xC0U | (code >> 6U));
        }
        put(0x80U | (code & 0x3FU));
    }

    // The character of an escape after its backslash, at `at_`: `\n`, `\x41`,
    // `\012`, or the character itself.
    [[nodiscard]] std::uint32_t escaped() {
        const char c = in_[at_++];
        switch (c) {
            case 'f':
                return 12U;
            case 'n':
                return 10U;
            case 'r':
                return 13U;
            case 't':
                return 9U;
            case 'v':
                return 11U;
            case 'c':
                if (at_ < in_.size()) {
                    return static_cast<unsigned char>(in_[at_++]) & 0x1FU;
                }
                return 0U;
            case 'x':
            case 'u': {
                const std::size_t length = c == 'x' ? 2U : 4U;
                std::uint32_t code = 0;
                for (std::size_t i = 0; i < length; ++i) {
                    const int digit =
                        at_ + i < in_.size() ? hex_value(in_[at_ + i]) : -1;
                    if (digit < 0) {
                        return static_cast<unsigned char>(c);
                    }
                    code = code * 16U + static_cast<std::uint32_t>(digit);
                }
                at_ += length;
                return code;
            }
            default:
                break;
        }
        if (c < '0' || c > '7') {
            return static_cast<unsigned char>(c);
        }
        std::uint32_t code = static_cast<std::uint32_t>(c - '0');
        for (int i = 0; i < 2 && at_ < in_.size() && in_[at_] >= '0' &&
                        in_[at_] <= '7' && code < 32U;
             ++i) {
            code = code * 8U + static_cast<std::uint32_t>(in_[at_++] - '0');
        }
        return code;
    }

    void escape() {
        ++at_;
        if (at_ >= in_.size()) {
            out_.error = 5017;
            return;
        }
        const char c = in_[at_];
        if (c == 'b' || c == 'B') {
            ++at_;
            out_.text += '\\';
            out_.text += c;
            repeatable_ = false;
            return;
        }
        if (is_class(c)) {
            ++at_;
            atom(out_.text.size(), false);
            out_.text += '\\';
            out_.text += c;
            return;
        }
        if (c == 'c' && at_ + 1U >= in_.size()) {
            ++at_;
            atom(out_.text.size(), true);
            out_.text += "(?!)";  // matches nothing
            return;
        }
        if (c >= '1' && c <= '9') {
            std::size_t end = at_;
            std::size_t number = 0;
            while (end < in_.size() && is_digit(in_[end]) && number < 10000U) {
                number =
                    number * 10U + static_cast<std::size_t>(in_[end] - '0');
                ++end;
            }
            if (number <= groups_) {
                at_ = end;
                atom(out_.text.size(), false);
                bool inside = false;
                for (const auto& group : open_) {
                    inside = inside || group.number == number;
                }
                // A group that is still open has nothing yet.
                out_.text +=
                    inside ? "(?:)" : "(?:\\" + std::to_string(number) + ")";
                return;
            }
        }
        // Not in one expression: the code moves `at_`.
        const std::uint32_t code = escaped();
        if (code >= 0x80U && (c == 'x' || c == 'u' || is_digit(c))) {
            atom(out_.text.size(), false);
            out_.text += "(?:";
            encode(code);
            out_.text += ')';
            return;
        }
        literal(code);
    }

    [[nodiscard]] static bool is_class(const char c) {
        return c == 'd' || c == 'D' || c == 'w' || c == 'W' || c == 's' ||
               c == 'S';
    }

    // One character of a set: its code, and how it is written.
    struct Member final {
        std::uint32_t code{};
        std::string text;
        bool is_class{};  // \d and the like
    };

    [[nodiscard]] std::optional<Member> member() {
        Member made;
        std::string before;
        before.swap(out_.text);
        const char c = in_[at_];
        bool ok = true;
        if (c == '\\') {
            ++at_;
            if (at_ >= in_.size()) {
                out_.error = 5017;
                ok = false;
            } else if (is_class(in_[at_])) {
                made.is_class = true;
                out_.text = std::string("\\") + in_[at_++];
            } else {
                const char kind = in_[at_];
                if (kind == 'b') {
                    ++at_;
                    made.code = 8U;
                } else {
                    made.code = escaped();
                }
                if (made.code >= 0x80U &&
                    (kind == 'x' || kind == 'u' || is_digit(kind))) {
                    encode(made.code);
                } else {
                    put(made.code);
                }
            }
        } else {
            // A character of UTF-8 text, whole.
            const auto first = static_cast<unsigned char>(c);
            std::size_t length = first >= 0xF0U   ? 4U
                                 : first >= 0xE0U ? 3U
                                 : first >= 0xC0U ? 2U
                                                  : 1U;
            made.code = length == 1U ? first : first & (0xFFU >> (length + 1U));
            put(first);
            ++at_;
            while (--length > 0U && at_ < in_.size() &&
                   (static_cast<unsigned char>(in_[at_]) & 0xC0U) == 0x80U) {
                const auto next = static_cast<unsigned char>(in_[at_++]);
                made.code = (made.code << 6U) | (next & 0x3FU);
                put(next);
            }
        }
        made.text.swap(out_.text);
        before.swap(out_.text);
        return ok ? std::optional{std::move(made)} : std::nullopt;
    }

    void set() {
        const std::size_t start = out_.text.size();
        ++at_;
        out_.text += '[';
        if (at_ < in_.size() && in_[at_] == '^') {
            ++at_;
            out_.text += '^';
        }
        // A `]` that comes first is one of the characters.
        for (bool first = true;; first = false) {
            if (at_ >= in_.size()) {
                out_.error = 5019;
                return;
            }
            if (in_[at_] == ']' && !first) {
                ++at_;
                break;
            }
            const auto low = member();
            if (!low.has_value()) {
                return;
            }
            out_.text += low->text;
            if (low->is_class || at_ + 1U >= in_.size() || in_[at_] != '-' ||
                in_[at_ + 1U] == ']') {
                continue;
            }
            ++at_;
            const auto high = member();
            if (!high.has_value()) {
                return;
            }
            if (high->is_class || high->code < low->code) {
                out_.error = 5021;
                return;
            }
            out_.text += '-';
            out_.text += high->text;
        }
        out_.text += ']';
        atom(start, false);
    }

    std::string_view in_;
    std::size_t at_{};
    RegexPattern out_;
    std::vector<Group> open_;
    std::size_t groups_{};
    std::size_t atom_{};
    bool assertion_{};
    bool repeatable_{};
};

}  // namespace

RegexPattern regex_pattern(const std::string_view pattern) {
    return Translator(pattern).run();
}

}  // namespace wfc::detail
