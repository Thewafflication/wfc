// What a debugger asks of the interpreter while the program is stopped
// (ADR-0013).
#include <algorithm>
#include <cctype>
#include <cstdlib>

#include "forms.hpp"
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

bool is_name_char(const char ch) {
    return std::isalnum(static_cast<unsigned char>(ch)) != 0 || ch == '_';
}

// The first place `name` (lower case) appears as a whole word in
// `text[from, to)`, ignoring case; npos when it does not.
std::size_t first_mention(const std::string_view text, const std::size_t from,
                          const std::size_t to, const std::string& name) {
    const auto end = std::min(to, text.size());
    if (name.empty() || from >= end) {
        return std::string_view::npos;
    }
    for (std::size_t at = from; at + name.size() <= end; ++at) {
        if (at > 0 && is_name_char(text[at - 1U])) {
            continue;
        }
        bool same = true;
        for (std::size_t i = 0; i < name.size() && same; ++i) {
            same = std::tolower(static_cast<unsigned char>(text[at + i])) ==
                   static_cast<unsigned char>(name[i]);
        }
        const auto after = at + name.size();
        if (same && (after >= text.size() || !is_name_char(text[after]))) {
            return at;
        }
    }
    return std::string_view::npos;
}

// A Value alternative's Visual Basic type name.
std::string scalar_type_name(const std::size_t index) {
    switch (index) {
        case 0:
            return "Long";
        case 1:
            return "String";
        case 2:
            return "Boolean";
        case 3:
            return "Double";
        case 4:
            return "Single";
        case 5:
            return "Currency";
        case 6:
            return "Decimal";
        case 7:
            return "Empty";
        case 8:
            return "Null";
        case 9:
            return "Integer";
        case 10:
            return "Nothing";
        case 13:
            return "Date";
        case 14:
            return "Byte";
        case 15:
            return "Error";
        default:
            return "Variant";
    }
}

// A diagnostic without its position (`WFC0015 at byte 1: ...`), which means
// nothing in a typed expression.
std::string debug_message(const std::string& diagnostic) {
    const auto at = diagnostic.find(" at byte ");
    const auto colon = diagnostic.find(": ", at == std::string::npos ? 0 : at);
    if (at == std::string::npos || colon == std::string::npos) {
        return diagnostic;
    }
    return diagnostic.substr(0, at) + diagnostic.substr(colon);
}

}  // namespace

std::string Interpreter::debug_class_name(const std::string& lowered) const {
    const auto found = class_definitions_.find(lowered);
    if (found != class_definitions_.end() &&
        !found->second.display_name.empty()) {
        return found->second.display_name;
    }
    return lowered;
}

std::string Interpreter::debug_type(const Value& value) const {
    if (const auto* object = std::get_if<ObjectInstance>(&value)) {
        if (object->data == nullptr) {
            return "Nothing";
        }
        if (object->data->native != nullptr) {
            return object->data->native->type_name();
        }
        if (object->data->com != nullptr) {
            return "Object";
        }
        return debug_class_name(object->data->class_name);
    }
    if (const auto* array = std::get_if<ArrayValue>(&value)) {
        std::string element = array->is_variant_element ? "Variant"
                              : array->is_object_element
                                  ? "Object"
                                  : scalar_type_name(array->element_type_index);
        if (!array->is_allocated) {
            return element + "()";
        }
        std::string bounds;
        if (array->dimensions.empty()) {
            bounds = std::to_string(array->lower_bound) + " To " +
                     std::to_string(
                         array->lower_bound +
                         static_cast<Integer>(array->elements.size()) - 1);
        } else {
            for (const auto& [low, high] : array->dimensions) {
                if (!bounds.empty()) {
                    bounds += ", ";
                }
                bounds += std::to_string(low) + " To " + std::to_string(high);
            }
        }
        return element + "(" + bounds + ")";
    }
    return scalar_type_name(value.index());
}

