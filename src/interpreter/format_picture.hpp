// The pictures of Format: numbers, dates and text through a Style string.
// Internal to the WFC evaluator; not part of the public API.

#ifndef WFC_INTERPRETER_FORMAT_PICTURE_HPP
#define WFC_INTERPRETER_FORMAT_PICTURE_HPP

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "vb_value.hpp"

namespace wfc::detail {

// A number as decimal digits: 0.DIGITS times ten to the power of `point`.
// Zero has no digits. A Double counts with its 15 digits, a Single with 7, and
// a Decimal, a Currency or a whole number with all of them.
struct DecimalDigits {
    bool negative{};
    std::string digits;
    int point{};

    [[nodiscard]] bool is_zero() const noexcept { return digits.empty(); }
    // Rounded half away from zero to `places` digits after the point.
    void round(int places);
};

// The digits of a number, Boolean or Date; nullopt for another value.
[[nodiscard]] std::optional<DecimalDigits> decimal_digits(const Value& value);

// What a picture works on: the first character of it with a meaning of its own
// decides (`0 # .` a number, `@ & < > !` text, a letter of a date a date). A
// picture of literals only is one for numbers.
enum class PictureKind : std::uint8_t { number, date, text };

// A Style taken apart: its sections, and what they work on. The name of a
// numeric format ("Currency") is replaced by the picture it stands for.
class FormatPicture {
public:
    explicit FormatPicture(const std::string& style);

    [[nodiscard]] PictureKind kind() const noexcept { return kind_; }
    [[nodiscard]] bool is_general_number() const noexcept {
        return general_number_;
    }

    [[nodiscard]] std::string number(const DecimalDigits& value) const;
    // Null and Empty: the fourth section of a numeric picture, the second one
    // of a text picture, otherwise nothing.
    [[nodiscard]] std::string nothing() const;
    [[nodiscard]] std::string text(const std::string& value) const;
    [[nodiscard]] std::string date(double serial, std::int64_t first_day,
                                   std::int64_t first_week) const;

private:
    [[nodiscard]] const std::u16string* section(std::size_t index) const;

    std::vector<std::u16string> sections_;
    std::string named_;       // a named date format, in lower case
    std::string flag_names_;  // "Yes/No", "True/False" or "On/Off"
    PictureKind kind_{PictureKind::number};
    bool general_number_{};
};

}  // namespace wfc::detail

#endif  // WFC_INTERPRETER_FORMAT_PICTURE_HPP
