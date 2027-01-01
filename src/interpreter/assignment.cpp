// Interpreter: Assignment, Set, Let, array elements, and Mid statements.
// Internal to the WFC evaluator; not part of the public API.
// Split out of src/evaluator.cpp; see src/interpreter/README.md.

#include "forms.hpp"
#include "interpreter.hpp"
#include "member_call.hpp"

namespace wfc::detail {

namespace {

// The value of a Property Let or Set is its last argument: behind named
// arguments it goes to the last parameter.
// Optional parameters before the value that got nothing are omitted.
void push_assigned_value(const ProcedureDef& definition,
                         std::vector<CallArgument>& arguments, Value value) {
    CallArgument assigned{std::move(value), nullptr};
    if (std::any_of(arguments.begin(), arguments.end(),
                    [](const CallArgument& a) { return !a.name.empty(); })) {
        assigned.name = kAssignedValueName;
    } else {
        const auto& parameters = definition.parameters;
        while (arguments.size() + 1U < parameters.size() &&
               parameters[arguments.size()].is_optional) {
            arguments.push_back(CallArgument{Value{Empty{}}, nullptr, true});
        }
    }
    arguments.push_back(std::move(assigned));
}

}  // namespace

std::optional<bool> Interpreter::parse_mid_statement(
    const std::size_t statement_offset) {
    const auto start = offset_;
    // MidB works on the bytes of the String, Mid on its characters.
    bool by_bytes = false;
    if (consume_keyword("midb")) {
        by_bytes = true;
    } else if (!consume_keyword("mid")) {
        return std::nullopt;
    }
    static_cast<void>(consume('$'));
    skip_horizontal_whitespace();
    if (!consume('(')) {
        offset_ = start;
        return std::nullopt;
    }
    skip_horizontal_whitespace();
    const auto variable_offset = offset_;
    char type_character{};
    auto name = parse_identifier(&type_character);
    if (!name.has_value()) {
        offset_ = start;
        return std::nullopt;
    }
    const auto variable = find_variable(*name);
    if (variable.value == nullptr) {
        set_error("WFC0015", "undeclared variable", variable_offset);
        return false;
    }
    skip_horizontal_whitespace();
    const auto long_argument = [&](Integer& out) -> bool {
        skip_horizontal_whitespace();
        const auto argument_offset = offset_;
        auto value = parse_expression();
        if (!value.has_value()) {
            return false;
        }
        if (!coerce_numeric_value(*value, Value{Integer{}}.index(),
                                  argument_offset) ||
            !std::holds_alternative<Integer>(*value)) {
            set_error("WFC0073", "Mid requires Long arguments",
                      argument_offset);
            return false;
        }
        out = std::get<Integer>(*value);
        return true;
    };
    Integer position{};
    Integer length = -1;
    if (!consume(',') || !long_argument(position)) {
        if (error_.diagnostic.empty()) {
            set_error("WFC0014", "expected start in Mid statement", offset_);
        }
        return false;
    }
    skip_horizontal_whitespace();
    bool has_length = false;
    if (consume(',')) {
        if (!long_argument(length)) {
            return false;
        }
        has_length = true;
    }
    skip_horizontal_whitespace();
    if (!consume(')')) {
        set_error("WFC0005", "expected closing parenthesis", offset_);
        return false;
    }
    skip_horizontal_whitespace();
    if (!consume('=')) {
        set_error("WFC0014", "expected assignment operator", offset_);
        return false;
    }
    skip_horizontal_whitespace();
    auto replacement = parse_expression();
    if (!replacement.has_value()) {
        return false;
    }
    if (!execute_) {
        return true;
    }
    if (!operand_value(*replacement, statement_offset)) {
        return false;
    }
    // Measured (statement probe, "mid statement ..."): a number is written
    // as its text, on either side; Null is refused; a length below zero is
    // an error.
    if (std::holds_alternative<Null>(*replacement)) {
        set_error("WFC0104", "Invalid use of Null", statement_offset);
        return false;
    }
    if (is_number(*replacement) || std::holds_alternative<bool>(*replacement) ||
        std::holds_alternative<DateValue>(*replacement)) {
        replacement = Value{render(*replacement)};
    }
    if (is_number(*variable.value) &&
        variable.scope->variant_variables.contains(*name)) {
        *variable.value = Value{render(*variable.value)};
    }
    auto* const target = std::get_if<std::string>(variable.value);
    const auto* text = std::get_if<std::string>(&*replacement);
    if (target == nullptr || text == nullptr) {
        set_error("WFC0016", "Mid statement requires String operands",
                  statement_offset);
        return false;
    }
    if (position < 1 || (has_length && length < 0)) {
        return raise_runtime(5, "Invalid procedure call or argument",
                             statement_offset);
    }
    if (by_bytes) {
        std::string target_bytes = string_to_bytes(*target);
        const std::string text_bytes = string_to_bytes(*text);
        const auto first = static_cast<std::size_t>(position - 1);
        if (first >= target_bytes.size()) {
            return raise_runtime(5, "Invalid procedure call or argument",
                                 statement_offset);
        }
        std::size_t byte_count =
            std::min(text_bytes.size(), target_bytes.size() - first);
        if (has_length) {
            byte_count = std::min(byte_count, static_cast<std::size_t>(length));
        }
        target_bytes.replace(first, byte_count, text_bytes, 0, byte_count);
        *target = bytes_to_string(target_bytes);
        return true;
    }
    const auto begin = static_cast<std::size_t>(position - 1);
    if (!is_ascii_text(*target) || !is_ascii_text(*text)) {
        auto target_units = to_utf16_units(*target);
        const auto text_units = to_utf16_units(*text);
        if (begin >= target_units.size()) {
            return raise_runtime(5, "Invalid procedure call or argument",
                                 statement_offset);
        }
        std::size_t unit_count =
            std::min(text_units.size(), target_units.size() - begin);
        if (length >= 0) {
            unit_count = std::min(unit_count, static_cast<std::size_t>(length));
        }
        target_units.replace(begin, unit_count, text_units, 0, unit_count);
        *target = from_utf16_units(target_units);
        return true;
    }
    if (begin >= target->size()) {
        return raise_runtime(5, "Invalid procedure call or argument",
                             statement_offset);
    }
    std::size_t count = std::min(text->size(), target->size() - begin);
    if (length >= 0) {
        count = std::min(count, static_cast<std::size_t>(length));
    }
    target->replace(begin, count, *text, 0, count);
    return true;
}

bool Interpreter::parse_lvalue_path(LValue& result) {
    const auto variable_offset = offset_;
    char type_character{};
    auto name = parse_identifier(&type_character);
    if (!name.has_value()) {
        set_error("WFC0011", "expected variable name", variable_offset);
        return false;
    }
    const auto variable = find_variable(*name);
    if (variable.value == nullptr) {
        set_error("WFC0015", "undeclared variable", variable_offset);
        return false;
    }
    result.ptr = variable.value;
    result.variant = variable.scope->variant_variables.contains(*name);
    result.any_type = result.variant;
    if (const auto fixed = variable.scope->fixed_string_lengths.find(*name);
        fixed != variable.scope->fixed_string_lengths.end()) {
        result.fixed = fixed->second;
    }
    const auto declared_class = [](const Scope& scope, const std::string& key) {
        const auto found = scope.object_class_names.find(key);
        return found != scope.object_class_names.end() ? found->second
                                                       : std::string{};
    };
    result.class_name = declared_class(*variable.scope, *name);
    // Whether the place is an array declared `As New`.
    bool as_new = variable.scope->auto_new_variables.contains(*name);
    while (true) {
        skip_horizontal_whitespace();
        if (at_end()) {
            return true;
        }
        if (current() == '(' && result.ptr != nullptr &&
            std::holds_alternative<ArrayValue>(*result.ptr)) {
            auto& array = std::get<ArrayValue>(*result.ptr);
            // `bytes()`: the whole array (`Get #1, , bytes()`).
            std::size_t look = offset_ + 1U;
            while (look < source_.size() &&
                   (source_[look] == ' ' || source_[look] == '\t')) {
                ++look;
            }
            if (look < source_.size() && source_[look] == ')') {
                offset_ = look + 1U;
                continue;
            }
            advance();
            auto indices = parse_index_list(subscript_dimension_count(array));
            if (!indices.has_value()) {
                return false;
            }
            if (execute_) {
                const auto flat_offset = array_flat_offset(array, *indices);
                if (!flat_offset.has_value()) {
                    return false;
                }
                if (as_new) {
                    make_new_element(array, *flat_offset);
                    as_new = false;
                }
                result.ptr = &array.elements[*flat_offset];
                result.array = &array;
                result.index = *flat_offset;
                result.fixed =
                    result.for_argument ? array.element_fixed_length : 0U;
                result.variant = false;
                result.any_type = array.is_variant_element;
                result.class_name = array.element_class_name;
            } else {
                result.ptr = nullptr;
            }
            continue;
        }
        if (current() == '.') {
            advance();
            skip_horizontal_whitespace();
            char field_type_character{};
            const auto field_offset = offset_;
            auto field_name = parse_identifier(&field_type_character);
            if (!field_name.has_value()) {
                set_error("WFC0011", "expected member name after '.'",
                          field_offset);
                return false;
            }
            if (!execute_ || result.ptr == nullptr) {
                result.ptr = nullptr;
                continue;
            }
            auto* instance = std::get_if<ObjectInstance>(result.ptr);
            if (instance == nullptr) {
                set_error("WFC0136",
                          "member access requires an object reference",
                          field_offset);
                return false;
            }
            const auto field =
                instance->data->fields.variables.find(*field_name);
            if (field == instance->data->fields.variables.end()) {
                set_error("WFC0135", "unknown member", field_offset);
                return false;
            }
            make_new_field(*instance->data, *field_name);
            as_new =
                instance->data->fields.auto_new_variables.contains(*field_name);
            // A declared array has no such field in Visual Basic; here it
            // stays the array itself.
            result.of_object =
                (result.of_object ||
                 !is_udt_class(instance->data->class_name)) &&
                (!std::holds_alternative<ArrayValue>(field->second) ||
                 instance->data->fields.variant_variables.contains(
                     *field_name));
            // The field goes with its object, which what runs before the
            // target is written to can let go of.
            if (result.for_argument && result.of_object) {
                result.owners.push_back(*result.ptr);
            } else {
                hold_object(*result.ptr);
            }
            result.class_name =
                declared_class(instance->data->fields, *field_name);
            result.ptr = &field->second;
            result.array = nullptr;
            result.any_type =
                instance->data->fields.variant_variables.contains(*field_name);
            const auto fixed =
                instance->data->fields.fixed_string_lengths.find(*field_name);
            result.fixed =
                fixed != instance->data->fields.fixed_string_lengths.end()
                    ? fixed->second
                    : 0U;
            continue;
        }
        return true;
    }
}

bool Interpreter::append_statement_eligible(const std::string& identifier) {
    std::size_t i = offset_;
    for (const char expected : identifier) {
        if (i >= source_.size() || ascii_lower(source_[i]) != expected) {
            return false;
        }
        ++i;
    }
    if (i < source_.size() &&
        (is_identifier_part(source_[i]) || source_[i] == '.')) {
        return false;
    }
    while (i < source_.size() && (source_[i] == ' ' || source_[i] == '\t')) {
        ++i;
    }
    if (i >= source_.size() || source_[i] != '&') {
        return false;
    }
    ++i;
    if (i < source_.size() && source_[i] == '=') {
        return false;
    }
    const auto* const class_def = current_class_def();
    bool in_string = false;
    while (i < source_.size() && source_[i] != '\r' && source_[i] != '\n') {
        const char ch = source_[i];
        if (ch == '"') {
            in_string = !in_string;
            ++i;
            continue;
        }
        if (in_string) {
            ++i;
            continue;
        }
        if (ch == ':' || ch == '\'') {
            break;
        }
        if (ch == '=' || ch == '<' || ch == '>') {
            return false;
        }
        if (is_identifier_start(ch)) {
            const bool member_access = i > 0 && source_[i - 1] == '.';
            std::string word;
            while (i < source_.size() && is_identifier_part(source_[i])) {
                word.push_back(ascii_lower(source_[i]));
                ++i;
            }
            if (member_access) {
                continue;
            }
            static const std::set<std::string, std::less<>> excluded = {
                "and",        "or",           "xor",       "eqv",   "imp",
                "like",       "is",           "else",      "not",   "input",
                "rnd",        "then",         "to",        "step",  "typeof",
                "new",        "set",          "let",       "get",   "put",
                "callbyname", "createobject", "getobject", "shell", "inputb",
                "inputbox"};
            if (excluded.contains(word) || procedures_.contains(word) ||
                (class_def != nullptr && class_def->methods.contains(word))) {
                return false;
            }
            continue;
        }
        ++i;
    }
    return !in_string;
}

auto Interpreter::try_append_assignment(const std::string& identifier,
                                        std::string& target) -> AppendOutcome {
    const char* const key = source_.data() + offset_;
    auto cached = append_eligibility_.find(key);
    if (cached == append_eligibility_.end()) {
        cached = append_eligibility_
                     .emplace(key, append_statement_eligible(identifier))
                     .first;
    }
    if (!cached->second) {
        return AppendOutcome::not_applicable;
    }
    offset_ += identifier.size();
    skip_horizontal_whitespace();
    static_cast<void>(consume('&'));
    std::string appended;
    while (true) {
        skip_horizontal_whitespace();
        const auto operand_offset = offset_;
        auto operand = parse_additive();
        if (!operand.has_value()) {
            return AppendOutcome::failed;
        }
        if (!operand_value(*operand, operand_offset, variant_operand_seen_)) {
            return AppendOutcome::failed;
        }
        if (is_object_reference(*operand) ||
            std::holds_alternative<ArrayValue>(*operand)) {
            set_error("WFC0020",
                      "concatenation requires String or Long operands",
                      operand_offset);
            return AppendOutcome::failed;
        }
        if (const auto* text = std::get_if<std::string>(&*operand)) {
            appended += *text;
        } else if (!std::holds_alternative<Null>(*operand)) {
            appended += render(*operand);
        }
        skip_horizontal_whitespace();
        if (!consume('&')) {
            break;
        }
    }
    const auto target_size = target.size();
    target += appended;
    merge_byte_halves(target, target_size);
    return AppendOutcome::done;
}

bool Interpreter::paren_followed_by(const std::size_t open_offset,
                                    const char next) const noexcept {
    std::size_t depth = 0;
    bool in_string = false;
    for (std::size_t i = open_offset; i < source_.size(); ++i) {
        const char ch = source_[i];
        if (ch == '\r' || ch == '\n') {
            return false;
        }
        if (ch == '"') {
            in_string = !in_string;
        } else if (!in_string) {
            if (ch == '(') {
                ++depth;
            } else if (ch == ')') {
                if (--depth == 0) {
                    std::size_t k = i + 1;
                    while (k < source_.size() &&
                           (source_[k] == ' ' || source_[k] == '\t')) {
                        ++k;
                    }
                    return k < source_.size() && source_[k] == next;
                }
            }
        }
    }
    return false;
}

bool Interpreter::is_own_function_name(const std::string& identifier) {
    if (current_procedure_def_ == nullptr || !in_procedure() ||
        !current_scope().is_function_frame) {
        return false;
    }
    if (const auto procedure = procedures_.find(identifier);
        procedure != procedures_.end() &&
        &procedure->second == current_procedure_def_) {
        return true;
    }
    if (current_instance() == nullptr) {
        return false;
    }
    const auto* const class_def = current_class_def();
    if (class_def == nullptr) {
        return false;
    }
    const auto method = class_def->methods.find(identifier);
    if (method != class_def->methods.end() &&
        &method->second == current_procedure_def_) {
        return true;
    }
    const auto getter = class_def->property_get.find(identifier);
    return getter != class_def->property_get.end() &&
           &getter->second == current_procedure_def_;
}

bool Interpreter::names_function(const std::string& identifier) {
    if (find_variable(identifier).value != nullptr) {
        // Inside the function its own name is the result it returns.
        return false;
    }
    if (module_procedure(identifier) != nullptr) {
        return true;
    }
    const auto* const class_def = current_class_def();
    return class_def != nullptr && !means_module(identifier) &&
           (class_def->methods.contains(identifier) ||
            class_def->property_get.contains(identifier));
}

bool Interpreter::starts_function_member_chain(const std::string& identifier) {
    if (!names_function(identifier)) {
        return false;
    }
    std::size_t look = offset_;
    while (look < source_.size() &&
           (source_[look] == ' ' || source_[look] == '\t')) {
        ++look;
    }
    if (look >= source_.size()) {
        return false;
    }
    if (source_[look] == '.') {
        // `Name .Member` after a space, inside a With block, passes the
        // member of the With object to the procedure.
        return look == offset_ || with_names_.empty();
    }
    return source_[look] == '(' && paren_followed_by(look, '.');
}

bool Interpreter::gives_indexed(const std::string& identifier,
                                const bool is_set) {
    if (const auto* const method = own_method(identifier)) {
        return list_indexes_result(*method);
    }
    const auto* const class_def = current_class_def();
    if (class_def != nullptr && !means_module(identifier)) {
        if ((is_set ? class_def->property_set : class_def->property_let)
                .contains(identifier)) {
            return false;
        }
        const auto getter = class_def->property_get.find(identifier);
        if (getter != class_def->property_get.end()) {
            return list_indexes_result(getter->second);
        }
    }
    const auto* const procedure = module_procedure(identifier);
    return procedure != nullptr &&
           !procedures_.contains((is_set ? "wfcset_" : "wfclet_") +
                                 identifier) &&
           list_indexes_result(*procedure);
}

std::optional<Value> Interpreter::function_member_base(
    const std::size_t identifier_offset) {
    offset_ = identifier_offset;
    auto base = parse_primary_base();
    if (!base.has_value()) {
        return std::nullopt;
    }
    skip_horizontal_whitespace();
    if (!at_end() && current() == '(') {
        // `Made(1).Add x`: the list indexes what Made gives.
        if (execute_ && std::holds_alternative<ObjectInstance>(*base)) {
            base = call_default_member(std::get<ObjectInstance>(*base),
                                       identifier_offset);
        } else if (std::holds_alternative<ArrayValue>(*base)) {
            base = parse_array_index(*base);
        } else if (!execute_ && parse_call_argument_list().has_value()) {
            base = Value{Nothing{}};
        } else if (error_.diagnostic.empty()) {
            const Integer number =
                std::holds_alternative<Nothing>(*base) ? 91 : 13;
            static_cast<void>(raise_runtime(
                number, vb_error_description(number), identifier_offset));
            return std::nullopt;
        }
        if (!base.has_value()) {
            return std::nullopt;
        }
        skip_horizontal_whitespace();
    }
    if (at_end() || current() != '.') {
        set_error("WFC0004", "unexpected trailing input", offset_);
        return std::nullopt;
    }
    if (!execute_ || !std::holds_alternative<ObjectInstance>(*base)) {
        if (execute_ && !std::holds_alternative<Nothing>(*base)) {
            set_error("WFC0136", "member access requires an object reference",
                      identifier_offset);
            return std::nullopt;
        }
        return Value{Nothing{}};
    }
    return base;
}

std::optional<bool> Interpreter::parse_function_member_statement(
    const std::string& identifier, const std::size_t identifier_offset,
    const char type_character) {
    if (type_character == '\0' && !at_end() && current() == '(' &&
        names_function(identifier) &&
        (paren_followed_by(offset_, '(') ||
         (paren_followed_by(offset_, '=') &&
          gives_indexed(identifier, /*is_set=*/false)))) {
        // `Made(1)(0) = x`, `Made(1) = x`: an element of the array the function
        // returned.
        offset_ = identifier_offset;
        auto made = parse_primary_base();
        if (!made.has_value()) {
            return false;
        }
        skip_horizontal_whitespace();
        if (at_end() || current() != '(') {
            set_error("WFC0004", "unexpected trailing input", offset_);
            return false;
        }
        return assign_through(std::move(*made), identifier_offset);
    }
    if (type_character != '\0' || !starts_function_member_chain(identifier)) {
        return std::nullopt;
    }
    auto base = function_member_base(identifier_offset);
    if (!base.has_value()) {
        return false;
    }
    const std::string temp_name = "wfcchain" + std::to_string(chain_counter_++);
    current_scope().variables.insert_or_assign(temp_name, std::move(*base));
    const bool chained_ok = parse_assignment_or_array_element(temp_name, '\0');
    current_scope().variables.erase(temp_name);
    return chained_ok;
}

bool Interpreter::assign_through(Value base, const std::size_t offset) {
    const bool holds_target = std::holds_alternative<ObjectInstance>(base) ||
                              std::holds_alternative<ArrayValue>(base);
    if (execute_ && !holds_target && current() == '(') {
        const Integer number = std::holds_alternative<Nothing>(base) ? 91 : 13;
        return raise_runtime(number, vb_error_description(number), offset);
    }
    const std::string temp_name = "wfcchain" + std::to_string(chain_counter_++);
    auto& scope = current_scope();
    scope.variables.insert_or_assign(
        temp_name, holds_target ? std::move(base) : Value{Nothing{}});
    // In a branch that does not run it may be an array.
    if (!holds_target) {
        scope.variant_variables.insert(temp_name);
    }
    const bool assigned = parse_assignment_or_array_element(temp_name, '\0');
    current_scope().variables.erase(temp_name);
    current_scope().variant_variables.erase(temp_name);
    return assigned;
}

bool Interpreter::set_through(Value& base, const std::size_t offset,
                              const bool as_new) {
    skip_horizontal_whitespace();
    if (!execute_) {
        while (!at_end() && (current() == '(' || current() == '.')) {
            if (current() == '(') {
                if (!parse_call_argument_list().has_value()) {
                    return false;
                }
            } else {
                advance();
                if (!parse_identifier(nullptr).has_value()) {
                    set_error("WFC0011", "expected member name after '.'",
                              offset_);
                    return false;
                }
            }
            skip_horizontal_whitespace();
        }
        if (!consume('=')) {
            set_error("WFC0014", "expected assignment operator", offset_);
            return false;
        }
        skip_horizontal_whitespace();
        return parse_expression().has_value();
    }
    const auto* const object = std::get_if<ObjectInstance>(&base);
    const bool is_nothing = std::holds_alternative<Nothing>(base);
    if (!at_end() && current() == '.') {
        if (object == nullptr && !is_nothing) {
            return raise_runtime(424, vb_error_description(424), offset);
        }
        advance();
        return parse_member_set_assignment(base, offset);
    }
    if (at_end() || current() != '(') {
        set_error("WFC0014", "expected assignment operator", offset_);
        return false;
    }
    if (auto* const array = std::get_if<ArrayValue>(&base)) {
        return parse_set_element(*array, offset, /*in_variant=*/true, as_new);
    }
    if (object == nullptr) {
        const Integer number = is_nothing ? 91 : 13;
        return raise_runtime(number, vb_error_description(number), offset);
    }
    const ObjectInstance held = *object;
    if (paren_followed_by(offset_, '(') || paren_followed_by(offset_, '.')) {
        auto part = call_default_member(held, offset);
        return part.has_value() && set_in_copy(std::move(*part), offset);
    }
    // `Set d("key") = object`: the default member of the object.
    InstanceData& instance = *held.data;
    if (instance.com != nullptr) {
        return com_set_member(base, std::string{}, offset);
    }
    if (instance.native != nullptr && instance.class_name == "wfcnative") {
        return native_set_member(base, "_default", offset);
    }
    const auto found = class_definitions_.find(instance.class_name);
    if (found != class_definitions_.end()) {
        const auto& class_def = found->second;
        const auto setter =
            class_def.property_set.find(class_def.default_member);
        if (!class_def.default_member.empty() &&
            setter != class_def.property_set.end()) {
            return invoke_property_let_or_set(instance, class_def,
                                              setter->second,
                                              class_def.default_member, offset);
        }
    }
    return raise_runtime(438, vb_error_description(438), offset);
}

bool Interpreter::set_in_copy(Value base, const std::size_t offset) {
    return set_through(base, offset) &&
           (!execute_ || terminate_if_last_reference(base));
}

// REQ-0265: without Option Explicit a name used as an assignment target or
// loop variable declares itself (a Variant, or the suffix's type).
bool Interpreter::declare_implicit(const std::string& identifier,
                                   const char type_character) {
    if (strict_here() || in_with_identifier(identifier) ||
        procedures_.contains(identifier)) {
        return false;
    }
    Value initial = Value{Empty{}};
    bool variant = true;
    if (type_character != '\0') {
        initial = zero_value_for_index(type_character_index(type_character));
        variant = false;
    } else if (const auto default_type = default_type_for(identifier)) {
        initial = zero_value_for_index(*default_type);
        variant = false;
    }
    current_scope().variables.emplace(identifier, std::move(initial));
    if (variant) {
        current_scope().variant_variables.insert(identifier);
    }
    return true;
}

bool Interpreter::parse_assignment(std::string identifier,
                                   const char type_character) {
    const auto identifier_offset =
        offset_ - identifier.size() - (type_character == '\0' ? 0U : 1U);
    const auto variable = find_variable(identifier);
    if (variable.value == nullptr) {
        // An unqualified write to a sibling Property Let of the class
        // currently executing -- the assignment counterpart of the
        // unqualified Property Get read/sibling method call
        // current_instance/current_class_def already give expressions
        // (see REQ-0203's parse_primary_base/parse_call_statement).
        if (type_character == '\0' && !means_module(identifier)) {
            if (auto* const instance = current_instance()) {
                if (const auto* const class_def = current_class_def()) {
                    const auto letter_iterator =
                        class_def->property_let.find(identifier);
                    if (letter_iterator != class_def->property_let.end()) {
                        return invoke_property_let_or_set(
                            *instance, *class_def, letter_iterator->second,
                            identifier, identifier_offset);
                    }
                }
            }
        }
        if (type_character == '\0') {
            if (const auto implicit = native_implicit_member(identifier)) {
                // A property of the form the code belongs to (implicit Me).
                offset_ = identifier_offset;
                return parse_member_assignment(*implicit, identifier_offset);
            }
            if (const auto global =
                    global_namespace_instance(identifier, true)) {
                // A public property or field of a VB_GlobalNameSpace class
                // (REQ-0283).
                offset_ = identifier_offset;
                return parse_member_assignment(*global, identifier_offset);
            }
            const auto letter = procedures_.find("wfclet_" + identifier);
            if (letter != procedures_.end()) {
                std::vector<CallArgument> arguments;
                skip_horizontal_whitespace();
                if (!at_end() && current() == '(') {
                    auto parsed = parse_call_argument_list();
                    if (!parsed.has_value()) {
                        return false;
                    }
                    arguments = std::move(*parsed);
                }
                skip_horizontal_whitespace();
                if (!consume('=')) {
                    set_error("WFC0014", "expected assignment operator",
                              offset_);
                    return false;
                }
                skip_horizontal_whitespace();
                auto value = parse_expression();
                if (!value.has_value()) {
                    return false;
                }
                push_assigned_value(letter->second, arguments,
                                    std::move(*value));
                return invoke_definition(
                           letter->second, identifier, std::move(arguments),
                           identifier_offset, main_source_, nullptr)
                    .has_value();
            }
        }
        if (declare_implicit(identifier, type_character)) {
            return parse_assignment(std::move(identifier), type_character);
        }
        set_error("WFC0015", "undeclared variable", identifier_offset);
        return false;
    }
    if (!type_character_matches(*variable.value, type_character,
                                identifier_offset)) {
        return false;
    }
    if (variable.scope->constants.contains(identifier)) {
        set_error("WFC0062", "cannot assign to constant", identifier_offset);
        return false;
    }
    if (variable.scope->object_variables.contains(identifier)) {
        const auto declared =
            variable.scope->object_class_names.find(identifier);
        if (declared != variable.scope->object_class_names.end() &&
            is_udt_class(declared->second)) {
            skip_horizontal_whitespace();
            if (!consume('=')) {
                set_error("WFC0014", "expected assignment operator", offset_);
                return false;
            }
            skip_horizontal_whitespace();
            auto source = parse_expression();
            if (!source.has_value()) {
                return false;
            }
            return assign_udt(*variable.value, *source, identifier_offset);
        }
        // `obj = value` assigns the class's default property (a Property
        // Let marked as the default member).
        if (declared != variable.scope->object_class_names.end()) {
            const auto declared_class =
                class_definitions_.find(declared->second);
            if (declared_class != class_definitions_.end() &&
                !declared_class->second.default_member.empty()) {
                const auto& class_def = declared_class->second;
                const auto letter =
                    class_def.property_let.find(class_def.default_member);
                if (letter != class_def.property_let.end()) {
                    if (!execute_) {
                        skip_horizontal_whitespace();
                        if (!consume('=')) {
                            set_error("WFC0014", "expected assignment operator",
                                      offset_);
                            return false;
                        }
                        skip_horizontal_whitespace();
                        return parse_expression().has_value();
                    }
                    if (const auto* instance =
                            std::get_if<ObjectInstance>(variable.value)) {
                        return invoke_property_let_or_set(
                            *instance->data, class_def, letter->second,
                            class_def.default_member, identifier_offset);
                    }
                    return raise_runtime(
                        91, "Object variable or With block variable not set",
                        identifier_offset);
                }
            }
        }
        // `Text1 = "x"`: the default property of a form or control.
        if (const auto* held = std::get_if<ObjectInstance>(variable.value);
            held != nullptr && held->data != nullptr &&
            held->data->native != nullptr &&
            held->data->class_name == "wfcnative") {
            return native_member_statement(*variable.value, "_default",
                                           identifier_offset);
        }
        // `Dest = value` where the class's default member is a field
        // (`Attribute Value.VB_VarUserMemId = 0`).
        if (declared != variable.scope->object_class_names.end()) {
            const auto declared_class =
                class_definitions_.find(declared->second);
            if (declared_class != class_definitions_.end() &&
                declared_class->second.fields.contains(
                    declared_class->second.default_member) &&
                std::holds_alternative<ObjectInstance>(*variable.value)) {
                return parse_member_assignment(
                    *variable.value, identifier_offset, {},
                    declared_class->second.default_member);
            }
        }
        // `o = value` for an `As Object`: the default property of the object
        // that it holds. The value is found first, also for Nothing.
        if (declared == variable.scope->object_class_names.end() ||
            declared->second == "object") {
            skip_horizontal_whitespace();
            if (!consume('=')) {
                set_error("WFC0014", "expected assignment operator", offset_);
                return false;
            }
            skip_horizontal_whitespace();
            auto value = parse_expression();
            if (!value.has_value() || !execute_) {
                return value.has_value();
            }
            if (const Value object = *variable.value;
                std::holds_alternative<ObjectInstance>(object)) {
                return late_default_member(object, kCallLet, {}, &*value,
                                           /*empty_field=*/true,
                                           identifier_offset)
                    .has_value();
            }
        }
        set_error("WFC0108", "object assignment requires Set",
                  identifier_offset);
        return false;
    }

    skip_horizontal_whitespace();
    if (!execute_ && !at_end() && current() == '(' &&
        variable.scope->variant_variables.contains(identifier)) {
        // `v(0) = x` in a branch that does not run: the Variant may hold an
        // array when it does (`If Not IsMissing(v) Then v(0) = x`).
        if (!parse_call_argument_list().has_value()) {
            return false;
        }
        skip_horizontal_whitespace();
    }
    if (!at_end() && current() == '.') {
        if (!execute_) {
            skip_to_statement_end();
            return true;
        }
        // `v.Level = 3` where v holds a number, a string or the like.
        set_error("WFC0136", "member access requires an object reference",
                  identifier_offset);
        return false;
    }
    if (!consume('=')) {
        set_error("WFC0014", "expected assignment operator", offset_);
        return false;
    }
    skip_horizontal_whitespace();
    if (execute_) {
        if (auto* const target = std::get_if<std::string>(variable.value);
            target != nullptr &&
            !variable.scope->fixed_string_lengths.contains(identifier)) {
            const auto outcome = try_append_assignment(identifier, *target);
            if (outcome != AppendOutcome::not_applicable) {
                return outcome == AppendOutcome::done;
            }
        }
    }
    auto value = parse_expression();
    if (!value.has_value()) {
        return false;
    }
    if (variable.scope->variant_variables.contains(identifier)) {
        // A Variant-declared variable freely accepts any value type,
        // retyping itself on each assignment (the agreed scalar-Variant
        // scope: no fixed-type enforcement for these variables).
        if (execute_) {
            // Assigning an object with a default property to a Variant
            // without Set takes the property's value.
            if (!let_value(*value, identifier_offset)) {
                return false;
            }
            if (stands_for_array(variable.value)) {
                // Only an array of the same type (measured: byte array probe).
                auto& array = std::get<ArrayValue>(*variable.value);
                auto* const given = std::get_if<ArrayValue>(&*value);
                if (given == nullptr ||
                    given->element_type_index != array.element_type_index ||
                    given->is_variant_element != array.is_variant_element ||
                    given->is_object_element != array.is_object_element) {
                    return raise_runtime(458, vb_error_description(458),
                                         identifier_offset);
                }
                if (!array.is_dynamic &&
                    given->elements.size() != array.elements.size()) {
                    return true;  // an array of fixed size keeps its size
                }
                given->is_dynamic = array.is_dynamic;
            }
            if (!terminate_if_last_reference(*variable.value)) {
                return false;
            }
            *variable.value = copy_if_udt(std::move(*value));
        }
        return true;
    }
    // Byte() <-> String assignment copies the string's UCS-2 bytes (VB6
    // semantics).
    if (auto* target_array = std::get_if<ArrayValue>(variable.value);
        target_array != nullptr &&
        target_array->element_type_index == Value{Byte{}}.index() &&
        std::holds_alternative<std::string>(*value)) {
        if (execute_) {
            const auto& text = std::get<std::string>(*value);
            target_array->elements.clear();
            for (const char byte : string_to_bytes(text)) {
                target_array->elements.emplace_back(static_cast<Byte>(byte));
            }
            target_array->lower_bound = 0;
            target_array->dimensions.clear();
            target_array->is_allocated = true;
        }
        return true;
    }
    if (std::holds_alternative<std::string>(*variable.value)) {
        if (const auto* source_array = std::get_if<ArrayValue>(&*value);
            source_array != nullptr &&
            source_array->element_type_index == Value{Byte{}}.index()) {
            if (execute_) {
                std::u16string units;
                const auto byte_at = [&](const std::size_t i) -> unsigned {
                    const auto* byte =
                        std::get_if<Byte>(&source_array->elements[i]);
                    return byte != nullptr ? *byte : static_cast<unsigned>('?');
                };
                for (std::size_t i = 0; i < source_array->elements.size();
                     i += 2U) {
                    if (i + 1U < source_array->elements.size()) {
                        units.push_back(static_cast<char16_t>(
                            byte_at(i) | (byte_at(i + 1U) << 8U)));
                    } else {
                        units.push_back(
                            static_cast<char16_t>(0xF700U | byte_at(i)));
                    }
                }
                *variable.value = from_utf16_units(units);
            }
            return true;
        }
    }
    if (!execute_ && std::holds_alternative<ArrayValue>(*variable.value)) {
        return true;  // what an object gives is known when the line runs
    }
    if (!coerce_numeric_value(*value, variable.value->index(),
                              identifier_offset)) {
        return false;
    }
    if (variable.value->index() != value->index()) {
        set_error("WFC0016", "assignment type mismatch", identifier_offset);
        return false;
    }
    if (execute_) {
        if (const auto fixed =
                variable.scope->fixed_string_lengths.find(identifier);
            fixed != variable.scope->fixed_string_lengths.end()) {
            if (auto* text = std::get_if<std::string>(&*value)) {
                fit_to_units(*text, fixed->second);
            }
        }
        if (std::holds_alternative<ArrayValue>(*value)) {
            deep_copy_udt_values(*value);
            // An array goes into an array variable of the same element type
            // only (measured: Long() = Integer() is a type mismatch).
            const auto* previous = std::get_if<ArrayValue>(variable.value);
            auto& given = std::get<ArrayValue>(*value);
            if (previous != nullptr && given.is_type_unknown &&
                !previous->is_variant_element && !previous->is_object_element) {
                // COM lost the type of the elements: each one is converted.
                for (auto& element : given.elements) {
                    if (!coerce_numeric_value(element,
                                              previous->element_type_index,
                                              identifier_offset)) {
                        return false;
                    }
                    if (element.index() != previous->element_type_index) {
                        return raise_runtime(13, "Type mismatch",
                                             identifier_offset);
                    }
                }
                given.element_type_index = previous->element_type_index;
                given.is_variant_element = false;
                given.is_type_unknown = false;
            }
            if (previous != nullptr &&
                !variable.scope->variant_variables.contains(identifier) &&
                previous->element_type_index !=
                    std::get<ArrayValue>(*value).element_type_index) {
                return raise_runtime(13, "Type mismatch", identifier_offset);
            }
        }
        // Assigning an array to a dynamic array leaves the target dynamic
        // (resizable).
        const bool target_was_dynamic = [&] {
            const auto* previous = std::get_if<ArrayValue>(variable.value);
            return previous != nullptr && previous->is_dynamic;
        }();
        *variable.value = std::move(*value);
        if (target_was_dynamic) {
            std::get<ArrayValue>(*variable.value).is_dynamic = true;
        }
    }
    return true;
}

bool Interpreter::native_type_matches(const std::string& declared_class_name,
                                      const InstanceData& source) const {
    const auto declared = class_definitions_.find(declared_class_name);
    if (declared == class_definitions_.end() ||
        declared->second.native_type.empty() ||
        declared->second.native_type == "control" ||
        declared->second.native_type == "vbcontrolextender" ||
        declared->second.native_type == "form" ||
        declared->second.native_type == "mdiform") {
        return true;
    }
    // The picture and font types have several spellings.
    const auto canonical = [](const std::string& name) {
        if (name == "stdpicture" || name == "picture" || name == "ipicture") {
            return std::string{"ipicturedisp"};
        }
        if (name == "stdfont" || name == "font" || name == "ifont") {
            return std::string{"ifontdisp"};
        }
        return name;
    };
    return canonical(lower_native_type(source)) ==
           canonical(declared->second.native_type);
}

bool Interpreter::class_satisfies(
    const std::string& actual_class_name,
    const std::string& declared_class_name) const {
    if (actual_class_name == declared_class_name) {
        return true;
    }
    // A control or form satisfies the generic control and form types.
    if (const auto declared = class_definitions_.find(declared_class_name);
        declared != class_definitions_.end() &&
        !declared->second.native_type.empty()) {
        if (declared->second.native_type == "form" ||
            declared->second.native_type == "mdiform") {
            const auto actual = class_definitions_.find(actual_class_name);
            return actual != class_definitions_.end() &&
                   actual->second.form != nullptr;
        }
        return actual_class_name == "wfcnative";
    }
    // A picture or font object of the runtime satisfies the stdole classes
    // that a project's type-library reference brings in.
    if (actual_class_name == "wfcnative" &&
        (declared_class_name == "stdpicture" ||
         declared_class_name == "picture" ||
         declared_class_name == "ipicturedisp" ||
         declared_class_name == "ipicture" ||
         declared_class_name == "stdfont" || declared_class_name == "font" ||
         declared_class_name == "ifontdisp" ||
         declared_class_name == "ifont")) {
        return true;
    }
    // A COM object satisfies any class imported from a type library.
    if (actual_class_name == "wfccom") {
        const auto declared = class_definitions_.find(declared_class_name);
        if (declared != class_definitions_.end() &&
            declared->second.com_proxy) {
            return true;
        }
    }
    // A built-in class registered under its public name (`As Dictionary`)
    // accepts the instance CreateObject builds under its internal `Wfc` name.
    if ("wfc" + declared_class_name == actual_class_name ||
        "wfc" + actual_class_name == declared_class_name) {
        return true;
    }
    const auto class_iterator = class_definitions_.find(actual_class_name);
    if (class_iterator == class_definitions_.end()) {
        return false;
    }
    for (const auto& implemented : class_iterator->second.implements) {
        if (implemented == declared_class_name) {
            return true;
        }
    }
    return false;
}

// `Set` of a Variant: what is no object is a type mismatch (424 for an object
// variable).
bool Interpreter::set_takes(const Value& value, const std::size_t offset) {
    return !execute_ || std::holds_alternative<Nothing>(value) ||
           std::holds_alternative<ObjectInstance>(value) ||
           raise_runtime(13, vb_error_description(13), offset);
}

bool Interpreter::com_to_class(Value& value, const std::string& class_name,
                               const std::size_t offset) {
    return !execute_ || com_cast(value, class_name) ||
           raise_runtime(13, vb_error_description(13), offset);
}

bool Interpreter::object_fits(const Value& value,
                              const std::string& declared_class_name) const {
    const auto* const held = std::get_if<ObjectInstance>(&value);
    return held == nullptr || declared_class_name.empty() ||
           (class_satisfies(held->data->class_name, declared_class_name) &&
            native_type_matches(declared_class_name, *held->data));
}

bool Interpreter::object_to_class(Value& value,
                                  const std::string& declared_class_name,
                                  const std::size_t offset) {
    unwrap_user_control(value, declared_class_name);
    return (object_fits(value, declared_class_name) ||
            raise_runtime(13, vb_error_description(13), offset)) &&
           com_to_class(value, declared_class_name, offset);
}

bool Interpreter::assign_object_reference(
    Value& target, const std::string& declared_class_name, Value source,
    const std::size_t offset) {
    unwrap_user_control(source, declared_class_name);
    if (execute_ && !std::holds_alternative<Nothing>(source) &&
        !std::holds_alternative<ObjectInstance>(source)) {
        set_error("WFC0106", "Set requires an object reference", offset);
        return false;
    }
    if (!object_fits(source, declared_class_name)) {
        set_error("WFC0137",
                  "Set source does not match the target's declared class",
                  offset);
        return false;
    }
    if (execute_) {
        if (!com_to_class(source, declared_class_name, offset) ||
            !terminate_if_last_reference(target)) {
            return false;
        }
        target = std::move(source);
    }
    return true;
}

bool Interpreter::invoke_property_let_or_set(
    InstanceData& instance, const ClassDef& class_def,
    const ProcedureDef& definition, const std::string& property_name,
    const std::size_t property_offset) {
    std::vector<CallArgument> arguments;
    skip_horizontal_whitespace();
    if (!at_end() && current() == '(') {
        auto parsed = parse_call_argument_list();
        if (!parsed.has_value()) {
            return false;
        }
        arguments = std::move(*parsed);
    }
    skip_horizontal_whitespace();
    if (!consume('=')) {
        set_error("WFC0014", "expected assignment operator", offset_);
        return false;
    }
    skip_horizontal_whitespace();
    auto value = parse_expression();
    if (!value.has_value()) {
        return false;
    }
    // A Let (unlike a Set) passes an object's default value.
    const auto let_found = class_def.property_let.find(property_name);
    if (let_found != class_def.property_let.end() &&
        &let_found->second == &definition &&
        !(is_library_collection(instance.class_name)
              ? let_value(*value, property_offset)
              : resolve_default_value(*value, property_offset))) {
        return false;
    }
    push_assigned_value(definition, arguments, std::move(*value));
    auto result =
        invoke_definition(definition, property_name, std::move(arguments),
                          property_offset, class_def.source, &instance);
    return result.has_value();
}

bool Interpreter::parse_member_set_assignment(
    const Value base, const std::size_t base_offset,
    const std::string& via_interface_class) {
    skip_horizontal_whitespace();
    const auto member_offset = offset_;
    char type_character{};
    auto member_name = parse_identifier(&type_character);
    if (!member_name.has_value() || type_character != '\0') {
        set_error("WFC0011", "expected member name after '.'", member_offset);
        return false;
    }
    if (std::holds_alternative<Nothing>(base)) {
        if (!execute_) {
            // Dry-run parsing of a not-taken branch (REQ-0229): as
            // parse_member_access_after_dot's identical case explains,
            // there is no class to resolve `.member` against at all
            // when `base` is genuinely `Nothing`. Still parses through
            // the `= expression` that must follow, so the source text
            // and the RHS's own shape are validated, but assigns
            // nothing (there is nowhere to assign it to).
            skip_horizontal_whitespace();
            if (!consume('=')) {
                set_error("WFC0014", "expected assignment operator", offset_);
                return false;
            }
            skip_horizontal_whitespace();
            return parse_expression().has_value();
        }
        set_error("WFC0106", "Invalid use of Nothing", base_offset);
        return false;
    }
    InstanceData& instance = *std::get<ObjectInstance>(base).data;
    // `Set obj.Prop(1)(0) = x`: what the member gives is changed, in a copy
    // when it is an array; the array of a record is the array itself.
    const auto list = source_.find_first_not_of(" \t", offset_);
    const bool has_list =
        list != std::string_view::npos && source_[list] == '(';
    const bool more_lists = has_list && paren_followed_by(list, '(');
    const bool more_parts = has_list && paren_followed_by(list, '.');
    const auto set_on_member = [&]() {
        if (const auto field = instance.fields.variables.find(*member_name);
            !execute_ || (field != instance.fields.variables.end() &&
                          is_udt_class(instance.class_name))) {
            Value nothing{Nothing{}};
            make_new_field(instance, *member_name);
            return set_through(
                execute_ ? field->second : nothing, member_offset,
                instance.fields.auto_new_variables.contains(*member_name));
        }
        offset_ = member_offset;
        auto part = parse_member_access_after_dot(base, base_offset,
                                                  /*require_function=*/true,
                                                  via_interface_class);
        return part.has_value() && set_in_copy(std::move(*part), base_offset);
    };
    if (more_lists || (more_parts && instance.com != nullptr)) {
        return set_on_member();
    }
    if (instance.com != nullptr) {
        return com_set_member(base, *member_name, member_offset);
    }
    if (instance.native != nullptr && native_owns(instance, *member_name)) {
        return native_set_member(base, *member_name, member_offset);
    }
    if (more_parts) {
        // `Set obj.Prop(1).Name = x`.
        return set_on_member();
    }
    const auto class_iterator = class_definitions_.find(instance.class_name);
    const ClassDef& class_def = class_iterator->second;
    if (!execute_ &&
        !has_member(instance, class_def, *member_name, via_interface_class)) {
        // A branch that does not run: the variable may hold another object
        // when it does.
        offset_ = member_offset;
        return parse_member_set_assignment(Value{Nothing{}}, base_offset,
                                           via_interface_class);
    }
    if (MemberShape shape; is_late_member(instance, class_def, *member_name,
                                          via_interface_class, shape) &&
                           assignment_follows()) {
        skip_horizontal_whitespace();
        if (shape.field == MemberShape::Field::none ||
            shape.field == MemberShape::Field::typed || current() == '(') {
            return parse_late_assignment(base, *member_name, kCallSet,
                                         member_offset);
        }
    }
    // Through an interface-typed reference the implementing class's
    // `Interface_Member` accessor is the target (REQ-0233).
    if (!via_interface_class.empty() &&
        std::find(class_def.implements.begin(), class_def.implements.end(),
                  via_interface_class) != class_def.implements.end()) {
        const std::string prefixed = via_interface_class + "_" + *member_name;
        const auto interface_setter = class_def.property_set.find(prefixed);
        if (interface_setter != class_def.property_set.end()) {
            return invoke_property_let_or_set(instance, class_def,
                                              interface_setter->second,
                                              prefixed, member_offset);
        }
    }
    const auto setter_iterator = class_def.property_set.find(*member_name);
    if (setter_iterator != class_def.property_set.end()) {
        if (!member_accessible(class_def, setter_iterator->second.is_private)) {
            set_error("WFC0142", "member is not accessible outside its class",
                      member_offset);
            return false;
        }
        return invoke_property_let_or_set(instance, class_def,
                                          setter_iterator->second, *member_name,
                                          member_offset);
    }
    const auto field_iterator = instance.fields.variables.find(*member_name);
    skip_horizontal_whitespace();
    if (field_iterator != instance.fields.variables.end() && !at_end() &&
        current() == '(' && is_udt_class(instance.class_name) &&
        std::holds_alternative<ArrayValue>(field_iterator->second)) {
        // `Set record.Items(i) = object`.
        return parse_set_element(
            std::get<ArrayValue>(field_iterator->second), member_offset,
            instance.fields.variant_variables.contains(*member_name),
            instance.fields.auto_new_variables.contains(*member_name));
    }
    if (field_iterator != instance.fields.variables.end() && !at_end() &&
        current() == '(' &&
        instance.fields.variant_variables.contains(*member_name)) {
        // `Set obj.Field(0) = x`: a Variable of a class is read like a
        // property, so an array in it is a copy.
        return set_in_copy(field_iterator->second, member_offset);
    }
    if (field_iterator == instance.fields.variables.end() ||
        (!instance.fields.object_variables.contains(*member_name) &&
         !instance.fields.variant_variables.contains(*member_name))) {
        set_error("WFC0135", "unknown member (no Property Set accessor)",
                  member_offset);
        return false;
    }
    const auto field_def_iterator = class_def.fields.find(*member_name);
    if (field_def_iterator != class_def.fields.end() &&
        !member_accessible(class_def, field_def_iterator->second.is_private)) {
        set_error("WFC0142", "member is not accessible outside its class",
                  member_offset);
        return false;
    }
    skip_horizontal_whitespace();
    if (!at_end() && current() == '.') {
        // Chained `Set a.b.c = x`: `a.b` holds the object `c` is set on.
        make_new_field(instance, *member_name);
        const Value& next_base = field_iterator->second;
        if (!std::holds_alternative<ObjectInstance>(next_base) &&
            !std::holds_alternative<Nothing>(next_base)) {
            set_error("WFC0136", "member access requires an object reference",
                      member_offset);
            return false;
        }
        advance();
        return parse_member_set_assignment(next_base, member_offset);
    }
    if (!consume('=')) {
        set_error("WFC0014", "expected assignment operator", offset_);
        return false;
    }
    skip_horizontal_whitespace();
    auto value = parse_expression();
    if (!value.has_value()) {
        return false;
    }
    const auto declared_class =
        instance.fields.object_class_names.find(*member_name);
    const std::string declared_class_name =
        declared_class != instance.fields.object_class_names.end()
            ? declared_class->second
            : std::string{};
    if (instance.fields.variant_variables.contains(*member_name) &&
        !set_takes(*value, member_offset)) {
        return false;
    }
    return assign_field_reference(instance, *member_name,
                                  field_iterator->second, declared_class_name,
                                  std::move(*value), member_offset);
}

// `(index [, index...]) = object` after `Set` and the name of an array.
bool Interpreter::parse_set_element(ArrayValue& array,
                                    const std::size_t identifier_offset,
                                    const bool in_variant, const bool as_new) {
    const bool record_elements =
        !array.elements.empty() &&
        std::holds_alternative<ObjectInstance>(array.elements.front());
    if (!array.is_object_element && !array.is_variant_element &&
        !record_elements) {
        if (in_variant && execute_) {
            return raise_runtime(13, vb_error_description(13),
                                 identifier_offset);
        }
        set_error("WFC0109", "Set requires an Object or Variant target",
                  identifier_offset);
        return false;
    }
    advance();  // consume '('
    const auto dimension_count = subscript_dimension_count(array);
    auto indices = parse_index_list(dimension_count);
    if (!indices.has_value()) {
        return false;
    }
    skip_horizontal_whitespace();
    if (!at_end() && current() == '(') {
        // `Set jag(1)(2) = expression`.
        if (!execute_) {
            Value nothing{Nothing{}};
            return set_through(nothing, identifier_offset);
        }
        const auto element_offset = array_flat_offset(array, *indices);
        if (!element_offset.has_value()) {
            return false;
        }
        if (as_new) {
            make_new_element(array, *element_offset);
        }
        return set_through(array.elements[*element_offset], identifier_offset);
    }
    if (!at_end() && current() == '.') {
        // `Set list(i).field = expression`: the member of the element.
        Value base{Nothing{}};
        if (execute_) {
            const auto element_offset = array_flat_offset(array, *indices);
            if (!element_offset.has_value()) {
                return raise_runtime(9, "Subscript out of range",
                                     identifier_offset);
            }
            if (as_new) {
                make_new_element(array, *element_offset);
            }
            base = array.elements[*element_offset];
        }
        advance();
        return parse_member_set_assignment(base, identifier_offset);
    }
    if (!consume('=')) {
        set_error("WFC0014", "expected assignment operator", offset_);
        return false;
    }
    skip_horizontal_whitespace();
    auto value = parse_expression();
    if (!value.has_value()) {
        return false;
    }
    if (!execute_) {
        return true;
    }
    const auto flat_offset = array_flat_offset(array, *indices);
    if (!flat_offset.has_value()) {
        return false;
    }
    if (array.is_variant_element && !in_variant &&
        !set_takes(*value, identifier_offset)) {
        return false;
    }
    return assign_object_reference(array.elements[*flat_offset],
                                   array.element_class_name, std::move(*value),
                                   identifier_offset);
}

bool Interpreter::parse_set_statement() {
    skip_horizontal_whitespace();
    const auto identifier_offset = offset_;
    char type_character{};
    auto identifier = parse_identifier(&type_character);
    if (!identifier.has_value()) {
        set_error("WFC0011", "expected variable name after Set",
                  identifier_offset);
        return false;
    }
    // `Set Me.Prop = expression`.
    if (type_character == '\0' && *identifier == "me") {
        skip_horizontal_whitespace();
        if (!at_end() && current() == '.') {
            auto base = me_value(identifier_offset);
            if (!base.has_value()) {
                return false;
            }
            advance();
            return parse_member_set_assignment(*base, identifier_offset);
        }
        set_error("WFC0011", "expected member name after '.'", offset_);
        return false;
    }
    auto variable = find_variable_raw(*identifier);
    {
        // `Set a.b = x` / `Set a(i) = x` use `a`'s object, so an auto-new
        // variable is created first; `Set a = x` replaces it untouched.
        std::size_t look = offset_;
        while (look < source_.size() &&
               (source_[look] == ' ' || source_[look] == '\t')) {
            ++look;
        }
        if (look < source_.size() &&
            (source_[look] == '.' || source_[look] == '(')) {
            variable = find_variable(*identifier);
        }
    }
    if (variable.value == nullptr && type_character == '\0' &&
        offset_ < source_.size() && current() == '(' &&
        names_function(*identifier) &&
        (paren_followed_by(offset_, '(') ||
         (paren_followed_by(offset_, '=') &&
          gives_indexed(*identifier, /*is_set=*/true)))) {
        // `Set Made(1)(0) = x`, `Set Made(1) = x`: an element of the array a
        // function returns.
        offset_ = identifier_offset;
        auto made = parse_primary_base();
        return made.has_value() &&
               set_in_copy(std::move(*made), identifier_offset);
    }
    if (variable.value == nullptr && type_character == '\0' &&
        starts_function_member_chain(*identifier)) {
        // `Set Made.Prop = x` / `Set Made(1).Prop = x`: a member of the
        // object a function returns.
        auto base = function_member_base(identifier_offset);
        if (!base.has_value()) {
            return false;
        }
        advance();
        return parse_member_set_assignment(*base, identifier_offset);
    }
    if (variable.value == nullptr) {
        // An unqualified `Set Prop = expr` for a sibling Property Set
        // of the class currently executing -- the Set counterpart of
        // parse_assignment's unqualified Property Let write (REQ-0205).
        if (type_character == '\0' && !means_module(*identifier)) {
            if (auto* const instance = current_instance()) {
                if (const auto* const class_def = current_class_def()) {
                    const auto setter_iterator =
                        class_def->property_set.find(*identifier);
                    if (setter_iterator != class_def->property_set.end()) {
                        return invoke_property_let_or_set(
                            *instance, *class_def, setter_iterator->second,
                            *identifier, identifier_offset);
                    }
                }
            }
        }
        if (type_character == '\0') {
            if (const auto implicit = native_implicit_member(*identifier)) {
                // `Set Font = f`: of the form the code belongs to.
                offset_ = identifier_offset;
                return parse_member_set_assignment(*implicit,
                                                   identifier_offset);
            }
            const auto setter = procedures_.find("wfcset_" + *identifier);
            if (setter != procedures_.end()) {
                std::vector<CallArgument> arguments;
                skip_horizontal_whitespace();
                if (!at_end() && current() == '(') {
                    auto parsed = parse_call_argument_list();
                    if (!parsed.has_value()) {
                        return false;
                    }
                    arguments = std::move(*parsed);
                }
                skip_horizontal_whitespace();
                if (!consume('=')) {
                    set_error("WFC0014", "expected assignment operator",
                              offset_);
                    return false;
                }
                skip_horizontal_whitespace();
                auto value = parse_expression();
                if (!value.has_value()) {
                    return false;
                }
                push_assigned_value(setter->second, arguments,
                                    std::move(*value));
                return invoke_definition(
                           setter->second, *identifier, std::move(arguments),
                           identifier_offset, main_source_, nullptr)
                    .has_value();
            }
        }
        set_error("WFC0015", "undeclared variable", identifier_offset);
        return false;
    }

    const auto after_identifier_offset = offset_;
    skip_horizontal_whitespace();
    const bool is_variant =
        variable.scope->variant_variables.contains(*identifier);
    if (type_character == '\0' && !at_end() && current() == '(' &&
        (is_variant ||
         std::holds_alternative<ObjectInstance>(*variable.value) ||
         std::holds_alternative<Nothing>(*variable.value))) {
        return set_through(*variable.value, identifier_offset);
    }
    if (type_character == '\0' && !at_end() && current() == '.' &&
        (std::holds_alternative<Nothing>(*variable.value) ||
         std::holds_alternative<ObjectInstance>(*variable.value))) {
        const auto base = *variable.value;
        std::string declared_interface;
        if (const auto declared =
                variable.scope->object_class_names.find(*identifier);
            declared != variable.scope->object_class_names.end()) {
            declared_interface = declared->second;
        }
        advance();
        return parse_member_set_assignment(base, identifier_offset,
                                           declared_interface);
    }
    // `Set arrayName(index [, index...]) = expression`, the Object-
    // element-array (REQ-0212) counterpart of a plain Object variable's
    // `Set name = expression`.
    if (type_character == '\0' && !at_end() && current() == '(' &&
        std::holds_alternative<ArrayValue>(*variable.value)) {
        return parse_set_element(
            std::get<ArrayValue>(*variable.value), identifier_offset,
            /*in_variant=*/false,
            variable.scope->auto_new_variables.contains(*identifier));
    }
    offset_ = after_identifier_offset;

    if (!type_character_matches(*variable.value, type_character,
                                identifier_offset)) {
        return false;
    }
    if (variable.scope->constants.contains(*identifier)) {
        set_error("WFC0062", "cannot assign to constant", identifier_offset);
        return false;
    }
    if (!at_end() && current() == '.') {
        if (!execute_) {
            skip_to_statement_end();
            return true;
        }
        set_error("WFC0136", "member access requires an object reference",
                  identifier_offset);
        return false;
    }
    if (!variable.scope->object_variables.contains(*identifier) &&
        !variable.scope->variant_variables.contains(*identifier)) {
        set_error("WFC0109", "Set requires an Object or Variant target",
                  identifier_offset);
        return false;
    }

    skip_horizontal_whitespace();
    if (!consume('=')) {
        set_error("WFC0014", "expected assignment operator", offset_);
        return false;
    }
    skip_horizontal_whitespace();
    auto value = parse_expression();
    if (!value.has_value()) {
        return false;
    }
    if (variable.scope->variant_variables.contains(*identifier) &&
        !set_takes(*value, identifier_offset)) {
        return false;
    }
    if (execute_ && stands_for_array(variable.value)) {
        return raise_runtime(13, vb_error_description(13), identifier_offset);
    }
    const auto declared_class =
        variable.scope->object_class_names.find(*identifier);
    const std::string declared_class_name =
        declared_class != variable.scope->object_class_names.end()
            ? declared_class->second
            : std::string{};
    InstanceData* const owner = current_instance();
    if (owner != nullptr && &owner->fields == variable.scope) {
        return assign_field_reference(*owner, *identifier, *variable.value,
                                      declared_class_name, std::move(*value),
                                      identifier_offset);
    }
    return assign_object_reference(*variable.value, declared_class_name,
                                   std::move(*value), identifier_offset);
}

bool Interpreter::assign_field_reference(InstanceData& owner,
                                         const std::string& field_name,
                                         Value& slot,
                                         const std::string& declared_class_name,
                                         Value source,
                                         const std::size_t offset) {
    bool with_events = false;
    if (const auto class_iterator = class_definitions_.find(owner.class_name);
        class_iterator != class_definitions_.end()) {
        const auto field_def = class_iterator->second.fields.find(field_name);
        with_events = field_def != class_iterator->second.fields.end() &&
                      field_def->second.with_events;
    }
    if (!with_events || !execute_) {
        return assign_object_reference(slot, declared_class_name,
                                       std::move(source), offset);
    }
    unwrap_user_control(source, declared_class_name);
    if ((!std::holds_alternative<Nothing>(source) &&
         !std::holds_alternative<ObjectInstance>(source)) ||
        !object_fits(source, declared_class_name)) {
        // The error; the variable still hears the object it holds.
        return assign_object_reference(slot, declared_class_name,
                                       std::move(source), offset);
    }
    if (!com_to_class(source, declared_class_name, offset)) {
        return false;
    }
    const auto unsubscribe = [&]() {
        if (const auto* old_instance = std::get_if<ObjectInstance>(&slot)) {
            auto& sinks = old_instance->data->event_sinks;
            std::erase_if(sinks, [&](const auto& entry) {
                return entry.second == field_name &&
                       entry.first.lock().get() == &owner;
            });
        }
    };
    unsubscribe();
    const std::shared_ptr<InstanceData> new_data =
        std::holds_alternative<ObjectInstance>(source)
            ? std::get<ObjectInstance>(source).data
            : nullptr;
    if (!assign_object_reference(slot, declared_class_name, std::move(source),
                                 offset)) {
        return false;
    }
    if (new_data != nullptr) {
        new_data->event_sinks.emplace_back(owner.weak_from_this(), field_name);
        if (new_data->com != nullptr) {
            static_cast<void>(com_connect_events(*new_data));
        }
    }
    return true;
}

bool Interpreter::parse_member_assignment(
    const Value base, const std::size_t base_offset,
    const std::string& via_interface_class, const std::string& forced_member) {
    skip_horizontal_whitespace();
    const auto member_offset = forced_member.empty() ? offset_ : base_offset;
    char type_character{};
    auto member_name = forced_member.empty()
                           ? parse_identifier(&type_character)
                           : std::optional<std::string>{forced_member};
    if (!member_name.has_value() || type_character != '\0') {
        set_error("WFC0011", "expected member name after '.'", member_offset);
        return false;
    }
    if (std::holds_alternative<Nothing>(base)) {
        if (!execute_) {
            // Dry-run parsing of a not-taken branch (REQ-0229): as
            // parse_member_access_after_dot's identical case explains,
            // there is no class to resolve `.member` against at all
            // when `base` is genuinely `Nothing`. Still parses through
            // the `= expression` that must follow, so the source text
            // and the RHS's own shape are validated, but assigns
            // nothing (there is nowhere to assign it to).
            skip_horizontal_whitespace();
            // Skip a longer chain (`o.Child.Prop(1).Name = x`) down to its last
            // member.
            while (!at_end() &&
                   (current() == '.' ||
                    (current() == '(' && !paren_opens_argument(offset_)))) {
                if (consume('.')) {
                    skip_horizontal_whitespace();
                    char chain_type_character{};
                    if (!parse_identifier(&chain_type_character).has_value()) {
                        set_error("WFC0011", "expected member name after '.'",
                                  offset_);
                        return false;
                    }
                } else {
                    advance();
                    if (!parse_index_list(kAnyDimensionCount).has_value()) {
                        return false;
                    }
                }
                skip_horizontal_whitespace();
            }
            if (!consume('=')) {
                if (at_statement_end() || current() != '=') {
                    // A call statement `obj.Method args`: parse (and ignore)
                    // the arguments, some of which may be left out.
                    skip_horizontal_whitespace();
                    if (!at_statement_end()) {
                        bare_call_arguments_ = true;
                        const bool parsed =
                            parse_call_argument_list().has_value();
                        bare_call_arguments_ = false;
                        return parsed;
                    }
                    return true;
                }
                set_error("WFC0014", "expected assignment operator", offset_);
                return false;
            }
            skip_horizontal_whitespace();
            return parse_expression().has_value();
        }
        set_error("WFC0106", "Invalid use of Nothing", base_offset);
        return false;
    }
    InstanceData& instance = *std::get<ObjectInstance>(base).data;
    if (instance.com != nullptr) {
        return com_member_statement(base, *member_name, member_offset);
    }
    if (instance.native != nullptr && native_owns(instance, *member_name)) {
        return native_member_statement(base, *member_name, member_offset);
    }
    const auto class_iterator = class_definitions_.find(instance.class_name);
    const ClassDef& class_def = class_iterator->second;
    if (!execute_ &&
        !has_member(instance, class_def, *member_name, via_interface_class)) {
        // A branch that does not run: the variable may hold another object
        // when it does.
        offset_ = member_offset;
        return parse_member_assignment(Value{Nothing{}}, base_offset,
                                       via_interface_class);
    }

    // An object is never assigned without Set: the statement uses the field.
    make_new_field(instance, *member_name);

    // `obj.Field.Method args` / `obj.Field.Prop = x`: a field that holds an
    // object, then a member of that object.
    if (const auto field = instance.fields.variables.find(*member_name);
        field != instance.fields.variables.end() &&
        std::holds_alternative<ObjectInstance>(field->second)) {
        const auto after_field = offset_;
        skip_horizontal_whitespace();
        if (!at_end() && current() == '.') {
            const std::string temp_name =
                "wfcchain" + std::to_string(chain_counter_++);
            current_scope().variables.insert_or_assign(temp_name,
                                                       field->second);
            const bool chained_ok =
                parse_assignment_or_array_element(temp_name, '\0');
            current_scope().variables.erase(temp_name);
            return chained_ok;
        }
        offset_ = after_field;
    }

    // `obj.Prop(args).member = x` / `obj.Prop.member = x`: read the property or
    // method first, then write the member of the object it returns. In
    // `obj.Prop(args)(0) = x` a Property Let is not meant either.
    const auto blanks_end = source_.find_first_not_of(" \t", offset_);
    const bool second_list = blanks_end != std::string_view::npos &&
                             source_[blanks_end] == '(' &&
                             paren_followed_by(blanks_end, '(');
    if (!instance.fields.variables.contains(*member_name) &&
        (second_list || !class_def.property_let.contains(*member_name)) &&
        (class_def.property_get.contains(*member_name) ||
         class_def.methods.contains(*member_name))) {
        const auto after_member = offset_;
        skip_horizontal_whitespace();
        if (!at_end() && (current() == '.' ||
                          (current() == '(' &&
                           (second_list || paren_followed_by(offset_, '.'))))) {
            offset_ = member_offset;
            auto chained = parse_member_access_after_dot(
                base, base_offset, /*require_function=*/true,
                via_interface_class);
            if (!chained.has_value()) {
                return false;
            }
            skip_horizontal_whitespace();
            if (!at_end() && (current() == '.' || current() == '(')) {
                return assign_through(std::move(*chained), member_offset);
            }
            set_error("WFC0014", "expected assignment operator", offset_);
            return false;
        }
        offset_ = after_member;
    }

    if (MemberShape shape; is_late_member(instance, class_def, *member_name,
                                          via_interface_class, shape) &&
                           assignment_follows()) {
        // The object itself checks the assignment. A variable of the class is
        // written below, unless the value goes to the object that it holds.
        bool to_member = shape.field == MemberShape::Field::none;
        if (shape.field == MemberShape::Field::object) {
            const auto declared =
                instance.fields.object_class_names.find(*member_name);
            to_member = declared == instance.fields.object_class_names.end() ||
                        !is_udt_class(declared->second);
        }
        if (to_member) {
            return parse_late_assignment(base, *member_name, kCallLet,
                                         member_offset);
        }
    }

    // REQ-0233: through an interface-typed reference the implementing
    // class's `Interface_Member` accessor is the target.
    if (!via_interface_class.empty()) {
        const std::string prefixed = via_interface_class + "_" + *member_name;
        const bool implements_interface =
            std::find(class_def.implements.begin(), class_def.implements.end(),
                      via_interface_class) != class_def.implements.end();
        if (implements_interface && class_def.property_let.contains(prefixed)) {
            return invoke_property_let_or_set(
                instance, class_def, class_def.property_let.at(prefixed),
                prefixed, member_offset);
        }
    }
    const auto letter_iterator = class_def.property_let.find(*member_name);
    if (letter_iterator != class_def.property_let.end()) {
        if (!member_accessible(class_def, letter_iterator->second.is_private)) {
            set_error("WFC0142", "member is not accessible outside its class",
                      member_offset);
            return false;
        }
        return invoke_property_let_or_set(instance, class_def,
                                          letter_iterator->second, *member_name,
                                          member_offset);
    }

    const auto field_iterator = instance.fields.variables.find(*member_name);
    if (field_iterator == instance.fields.variables.end()) {
        set_error("WFC0135", "unknown member", member_offset);
        return false;
    }
    const auto field_def_iterator = class_def.fields.find(*member_name);
    if (field_def_iterator != class_def.fields.end() &&
        !member_accessible(class_def, field_def_iterator->second.is_private)) {
        set_error("WFC0142", "member is not accessible outside its class",
                  member_offset);
        return false;
    }
    if (std::holds_alternative<ArrayValue>(field_iterator->second)) {
        skip_horizontal_whitespace();
        if (!at_end() && current() == '(') {
            return parse_array_element_assignment_on(
                field_iterator->second, member_offset,
                instance.fields.auto_new_variables.contains(*member_name));
        }
    }
    {
        // Chained write (`o.i.tag = 9`): the field holds the object the
        // next `.member` is written on, so recurse with it as the base.
        const auto chain_offset = offset_;
        skip_horizontal_whitespace();
        if (!at_end() && current() == '.') {
            const Value& next_base = field_iterator->second;
            if (!std::holds_alternative<ObjectInstance>(next_base) &&
                !std::holds_alternative<Nothing>(next_base)) {
                set_error("WFC0136",
                          "member access requires an object reference",
                          member_offset);
                return false;
            }
            ++offset_;
            return parse_member_assignment(next_base, member_offset);
        }
        offset_ = chain_offset;
    }
    if (instance.fields.object_variables.contains(*member_name)) {
        const auto declared =
            instance.fields.object_class_names.find(*member_name);
        if (declared != instance.fields.object_class_names.end() &&
            is_udt_class(declared->second)) {
            skip_horizontal_whitespace();
            if (!consume('=')) {
                set_error("WFC0014", "expected assignment operator", offset_);
                return false;
            }
            skip_horizontal_whitespace();
            auto source = parse_expression();
            if (!source.has_value()) {
                return false;
            }
            return assign_udt(field_iterator->second, *source, member_offset);
        }
        // `Form2.Text1 = "x"`: the default property of a control.
        if (const auto* held =
                std::get_if<ObjectInstance>(&field_iterator->second);
            held != nullptr && held->data != nullptr &&
            held->data->native != nullptr &&
            held->data->class_name == "wfcnative") {
            return native_member_statement(field_iterator->second, "_default",
                                           member_offset);
        }
        const auto held_class =
            declared != instance.fields.object_class_names.end()
                ? class_definitions_.find(declared->second)
                : class_definitions_.end();
        skip_horizontal_whitespace();
        if (held_class != class_definitions_.end() &&
            !held_class->second.default_member.empty() && consume('=')) {
            // `obj.Field = value`: the default member of what the field holds.
            skip_horizontal_whitespace();
            auto value = parse_expression();
            if (!value.has_value() || !execute_) {
                return value.has_value();
            }
            if (!let_value(*value, member_offset)) {
                return false;
            }
            const Value object = field_iterator->second;
            return late_default_member(object, kCallLet, {}, &*value, true,
                                       member_offset)
                .has_value();
        }
        set_error("WFC0108", "object assignment requires Set", member_offset);
        return false;
    }
    skip_horizontal_whitespace();
    if (!consume('=')) {
        set_error("WFC0014", "expected assignment operator", offset_);
        return false;
    }
    skip_horizontal_whitespace();
    auto value = parse_expression();
    if (!value.has_value()) {
        return false;
    }
    if (instance.fields.variant_variables.contains(*member_name)) {
        if (execute_) {
            if (!let_value(*value, member_offset)) {
                return false;
            }
            if (!terminate_if_last_reference(field_iterator->second)) {
                return false;
            }
            field_iterator->second = copy_if_udt(std::move(*value));
        }
        return true;
    }
    if (!execute_ &&
        std::holds_alternative<ArrayValue>(field_iterator->second)) {
        return true;
    }
    if (!coerce_numeric_value(*value, field_iterator->second.index(),
                              member_offset)) {
        return false;
    }
    if (field_iterator->second.index() != value->index()) {
        set_error("WFC0016", "assignment type mismatch", member_offset);
        return false;
    }
    if (execute_) {
        if (const auto fixed =
                instance.fields.fixed_string_lengths.find(*member_name);
            fixed != instance.fields.fixed_string_lengths.end()) {
            if (auto* text = std::get_if<std::string>(&*value)) {
                fit_to_units(*text, fixed->second);
            }
        }
        field_iterator->second = std::move(*value);
    }
    return true;
}

bool Interpreter::parse_assignment_or_array_element(std::string identifier,
                                                    const char type_character) {
    if ((type_character == '\0' || type_character == '$') &&
        (identifier == "date" || identifier == "time") &&
        find_variable(identifier).value == nullptr) {
        // The `Date = x` and `Time = x` statements set the system clock.
        const auto saved_offset = offset_;
        skip_horizontal_whitespace();
        if (!at_end() && current() == '=') {
            advance();
            skip_horizontal_whitespace();
            const auto value_offset = offset_;
            const auto value = parse_expression();
            if (!value.has_value()) {
                return false;
            }
            return !execute_ ||
                   set_system_clock(identifier == "date", *value, value_offset);
        }
        offset_ = saved_offset;
    }
    if (type_character == '\0' && identifier == "me") {
        const auto identifier_offset = offset_ - identifier.size();
        const auto saved_offset = offset_;
        skip_horizontal_whitespace();
        if (!at_end() && current() == '.') {
            auto base = me_value(identifier_offset);
            if (!base.has_value()) {
                return false;
            }
            advance();
            if (const auto* const me_instance =
                    std::get_if<ObjectInstance>(&*base)) {
                // `Me.Method args` with no `Call`.
                const auto& me_class =
                    class_definitions_.at(me_instance->data->class_name);
                const auto peek_offset = offset_;
                char peek_type_character{};
                auto peek_member_name = parse_identifier(&peek_type_character);
                skip_horizontal_whitespace();
                const bool bare_statement_end = at_statement_end();
                const bool arguments_follow =
                    !bare_statement_end && current() != '=' &&
                    (current() != '(' || paren_opens_argument(offset_)) &&
                    (current() != '.' || at_with_argument());
                const bool is_method =
                    peek_member_name.has_value() &&
                    peek_type_character == '\0' &&
                    me_class.methods.contains(*peek_member_name);
                offset_ = peek_offset;
                if ((bare_statement_end || arguments_follow) && is_method) {
                    bare_call_arguments_ = arguments_follow;
                    const auto result = parse_member_access_after_dot(
                        *base, identifier_offset, /*require_function=*/false);
                    return result.has_value();
                }
            }
            return parse_member_assignment(*base, identifier_offset);
        }
        offset_ = saved_offset;
    }
    if (type_character == '\0') {
        const auto variable = find_variable(identifier);
        if (variable.value != nullptr &&
            std::holds_alternative<ArrayValue>(*variable.value)) {
            const auto saved_offset = offset_;
            skip_horizontal_whitespace();
            if (!at_end() && current() == '(') {
                const auto identifier_offset = saved_offset - identifier.size();
                return parse_array_element_assignment(identifier,
                                                      identifier_offset);
            }
            offset_ = saved_offset;
        }
        if (variable.value != nullptr &&
            (std::holds_alternative<ObjectInstance>(*variable.value) ||
             (!execute_ && std::holds_alternative<Nothing>(*variable.value)))) {
            // `obj(args).member ...` (for example `items(1).Name = x` on a
            // Collection): run the default-member call, then treat its object
            // as the statement's base.
            {
                const auto call_offset = offset_;
                skip_horizontal_whitespace();
                if (!at_end() && current() == '(' &&
                    (paren_followed_by(offset_, '.') ||
                     paren_followed_by(offset_, '('))) {
                    // `obj(a)(b) = x`: the second list applies to the object
                    // or array the first one gave.
                    std::optional<Value> chained;
                    if (!identifier.starts_with("wfcchain")) {
                        offset_ = call_offset - identifier.size();
                        chained = parse_primary_base();
                    } else if (const auto* const holder =
                                   std::get_if<ObjectInstance>(
                                       variable.value)) {
                        // The name of an earlier part of the statement is not
                        // in the source.
                        const ObjectInstance held = *holder;
                        chained = call_default_member(held, call_offset);
                    } else if (parse_call_argument_list().has_value()) {
                        chained = Value{Nothing{}};
                    }
                    if (!chained.has_value()) {
                        return false;
                    }
                    skip_horizontal_whitespace();
                    if (at_end() || (current() != '.' && current() != '(')) {
                        set_error("WFC0004", "unexpected trailing input",
                                  offset_);
                        return false;
                    }
                    return assign_through(std::move(*chained), call_offset);
                }
                offset_ = call_offset;
            }
        }
        if (variable.value != nullptr &&
            std::holds_alternative<ObjectInstance>(*variable.value)) {
            // `obj!key = value` (COM default-member write).
            const auto bang_start = offset_;
            skip_horizontal_whitespace();
            if (const auto key = take_bang_key()) {
                auto& bang_instance =
                    *std::get<ObjectInstance>(*variable.value).data;
                if (bang_instance.com != nullptr) {
                    return com_member_statement(*variable.value, std::string{},
                                                bang_start, key);
                }
                // `obj!key = value` on a class: its default Property Let
                // with the name as the key.
                const auto bang_class =
                    class_definitions_.find(bang_instance.class_name);
                if (bang_class != class_definitions_.end() &&
                    !bang_class->second.default_member.empty()) {
                    const auto& class_def = bang_class->second;
                    const auto letter =
                        class_def.property_let.find(class_def.default_member);
                    skip_horizontal_whitespace();
                    if (letter != class_def.property_let.end() &&
                        consume('=')) {
                        skip_horizontal_whitespace();
                        auto value = parse_expression();
                        if (!value.has_value()) {
                            return false;
                        }
                        if (!execute_) {
                            return true;
                        }
                        if (!resolve_default_value(*value, bang_start)) {
                            return false;
                        }
                        std::vector<CallArgument> arguments;
                        arguments.push_back(
                            CallArgument{Value{*key}, nullptr, false, {}});
                        arguments.push_back(
                            CallArgument{std::move(*value), nullptr});
                        return invoke_definition(
                                   letter->second, class_def.default_member,
                                   std::move(arguments), bang_start,
                                   class_def.source, &bang_instance)
                            .has_value();
                    }
                }
                set_error("WFC0135", "unknown member", bang_start);
                return false;
            }
            offset_ = bang_start;
        }
        if (variable.value != nullptr &&
            std::holds_alternative<ObjectInstance>(*variable.value)) {
            // `obj(args) = value` through the class's default member
            // (a Property Let).
            const auto saved_offset = offset_;
            skip_horizontal_whitespace();
            if (!at_end() && current() == '(') {
                auto& instance_data =
                    *std::get<ObjectInstance>(*variable.value).data;
                if (instance_data.com != nullptr) {
                    return com_member_statement(*variable.value, std::string{},
                                                saved_offset);
                }
                if (instance_data.native != nullptr &&
                    instance_data.class_name == "wfcnative") {
                    return native_member_statement(*variable.value, "_default",
                                                   saved_offset);
                }
                const auto class_iterator =
                    class_definitions_.find(instance_data.class_name);
                if (class_iterator != class_definitions_.end() &&
                    !class_iterator->second.default_member.empty()) {
                    const auto& class_def = class_iterator->second;
                    const auto letter =
                        class_def.property_let.find(class_def.default_member);
                    if (letter != class_def.property_let.end()) {
                        return invoke_property_let_or_set(
                            instance_data, class_def, letter->second,
                            class_def.default_member, saved_offset);
                    }
                }
            }
            offset_ = saved_offset;
        }
        if (variable.value != nullptr && execute_ &&
            (variable.scope->variant_variables.contains(identifier) ||
             identifier.starts_with("wfcchain"))) {
            // `v(0) = x` of a Variant that holds no array, or an object
            // without a default Property Let.
            const auto look = source_.find_first_not_of(" \t", offset_);
            if (look != std::string_view::npos && source_[look] == '(') {
                const Integer number =
                    std::holds_alternative<Nothing>(*variable.value) ? 91
                    : std::holds_alternative<ObjectInstance>(*variable.value)
                        ? 438
                        : 13;
                return raise_runtime(number, vb_error_description(number),
                                     offset_);
            }
        }
        if (variable.value != nullptr &&
            (std::holds_alternative<Nothing>(*variable.value) ||
             std::holds_alternative<ObjectInstance>(*variable.value))) {
            const auto saved_offset = offset_;
            skip_horizontal_whitespace();
            if (!at_end() && current() == '.') {
                const auto identifier_offset = saved_offset - identifier.size();
                const auto base = *variable.value;
                advance();
                // `obj.Method` with no `Call` and no parentheses (zero
                // arguments; REQ-0217): checked only when nothing else
                // follows the bare member name on this statement (no
                // `=`, no `(`), so it never competes with `obj.Prop =
                // expr` or `obj.Method(args) = ...` (an indexed
                // Property Let/Set), both still handled by
                // parse_member_assignment below.
                if (const auto* const instance_base =
                        std::get_if<ObjectInstance>(&base)) {
                    // REQ-0233: `obj`'s own declared class, so a
                    // bare `obj.Method` reaching an interface member
                    // is recognized here the same way `obj.Method`
                    // through `parse_primary`'s expression path
                    // already is -- checked against the
                    // interface-prefixed name below, not just the
                    // bare one.
                    std::string declared_interface_class;
                    const auto declared_class =
                        variable.scope->object_class_names.find(identifier);
                    if (declared_class !=
                        variable.scope->object_class_names.end()) {
                        declared_interface_class = declared_class->second;
                    }
                    const auto& instance_class_def =
                        class_definitions_.at(instance_base->data->class_name);
                    bool implements_interface = false;
                    for (const auto& implemented :
                         instance_class_def.implements) {
                        if (implemented == declared_interface_class) {
                            implements_interface = true;
                            break;
                        }
                    }
                    const auto peek_offset = offset_;
                    char peek_type_character{};
                    const auto of_module = of_module_;
                    auto peek_member_name =
                        parse_identifier(&peek_type_character);
                    of_module_ = of_module;
                    skip_horizontal_whitespace();
                    const bool bare_statement_end = at_statement_end();
                    const bool arguments_follow =
                        !bare_statement_end && current() != '=' &&
                        (current() != '(' || paren_opens_argument(offset_)) &&
                        (current() != '.' || at_with_argument());
                    const bool is_method =
                        peek_member_name.has_value() &&
                        peek_type_character == '\0' &&
                        (instance_class_def.methods.contains(
                             *peek_member_name) ||
                         (implements_interface &&
                          instance_class_def.methods.contains(
                              declared_interface_class + "_" +
                              *peek_member_name)));
                    ParenGroup paren_group;
                    if (is_method && !at_end() && current() == '(') {
                        paren_group = scan_statement_paren_group(offset_);
                    }
                    offset_ = peek_offset;
                    if (paren_group.ends_statement && is_method) {
                        bare_call_arguments_ = !paren_group.is_list;
                        const auto result = parse_member_access_after_dot(
                            base, identifier_offset, /*require_function=*/false,
                            declared_interface_class);
                        bare_call_arguments_ = false;
                        return result.has_value();
                    }
                    if ((bare_statement_end || arguments_follow) && is_method) {
                        bare_call_arguments_ = arguments_follow;
                        const auto result = parse_member_access_after_dot(
                            base, identifier_offset, /*require_function=*/false,
                            declared_interface_class);
                        return result.has_value();
                    }
                }
                const auto declared_for_assignment =
                    variable.scope->object_class_names.find(identifier);
                return parse_member_assignment(
                    base, identifier_offset,
                    declared_for_assignment !=
                            variable.scope->object_class_names.end()
                        ? declared_for_assignment->second
                        : std::string{});
            }
            offset_ = saved_offset;
        }
    }
    return parse_assignment(std::move(identifier), type_character);
}

std::size_t Interpreter::array_expected_dimension_count(
    const ArrayValue& array) noexcept {
    if (!array.dimensions.empty()) {
        return array.dimensions.size();
    }
    if (!array.is_allocated && array.dynamic_dimension_count > 0U) {
        return array.dynamic_dimension_count;
    }
    return 1U;
}

std::optional<std::vector<std::pair<Integer, std::size_t>>>
Interpreter::parse_index_list(const std::size_t dimension_count) {
    std::vector<std::pair<Integer, std::size_t>> indices;
    while (true) {
        skip_horizontal_whitespace();
        const auto index_offset = offset_;
        auto index_value = parse_expression();
        if (!index_value.has_value()) {
            return std::nullopt;
        }
        if (execute_ && std::holds_alternative<Null>(*index_value)) {
            set_error("WFC0104", "Invalid use of Null", index_offset);
            return std::nullopt;
        }
        const auto index = coerce_long(*index_value, index_offset);
        if (!index.has_value()) {
            return std::nullopt;
        }
        indices.emplace_back(*index, index_offset);
        skip_horizontal_whitespace();
        if (!at_end() && current() == ',') {
            advance();
            continue;
        }
        break;
    }
    if (!consume(')')) {
        set_error("WFC0005", "expected closing parenthesis", offset_);
        return std::nullopt;
    }
    if (dimension_count != kAnyDimensionCount &&
        indices.size() != dimension_count) {
        set_error("WFC0115", "index count does not match array dimensions",
                  indices.front().second);
        return std::nullopt;
    }
    return indices;
}

std::optional<std::size_t> Interpreter::array_flat_offset(
    const ArrayValue& array,
    const std::vector<std::pair<Integer, std::size_t>>& indices) {
    if (array.dimensions.empty()) {
        const Integer upper_bound =
            array.lower_bound + static_cast<Integer>(array.elements.size()) - 1;
        if (indices[0].first < array.lower_bound ||
            indices[0].first > upper_bound) {
            set_error("WFC0111", "array subscript out of range",
                      indices[0].second);
            return std::nullopt;
        }
        return static_cast<std::size_t>(indices[0].first - array.lower_bound);
    }
    std::size_t flat_offset = 0;
    for (std::size_t dim = 0; dim < array.dimensions.size(); ++dim) {
        const auto& dimension_bound = array.dimensions[dim];
        const auto& index_entry = indices[dim];
        if (index_entry.first < dimension_bound.first ||
            index_entry.first > dimension_bound.second) {
            set_error("WFC0111", "array subscript out of range",
                      index_entry.second);
            return std::nullopt;
        }
        const auto dimension_size =
            static_cast<std::size_t>(dimension_bound.second -
                                     dimension_bound.first) +
            1U;
        flat_offset =
            flat_offset * dimension_size +
            static_cast<std::size_t>(index_entry.first - dimension_bound.first);
    }
    return flat_offset;
}

bool Interpreter::parse_array_element_assignment(
    const std::string& identifier, const std::size_t identifier_offset) {
    const auto variable = find_variable(identifier);
    return parse_array_element_assignment_on(
        *variable.value, identifier_offset,
        variable.scope->auto_new_variables.contains(identifier));
}

bool Interpreter::parse_array_element_assignment_on(
    Value& slot, const std::size_t identifier_offset, const bool as_new) {
    advance();  // consume '('
    auto& array = std::get<ArrayValue>(slot);
    const auto dimension_count = subscript_dimension_count(array);
    auto indices = parse_index_list(dimension_count);
    if (!indices.has_value()) {
        return false;
    }
    // `v(0).Name = x`: write a member of the object a Variant element holds.
    if (array.is_variant_element && !at_end() && current() == '.') {
        Value base{Nothing{}};
        if (execute_) {
            const auto flat_offset = array_flat_offset(array, *indices);
            if (!flat_offset.has_value()) {
                return false;
            }
            base = array.elements[*flat_offset];
            if (!std::holds_alternative<ObjectInstance>(base)) {
                set_error("WFC0136",
                          "member access requires an object reference",
                          identifier_offset);
                return false;
            }
        }
        advance();
        return parse_member_assignment(base, identifier_offset);
    }
    // `jag(1)(2) = x`: assign into an array held by a Variant element.
    if (array.is_variant_element && !at_end() && current() == '(') {
        if (!execute_) {
            while (!at_end() && current() == '(') {
                advance();
                if (!parse_index_list(kAnyDimensionCount).has_value()) {
                    return false;
                }
            }
            skip_horizontal_whitespace();
            if (!consume('=')) {
                set_error("WFC0014", "expected assignment operator", offset_);
                return false;
            }
            skip_horizontal_whitespace();
            return parse_expression().has_value();
        }
        const auto flat_offset = array_flat_offset(array, *indices);
        if (!flat_offset.has_value()) {
            return false;
        }
        Value& inner = array.elements[*flat_offset];
        if (!std::holds_alternative<ArrayValue>(inner)) {
            // `list(1)("key") = x`: the default member of the object.
            return assign_through(inner, identifier_offset);
        }
        return parse_array_element_assignment_on(inner, identifier_offset);
    }
    // An Object-element array (REQ-0212) matches a scalar Object
    // variable's own rule: a plain `=` is rejected outright, requiring
    // `Set arr(i) = ...` instead (see parse_member_set_assignment's
    // array-element branch).
    if (array.is_object_element) {
        skip_horizontal_whitespace();
        const bool member_write = !at_end() && current() == '.';
        const bool udt_write =
            !member_write && is_udt_class(array.element_class_name);
        const auto element_class =
            class_definitions_.find(array.element_class_name);
        const bool has_default =
            array.element_class_name.empty() ||
            (element_class != class_definitions_.end() &&
             !element_class->second.default_member.empty());
        if (!member_write && !udt_write && has_default && consume('=')) {
            // The default member of the object is set.
            skip_horizontal_whitespace();
            if (!execute_) {
                return parse_expression().has_value();
            }
            const auto flat_offset = array_flat_offset(array, *indices);
            if (!flat_offset.has_value()) {
                return false;
            }
            auto value = parse_expression();
            if (!value.has_value() || !let_value(*value, identifier_offset)) {
                return false;
            }
            if (as_new) {
                make_new_element(array, *flat_offset);
            }
            const Value object = array.elements[*flat_offset];
            return late_default_member(object, kCallLet, {}, &*value, true,
                                       identifier_offset)
                .has_value();
        }
        if (!member_write && !udt_write) {
            set_error("WFC0108", "object assignment requires Set",
                      identifier_offset);
            return false;
        }
        Value* element = nullptr;
        if (execute_) {
            const auto flat_offset = array_flat_offset(array, *indices);
            if (!flat_offset.has_value()) {
                return false;
            }
            if (as_new) {
                make_new_element(array, *flat_offset);
            }
            element = &array.elements[*flat_offset];
        }
        Value placeholder{Nothing{}};
        if (member_write) {
            advance();
            if (element != nullptr) {
                if (const auto* const instance_base =
                        std::get_if<ObjectInstance>(element)) {
                    // `arr(i).Method args` with no `Call`: reaches
                    // the method directly, or through the array's
                    // declared interface (REQ-0233).
                    const auto& instance_class_def =
                        class_definitions_.at(instance_base->data->class_name);
                    const std::string& interface_name =
                        array.element_class_name;
                    bool implements_interface = false;
                    for (const auto& implemented :
                         instance_class_def.implements) {
                        if (implemented == interface_name) {
                            implements_interface = true;
                        }
                    }
                    const auto peek_offset = offset_;
                    char peek_type_character{};
                    const auto of_module = of_module_;
                    auto peek_member_name =
                        parse_identifier(&peek_type_character);
                    of_module_ = of_module;
                    skip_horizontal_whitespace();
                    const bool bare_statement_end = at_statement_end();
                    const bool arguments_follow =
                        !bare_statement_end && current() != '=' &&
                        (current() != '(' || paren_opens_argument(offset_)) &&
                        (current() != '.' || at_with_argument());
                    const bool is_method =
                        peek_member_name.has_value() &&
                        peek_type_character == '\0' &&
                        (instance_class_def.methods.contains(
                             *peek_member_name) ||
                         (implements_interface &&
                          instance_class_def.methods.contains(
                              interface_name + "_" + *peek_member_name)));
                    offset_ = peek_offset;
                    if ((bare_statement_end || arguments_follow) && is_method) {
                        bare_call_arguments_ = arguments_follow;
                        const auto base = *element;
                        const auto result = parse_member_access_after_dot(
                            base, identifier_offset, /*require_function=*/false,
                            interface_name);
                        return result.has_value();
                    }
                }
            }
            return parse_member_assignment(
                element != nullptr ? *element : placeholder, identifier_offset);
        }
        if (!consume('=')) {
            set_error("WFC0014", "expected assignment operator", offset_);
            return false;
        }
        skip_horizontal_whitespace();
        auto source = parse_expression();
        if (!source.has_value()) {
            return false;
        }
        return assign_udt(element != nullptr ? *element : placeholder, *source,
                          identifier_offset);
    }

    skip_horizontal_whitespace();
    if (!consume('=')) {
        set_error("WFC0014", "expected assignment operator", offset_);
        return false;
    }
    skip_horizontal_whitespace();
    auto value = parse_expression();
    if (!value.has_value()) {
        return false;
    }

    // A Variant-element array (REQ-0212) retypes freely per element,
    // the same as a scalar Variant variable -- no fixed-type
    // enforcement.
    if (!array.is_variant_element) {
        const auto element_type_index = array.element_type_index;
        if (!coerce_numeric_value(*value, element_type_index,
                                  identifier_offset)) {
            return false;
        }
        if (element_type_index != value->index()) {
            set_error("WFC0016", "assignment type mismatch", identifier_offset);
            return false;
        }
    }
    if (!execute_) {
        return true;
    }
    if (array.is_variant_element && !let_value(*value, identifier_offset)) {
        return false;
    }
    const auto flat_offset = array_flat_offset(array, *indices);
    if (!flat_offset.has_value()) {
        return false;
    }
    if (array.element_fixed_length != 0U) {
        if (auto* text = std::get_if<std::string>(&*value)) {
            fit_to_units(*text, array.element_fixed_length);
        }
    }
    array.elements[*flat_offset] = copy_if_udt(std::move(*value));
    return true;
}

}  // namespace wfc::detail