// A value as the Immediate window would show it, with its kind visible: a
// String in quotes, a Date in #, Empty/Null/Nothing by name, arrays and the
// fields of a UDT or a class instance in braces.
std::string Interpreter::debug_display(const Value& value,
                                       const int depth) const {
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
        const auto& data = *object->data;
        const auto type = debug_type(value);
        const auto found = class_definitions_.find(data.class_name);
        if (data.native != nullptr || data.com != nullptr ||
            found == class_definitions_.end()) {
            return "<" + type + ">";
        }
        if (depth > 2) {
            return found->second.is_udt ? "{...}" : type + " {...}";
        }
        std::string result =
            found->second.is_udt ? std::string("{") : type + " {";
        bool first = true;
        for (const auto& field : found->second.field_order) {
            const auto slot = data.fields.variables.find(field);
            if (slot == data.fields.variables.end()) {
                continue;
            }
            if (!first) {
                result += ", ";
            }
            first = false;
            result += debug_spelling(found->second.source, 0,
                                     found->second.source.size(), field) +
                      " = " + debug_display(slot->second, depth + 1);
        }
        return result + "}";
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
            result += debug_display(array->elements[i], depth + 1);
        }
        return result + "}";
    }
    return render(value);
}

// The spelling a name (lower case) has where it first appears in
// `text[from, to)`; the name itself when it does not appear.
std::string Interpreter::debug_spelling(const std::string_view text,
                                        const std::size_t from,
                                        const std::size_t to,
                                        const std::string& name) {
    const auto at = first_mention(text, from, to, name);
    if (at == std::string_view::npos) {
        return name;
    }
    return std::string(text.substr(at, name.size()));
}

std::string Interpreter::debug_variable_type(const Scope& scope,
                                             const std::string& name,
                                             const Value& value) const {
    if (const auto fixed = scope.fixed_string_lengths.find(name);
        fixed != scope.fixed_string_lengths.end()) {
        return "String * " + std::to_string(fixed->second);
    }
    if (scope.variant_variables.contains(name)) {
        return "Variant/" + debug_type(value);
    }
    if (scope.object_variables.contains(name)) {
        const auto declared = scope.object_class_names.find(name);
        if (declared != scope.object_class_names.end()) {
            return debug_class_name(declared->second);
        }
        return "Object/" + debug_type(value);
    }
    return debug_type(value);
}

DebugFrame Interpreter::debug_frame() const {
    DebugFrame frame;
    frame.scope_index = scopes_.size() - 1U;
    frame.instance_depth = instance_scopes_.size();
    frame.procedure = current_procedure_def_;
    frame.source = source_;
    return frame;
}

Interpreter::DebugAccess Interpreter::begin_debug_access(
    const DebugFrame* frame, const std::string_view text) {
    DebugAccess saved{snapshot_error(),
                      source_,
                      offset_,
                      execute_,
                      variant_operand_seen_,
                      variant_string_seen_,
                      variant_number_seen_,
                      debug_scope_,
                      debug_scope_size_,
                      {},
                      current_procedure_def_,
                      debug_hook_};
    if (frame != nullptr && frame->scope_index < scopes_.size()) {
        debug_scope_ = frame->scope_index;
        debug_scope_size_ = scopes_.size();
        while (instance_scopes_.size() > frame->instance_depth) {
            saved.instances.push_back(instance_scopes_.back());
            instance_scopes_.pop_back();
        }
        current_procedure_def_ = frame->procedure;
    }
    error_ = wfc::Evaluation{};
    debug_hook_ = nullptr;
    source_ = text;
    offset_ = 0;
    execute_ = true;
    return saved;
}

