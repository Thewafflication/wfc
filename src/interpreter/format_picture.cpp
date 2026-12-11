// Interpreter: the pictures of Format. The rules are those measured under
// Visual Basic 6 (evidence/reference/format-probe and picture-probe).

#include "format_picture.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <string_view>
#include <vector>

#include "vb_date.hpp"
#include "vb_text.hpp"

namespace wfc::detail {

namespace {

constexpr std::array<const char*, 12> month_names{
    "January", "February", "March",     "April",   "May",      "June",
    "July",    "August",   "September", "October", "November", "December"};
constexpr std::array<const char*, 7> day_names{
    "Sunday",   "Monday", "Tuesday", "Wednesday",
    "Thursday", "Friday", "Saturday"};

[[nodiscard]] char16_t lower_ascii(const char16_t c) noexcept {
    return c >= u'A' && c <= u'Z' ? static_cast<char16_t>(c + 32) : c;
}

// The part of a date that starts at `at`, the longest one the letters allow.
// Empty for a letter that means nothing.
[[nodiscard]] std::u16string date_token(const std::u16string_view picture,
                                        const std::size_t at) {
    static constexpr std::array<std::u16string_view, 29> tokens{
        u"am/pm", u"ampm", u"a/p", u"dddddd", u"ddddd", u"dddd",
        u"ddd",   u"dd",   u"d",   u"mmmm",   u"mmm",   u"mm",
        u"m",     u"yyyy", u"yy",  u"y",      u"hh",    u"h",
        u"nn",    u"n",    u"ss",  u"s",      u"ttttt", u"ww",
        u"w",     u"q",    u"c",   u"/",      u":"};
    for (const auto token : tokens) {
        if (picture.size() - at < token.size()) {
            continue;
        }
        bool same = true;
        for (std::size_t i = 0; i < token.size() && same; ++i) {
            same = lower_ascii(picture[at + i]) == token[i];
        }
        if (same) {
            return std::u16string(token);
        }
    }
    return {};
}

// Steps over a literal at `at` (`\x`, `"text"`) and gives its characters;
// nullopt when the character there is not the start of one.
[[nodiscard]] std::optional<std::u16string> take_literal(
    const std::u16string_view picture, std::size_t& at) {
    if (picture[at] == u'\\') {
        at += 2U;  // with nothing after it, it says nothing
        return at <= picture.size() ? std::u16string(1U, picture[at - 1U])
                                    : std::u16string{};
    }
    if (picture[at] == u'"') {
        const auto close = picture.find(u'"', at + 1U);
        const auto end =
            close == std::u16string_view::npos ? picture.size() : close;
        std::u16string literal(picture.substr(at + 1U, end - at - 1U));
        at = std::min(picture.size(), end + 1U);
        return literal;
    }
    return std::nullopt;
}

// One section of a numeric picture, taken apart.
struct NumericSection {
    enum class Part : std::uint8_t { zero, digit, point, literal, exponent };
    struct Token {
        Part part;
        std::u16string literal;  // the characters; `E` or `e` of an exponent
        bool after_exponent{};
    };
    std::vector<Token> tokens;
    std::size_t whole{};     // placeholders before the point
    std::size_t fraction{};  // and after it
    std::size_t exponent_digits{};
    int scale{};  // the power of ten from `%` and from commas at the end
    bool has_point{};
    bool has_exponent{};
    bool forced_sign{};  // `E+`
    bool grouped{};

