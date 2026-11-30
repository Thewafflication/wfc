// What a debugger asks of the interpreter while the program is stopped
// (ADR-0013).
#include "interpreter.hpp"

namespace wfc::detail {

namespace {

std::string quoted(const std::string& text) {
    std::string result = "\"";
    for (const char ch : text) {
        result.push_back(ch);
        if (ch == '"') {
            result.push_back('"');
        }
    }
    result.push_back('"');
    return result;
}

}  // namespace

// A value as the Immediate window would show it, with its kind visible: a
// String in quotes, a Date in #, Empty/Null/Nothing by name.
std::string Interpreter::debug_display(const Value& value) {
    if (const auto* text = std::get_if<std::string>(&value)) {
        return quoted(*text);
    }
    if (const auto* flag = std::get_if<bool>(&value)) {
        return *flag ? "True" : "False";
    }
    if (std::holds_alternative<Empty>(value)) {
        return "Empty";
    }
    if (std::holds_alternative<Null>(value)) {
        return "Null";
    }
    if (std::holds_alternative<Nothing>(value)) {
        return "Nothing";
    }
    if (std::holds_alternative<DateValue>(value)) {
        return "#" + render(value) + "#";
    }
    if (const auto* object = std::get_if<ObjectInstance>(&value)) {
        if (object->data == nullptr) {
            return "Nothing";
        }
        return "<" + object->data->class_name + ">";
    }
    if (const auto* array = std::get_if<ArrayValue>(&value)) {
        if (!array->is_allocated) {
            return "{}";
        }
        constexpr std::size_t kShown = 20;
        std::string result = "{";
        for (std::size_t i = 0; i < array->elements.size(); ++i) {
            if (i == kShown) {
                result += ", ...";
                break;
            }
            if (i != 0) {
                result += ", ";
            }
            result += debug_display(array->elements[i]);
        }
        return result + "}";
    }
    return render(value);
}

bool Interpreter::debug_evaluate(const std::string_view expression,
                                 std::string& shown) {
    shown.clear();
    const std::string text(expression);
    auto saved_error = snapshot_error();
    const auto saved_source = source_;
    const auto saved_offset = offset_;
    const bool saved_execute = execute_;
    const bool saved_variant_operand = variant_operand_seen_;
    const bool saved_variant_string = variant_string_seen_;
    const bool saved_variant_number = variant_number_seen_;
    error_ = wfc::Evaluation{};
    source_ = text;
    offset_ = 0;
    execute_ = true;
    auto value = parse_expression();
    if (value.has_value()) {
        skip_horizontal_whitespace();
        if (!at_end()) {
            value.reset();
            if (error_.diagnostic.empty()) {
                shown = "A syntax error in the expression at \"" +
                        text.substr(offset_) + "\".";
            }
        }
    }
    if (value.has_value()) {
        shown = debug_display(*value);
    } else if (!error_.diagnostic.empty()) {
        shown = error_.diagnostic;
    } else if (shown.empty()) {
        shown = "The expression cannot be evaluated.";
    }
    source_ = saved_source;
    offset_ = saved_offset;
    execute_ = saved_execute;
    variant_operand_seen_ = saved_variant_operand;
    variant_string_seen_ = saved_variant_string;
    variant_number_seen_ = saved_variant_number;
    restore_error(std::move(saved_error));
    return value.has_value();
}

}  // namespace wfc::detail