void Interpreter::end_debug_access(DebugAccess saved) {
    while (!saved.instances.empty()) {
        instance_scopes_.push_back(saved.instances.back());
        saved.instances.pop_back();
    }
    source_ = saved.source;
    offset_ = saved.offset;
    execute_ = saved.execute;
    variant_operand_seen_ = saved.variant_operand;
    variant_string_seen_ = saved.variant_string;
    variant_number_seen_ = saved.variant_number;
    debug_scope_ = saved.scope;
    debug_scope_size_ = saved.scope_size;
    current_procedure_def_ = saved.procedure;
    debug_hook_ = saved.hook;
    restore_error(std::move(saved.error));
}

bool Interpreter::debug_evaluate(const std::string_view expression,
                                 std::string& shown, const DebugFrame* frame,
                                 std::string* type) {
    shown.clear();
    const std::string text(expression);
    auto saved = begin_debug_access(frame, text);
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
        shown = debug_display(*value, 0);
        if (type != nullptr) {
            *type = debug_type(*value);
            // A variable's declared type, when the expression is one.
            std::string name;
            for (const char ch : text) {
                if (ch != ' ' && ch != '\t') {
                    name.push_back(static_cast<char>(
                        std::tolower(static_cast<unsigned char>(ch))));
                }
            }
            if (!name.empty() &&
                std::all_of(name.begin(), name.end(), is_name_char)) {
                const auto found = find_variable_raw(name);
                if (found.value != nullptr && found.scope != nullptr) {
                    *type =
                        debug_variable_type(*found.scope, name, *found.value);
                }
            }
        }
    } else if (!error_.diagnostic.empty()) {
        shown = debug_message(error_.diagnostic);
    } else if (shown.empty()) {
        shown = "The expression cannot be evaluated.";
    }
    end_debug_access(std::move(saved));
    return value.has_value();
}

bool Interpreter::debug_execute(const std::string_view statement,
                                std::string& message, const DebugFrame* frame) {
    message.clear();
    const std::string text(statement);
    auto saved = begin_debug_access(frame, text);
    bool done = parse_statement_core();
    if (done) {
        skip_horizontal_whitespace();
        if (!at_end()) {
            done = false;
            message = "Only one statement can be run.";
        }
    }
    if (!done && message.empty()) {
        message = error_.diagnostic.empty()
                      ? std::string("The statement cannot be run.")
                      : debug_message(error_.diagnostic);
    }
    end_debug_access(std::move(saved));
    return done;
}

std::vector<DebugVariable> Interpreter::debug_variables(const Scope& scope,
                                                        std::string_view text,
                                                        std::size_t from,
                                                        std::size_t to) const {
    struct Entry {
        std::size_t position;
        DebugVariable variable;
    };
    std::vector<Entry> entries;
    for (const auto& [name, value] : scope.variables) {
        if (scope.constants.contains(name) ||
            name.find('.') != std::string::npos) {
            continue;
        }
        if (const auto declared = scope.object_class_names.find(name);
            declared != scope.object_class_names.end() &&
            declared->second.starts_with("wfc")) {
            continue;  // App, Screen, ...: services, not variables
        }
        if (name == "forms") {
            continue;
        }
        const auto at = first_mention(text, from, to, name);
        Entry entry;
        entry.position = at;
        entry.variable.name = at == std::string_view::npos
                                  ? name
                                  : std::string(text.substr(at, name.size()));
        entry.variable.type = debug_variable_type(scope, name, value);
        entry.variable.value = debug_display(value, 0);
        entry.variable.expandable = debug_expandable(value);
        entries.push_back(std::move(entry));
    }
    std::sort(entries.begin(), entries.end(),
              [](const Entry& left, const Entry& right) {
                  if (left.position != right.position) {
                      return left.position < right.position;
                  }
                  return left.variable.name < right.variable.name;
              });
    std::vector<DebugVariable> result;
    result.reserve(entries.size());
    for (auto& entry : entries) {
        result.push_back(std::move(entry.variable));
    }
    return result;
}