    [[nodiscard]] bool has_places() const noexcept {
        return whole + fraction != 0U;
    }
    [[nodiscard]] bool shows_number() const noexcept {
        return has_places() || has_point;
    }
};

[[nodiscard]] NumericSection parse_numeric(const std::u16string_view picture) {
    using Part = NumericSection::Part;
    NumericSection result;
    int commas = 0;
    const auto literal = [&](std::u16string text) {
        if (text.empty()) {
            return;
        }
        result.tokens.push_back(
            {Part::literal, std::move(text), result.has_exponent});
    };
    for (std::size_t i = 0; i < picture.size();) {
        if (auto text = take_literal(picture, i)) {
            literal(std::move(*text));
            continue;
        }
        const char16_t c = picture[i++];
        const bool seen = result.shows_number();
        if (c == u'0' || c == u'#') {
            if (!result.has_point) {
                ++result.whole;
                result.grouped = result.grouped || commas != 0;
                commas = 0;
            } else {
                ++result.fraction;
            }
            result.tokens.push_back({c == u'0' ? Part::zero : Part::digit,
                                     {},
                                     result.has_exponent});
        } else if (c == u'.' && !result.has_point) {
            result.has_point = true;
            result.tokens.push_back({Part::point, {}, result.has_exponent});
        } else if (c == u',' && seen) {
            commas += result.has_point || result.has_exponent ? 0 : 1;
        } else if ((c == u'E' || c == u'e') && seen && !result.has_exponent) {
            if (i >= picture.size()) {
                continue;  // the last character (`0E`) is dropped
            }
            if (picture[i] != u'+' && picture[i] != u'-') {
                literal({c});
                continue;
            }
            result.forced_sign = picture[i++] == u'+';
            result.tokens.push_back({Part::exponent, {c}, false});
            result.has_exponent = true;
            // As many digits at least as there are places up to the last `0`.
            for (std::size_t n = 1; i < picture.size() &&
                                    (picture[i] == u'0' || picture[i] == u'#');
                 ++n) {
                result.exponent_digits =
                    picture[i++] == u'0' ? n : result.exponent_digits;
            }
            result.exponent_digits =
                std::min<std::size_t>(result.exponent_digits, 3U);
        } else if (c == u'*') {
            ++i;  // the character to fill with: there is nothing to fill
        } else {
            result.scale += c == u'%' && seen ? 2 : 0;
            literal({c});
        }
    }
    result.scale -= 3 * commas;
    return result;
}

[[nodiscard]] std::u16string render_numeric(const NumericSection& section,
                                            const DecimalDigits& rounded,
                                            const int exponent,
                                            const bool scientific_zero) {
    using Part = NumericSection::Part;
    const auto digit_at = [&](const int position) {
        return position >= 0 && static_cast<std::size_t>(position) <
                                    rounded.digits.size()
                   ? static_cast<char16_t>(
                         rounded.digits[static_cast<std::size_t>(position)])
                   : u'0';
    };
    const int whole_digits = std::max(rounded.point, 0);
    const auto places = static_cast<int>(section.whole);
    // A `#` shows a zero when a `0` stands before it, and so does the last
    // fraction digit that is not zero for the ones before it.
    int shown = whole_digits;
    int place = places;
    int shown_fraction =
        std::max(0, static_cast<int>(rounded.digits.size()) - rounded.point);
    int fraction_place = 0;
    bool point_seen = false;
    for (const auto& token : section.tokens) {
        if (token.part == Part::point) {
            point_seen = true;
        } else if (token.part == Part::zero || token.part == Part::digit) {
            const bool zero = token.part == Part::zero;
            if (!point_seen) {
                shown =
                    zero || scientific_zero ? std::max(shown, place) : shown;
                --place;
            } else {
                ++fraction_place;
                shown_fraction = zero || token.after_exponent
                                     ? std::max(shown_fraction, fraction_place)
                                     : shown_fraction;
            }
        }
    }
    std::u16string out;
    const auto whole_digit = [&](const int from_right) {
        out.push_back(digit_at(whole_digits - from_right));
        if (section.grouped && from_right > 1 && (from_right - 1) % 3 == 0) {
            out.push_back(u',');
        }
    };
    place = places;
    fraction_place = 0;
    point_seen = false;
    bool overflow_shown = false;
    const auto show_overflow = [&] {
        for (int n = shown; !overflow_shown && n > places; --n) {
            whole_digit(n);
        }
        overflow_shown = true;
    };
    for (const auto& token : section.tokens) {
        switch (token.part) {
            case Part::literal:
                out += token.literal;
                break;
            case Part::exponent: {
                out += token.literal;
                if (exponent < 0) {
                    out.push_back(u'-');
                } else if (section.forced_sign) {
                    out.push_back(u'+');
                }
                const auto text = std::to_string(std::abs(exponent));
                out.append(section.exponent_digits > text.size()
                               ? section.exponent_digits - text.size()
                               : 0U,
                           u'0');
                out.append(text.begin(), text.end());
                break;
            }
            case Part::point:
                show_overflow();
                out.push_back(u'.');
                point_seen = true;
                break;
            case Part::zero:
            case Part::digit:
                if (point_seen) {
                    if (++fraction_place <= shown_fraction) {
                        out.push_back(
                            digit_at(rounded.point + fraction_place - 1));
                    }
                } else {
                    show_overflow();
                    if (place <= shown) {
                        whole_digit(place);
                    }
                    --place;
                }
                break;
        }
    }
    return out;
}

}  // namespace

void DecimalDigits::round(const int places) {
    const int keep = point + places;
    if (keep < 0) {
        digits.clear();
    } else if (static_cast<std::size_t>(keep) < digits.size()) {
        const bool up = digits[static_cast<std::size_t>(keep)] >= '5';
        digits.resize(static_cast<std::size_t>(keep));
        if (up) {
            while (!digits.empty() && digits.back() == '9') {
                digits.pop_back();
            }
            if (digits.empty()) {
                digits = "1";
                ++point;
            } else {
                ++digits.back();
            }
        }
    }
    while (!digits.empty() && digits.back() == '0') {
        digits.pop_back();
    }
    if (digits.empty()) {
        point = 0;
    }
}

std::optional<DecimalDigits> decimal_digits(const Value& value) {
    std::string text;
    const auto floating = [&](const double number, const int digits) {
        std::array<char, 64> buffer{};
        const auto end =
            std::to_chars(buffer.data(), buffer.data() + buffer.size(), number,
                          std::chars_format::scientific, digits - 1);
        text.assign(buffer.data(), end.ptr);
    };
    if (const auto* integer = std::get_if<Integer>(&value)) {
        text = std::to_string(*integer);
    } else if (const auto* small = std::get_if<Int16>(&value)) {
        text = std::to_string(*small);
    } else if (const auto* byte = std::get_if<Byte>(&value)) {
        text = std::to_string(static_cast<unsigned>(*byte));
    } else if (const auto* flag = std::get_if<bool>(&value)) {
        text = *flag ? "-1" : "0";
    } else if (const auto* decimal = std::get_if<Decimal>(&value)) {
        text = render_decimal(*decimal);
    } else if (const auto* currency = std::get_if<Currency>(&value)) {
        text = std::to_string(currency->scaled) + "e-4";
    } else if (const auto* number = std::get_if<double>(&value)) {
        floating(*number, 15);
    } else if (const auto* single = std::get_if<float>(&value)) {
        floating(static_cast<double>(*single), 7);
    } else if (const auto* date = std::get_if<DateValue>(&value)) {
        floating(date->serial, 15);
    } else {
        return std::nullopt;
    }
    DecimalDigits result;
    std::optional<int> point;
    int exponent = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c == '-') {
            result.negative = true;
        } else if (c == '.') {
            point = static_cast<int>(result.digits.size());
        } else if (c == 'e') {
            exponent = std::atoi(text.c_str() + i + 1U);
            break;
        } else {
            result.digits.push_back(c);
        }
    }
    result.point =
        point.value_or(static_cast<int>(result.digits.size())) + exponent;
    const auto first = result.digits.find_first_not_of('0');
    if (first == std::string::npos) {
        return DecimalDigits{};
    }
    result.digits.erase(0U, first);
    result.point -= static_cast<int>(first);
    while (result.digits.back() == '0') {
        result.digits.pop_back();
    }
    return result;
}

