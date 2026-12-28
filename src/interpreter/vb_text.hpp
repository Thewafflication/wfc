// Three-valued logic, UTF-16 string views, identifiers, and VBA constants.
// Internal to the WFC evaluator; not part of the public API.
// Split out of src/evaluator.cpp; see src/interpreter/README.md.

#ifndef WFC_INTERPRETER_VB_TEXT_HPP
#define WFC_INTERPRETER_VB_TEXT_HPP

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include "vb_case_table.hpp"

#include "vb_date.hpp"

namespace wfc::detail {

// A Double or Single as Visual Basic 6 writes it: `digits` significant digits
// (15 and 7), the exponent form from 1E15 up, and a number below 1 in full
// while the zeros after the point and the significant digits together fit the
// digits of the type (measured under VB6: 0.00001, 0.0000000001, but
// 1.23456789012345E-02, which needs 16 places); C's %G decides by the exponent
// alone. Negative zero is "0".
[[nodiscard]] inline std::string float_text(const double number,
                                            const int digits) {
    if (std::isnan(number) || std::isinf(number)) {
        return std::to_string(number);
    }
    char buffer[48];
    std::snprintf(buffer, sizeof(buffer), "%.*G", digits, number);
    std::string text = buffer;
    if (text == "-0") {
        return "0";
    }
    if (std::fabs(number) >= 1.0 || number == 0.0) {
        return text;
    }
    std::snprintf(buffer, sizeof(buffer), "%.*E", digits - 1, number);
    const std::string_view scientific = buffer;
    const auto mark = scientific.find('E');
    const bool negative = scientific.front() == '-';
    std::string significant;
    for (std::size_t index = negative ? 1U : 0U; index < mark; ++index) {
        if (scientific[index] != '.') {
            significant.push_back(scientific[index]);
        }
    }
    while (significant.size() > 1 && significant.back() == '0') {
        significant.pop_back();
    }
    const int exponent =
        std::atoi(std::string(scientific.substr(mark + 1)).c_str());
    const int zeros = -exponent - 1;
    std::string result = negative ? "-" : "";
    if (zeros + static_cast<int>(significant.size()) <= digits) {
        result += "0." + std::string(static_cast<std::size_t>(zeros), '0') +
                  significant;
        return result;
    }
    result += significant.substr(0, 1);
    if (significant.size() > 1) {
        result += "." + significant.substr(1);
    }
    result += "E-";
    result += (-exponent < 10 ? "0" : "") + std::to_string(-exponent);
    return result;
}

// Kleene three-valued logic for the logical operators: nullopt represents
// Null (unknown); a definite Boolean is represented as its own value. These
// tables are verified against the local VB6 6.00.8176 reference for And, Or,
// and Not; Xor/Eqv/Imp are derived algebraically from those verified
// primitives (Eqv = Not(Xor(a,b)), Imp = Not(a) Or b), which VBA's own
// documentation defines them as.
[[nodiscard]] inline std::optional<bool> ternary_and(
    const std::optional<bool> left, const std::optional<bool> right) noexcept {
    if (left == false || right == false) {
        return false;
    }
    if (left.has_value() && right.has_value()) {
        return true;
    }
    return std::nullopt;
}

[[nodiscard]] inline std::optional<bool> ternary_or(
    const std::optional<bool> left, const std::optional<bool> right) noexcept {
    if (left == true || right == true) {
        return true;
    }
    if (left.has_value() && right.has_value()) {
        return false;
    }
    return std::nullopt;
}

[[nodiscard]] inline std::optional<bool> ternary_not(
    const std::optional<bool> value) noexcept {
    if (!value.has_value()) {
        return std::nullopt;
    }
    return !*value;
}

[[nodiscard]] inline std::optional<bool> ternary_xor(
    const std::optional<bool> left, const std::optional<bool> right) noexcept {
    if (left.has_value() && right.has_value()) {
        return *left != *right;
    }
    return std::nullopt;
}

[[nodiscard]] inline std::optional<bool> ternary_eqv(
    const std::optional<bool> left, const std::optional<bool> right) noexcept {
    return ternary_not(ternary_xor(left, right));
}

[[nodiscard]] inline std::optional<bool> ternary_imp(
    const std::optional<bool> left, const std::optional<bool> right) noexcept {
    return ternary_or(ternary_not(left), right);
}

[[nodiscard]] inline char ascii_lower(const char character) noexcept {
    if (character >= 'A' && character <= 'Z') {
        return static_cast<char>(character + ('a' - 'A'));
    }
    return character;
}

[[nodiscard]] inline char ascii_upper(const char character) noexcept {
    if (character >= 'a' && character <= 'z') {
        return static_cast<char>(character - ('a' - 'A'));
    }
    return character;
}

// String model: a VB String is a sequence of UTF-16 code units. WFC stores it
// as UTF-8 (so I/O and source text need no conversion) and counts, slices and
// searches by UTF-16 unit. Bytes that are not valid UTF-8 count as one unit
// each (their Latin-1 value). ASCII-only text takes the plain byte paths.
[[nodiscard]] inline bool is_ascii_text(const std::string_view text) noexcept {
    for (const char character : text) {
        if (static_cast<unsigned char>(character) >= 0x80U) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] inline bool is_byte_half(const char16_t unit) noexcept {
    return unit >= 0xF700U && unit <= 0xF7FFU;
}

[[nodiscard]] inline std::u16string to_utf16_units(
    const std::string_view text) {
    std::u16string units;
    units.reserve(text.size());
    std::size_t i = 0;
    while (i < text.size()) {
        const auto lead = static_cast<unsigned char>(text[i]);
        std::size_t length = lead < 0x80U                      ? 1U
                             : (lead >= 0xF0U && lead < 0xF8U) ? 4U
                             : (lead >= 0xE0U && lead < 0xF0U) ? 3U
                             : (lead >= 0xC2U && lead < 0xE0U) ? 2U
                                                               : 0U;
        bool valid = length != 0 && i + length <= text.size();
        std::uint32_t code = length == 1U   ? lead
                             : length == 2U ? (lead & 0x1FU)
                             : length == 3U ? (lead & 0x0FU)
                                            : (lead & 0x07U);
        for (std::size_t k = 1; valid && k < length; ++k) {
            const auto next = static_cast<unsigned char>(text[i + k]);
            valid = (next & 0xC0U) == 0x80U;
            code = (code << 6) | (next & 0x3FU);
        }
        if (!valid) {
            units.push_back(static_cast<char16_t>(lead));
            ++i;
            continue;
        }
        i += length;
        if (code >= 0x10000U) {
            code -= 0x10000U;
            units.push_back(static_cast<char16_t>(0xD800U + (code >> 10U)));
            units.push_back(static_cast<char16_t>(0xDC00U + (code & 0x3FFU)));
        } else {
            units.push_back(static_cast<char16_t>(code));
        }
    }
    return units;
}

inline void append_utf8_unit(std::string& out, const std::uint32_t code) {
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

[[nodiscard]] inline std::string from_utf16_units(
    const std::u16string_view units) {
    std::string out;
    out.reserve(units.size());
    for (std::size_t i = 0; i < units.size(); ++i) {
        std::uint32_t code = units[i];
        if (code >= 0xD800U && code < 0xDC00U && i + 1U < units.size() &&
            units[i + 1U] >= 0xDC00U && units[i + 1U] < 0xE000U) {
            code = 0x10000U + ((code - 0xD800U) << 10U) +
                   (units[i + 1U] - 0xDC00U);
            ++i;
        }
        append_utf8_unit(out, code);
    }
    return out;
}

// Number of UTF-16 units in `text`.
[[nodiscard]] inline std::size_t utf16_length(const std::string& text) {
    return is_ascii_text(text) ? text.size() : to_utf16_units(text).size();
}

// Pads with spaces or truncates `text` to exactly `units` UTF-16 units (a
// fixed-length String).
inline void fit_to_units(std::string& text, const std::size_t units) {
    if (is_ascii_text(text)) {
        text.resize(units, ' ');
        return;
    }
    auto wide = to_utf16_units(text);
    wide.resize(units, u' ');
    text = from_utf16_units(wide);
}

// The Unicode character a Windows-1252 byte stands for (what Chr() yields).
[[nodiscard]] inline std::uint32_t ansi_to_unicode(
    const unsigned code) noexcept {
    static constexpr std::uint16_t table[32] = {
        0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
        0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D, 0x017D, 0x008F,
        0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
        0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x009D, 0x017E, 0x0178};
    return code >= 0x80U && code <= 0x9FU ? table[code - 0x80U] : code;
}

// File text is ANSI (Windows-1252) on disk; Strings are Unicode in memory.
[[nodiscard]] inline std::string ansi_bytes_to_text(const std::string& bytes) {
    if (is_ascii_text(bytes)) {
        return bytes;
    }
    std::string text;
    text.reserve(bytes.size() + 8U);
    for (const char byte : bytes) {
        append_utf8_unit(text,
                         ansi_to_unicode(static_cast<unsigned char>(byte)));
    }
    return text;
}

// The Windows-1252 byte for a character, or '?' when it has none.
// A character that the ANSI code page does not hold, the way Windows writes
// it there (its "best fit": a letter with a mark that the code page lacks
// becomes the plain letter, as Visual Basic shows: Asc(ChrW(256)) is 65),
// or 0 when Windows has no character for it either. Defined in winapi.cpp.
[[nodiscard]] unsigned ansi_best_fit(std::uint32_t code) noexcept;

// The text Windows has for an HRESULT or a system error code, its final
// line break written as a blank, or empty. Defined in winapi.cpp.
[[nodiscard]] std::string system_error_text(std::uint32_t code);

[[nodiscard]] inline unsigned unicode_to_ansi(
    const std::uint32_t code) noexcept {
    if (code < 0x80U || (code >= 0xA0U && code <= 0xFFU)) {
        return code;
    }
    for (unsigned byte = 0x80U; byte <= 0x9FU; ++byte) {
        if (ansi_to_unicode(byte) == code) {
            return byte;
        }
    }
    if (const unsigned fitted = ansi_best_fit(code); fitted != 0U) {
        return fitted;
    }
    return static_cast<unsigned>('?');
}

[[nodiscard]] inline std::string text_to_ansi_bytes(const std::string& text) {
    if (is_ascii_text(text)) {
        return text;
    }
    std::string bytes;
    for (const char16_t unit : to_utf16_units(text)) {
        bytes.push_back(static_cast<char>(
            is_byte_half(unit) ? (unit & 0xFFU) : unicode_to_ansi(unit)));
    }
    return bytes;
}

// The B functions (LenB, AscB, ChrB, LeftB, MidB, ...) see a String as its
// UTF-16LE bytes. A lone byte -- which ChrB and an odd-length slice produce --
// is held as a private-use "half unit" U+F700+byte, so that `ChrB(65) &
// ChrB(0)` can rejoin into the unit "A".
[[nodiscard]] inline std::string string_to_bytes(const std::string& text) {
    std::string bytes;
    bytes.reserve(text.size() * 2U);
    for (const char16_t unit : to_utf16_units(text)) {
        if (is_byte_half(unit)) {
            bytes.push_back(static_cast<char>(unit & 0xFFU));
        } else {
            bytes.push_back(static_cast<char>(unit & 0xFFU));
            bytes.push_back(static_cast<char>(unit >> 8U));
        }
    }
    return bytes;
}

[[nodiscard]] inline std::string bytes_to_string(const std::string& bytes) {
    std::u16string units;
    for (std::size_t i = 0; i < bytes.size(); i += 2U) {
        const auto low = static_cast<unsigned char>(bytes[i]);
        if (i + 1U < bytes.size()) {
            units.push_back(static_cast<char16_t>(
                low | (static_cast<unsigned char>(bytes[i + 1U]) << 8U)));
        } else {
            units.push_back(static_cast<char16_t>(0xF700U | low));
        }
    }
    return from_utf16_units(units);
}

// The String that a Byte array stands for; nothing for another array.
[[nodiscard]] inline std::optional<std::string> byte_array_text(
    const ArrayValue& array) {
    if (!byte_array_size(array).has_value()) {
        return std::nullopt;
    }
    std::string bytes;
    bytes.reserve(array.elements.size());
    for (const auto& element : array.elements) {
        const auto* byte = std::get_if<Byte>(&element);
        bytes.push_back(byte != nullptr ? static_cast<char>(*byte) : '\0');
    }
    return bytes_to_string(bytes);
}

// After `text` was extended past `left_size` bytes: two half units that now
// touch merge into one real unit.
inline void merge_byte_halves(std::string& text, const std::size_t left_size) {
    if (left_size < 3U || left_size + 3U > text.size()) {
        return;
    }
    const auto half_at = [&](const std::size_t at) -> int {
        if (static_cast<unsigned char>(text[at]) != 0xEFU) {
            return -1;
        }
        const auto second = static_cast<unsigned char>(text[at + 1U]);
        if (second < 0x9CU || second > 0x9FU) {
            return -1;
        }
        const unsigned code =
            0xF000U | ((second & 0x3FU) << 6U) |
            (static_cast<unsigned char>(text[at + 2U]) & 0x3FU);
        return is_byte_half(static_cast<char16_t>(code))
                   ? static_cast<int>(code & 0xFFU)
                   : -1;
    };
    const int low = half_at(left_size - 3U);
    const int high = half_at(left_size);
    if (low < 0 || high < 0) {
        return;
    }
    std::string merged;
    append_utf8_unit(merged, static_cast<std::uint32_t>(low | (high << 8)));
    text.replace(left_size - 3U, 6U, merged);
}

// Half units print as the raw byte they hold.
[[nodiscard]] inline std::string show_byte_halves(const std::string& text) {
    if (text.find('\xEF') == std::string::npos) {
        return text;
    }
    std::string shown;
    for (const char16_t unit : to_utf16_units(text)) {
        if (is_byte_half(unit)) {
            shown.push_back(static_cast<char>(unit & 0xFFU));
        } else {
            append_utf8_unit(shown, unit);
        }
    }
    return shown;
}

// Latin Extended-A letters pair upper/lower as even/odd, except two runs where
// the odd one is the capital.
[[nodiscard]] inline bool latin_ext_a_letter(const char16_t c) noexcept {
    return c >= 0x100U && c <= 0x17FU && c != 0x130U && c != 0x131U &&
           c != 0x138U && c != 0x149U && c != 0x178U && c != 0x17FU;
}

[[nodiscard]] inline bool latin_ext_a_odd_upper(const char16_t c) noexcept {
    return (c >= 0x139U && c <= 0x148U) || (c >= 0x179U && c <= 0x17EU);
}

// The entry of the table of cases for a character (null when it has no case).
[[nodiscard]] inline const CaseEntry* case_entry(const char16_t c) noexcept {
    std::size_t low = 0;
    std::size_t high = sizeof(kCaseTable) / sizeof(kCaseTable[0]);
    while (low < high) {
        const std::size_t middle = low + (high - low) / 2U;
        if (kCaseTable[middle].code < c) {
            low = middle + 1U;
        } else {
            high = middle;
        }
    }
    return low < sizeof(kCaseTable) / sizeof(kCaseTable[0]) &&
                   kCaseTable[low].code == c
               ? &kCaseTable[low]
               : nullptr;
}

[[nodiscard]] inline char16_t unit_to_lower(const char16_t c) noexcept {
    if (c < 0x80U) {
        return c >= u'A' && c <= u'Z' ? static_cast<char16_t>(c + 32) : c;
    }
    const CaseEntry* const entry = case_entry(c);
    return entry == nullptr ? c : static_cast<char16_t>(entry->lower);
}

[[nodiscard]] inline char16_t unit_to_upper(const char16_t c) noexcept {
    if (c < 0x80U) {
        return c >= u'a' && c <= u'z' ? static_cast<char16_t>(c - 32) : c;
    }
    const CaseEntry* const entry = case_entry(c);
    return entry == nullptr ? c : static_cast<char16_t>(entry->upper);
}

// Case-fold `text` for a text comparison (ASCII bytes, or full units when
// non-ASCII).
// The order of two texts where case does not count (Option Compare Text,
// vbTextCompare): -1, 0 or 1. It is the order of Windows for the user's
// locale, as in Visual Basic: a hyphen and an apostrophe count last ("co-op"
// comes right after "coop"), an accent after the letters ("\u00E9t" between
// "et" and "eu"), and "\u00DF" is "ss". Defined in winapi.cpp.
[[nodiscard]] int text_order(std::string_view left, std::string_view right);

[[nodiscard]] inline std::string fold_case(const std::string& text) {
    if (is_ascii_text(text)) {
        std::string folded = text;
        for (char& character : folded) {
            character = ascii_lower(character);
        }
        return folded;
    }
    auto units = to_utf16_units(text);
    for (auto& unit : units) {
        unit = unit_to_lower(unit);
    }
    return from_utf16_units(units);
}

[[nodiscard]] inline bool is_identifier_start(const char character) noexcept {
    return (character >= 'A' && character <= 'Z') ||
           (character >= 'a' && character <= 'z');
}

[[nodiscard]] inline bool is_identifier_part(const char character) noexcept {
    return is_identifier_start(character) ||
           (character >= '0' && character <= '9') || character == '_';
}

// Source-visible VBA constant enumerations. Each name resolves to the value in
// its `REQ-008x`/`REQ-0089` type-library contract and is a reserved identifier
// so source cannot shadow it. Members are exposed for source compatibility;
// they carry no runtime behavior beyond their integer value.
[[nodiscard]] inline std::optional<Integer> vba_constant_value(
    const std::string_view identifier) {
    static const std::unordered_map<std::string_view, Integer> table = {
        // VbCompareMethod (REQ-0089)
        {"vbbinarycompare", 0},
        {"vbtextcompare", 1},
        {"vbdatabasecompare", 2},
        {"vbusecompareoption", -1},
        // ColorConstants (RGB values as Long)
        {"vbblack", 0},
        {"vbred", 255},
        {"vbgreen", 65280},
        {"vbyellow", 65535},
        {"vbblue", 16711680},
        {"vbmagenta", 16711935},
        {"vbcyan", 16776960},
        {"vbwhite", 16777215},
        // Common VBRUN constants (key codes, shift masks, mouse buttons, Show
        // modes)
        {"vbkeyreturn", 13},
        {"vbkeyescape", 27},
        {"vbkeyspace", 32},
        {"vbkeyback", 8},
        {"vbkeytab", 9},
        {"vbkeyleft", 37},
        {"vbkeyup", 38},
        {"vbkeyright", 39},
        {"vbkeydown", 40},
        {"vbkeydelete", 46},
        {"vbkeyinsert", 45},
        {"vbkeyhome", 36},
        {"vbkeyend", 35},
        {"vbkeypageup", 33},
        {"vbkeypagedown", 34},
        {"vbkeyshift", 16},
        {"vbkeycontrol", 17},
        {"vbkeymenu", 18},
        {"vbkeyf1", 112},
        {"vbkeyf2", 113},
        {"vbkeyf3", 114},
        {"vbkeyf4", 115},
        {"vbkeyf5", 116},
        {"vbkeyf6", 117},
        {"vbkeyf7", 118},
        {"vbkeyf8", 119},
        {"vbkeyf9", 120},
        {"vbkeyf10", 121},
        {"vbkeyf11", 122},
        {"vbkeyf12", 123},
        {"vbkeyf13", 124},
        {"vbkeyf14", 125},
        {"vbkeyf15", 126},
        {"vbkeyf16", 127},
        {"vbkeylbutton", 1},
        {"vbkeyrbutton", 2},
        {"vbkeycancel", 3},
        {"vbkeymbutton", 4},
        {"vbkeyclear", 12},
        {"vbkeypause", 19},
        {"vbkeycapital", 20},
        {"vbkeyselect", 41},
        {"vbkeyprint", 42},
        {"vbkeyexecute", 43},
        {"vbkeysnapshot", 44},
        {"vbkeyhelp", 47},
        {"vbkeynumlock", 144},
        {"vbkeyscrolllock", 145},
        {"vbkeynumpad0", 96},
        {"vbkeynumpad1", 97},
        {"vbkeynumpad2", 98},
        {"vbkeynumpad3", 99},
        {"vbkeynumpad4", 100},
        {"vbkeynumpad5", 101},
        {"vbkeynumpad6", 102},
        {"vbkeynumpad7", 103},
        {"vbkeynumpad8", 104},
        {"vbkeynumpad9", 105},
        {"vbkeymultiply", 106},
        {"vbkeyadd", 107},
        {"vbkeyseparator", 108},
        {"vbkeysubtract", 109},
        {"vbkeydecimal", 110},
        {"vbkeydivide", 111},
        {"vbshiftmask", 1},
        {"vbctrlmask", 2},
        {"vbaltmask", 4},
        {"vbleftbutton", 1},
        {"vbrightbutton", 2},
        {"vbmiddlebutton", 4},
        {"vbmodeless", 0},
        {"vbmodal", 1},
        // CheckBoxConstants (the Value of a CheckBox)
        {"vbunchecked", 0},
        {"vbchecked", 1},
        {"vbgrayed", 2},
        // VbVarType (REQ-0080)
        {"vbempty", 0},
        {"vbnull", 1},
        {"vbinteger", 2},
        {"vblong", 3},
        {"vbsingle", 4},
        {"vbdouble", 5},
        {"vbcurrency", 6},
        {"vbdate", 7},
        {"vbstring", 8},
        {"vbobject", 9},
        {"vberror", 10},
        {"vbboolean", 11},
        {"vbvariant", 12},
        {"vbdataobject", 13},
        {"vbdecimal", 14},
        {"vbbyte", 17},
        {"vbuserdefinedtype", 36},
        {"vbarray", 8192},
        // VbStrConv (REQ-0084)
        {"vbuppercase", 1},
        {"vblowercase", 2},
        {"vbpropercase", 3},
        {"vbwide", 4},
        {"vbnarrow", 8},
        {"vbkatakana", 16},
        {"vbhiragana", 32},
        {"vbunicode", 64},
        {"vbfromunicode", 128},
        // VbTriState (REQ-0092)
        {"vbusedefault", -2},
        {"vbtrue", -1},
        {"vbfalse", 0},
        // VbCallType (REQ-0093)
        {"vbmethod", 1},
        {"vbget", 2},
        {"vblet", 4},
        {"vbset", 8},
        // VbFileAttribute (REQ-0083)
        {"vbnormal", 0},
        {"vbreadonly", 1},
        {"vbhidden", 2},
        {"vbsystem", 4},
        {"vbvolume", 8},
        {"vbdirectory", 16},
        {"vbarchive", 32},
        {"vbalias", 64},
        // VbMsgBoxResult (REQ-0082)
        {"vbok", 1},
        {"vbcancel", 2},
        {"vbabort", 3},
        {"vbretry", 4},
        {"vbignore", 5},
        {"vbyes", 6},
        {"vbno", 7},
        // VbDayOfWeek (REQ-0085)
        {"vbusesystemdayofweek", 0},
        {"vbsunday", 1},
        {"vbmonday", 2},
        {"vbtuesday", 3},
        {"vbwednesday", 4},
        {"vbthursday", 5},
        {"vbfriday", 6},
        {"vbsaturday", 7},
        // VbMsgBoxStyle (REQ-0081)
        {"vbokonly", 0},
        {"vbokcancel", 1},
        {"vbabortretryignore", 2},
        {"vbyesnocancel", 3},
        {"vbyesno", 4},
        {"vbretrycancel", 5},
        {"vbcritical", 16},
        {"vbquestion", 32},
        {"vbexclamation", 48},
        {"vbinformation", 64},
        {"vbdefaultbutton1", 0},
        {"vbdefaultbutton2", 256},
        {"vbdefaultbutton3", 512},
        {"vbdefaultbutton4", 768},
        {"vbapplicationmodal", 0},
        {"vbsystemmodal", 4096},
        {"vbmsgboxhelpbutton", 16384},
        {"vbmsgboxright", 524288},
        {"vbmsgboxrtlreading", 1048576},
        {"vbmsgboxsetforeground", 65536},
        // VbAppWinStyle (REQ-0088)
        {"vbhide", 0},
        {"vbnormalfocus", 1},
        {"vbminimizedfocus", 2},
        {"vbmaximizedfocus", 3},
        {"vbnormalnofocus", 4},
        {"vbminimizednofocus", 6},
        // FormWindowStateConstants (vbNormal, 0, is VbFileAttribute's)
        {"vbminimized", 1},
        {"vbmaximized", 2},
        // VbFirstWeekOfYear (REQ-0086)
        {"vbusesystem", 0},
        {"vbfirstjan1", 1},
        {"vbfirstfourdays", 2},
        {"vbfirstfullweek", 3},
        // ScaleModeConstants
        {"vbuser", 0},
        // AsyncRead of a UserControl (REQ-0294).
        {"vbasynctypepicture", 0},
        {"vbasynctypefile", 1},
        {"vbasynctypebytearray", 2},
        {"vbasyncstatuscodeerror", 0},
        {"vbasyncstatuscodefindingresource", 1},
        {"vbasyncstatuscodeconnecting", 2},
        {"vbasyncstatuscoderedirecting", 3},
        {"vbasyncstatuscodebegindownloaddata", 4},
        {"vbasyncstatuscodedownloadingdata", 5},
        {"vbasyncstatuscodeenddownloaddata", 6},
        {"vbasyncstatuscodeusingcashedcopy", 10},
        {"vbasyncstatuscodesendingrequest", 11},
        {"vbasyncstatuscodemimetypeavailable", 13},
        {"vbasyncstatuscodecachefilenameavailable", 14},
        {"vbasyncstatuscodebeginsyncoperation", 15},
        {"vbasyncstatuscodeendsyncoperation", 16},
        {"vbasyncreadsynchronousdownload", 1},
        {"vbasyncreadofflineoperation", 8},
        {"vbasyncreadforceupdate", 16},
        {"vbasyncreadresynchronize", 512},
        {"vbasyncreadgetfromcacheifnetfail", 524288},
        {"vbtwips", 1},
        {"vbpoints", 2},
        {"vbpixels", 3},
        {"vbcharacters", 4},
        {"vbinches", 5},
        {"vbmillimeters", 6},
        {"vbcentimeters", 7},
        // PrinterObjectConstants (REQ-0321): the DEVMODE values
        {"vbprorportrait", 1},
        {"vbprorlandscape", 2},
        {"vbprcmmonochrome", 1},
        {"vbprcmcolor", 2},
        {"vbprdpsimplex", 1},
        {"vbprdphorizontal", 2},
        {"vbprdpvertical", 3},
        {"vbprpqdraft", -1},
        {"vbprpqlow", -2},
        {"vbprpqmedium", -3},
        {"vbprpqhigh", -4},
        {"vbprbnupper", 1},
        {"vbprbnlower", 2},
        {"vbprbnmiddle", 3},
        {"vbprbnmanual", 4},
        {"vbprbnenvelope", 5},
        {"vbprbnenvmanual", 6},
        {"vbprbnauto", 7},
        {"vbprbntractor", 8},
        {"vbprbnsmallfmt", 9},
        {"vbprbnlargefmt", 10},
        {"vbprbnlargecapacity", 11},
        {"vbprbncassette", 14},
        {"vbprpsletter", 1},
        {"vbprpslettersmall", 2},
        {"vbprpstabloid", 3},
        {"vbprpsledger", 4},
        {"vbprpslegal", 5},
        {"vbprpsstatement", 6},
        {"vbprpsexecutive", 7},
        {"vbprpsa3", 8},
        {"vbprpsa4", 9},
        {"vbprpsa4small", 10},
        {"vbprpsa5", 11},
        {"vbprpsb4", 12},
        {"vbprpsb5", 13},
        {"vbprpsfolio", 14},
        {"vbprpsquarto", 15},
        {"vbprps10x14", 16},
        {"vbprps11x17", 17},
        {"vbprpsnote", 18},
        {"vbprpsenv9", 19},
        {"vbprpsenv10", 20},
        {"vbprpsenv11", 21},
        {"vbprpsenv12", 22},
        {"vbprpsenv14", 23},
        {"vbprpscsheet", 24},
        {"vbprpsdsheet", 25},
        {"vbprpsesheet", 26},
        {"vbprpsenvdl", 27},
        {"vbprpsenvc5", 28},
        {"vbprpsenvc3", 29},
        {"vbprpsenvc4", 30},
        {"vbprpsenvc6", 31},
        {"vbprpsenvc65", 32},
        {"vbprpsenvb4", 33},
        {"vbprpsenvb5", 34},
        {"vbprpsenvb6", 35},
        {"vbprpsenvitaly", 36},
        {"vbprpsenvmonarch", 37},
        {"vbprpsenvpersonal", 38},
        {"vbprpsfanfoldus", 39},
        {"vbprpsfanfoldstdgerman", 40},
        {"vbprpsfanfoldlglgerman", 41},
        {"vbprpsuser", 256},
        // DragConstants / DragOverConstants
        {"vbenddrag", 2},
        {"vbbegindrag", 1},
        {"vbenter", 0},
        {"vbleave", 1},
        {"vbover", 2},
        // OLE drag and drop
        {"vbdropeffectnone", 0},
        {"vbdropeffectcopy", 1},
        {"vbdropeffectmove", 2},
        {"vbdropeffectscroll", -2147483647L - 1L},
        {"vboledragmanual", 0},
        {"vboledragautomatic", 1},
        {"vboledropnone", 0},
        {"vboledropmanual", 1},
        {"vboledropautomatic", 2},
        // MSComctlLib enumerations
        {"sbrtext", 0},
        {"sbrcaps", 1},
        {"sbrnum", 2},
        {"sbrins", 3},
        {"sbrscrl", 4},
        {"sbrtime", 5},
        {"sbrdate", 6},
        {"sbrkana", 7},
        {"sbrnoautosize", 0},
        {"sbrspring", 1},
        {"sbrcontents", 2},
        {"sbrleft", 0},
        {"sbrcenter", 1},
        {"sbrright", 2},
        {"sbrnobevel", 0},
        {"sbrinset", 1},
        {"sbrraised", 2},
        {"sbrnormal", 0},
        {"scktcpprotocol", 0},
        {"sckudpprotocol", 1},
        {"sckclosed", 0},
        {"sckopen", 1},
        {"scklistening", 2},
        {"sckconnectionpending", 3},
        {"sckresolvinghost", 4},
        {"sckhostresolved", 5},
        {"sckconnecting", 6},
        {"sckconnected", 7},
        {"sckclosing", 8},
        {"sckerror", 9},
        {"cdlcancel", 32755},
        {"cdlofnreadonly", 1},
        {"cdlofnoverwriteprompt", 2},
        {"cdlofnhidereadonly", 4},
        {"cdlofnnochangedir", 8},
        {"cdlofnshowhelp", 16},
        {"cdlofnnovalidate", 256},
        {"cdlofnallowmultiselect", 512},
        {"cdlofnextensiondifferent", 1024},
        {"cdlofnpathmustexist", 2048},
        {"cdlofnfilemustexist", 4096},
        {"cdlofncreateprompt", 8192},
        {"cdlofnshareaware", 16384},
        {"cdlofnnoreadonlyreturn", 32768},
        {"cdlofnnotestfilecreate", 65536},
        {"cdlofnnolongnames", 262144},
        {"cdlofnexplorer", 524288},
        {"cdlofnlongnames", 2097152},
        {"cdlcfscreenfonts", 1},
        {"cdlcfprinterfonts", 2},
        {"cdlcfboth", 3},
        {"cdlcfshowhelp", 4},
        {"cdlcfeffects", 256},
        {"cdlcfapply", 512},
        {"cdlcfansionly", 1024},
        {"cdlcflimitsize", 8192},
        {"cdlcffixedpitchonly", 16384},
        {"cdlcfwysiwyg", 32768},
        {"cdlcfforcefontexist", 65536},
        {"cdlcfscalableonly", 131072},
        {"cdlcfttonly", 262144},
        {"cdlcfnofacesel", 524288},
        {"cdlcfnostylesel", 1048576},
        {"cdlcfnosizesel", 2097152},
        {"cdlccrgbinit", 1},
        {"cdlccfullopen", 2},
        {"cdlccpreventfullopen", 4},
        {"cdlccshowhelp", 8},
        {"sbrsimple", 1},
        {"tbrdefault", 0},
        {"tbrcheck", 1},
        {"tbrbuttongroup", 2},
        {"tbrseparator", 3},
        {"tbrplaceholder", 4},
        {"tbrdropdown", 5},
        {"tbrunpressed", 0},
        {"tbrpressed", 1},
        {"tbrstandard", 0},
        {"tbrflat", 1},
        {"tbrtextalignbottom", 0},
        {"tbrtextalignright", 1},
        {"tabtabs", 0},
        {"tabbuttons", 1},
        {"tabflatbuttons", 2},
        {"tabplacementtop", 0},
        {"tabplacementbottom", 1},
        {"tabplacementleft", 2},
        {"tabplacementright", 3},
        {"tabjustified", 0},
        {"tabnonjustified", 1},
        {"tabfixed", 2},
        {"tvwfirst", 0},
        {"tvwlast", 1},
        {"tvwnext", 2},
        {"tvwprevious", 3},
        {"tvwchild", 4},
        {"tvwtextonly", 0},
        {"tvwpicturetext", 1},
        {"tvwplusminustext", 2},
        {"tvwpluspicturetext", 3},
        {"tvwtreelinestext", 4},
        {"tvwtreelinespicturetext", 5},
        {"tvwtreelinesplusminustext", 6},
        {"tvwtreelinesplusminuspicturetext", 7},
        {"tvwtreelines", 0},
        {"tvwrootlines", 1},
        {"lvwicon", 0},
        {"lvwsmallicon", 1},
        {"lvwlist", 2},
        {"lvwreport", 3},
        {"lvwnone", 0},
        {"lvwautoleft", 1},
        {"lvwautotop", 2},
        {"lvwascending", 0},
        {"lvwdescending", 1},
        {"lvwcolumnleft", 0},
        {"lvwcolumnright", 1},
        {"lvwcolumncenter", 2},
        {"lvwtext", 0},
        {"lvwsubitem", 1},
        {"lvwtag", 2},
        {"lvwwholeword", 0},
        {"lvwpartial", 1},
        {"lvwtopleft", 0},
        {"lvwtopright", 1},
        {"lvwbottomleft", 2},
        {"lvwbottomright", 3},
        {"lvwcenter", 4},
        {"lvwtile", 5},
        {"ccorientationhorizontal", 0},
        {"ccorientationvertical", 1},
        {"ccscrollingstandard", 0},
        {"ccscrollingsmooth", 1},
        {"ccappearanceflat", 0},
        {"cc3d", 1},
        {"ccborderstylenone", 0},
        {"ccfixedsingle", 1},
        {"cclabeleditautomatic", 0},
        {"cclabeleditmanual", 1},
        {"sldbottomright", 0},
        {"sldtopleft", 1},
        {"sldboth", 2},
        {"sldnoticks", 3},
        {"sldaboveleft", 0},
        {"sldbelowright", 1},
        // ArrangeConstants
        {"vbcascade", 0},
        {"vbtilehorizontal", 1},
        {"vbtilevertical", 2},
        {"vbarrangeicons", 3},
        // FillStyleConstants / DrawStyleConstants
        {"vbfssolid", 0},
        {"vbfstransparent", 1},
        {"vbsolid", 0},
        {"vbdash", 1},
        {"vbdot", 2},
        {"vbdashdot", 3},
        {"vbdashdotdot", 4},
        {"vbinvisible", 5},
        {"vbinsidesolid", 6},
        // ClipBoardConstants (Clipboard formats)
        {"vbcftext", 1},
        {"vbcfbitmap", 2},
        {"vbcfmetafile", 3},
        {"vbcfdib", 8},
        {"vbcfpalette", 9},
        {"vbcfemetafile", 14},
        {"vbcffiles", 15},
        {"vbcfrtf", -16639},
        {"vbcflink", -16640},
        // MousePointerConstants
        {"vbdefault", 0},
        {"vbarrow", 1},
        {"vbcrosshair", 2},
        {"vbibeam", 3},
        {"vbiconpointer", 4},
        {"vbsizepointer", 5},
        {"vbsizenesw", 6},
        {"vbsizens", 7},
        {"vbsizenwse", 8},
        {"vbsizewe", 9},
        {"vbuparrow", 10},
        {"vbhourglass", 11},
        {"vbresbitmap", 0},
        {"vbresicon", 1},
        {"vbrescursor", 2},
        {"vbnodrop", 12},
        {"vbarrowhourglass", 13},
        {"vbarrowquestion", 14},
        {"vbsizeall", 15},
        {"vbcustom", 99},
        // VbCalendar (REQ-0090)
        {"vbcalgreg", 0},
        {"vbcalhijri", 1},
        // VbDateTimeFormat (REQ-0091)
        {"vbgeneraldate", 0},
        {"vblongdate", 1},
        {"vbshortdate", 2},
        {"vblongtime", 3},
        {"vbshorttime", 4},
        // VbIMEStatus (REQ-0087)
        {"vbimenoop", 0},
        {"vbimemodenocontrol", 0},
        {"vbimeon", 1},
        {"vbimemodeon", 1},
        {"vbimeoff", 2},
        {"vbimemodeoff", 2},
        {"vbimedisable", 3},
        {"vbimemodedisable", 3},
        {"vbimehiragana", 4},
        {"vbimemodehiragana", 4},
        {"vbimekatakanadbl", 5},
        {"vbimemodekatakana", 5},
        {"vbimekatakanasng", 6},
        {"vbimemodekatakanahalf", 6},
        {"vbimealphadbl", 7},
        {"vbimemodealphafull", 7},
        {"vbimealphasng", 8},
        {"vbimemodealpha", 8},
        {"vbimemodehangulfull", 9},
        {"vbimemodehangul", 10},
        // General constants (REQ-0094), integer member
        {"vbobjecterror", -2147221504},
    };
    const auto entry = table.find(identifier);
    if (entry == table.end()) {
        // vbKeyA..vbKeyZ and vbKey0..vbKey9 are their ASCII codes.
        if (identifier.size() == 6U && identifier.substr(0, 5U) == "vbkey") {
            const char last = identifier[5];
            if (last >= 'a' && last <= 'z') {
                return static_cast<Integer>(last - 'a' + 'A');
            }
            if (last >= '0' && last <= '9') {
                return static_cast<Integer>(last);
            }
        }
        return std::nullopt;
    }
    return entry->second;
}

// Source-visible VBA string constants (REQ-0094). Each resolves to its exact
// stored bytes and is reserved so source cannot shadow it.
[[nodiscard]] inline std::optional<std::string> vba_string_constant(
    const std::string_view identifier) {
    static const std::unordered_map<std::string_view, std::string> table = {
        {"vbnullstring", std::string{}},
        {"vbnullchar", std::string(1, '\0')},
        {"vbcrlf", "\r\n"},
        {"vbnewline", "\r\n"},
        {"vbcr", "\r"},
        {"vblf", "\n"},
        {"vbback", "\b"},
        {"vbformfeed", "\f"},
        {"vbtab", "\t"},
        {"vbverticaltab", "\v"},
    };
    const auto entry = table.find(identifier);
    if (entry == table.end()) {
        return std::nullopt;
    }
    return entry->second;
}

[[nodiscard]] inline bool is_reserved_identifier(
    const std::string_view identifier) noexcept {
    return identifier == "and" || identifier == "as" ||
           identifier == "boolean" || identifier == "dim" ||
           identifier == "do" || identifier == "each" || identifier == "eqv" ||
           identifier == "erase" || identifier == "exit" ||
           identifier == "false" || identifier == "for" ||
           identifier == "else" || identifier == "elseif" ||
           identifier == "if" || identifier == "imp" || identifier == "in" ||
           identifier == "is" || identifier == "let" || identifier == "long" ||
           identifier == "case" || identifier == "const" ||
           identifier == "loop" || identifier == "mod" ||
           identifier == "next" || identifier == "not" ||
           identifier == "null" || identifier == "empty" ||
           identifier == "nothing" || identifier == "object" ||
           identifier == "set" || identifier == "sub" ||
           identifier == "function" || identifier == "call" ||
           identifier == "new" || identifier == "property" ||
           identifier == "get" || identifier == "me" || identifier == "byval" ||
           identifier == "byref" || identifier == "optional" ||
           identifier == "paramarray" || identifier == "static" ||
           identifier == "private" || identifier == "public" ||
           identifier == "option" || identifier == "or" ||
           identifier == "preserve" || identifier == "print" ||
           identifier == "randomize" || identifier == "redim" ||
           identifier == "rem" || identifier == "select" ||
           identifier == "string" || identifier == "then" ||
           identifier == "explicit" || identifier == "typeof" ||
           identifier == "erl" || identifier == "type" || identifier == "err" ||
           identifier == "goto" || identifier == "resume" ||
           identifier == "enum" || identifier == "step" || identifier == "to" ||
           identifier == "true" || identifier == "until" ||
           identifier == "wend" || identifier == "while" ||
           identifier == "with" || identifier == "xor" ||
           vba_constant_value(identifier).has_value() ||
           vba_string_constant(identifier).has_value();
}

// Class members may reuse a few statement keywords (`Public Sub Print`).
[[nodiscard]] inline bool is_reserved_member_name(
    const std::string_view identifier) noexcept {
    return identifier != "print" && identifier != "randomize" &&
           identifier != "empty" && identifier != "type" &&
           is_reserved_identifier(identifier);
}

}  // namespace wfc::detail

#endif  // WFC_INTERPRETER_VB_TEXT_HPP