std::vector<DebugVariable> Interpreter::debug_locals(
    const DebugFrame& frame) const {
    if (frame.scope_index == 0 || frame.scope_index >= scopes_.size() ||
        frame.procedure == nullptr) {
        return {};
    }
    const auto text = frame.source;
    const auto body = std::min(frame.procedure->body_start, text.size());
    // From the header line, so the parameters come first.
    const auto header =
        body < 2U ? std::string_view::npos : text.rfind('\n', body - 2U);
    const auto from = header == std::string_view::npos ? 0 : header + 1U;
    auto result = debug_variables(scopes_[frame.scope_index], text, from,
                                  frame.procedure->body_end);
    if (frame.instance_depth > 0 &&
        frame.instance_depth <= instance_scopes_.size()) {
        auto* instance = instance_scopes_[frame.instance_depth - 1U];
        if (instance != nullptr) {
            const Value me{ObjectInstance{instance->shared_from_this()}};
            result.push_back({"Me",
                              debug_type(me),
                              debug_display(me, 0),
                              debug_expandable(me),
                              {},
                              {}});
        }
    }
    return result;
}

std::vector<DebugVariable> Interpreter::debug_module_variables() const {
    return debug_variables(scopes_.front(), main_source_, 0,
                           main_source_.size());
}

}  // namespace wfc::detail

namespace wfc::detail {

bool Interpreter::parse_debug_assert(const std::size_t statement_offset) {
    skip_horizontal_whitespace();
    const auto condition_offset = offset_;
    auto condition = parse_expression();
    if (!condition.has_value()) {
        return false;
    }
    const auto holds =
        coerce_condition_boolean(*condition, condition_offset, "WFC0021",
                                 "Debug.Assert condition must be Boolean");
    if (!holds.has_value()) {
        return false;
    }
    if (!*holds && !debug_hook_->break_here(*this, source_, statement_offset,
                                            DebugBreak::assertion, {})) {
        end_requested_ = true;
        set_error("WFC0998", "program ended", statement_offset);
        return false;
    }
    return true;
}

std::string Interpreter::debug_error_message() const {
    const auto number = runtime_error_number();
    // Err is filled in when the error is handled; a raised error already
    // carries its own text.
    std::string text = number == err_number_ && !err_description_.empty()
                           ? err_description_
                           : vb_error_description(number);
    return "Run-time error '" + std::to_string(number) + "': " + text;
}

bool Interpreter::debug_error_handled() const {
    return std::any_of(scopes_.begin(), scopes_.end(), [](const Scope& scope) {
        return scope.on_error_mode != 0 && !scope.in_error_handler;
    });
}

}  // namespace wfc::detail