FormatPicture::FormatPicture(const std::string& style) {
    std::string lowered = style;
    for (char& c : lowered) {
        c = c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : c;
    }
    if (lowered == "general number") {
        general_number_ = true;
        return;
    }
    for (const std::string_view name :
         {"general date", "long date", "medium date", "short date", "long time",
          "medium time", "short time"}) {
        if (lowered == name) {
            kind_ = PictureKind::date;
            named_ = lowered;
            return;
        }
    }
    if (lowered == "yes/no" || lowered == "true/false" || lowered == "on/off") {
        flag_names_ = lowered == "yes/no"       ? "Yes/No"
                      : lowered == "true/false" ? "True/False"
                                                : "On/Off";
        return;
    }
    std::u16string picture =
        to_utf16_units(lowered == "currency"     ? "$#,##0.00;($#,##0.00)"
                       : lowered == "fixed"      ? "0.00"
                       : lowered == "standard"   ? "#,##0.00"
                       : lowered == "percent"    ? "0.00%"
                       : lowered == "scientific" ? "0.00E+00"
                                                 : style);
    // The sections, and the first character that has a meaning.
    std::u16string current;
    bool decided = false;
    for (std::size_t i = 0; i < picture.size();) {
        const std::size_t start = i;
        if (take_literal(picture, i).has_value()) {
            i = std::min(i, picture.size());
            current += picture.substr(start, i - start);
            continue;
        }
        const char16_t c = picture[i++];
        if (c == u';') {
            sections_.push_back(std::move(current));
            current.clear();
            continue;
        }
        if (c == u'[') {
            // A colour (`[Red]`) says nothing here; an open bracket hides the
            // rest of the picture.
            const auto close = picture.find(u']', i);
            i = close == std::u16string::npos ? picture.size() : close + 1U;
            continue;
        }
        if (!decided) {
            decided = true;
            if (c == u'0' || c == u'#' || c == u'.') {
                kind_ = PictureKind::number;
            } else if (std::u16string_view{u"@&<>!"}.find(c) !=
                       std::u16string_view::npos) {
                kind_ = PictureKind::text;
            } else if (!date_token(picture, start).empty()) {
                kind_ = PictureKind::date;
            } else {
                decided = false;
            }
        }
        current.push_back(c);
        if (c == u'*' && i < picture.size()) {
            current.push_back(picture[i++]);
        }
    }
    sections_.push_back(std::move(current));
}

