// Interpreter: the text of a value (the pictures of Format are in
// format_picture.cpp). Internal to the WFC evaluator; not part of the public
// API. Split out of src/evaluator.cpp; see src/interpreter/README.md.

#include "interpreter.hpp"

namespace wfc::detail {

std::string Interpreter::render_currency(const std::int64_t scaled) {
    const bool negative = scaled < 0;
    const std::uint64_t magnitude =
        negative ? (~static_cast<std::uint64_t>(scaled) + 1ULL)
                 : static_cast<std::uint64_t>(scaled);
    const std::uint64_t whole_part = magnitude / 10000ULL;
    const std::uint64_t fraction_part = magnitude % 10000ULL;
    std::string result = std::to_string(whole_part);
    if (fraction_part != 0ULL) {
        std::string fraction = std::to_string(fraction_part);
        fraction.insert(fraction.begin(), 4U - fraction.size(), '0');
        while (fraction.back() == '0') {
            fraction.pop_back();
        }
        result += '.';
        result += fraction;
    }
    if (negative) {
        result.insert(result.begin(), '-');
    }
    return result;
}

std::string Interpreter::render_floating(const double number,
                                         const int digits) {
    return float_text(number, digits);
}

std::string Interpreter::render(const Value& value) {
    if (const auto* integer = std::get_if<Integer>(&value)) {
        return std::to_string(*integer);
    }
    if (const auto* short_integer = std::get_if<Int16>(&value)) {
        return std::to_string(*short_integer);
    }
    if (const auto* byte = std::get_if<Byte>(&value)) {
        return std::to_string(static_cast<unsigned>(*byte));
    }
    if (const auto* number = std::get_if<double>(&value)) {
        return render_floating(*number, 15);
    }
    if (const auto* single = std::get_if<float>(&value)) {
        return render_floating(static_cast<double>(*single), 7);
    }
    if (const auto* currency = std::get_if<Currency>(&value)) {
        return render_currency(currency->scaled);
    }
    if (const auto* decimal = std::get_if<Decimal>(&value)) {
        return render_decimal(*decimal);
    }
    if (const auto* date = std::get_if<DateValue>(&value)) {
        return render_date(date->serial);
    }
    if (const auto* error = std::get_if<ErrorValue>(&value)) {
        return "Error " + std::to_string(error->code == kMissingArgument
                                             ? 448
                                             : error->code);
    }
    if (const auto* string = std::get_if<std::string>(&value)) {
        return *string;
    }
    // Empty renders as an empty string (verified: Print/CStr of an
    // uninitialized Variant produces no text). Null also renders as an
    // empty string here as a safe, non-crashing fallback for this
    // unconditional static formatter; every explicit conversion path
    // that must instead raise "Invalid use of Null" (CStr, concatenation
    // of two Nulls, etc.) rejects Null before ever calling render().
    if (std::holds_alternative<Empty>(value) ||
        std::holds_alternative<Null>(value)) {
        return "";
    }
    // Nothing, a live instance, and arrays render as empty strings here
    // as a safe, non-crashing fallback for this unconditional static
    // formatter, matching Null/Empty's convention; CStr explicitly
    // rejects an object reference (mirroring its Null rejection) before
    // ever calling render().
    if (is_object_reference(value) ||
        std::holds_alternative<ArrayValue>(value)) {
        return "";
    }
    return std::get<bool>(value) ? "True" : "False";
}

}  // namespace wfc::detail