namespace wfc::detail {

bool Interpreter::debug_expandable(const Value& value) const {
    if (const auto* array = std::get_if<ArrayValue>(&value)) {
        return array->is_allocated && !array->elements.empty();
    }
    if (const auto* object = std::get_if<ObjectInstance>(&value)) {
        if (object->data == nullptr || object->data->native != nullptr ||
            object->data->com != nullptr) {
            return false;
        }
        const auto found = class_definitions_.find(object->data->class_name);
        return found != class_definitions_.end() &&
               !found->second.field_order.empty();
    }
    return false;
}

std::vector<DebugVariable> Interpreter::debug_children(
    const std::string_view root, const std::vector<std::string>& steps,
    const DebugFrame* frame) {
    const std::string text(root);
    auto saved = begin_debug_access(frame, text);
    auto value = parse_expression();
    if (value.has_value()) {
        skip_horizontal_whitespace();
        if (!at_end()) {
            value.reset();
        }
    }
    end_debug_access(std::move(saved));
    if (!value.has_value()) {
        return {};
    }
    Value current = std::move(*value);
    for (const auto& step : steps) {
        Value next;
        if (const auto* array = std::get_if<ArrayValue>(&current);
            array != nullptr && step.starts_with('#')) {
            const auto index = static_cast<std::size_t>(
                std::strtoull(step.c_str() + 1, nullptr, 10));
            if (index >= array->elements.size()) {
                return {};
            }
            next = array->elements[index];
        } else if (const auto* object = std::get_if<ObjectInstance>(&current);
                   object != nullptr && object->data != nullptr) {
            const auto slot = object->data->fields.variables.find(step);
            if (slot == object->data->fields.variables.end()) {
                return {};
            }
            next = slot->second;
        } else {
            return {};
        }
        current = std::move(next);
    }
    std::vector<DebugVariable> children;
    if (const auto* array = std::get_if<ArrayValue>(&current)) {
        constexpr std::size_t kLimit = 1000;
        const auto count = std::min(array->elements.size(), kLimit);
        for (std::size_t i = 0; i < count; ++i) {
            std::string label;
            if (array->dimensions.empty()) {
                label = std::to_string(array->lower_bound +
                                       static_cast<Integer>(i));
            } else {
                // Row-major: the last dimension varies fastest.
                std::vector<Integer> indices(array->dimensions.size());
                auto rest = i;
                for (std::size_t d = array->dimensions.size(); d-- > 0;) {
                    const auto [low, high] = array->dimensions[d];
                    const auto extent =
                        static_cast<std::size_t>(high - low + 1);
                    indices[d] = low + static_cast<Integer>(rest % extent);
                    rest /= extent;
                }
                for (std::size_t d = 0; d < indices.size(); ++d) {
                    label += (d == 0 ? "" : ", ") + std::to_string(indices[d]);
                }
            }
            const auto& element = array->elements[i];
            DebugVariable child;
            child.name = "(" + label + ")";
            child.type = debug_type(element);
            child.value = debug_display(element, 1);
            child.expandable = debug_expandable(element);
            child.step = "#" + std::to_string(i);
            child.suffix = child.name;
            children.push_back(std::move(child));
        }
        return children;
    }
    if (const auto* object = std::get_if<ObjectInstance>(&current)) {
        if (object->data == nullptr || !debug_expandable(current)) {
            return {};
        }
        const auto& data = *object->data;
        const auto& definition = class_definitions_.at(data.class_name);
        for (const auto& field : definition.field_order) {
            const auto slot = data.fields.variables.find(field);
            if (slot == data.fields.variables.end()) {
                continue;
            }
            DebugVariable child;
            child.name = debug_spelling(definition.source, 0,
                                        definition.source.size(), field);
            child.type = debug_variable_type(data.fields, field, slot->second);
            child.value = debug_display(slot->second, 1);
            child.expandable = debug_expandable(slot->second);
            child.step = field;
            child.suffix = "." + child.name;
            children.push_back(std::move(child));
        }
    }
    return children;
}

}  // namespace wfc::detail

namespace wfc::detail {

bool Interpreter::debug_has_windows() const {
    return forms_ != nullptr && forms_->host != nullptr &&
           forms_->headless == nullptr;
}

void Interpreter::debug_repaint() {
    if (debug_has_windows()) {
        forms_->host->repaint();
    }
}

}  // namespace wfc::detail

namespace wfc::detail {

bool Interpreter::debug_loop_end(const std::string_view keyword) {
    if (debug_hook_ == nullptr || !execute_) {
        return true;
    }
    const auto at = offset_;
    const bool closes = consume_keyword(keyword);
    offset_ = at;
    if (closes && !debug_hook_->statement(*this, source_, at)) {
        end_requested_ = true;
        set_error("WFC0998", "program ended", at);
        return false;
    }
    return true;
}

}  // namespace wfc::detail

namespace wfc::detail {

void Interpreter::debug_bind(const std::string& lowered_name, Value value,
                             const bool variant) {
    auto& scope = scopes_.front();
    scope.variables[lowered_name] = std::move(value);
    if (variant) {
        scope.variant_variables.insert(lowered_name);
    } else {
        scope.variant_variables.erase(lowered_name);
    }
}

void Interpreter::debug_unbind_all() {
    auto& scope = scopes_.front();
    scope.variables.clear();
    scope.variant_variables.clear();
}

}  // namespace wfc::detail