const std::u16string* FormatPicture::section(const std::size_t index) const {
    return index < sections_.size() && !sections_[index].empty()
               ? &sections_[index]
               : nullptr;
}

std::string FormatPicture::number(const DecimalDigits& value) const {
    if (!flag_names_.empty()) {
        const auto slash = flag_names_.find('/');
        return value.is_zero() ? flag_names_.substr(slash + 1U)
                               : flag_names_.substr(0U, slash);
    }
    // An empty section for negative numbers or for zero leaves them to the
    // first one; an empty first section shows nothing.
    const std::u16string* picture = nullptr;
    DecimalDigits shown = value;
    for (bool zero = value.is_zero();; zero = true) {
        const std::size_t wanted = zero ? 2U : value.negative ? 1U : 0U;
        picture = section(wanted);
        const bool own =
            picture != nullptr && !parse_numeric(*picture).tokens.empty();
        picture = own ? picture : section(0U);
        if (picture == nullptr) {
            return {};
        }
        const NumericSection parts = parse_numeric(*picture);
        if (parts.tokens.empty()) {
            return {};
        }
        shown = zero ? DecimalDigits{} : value;
        std::u16string text;
        int exponent = 0;
        if (parts.shows_number()) {
            shown.point += shown.is_zero() ? 0 : parts.scale;
            if (parts.has_exponent) {
                const auto places = static_cast<int>(parts.whole);
                if (!shown.is_zero()) {
                    // As many digits as the picture has places for.
                    exponent = shown.point - places;
                    shown.point = places;
                    shown.round(static_cast<int>(parts.fraction));
                    if (shown.point > places) {
                        ++exponent;
                        shown.point = places;
                    }
                }
            } else {
                shown.round(static_cast<int>(parts.fraction));
            }
            if (!zero && parts.has_places() && shown.is_zero()) {
                continue;  // it rounds to zero: shown as a zero is
            }
        }
        text =
            render_numeric(parts, shown, exponent, zero && parts.has_exponent);
        if (!zero && value.negative && !(own && wanted == 1U)) {
            text.insert(text.begin(), u'-');
        }
        return from_utf16_units(text);
    }
}

std::string FormatPicture::nothing() const {
    if (kind_ == PictureKind::text) {
        return text({});
    }
    const auto* picture = kind_ == PictureKind::number ? section(3U) : nullptr;
    return picture == nullptr ? std::string{}
                              : from_utf16_units(render_numeric(
                                    parse_numeric(*picture), {}, 0, false));
}

std::string FormatPicture::text(const std::string& value) const {
    const auto* picture = section(value.empty() ? 1U : 0U);
    if (picture == nullptr) {
        return value;
    }
    struct Token {
        char16_t mark;  // `@`, `&`, or 0 for a literal
        std::u16string literal;
    };
    std::vector<Token> tokens;
    std::size_t places = 0;
    bool upper = false;
    bool lower = false;
    bool from_left = false;
    for (std::size_t i = 0; i < picture->size();) {
        if (auto literal = take_literal(*picture, i)) {
            tokens.push_back({0, std::move(*literal)});
            continue;
        }
        const char16_t c = (*picture)[i++];
        if (c == u'>' || c == u'<') {
            upper = upper || c == u'>';
            lower = lower || c == u'<';
        } else if (c == u'!') {
            from_left = true;
        } else if (c == u'*') {
            ++i;
        } else if (c == u'@' || c == u'&') {
            tokens.push_back({c, {}});
            ++places;
        } else {
            tokens.push_back({0, {c}});
        }
    }
    std::u16string units = to_utf16_units(value);
    if (from_left && units.size() > places) {
        units.erase(0U, units.size() - places);  // the last characters stay
    }
    for (auto& unit : units) {
        // `<` and `>` in one picture cancel each other.
        unit = upper == lower ? unit
               : upper        ? unit_to_upper(unit)
                              : unit_to_lower(unit);
    }
    // The text stands at the right end of the places (`!`: at the left end);
    // what is too long follows the picture.
    std::size_t empty_places =
        !from_left && places > units.size() ? places - units.size() : 0U;
    std::u16string out;
    std::size_t next = 0;
    for (const auto& token : tokens) {
        if (token.mark == 0) {
            out += token.literal;
        } else if (empty_places != 0U || next >= units.size()) {
            empty_places -= empty_places != 0U ? 1U : 0U;
            if (token.mark == u'@') {
                out.push_back(u' ');
            }
        } else {
            out.push_back(units[next++]);
        }
    }
    out += units.substr(next);
    return from_utf16_units(out);
}

std::string FormatPicture::date(const double serial,
                                const std::int64_t first_day,
                                const std::int64_t first_week) const {
    const auto parts = split_date(serial);
    // The seconds are rounded, which can reach the next day.
    const double today = date_serial(parts.year, parts.month, parts.day);
    const auto pad = [](const std::int64_t number) {
        const auto text = std::to_string(number);
        return text.size() < 2U ? "0" + text : text;
    };
    const std::string month =
        month_names[static_cast<std::size_t>(parts.month - 1)];
    const std::string day =
        day_names[static_cast<std::size_t>(parts.weekday - 1)];
    const std::int64_t hour12 = parts.hour % 12 == 0 ? 12 : parts.hour % 12;
    const std::string long_date = day + ", " + month + " " +
                                  std::to_string(parts.day) + ", " +
                                  four_digit_year(parts.year);
    const bool morning = parts.hour < 12;
    if (named_ == "general date") {
        return render_date(serial, true);
    }
    if (named_ == "long date") {
        return long_date;
    }
    if (named_ == "medium date") {
        return pad(parts.day) + "-" + month.substr(0, 3) + "-" +
               pad(parts.year % 100);
    }
    if (named_ == "short date") {
        return render_date_part(parts, true);
    }
    if (named_ == "long time") {
        return render_time_part(parts);
    }
    if (named_ == "medium time") {
        return pad(hour12) + ":" + pad(parts.minute) +
               (morning ? " AM" : " PM");
    }
    if (named_ == "short time") {
        return pad(parts.hour) + ":" + pad(parts.minute);
    }
    const auto* picture = section(0U);
    if (picture == nullptr) {
        return {};
    }
    // The hour counts to twelve when the picture says AM or PM anywhere.
    bool halves = false;
    for (std::size_t i = 0; i < picture->size();) {
        if (!take_literal(*picture, i)) {
            const auto token = date_token(*picture, i);
            halves = halves || (!token.empty() && token[0] == u'a');
            i += std::max<std::size_t>(token.size(), 1U);
        }
    }
    std::string out;
    bool after_hour = false;  // an `m` right after the hour means minutes
    for (std::size_t i = 0; i < picture->size();) {
        if (const auto literal = take_literal(*picture, i)) {
            out += from_utf16_units(*literal);
            continue;
        }
        const std::size_t start = i;
        const std::u16string token = date_token(*picture, i);
        if (token.empty()) {
            const char16_t c = (*picture)[i++];
            if (c == u'*') {
                ++i;
            } else {
                // A character outside the basic plane is two units.
                std::u16string unit(1U, c);
                if (c >= 0xD800 && c < 0xDC00 && i < picture->size()) {
                    unit.push_back((*picture)[i++]);
                }
                out += from_utf16_units(unit);
            }
            continue;
        }
        i += token.size();
        if (token == u"/" || token == u":") {
            out.push_back(static_cast<char>(token[0]));
            continue;
        }
        const bool minutes = token == u"n" || token == u"nn" ||
                             (after_hour && (token == u"m" || token == u"mm"));
        const bool upper = (*picture)[start] < u'a';
        after_hour = token[0] == u'h';
        if (minutes) {
            out += token.size() == 2U ? pad(parts.minute)
                                      : std::to_string(parts.minute);
        } else if (token == u"d") {
            out += std::to_string(parts.day);
        } else if (token == u"dd") {
            out += pad(parts.day);
        } else if (token == u"ddd") {
            out += day.substr(0, 3);
        } else if (token == u"dddd") {
            out += day;
        } else if (token == u"ddddd") {
            out += render_date_part(parts, true);
        } else if (token == u"dddddd") {
            out += long_date;
        } else if (token == u"m") {
            out += std::to_string(parts.month);
        } else if (token == u"mm") {
            out += pad(parts.month);
        } else if (token == u"mmm") {
            out += month.substr(0, 3);
        } else if (token == u"mmmm") {
            out += month;
        } else if (token == u"y") {
            out += std::to_string(static_cast<std::int64_t>(
                                      today - date_serial(parts.year, 1, 1)) +
                                  1);
        } else if (token == u"yy") {
            out += pad(parts.year % 100);
        } else if (token == u"yyyy") {
            out += four_digit_year(parts.year);
        } else if (token == u"h" || token == u"hh") {
            const auto hour = halves ? hour12 : parts.hour;
            out += token.size() == 2U ? pad(hour) : std::to_string(hour);
        } else if (token == u"s") {
            out += std::to_string(parts.second);
        } else if (token == u"ss") {
            out += pad(parts.second);
        } else if (token == u"ttttt") {
            out += render_time_part(parts);
        } else if (token == u"w") {
            out += std::to_string((parts.weekday - first_day + 7) % 7 + 1);
        } else if (token == u"ww") {
            out +=
                std::to_string(vb_week_of_year(today, first_day, first_week));
        } else if (token == u"q") {
            out += std::to_string((parts.month - 1) / 3 + 1);
        } else if (token == u"c") {
            out += render_date(serial, true);
        } else if (token == u"ampm") {
            out += morning ? "AM" : "PM";
        } else {  // am/pm or a/p, in the case of the picture
            std::string half = morning ? "AM" : "PM";
            half.resize(token == u"a/p" ? 1U : 2U);
            for (char& c : half) {
                c = upper ? c : static_cast<char>(c + 32);
            }
            out += half;
        }
    }
    return out;
}

}  // namespace wfc::detail
