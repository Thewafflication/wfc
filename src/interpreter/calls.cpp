// Interpreter: Procedure calls, arguments, class instances, and member access.
// Internal to the WFC evaluator; not part of the public API.
// Split out of src/evaluator.cpp; see src/interpreter/README.md.

#include "forms.hpp"
#include "interpreter.hpp"
#include "member_call.hpp"
#include "pictures.hpp"

namespace wfc::detail {

namespace {

[[nodiscard]] bool is_object_value(const Value& value) {
    return std::holds_alternative<ObjectInstance>(value) ||
           std::holds_alternative<Nothing>(value);
}

// What the variable that an argument is takes back from the call.
void mark_target_type(CallArgument& argument, const bool any_type) {
    const Value& held = *argument.byref_target;
    argument.declared_target =
        !any_type && (std::holds_alternative<ObjectInstance>(held) ||
                      std::holds_alternative<Nothing>(held) ||
                      std::holds_alternative<ArrayValue>(held));
    argument.typed_target = !any_type && !argument.declared_target;
}

// A fixed-length String keeps its length.
void fit_target(const CallArgument& argument, Value& left) {
    if (auto* const text = std::get_if<std::string>(&left);
        text != nullptr && argument.fixed_length != 0U) {
        fit_to_units(*text, argument.fixed_length);
    }
}

}  // namespace

bool Interpreter::parse_raise_event_statement(
    const std::size_t statement_offset) {
    skip_horizontal_whitespace();
    const auto name_offset = offset_;
    char type_character{};
    const auto event_name = parse_identifier(&type_character);
    if (!event_name.has_value() || type_character != '\0') {
        set_error("WFC0011", "expected event name", name_offset);
        return false;
    }
    InstanceData* const source = current_instance();
    const ClassDef* const source_class = current_class_def();
    if (source == nullptr || source_class == nullptr ||
        !source_class->events.contains(*event_name)) {
        set_error("WFC0015", "event is not declared in this class",
                  statement_offset);
        return false;
    }
    std::vector<CallArgument> arguments;
    skip_horizontal_whitespace();
    if (!at_end() && current() == '(') {
        auto parsed = parse_call_argument_list();
        if (!parsed.has_value()) {
            return false;
        }
        arguments = std::move(*parsed);
    }
    if (!execute_) {
        return true;
    }
    return dispatch_event_to_sinks(*source, *event_name, arguments,
                                   statement_offset);
}

bool Interpreter::dispatch_event_to_sinks(
    InstanceData& source, const std::string& event_name,
    const std::vector<CallArgument>& arguments, const std::size_t offset) {
    if (source.external_sink) {
        source.external_sink(event_name, arguments);
    }
    if (!raise_user_control_event(*this, source, event_name, arguments,
                                  offset)) {
        return false;
    }
    const auto sinks = source.event_sinks;  // handlers may resubscribe
    for (const auto& [weak_sink, field_name] : sinks) {
        const auto sink = weak_sink.lock();
        if (sink == nullptr) {
            continue;
        }
        const auto sink_class = class_definitions_.find(sink->class_name);
        if (sink_class == class_definitions_.end()) {
            continue;
        }
        const std::string handler = field_name + "_" + event_name;
        const auto method = sink_class->second.methods.find(handler);
        if (method == sink_class->second.methods.end()) {
            continue;
        }
        // The statement around an event can run for long (DoEvents, a modal
        // form): it does not hold what the handlers used.
        const auto held = held_objects_.size();
        if (!invoke_definition(method->second, handler, arguments, offset,
                               sink_class->second.source, sink.get())
                 .has_value() ||
            !release_held_objects(held)) {
            return false;
        }
    }
    return true;
}

void Interpreter::deliver_com_event(InstanceData& source,
                                    const std::string& event_name,
                                    const std::vector<std::string>& names,
                                    std::vector<CallArgument>& arguments) {
    if (!raise_hosted_ocx_event(*this, source, event_name, names, arguments,
                                offset_) ||
        !dispatch_event_to_sinks(source, event_name, arguments, offset_)) {
        com_event_failed_ = true;
    }
}

std::optional<Value> Interpreter::instantiate_class(
    const std::string& class_name, const std::size_t offset) {
    const auto class_iterator = class_definitions_.find(class_name);
    if (class_iterator == class_definitions_.end()) {
        set_error("WFC0134", "unknown class name", offset);
        return std::nullopt;
    }
    if (constant_expression_) {
        set_error("WFC0074", "constant initializer cannot call a procedure",
                  offset);
        return std::nullopt;
    }
    if (const auto& native = class_iterator->second.native_type;
        native == "stdfont" || native == "font") {
        return make_standalone_font();
    }
    if (const auto& native = class_iterator->second.native_type;
        native == "stdpicture" || native == "picture") {
        return make_empty_picture_value();
    }
    if (class_iterator->second.com_proxy) {
        // A class imported from a type library: create the COM object.
        if (class_iterator->second.com_clsid.empty()) {
            static_cast<void>(raise_runtime(
                429, "ActiveX component can't create object", offset));
            return std::nullopt;
        }
        return com_create_object(class_iterator->second.com_clsid, offset);
    }
    // A user-defined type that contains itself would otherwise recurse
    // without end while its fields are created.
    if (stack_nearly_exhausted()) {
        set_error("WFC0123", "procedure call nesting is too deep", offset);
        return std::nullopt;
    }
    auto instance = std::make_shared<InstanceData>();
    instance->class_name = class_name;
    for (const auto& [constant_name, constant_value] :
         class_iterator->second.constants) {
        instance->fields.variables.emplace(constant_name, constant_value);
        instance->fields.constants.insert(constant_name);
    }
    for (const auto& [field_name, field_def] : class_iterator->second.fields) {
        Value initial_value;
        if (field_def.auto_new && !is_udt_class(field_def.class_name)) {
            // Made when it is used, as the elements of an array are.
            instance->fields.auto_new_variables.insert(field_name);
        }
        if (field_def.is_array) {
            Value element_default =
                field_def.is_variant  ? Value{Empty{}}
                : field_def.is_object ? Value{Nothing{}}
                : field_def.fixed_length != 0U
                    ? Value{std::string(field_def.fixed_length, '\0')}
                    : array_element_default(field_def.type_index);
            const std::size_t element_type_index = element_default.index();
            ArrayValue array{/*elements=*/{},
                             /*lower_bound=*/0,
                             /*is_dynamic=*/field_def.dimensions.empty(),
                             /*is_allocated=*/!field_def.dimensions.empty(),
                             element_type_index,
                             field_def.dimensions.size() > 1U
                                 ? field_def.dimensions
                                 : std::vector<std::pair<Integer, Integer>>{},
                             field_def.is_variant,
                             field_def.is_object,
                             field_def.class_name};
            array.element_fixed_length = field_def.fixed_length;
            if (!field_def.dimensions.empty()) {
                std::size_t total = 1U;
                for (const auto& dimension : field_def.dimensions) {
                    total *= static_cast<std::size_t>(dimension.second -
                                                      dimension.first) +
                             1U;
                }
                array.lower_bound = field_def.dimensions.front().first;
                const bool udt_elements = field_def.is_object &&
                                          !field_def.class_name.empty() &&
                                          is_udt_class(field_def.class_name);
                for (std::size_t i = 0; i < total; ++i) {
                    if (udt_elements) {
                        auto nested =
                            instantiate_class(field_def.class_name, offset);
                        if (!nested.has_value()) {
                            return std::nullopt;
                        }
                        array.elements.push_back(std::move(*nested));
                    } else {
                        array.elements.push_back(element_default);
                    }
                }
            }
            instance->fields.variables.emplace(field_name,
                                               Value{std::move(array)});
            continue;
        }
        if (field_def.is_object && !field_def.class_name.empty() &&
            is_udt_class(field_def.class_name)) {
            auto nested = instantiate_class(field_def.class_name, offset);
            if (!nested.has_value()) {
                return std::nullopt;
            }
            initial_value = std::move(*nested);
        } else if (field_def.is_object) {
            initial_value = Value{Nothing{}};
        } else if (field_def.is_variant) {
            initial_value = Value{Empty{}};
        } else if (field_def.fixed_length != 0U) {
            initial_value = Value{std::string(field_def.fixed_length, '\0')};
            instance->fields.fixed_string_lengths[field_name] =
                field_def.fixed_length;
        } else {
            initial_value = zero_value_for_index(field_def.type_index);
        }
        instance->fields.variables.emplace(field_name,
                                           std::move(initial_value));
        if (field_def.is_variant) {
            instance->fields.variant_variables.insert(field_name);
        } else if (field_def.is_object) {
            instance->fields.object_variables.insert(field_name);
            if (!field_def.class_name.empty()) {
                instance->fields.object_class_names.emplace(
                    field_name, field_def.class_name);
            }
        }
    }
    if (class_iterator->second.form != nullptr &&
        !create_form_instance(instance, class_iterator->second, offset)) {
        return std::nullopt;
    }
    const auto initializer_iterator =
        class_iterator->second.methods.find("class_initialize");
    if (initializer_iterator != class_iterator->second.methods.end()) {
        // invoke_definition's own !execute_ short-circuit already skips
        // actually running the body during a dry-run/type-check-only
        // pass (an unreached If branch, ...), so New still allocates a
        // correctly-typed placeholder instance there without invoking
        // any Class_Initialize side effect.
        if (!invoke_definition(initializer_iterator->second, "class_initialize",
                               {}, offset, class_iterator->second.source,
                               instance.get())
                 .has_value()) {
            instance->discarded = true;
            return std::nullopt;
        }
    }
    return Value{ObjectInstance{std::move(instance)}};
}

std::optional<CallArgument> Interpreter::parse_call_argument(
    const bool defer_arrays) {
    skip_horizontal_whitespace();
    if (!at_end() && is_identifier_start(current())) {
        // `name:=value`
        const auto before_name = offset_;
        char name_type_character{};
        auto argument_name = parse_identifier(&name_type_character);
        skip_horizontal_whitespace();
        if (argument_name.has_value() && name_type_character == '\0' &&
            !at_end() && current() == ':' && peek(1) == '=') {
            offset_ += 2;
            auto named = parse_call_argument(defer_arrays);
            if (named.has_value()) {
                named->name = std::move(*argument_name);
            }
            return named;
        }
        offset_ = before_name;
        if (consume_keyword("byval")) {
            skip_horizontal_whitespace();
            auto value = parse_expression();
            if (!value.has_value()) {
                return std::nullopt;
            }
            CallArgument argument{std::move(*value), nullptr};
            argument.by_value = true;
            return argument;
        }
    }
    if (!at_end() && (is_identifier_start(current()) || at_with_member())) {
        const auto saved_offset = offset_;
        char type_character{};
        auto identifier = parse_identifier(&type_character);
        skip_horizontal_whitespace();
        if (identifier.has_value() && !at_end() && current() == '(') {
            // `F(bytes())`: the whole array, as `F(bytes)`.
            std::size_t look = offset_ + 1U;
            while (look < source_.size() &&
                   (source_[look] == ' ' || source_[look] == '\t')) {
                ++look;
            }
            const auto variable = find_variable(*identifier);
            if (look < source_.size() && source_[look] == ')' &&
                variable.value != nullptr &&
                std::holds_alternative<ArrayValue>(*variable.value)) {
                offset_ = look + 1U;
                skip_horizontal_whitespace();
            }
        }
        const bool bare_candidate =
            type_character == '\0' &&
            (at_statement_end() || current() == ',' || current() == ')');
        if (bare_candidate) {
            const auto variable = find_variable(*identifier);
            if (variable.value != nullptr && variable.scope != nullptr &&
                variable.scope->fixed_string_lengths.contains(*identifier)) {
                CallArgument text{*variable.value, variable.value};
                mark_target_type(text, false);
                text.fixed_length =
                    variable.scope->fixed_string_lengths.at(*identifier);
                return text;
            }
            if (variable.value != nullptr && defer_arrays && execute_ &&
                std::holds_alternative<ArrayValue>(*variable.value)) {
                // Not copied: a ByRef array parameter borrows the elements.
                CallArgument lent{Value{Empty{}}, variable.value};
                lent.lent_array = true;
                lent.array_target =
                    variable.scope == nullptr ||
                    !variable.scope->variant_variables.contains(*identifier) ||
                    stands_for_array(variable.value);
                return lent;
            }
            if (variable.value != nullptr) {
                CallArgument bare{*variable.value, variable.value};
                mark_target_type(bare,
                                 variable.scope == nullptr ||
                                     variable.scope->variant_variables.contains(
                                         *identifier));
                // An argument of compiled code.
                bare.unknown_target = identifier->starts_with("wfcarg");
                if (variable.scope != nullptr) {
                    const auto declared =
                        variable.scope->object_class_names.find(*identifier);
                    if (declared != variable.scope->object_class_names.end()) {
                        bare.target_class = declared->second;
                    }
                }
                bare.array_target =
                    std::holds_alternative<ArrayValue>(*variable.value) &&
                    (variable.scope == nullptr ||
                     !variable.scope->variant_variables.contains(*identifier));
                return bare;
            }
        } else if (type_character == '\0' && execute_ && !at_end() &&
                   (current() == '(' || current() == '.')) {
            // `arr(i)`, `rec.Field`, `objs(i).Field` alone in an argument slot
            // are ByRef targets too.
            const auto variable = find_variable(*identifier);
            if (variable.value != nullptr &&
                (std::holds_alternative<ArrayValue>(*variable.value) ||
                 std::holds_alternative<ObjectInstance>(*variable.value))) {
                auto saved_error = snapshot_error();
                offset_ = saved_offset;
                LValue target;
                target.for_argument = true;
                if (parse_lvalue_path(target)) {
                    skip_horizontal_whitespace();
                    if (target.ptr != nullptr &&
                        (at_statement_end() || current() == ',' ||
                         current() == ')')) {
                        if (target.of_object) {
                            // A public field of an object is a property to
                            // the code outside (measured, `Me.Field` too):
                            // what the procedure leaves does not come back,
                            // and the object may end meanwhile.
                            CallArgument property{*target.ptr, nullptr};
                            deep_copy_udt_values(property.value);
                            for (const auto& owner : target.owners) {
                                if (std::get<ObjectInstance>(owner)
                                        .data.use_count() == 1) {
                                    hold_object(owner);  // an index let go
                                }
                            }
                            return property;
                        }
                        CallArgument element{*target.ptr, target.ptr};
                        element.target_class = target.class_name;
                        element.fixed_length = target.fixed;
                        mark_target_type(element, target.any_type);
                        element.element_array = target.array;
                        element.element_index = target.index;
                        element.array_target =
                            !target.any_type &&
                            std::holds_alternative<ArrayValue>(*target.ptr);
                        return element;
                    }
                }
                restore_error(std::move(saved_error));
            }
        }
        offset_ = saved_offset;
    }
    auto value = parse_expression();
    if (!value.has_value()) {
        return std::nullopt;
    }
    return CallArgument{std::move(*value), nullptr};
}

bool Interpreter::run_procedure_body(const std::size_t body_end) {
    while (true) {
        skip_program_leading_trivia();
        if (offset_ >= body_end || at_end()) {
            return true;
        }
        if (!parse_statement()) {
            if (take_pending_jump()) {
                continue;
            }
            return false;
        }
        if (!consume_statement_end()) {
            return false;
        }
        if (exit_sub_requested_ || exit_function_requested_) {
            exit_sub_requested_ = false;
            exit_function_requested_ = false;
            return true;
        }
    }
}

std::optional<std::vector<CallArgument>>
Interpreter::parse_call_argument_list() {
    // REQ-0243: `Name a, b` / `obj.Method a, b` (no parentheses).
    const bool bare_arguments = bare_call_arguments_;
    bare_call_arguments_ = false;
    const bool defer_arrays = defer_array_arguments_;
    defer_array_arguments_ = false;
    skip_horizontal_whitespace();
    if (bare_arguments) {
        std::vector<CallArgument> arguments;
        while (true) {
            skip_horizontal_whitespace();
            std::optional<CallArgument> argument;
            if (!at_end() && current() == ',') {
                argument = CallArgument{Value{Empty{}}, nullptr,
                                        true};  // omitted slot
            } else {
                argument = parse_call_argument(defer_arrays);
            }
            if (!argument.has_value()) {
                return std::nullopt;
            }
            arguments.push_back(std::move(*argument));
            skip_horizontal_whitespace();
            if (!consume(',')) {
                return arguments;
            }
            skip_horizontal_whitespace();
        }
    }
    if (!consume('(')) {
        return std::vector<CallArgument>{};
    }
    skip_horizontal_whitespace();
    std::vector<CallArgument> arguments;
    if (!consume(')')) {
        while (true) {
            skip_horizontal_whitespace();
            std::optional<CallArgument> argument;
            if (!at_end() && (current() == ',' || current() == ')')) {
                argument = CallArgument{Value{Empty{}}, nullptr, true};
            } else {
                argument = parse_call_argument(defer_arrays);
            }
            if (!argument.has_value()) {
                return std::nullopt;
            }
            arguments.push_back(std::move(*argument));
            skip_horizontal_whitespace();
            if (consume(')')) {
                break;
            }
            if (!consume(',')) {
                set_error("WFC0005", "expected closing parenthesis", offset_);
                return std::nullopt;
            }
            skip_horizontal_whitespace();
        }
    }
    return arguments;
}

std::optional<Value> Interpreter::invoke_definition(
    const ProcedureDef& definition, const std::string& binding_name,
    std::vector<CallArgument> arguments, const std::size_t identifier_offset,
    const std::string_view body_source, InstanceData* const instance) {
    // REQ-0206: Optional parameters make the required argument count a
    // range rather than a fixed number; a trailing ParamArray removes
    // the upper bound entirely (every argument from its position
    // onward is collected into it, including zero of them).
    const auto copy_lent = [](CallArgument& argument) {
        if (argument.lent_array) {
            argument.value = *argument.byref_target;
            argument.lent_array = false;
        }
    };
    if (definition.is_external || !execute_) {
        std::for_each(arguments.begin(), arguments.end(), copy_lent);
    }
    if (definition.is_external) {
        if (!execute_) {
            return Value{Empty{}};
        }
        // An ANSI/Unicode (`A`/`W`) export suffix selects the same emulation.
        std::string export_name = definition.external_name.empty()
                                      ? binding_name
                                      : definition.external_name;
        if (export_name == "messageboxa" || export_name == "messageboxw") {
            export_name.pop_back();
        }
        // A few ubiquitous Win32 timing calls are emulated natively.
        if (export_name == "gettickcount" || export_name == "timegettime") {
            const auto ticks =
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now().time_since_epoch())
                    .count();
            return Value{
                static_cast<Integer>(static_cast<std::uint32_t>(ticks))};
        }
        if ((export_name == "queryperformancecounter" ||
             export_name == "queryperformancefrequency") &&
            arguments.size() == 1U && arguments[0].byref_target != nullptr &&
            std::holds_alternative<Currency>(*arguments[0].byref_target)) {
            // A 10 MHz counter; a Currency receives the raw 64-bit count.
            std::int64_t count = 10000000;
            if (export_name == "queryperformancecounter") {
                count = std::chrono::duration_cast<std::chrono::nanoseconds>(
                            std::chrono::steady_clock::now().time_since_epoch())
                            .count() /
                        100;
            }
            *arguments[0].byref_target = Value{Currency{count}};
            return Value{Integer{1}};
        }
        if (export_name == "messagebox" && arguments.size() == 4U) {
            // No UI: answer with the default button of the requested set.
            const auto flags = whole_value(arguments[3].value).value_or(0);
            static const std::array<Integer, 6> defaults{1, 1, 3, 6, 6, 4};
            const auto set = static_cast<std::size_t>(flags & 7);
            return Value{set < defaults.size() ? defaults[set] : Integer{1}};
        }
        if (export_name == "sleep" && arguments.size() == 1U) {
            if (const auto milliseconds = whole_value(arguments[0].value)) {
                if (*milliseconds > 0) {
                    std::this_thread::sleep_for(
                        std::chrono::milliseconds(*milliseconds));
                }
                return Value{Empty{}};
            }
        }
        if (auto emulated =
                emulate_win32_call(export_name, arguments, identifier_offset)) {
            return emulated;
        }
        if (error_.diagnostic.empty()) {
            // Everything else is called in the real DLL (REQ-0307).
            if (auto called = call_declared_dll(definition, arguments,
                                                identifier_offset)) {
                return called;
            }
        }
        if (error_.diagnostic.empty()) {
            static_cast<void>(raise_runtime(
                453, "Specified DLL function not found", identifier_offset));
        }
        return std::nullopt;
    }
    const auto& parameters = definition.parameters;
    if (std::any_of(arguments.begin(), arguments.end(),
                    [](const CallArgument& a) { return !a.name.empty(); })) {
        // Bind `name:=value` arguments to their parameter positions. A call
        // through an interface uses the names of the interface.
        const auto* const named =
            interface_parameters(binding_name, parameters.size(), instance);
        std::vector<CallArgument> ordered;
        std::size_t positional = 0;
        while (positional < arguments.size() &&
               arguments[positional].name.empty()) {
            ++positional;
        }
        for (std::size_t i = 0; i < positional; ++i) {
            ordered.push_back(std::move(arguments[i]));
        }
        for (std::size_t i = positional; i < arguments.size(); ++i) {
            if (arguments[i].name.empty()) {
                set_error("WFC0072",
                          "positional argument follows a named argument",
                          identifier_offset);
                return std::nullopt;
            }
            std::size_t slot = parameters.size();
            if (arguments[i].name == kAssignedValueName && slot > 0U) {
                --slot;
            }
            for (std::size_t k = 0; k < parameters.size(); ++k) {
                const auto& known =
                    named != nullptr ? (*named)[k].name : parameters[k].name;
                if (!parameters[k].is_param_array &&
                    known == arguments[i].name) {
                    slot = k;
                    break;
                }
            }
            if (slot >= parameters.size()) {
                static_cast<void>(raise_runtime(448, "Named argument not found",
                                                identifier_offset));
                return std::nullopt;
            }
            while (ordered.size() <= slot) {
                ordered.push_back(CallArgument{Value{Empty{}}, nullptr, true});
            }
            if (!ordered[slot].omitted) {
                static_cast<void>(raise_runtime(448, "Named argument not found",
                                                identifier_offset));
                return std::nullopt;
            }
            ordered[slot] = std::move(arguments[i]);
            ordered[slot].name.clear();
            ordered[slot].omitted = false;
        }
        // A parameter before them that gets nothing has to be Optional.
        for (std::size_t i = positional; i < ordered.size(); ++i) {
            if (ordered[i].omitted && !parameters[i].is_optional &&
                !parameters[i].is_param_array) {
                static_cast<void>(raise_runtime(450, vb_error_description(450),
                                                identifier_offset));
                return std::nullopt;
            }
        }
        arguments = std::move(ordered);
    }
    const bool has_param_array =
        !parameters.empty() && parameters.back().is_param_array;
    const std::size_t fixed_and_optional_count =
        has_param_array ? parameters.size() - 1U : parameters.size();
    // A whole array lent to a ByRef array parameter is moved there, not
    // copied, and so is an array variable to a ByRef Variant parameter;
    // anything else gets a copy of it.
    for (std::size_t index = 0U; index < arguments.size(); ++index) {
        auto& argument = arguments[index];
        if (!argument.lent_array) {
            continue;
        }
        const bool lendable =
            index < fixed_and_optional_count && !parameters[index].by_val &&
            (parameters[index].is_array_parameter ||
             (parameters[index].is_variant && argument.array_target));
        if (!lendable) {
            copy_lent(argument);
        }
    }
    std::size_t required_count = fixed_and_optional_count;
    while (required_count > 0U && parameters[required_count - 1U].is_optional) {
        --required_count;
    }
    if (arguments.size() < required_count ||
        (!has_param_array && arguments.size() > fixed_and_optional_count)) {
        // An object of the library (a Dictionary, a Collection) is reached
        // through its interface: the count is checked when the member is
        // called. A class of the program is checked beforehand.
        const auto library_object = [&] {
            if (instance == nullptr) {
                return false;
            }
            std::string lowered;
            for (const char c : instance->class_name) {
                lowered.push_back(ascii_lower(c));
            }
            return lowered == "dictionary" || lowered == "wfcdictionary" ||
                   lowered == "collection";
        };
        if (execute_ && library_object()) {
            // A member of an object: the count is checked when it is called.
            static_cast<void>(raise_runtime(
                450, "Wrong number of arguments or invalid property assignment",
                identifier_offset));
            return std::nullopt;
        }
        set_error("WFC0072", "procedure received the wrong number of arguments",
                  identifier_offset);
        return std::nullopt;
    }

    if (!execute_) {
        if (!definition.is_function) {
            return Value{Empty{}};
        }
        if (definition.return_is_object) {
            return Value{Nothing{}};
        }
        if (definition.return_is_array) {
            return Value{ArrayValue{
                /*elements=*/{}, /*lower_bound=*/0, /*is_dynamic=*/true,
                /*is_allocated=*/false, definition.return_type_index}};
        }
        return definition.return_is_variant
                   ? Value{Empty{}}
                   : zero_value_for_index(definition.return_type_index);
    }
    // See call_procedure's own identical guard: every nested call
    // recurses through this same C++ function, so unbounded VB6
    // recursion (now including a method calling another method, or
    // itself) must still be bounded to avoid a native stack overflow.
    if (procedure_depth_ >= max_procedure_depth_ || stack_nearly_exhausted()) {
        set_error("WFC0123", "procedure call nesting is too deep",
                  identifier_offset);
        return std::nullopt;
    }

    Scope frame;
    for (std::size_t index = 0U; index < fixed_and_optional_count; ++index) {
        const auto& parameter = parameters[index];
        // An omitted trailing Optional argument binds its own default
        // (or the type's zero value when no `= expr` was written) --
        // this synthesized argument is never a ByRef write-back target,
        // matching a literal/expression argument.
        CallArgument synthesized_argument;
        CallArgument* argument_ptr;
        if (index < arguments.size() && !arguments[index].omitted) {
            argument_ptr = &arguments[index];
        } else {
            if (!parameter.is_optional) {
                static_cast<void>(raise_runtime(449, "Argument not optional",
                                                identifier_offset));
                return std::nullopt;
            }
            // REQ-0224: only an omitted Optional Variant argument
            // with no explicit default is a candidate for IsMissing
            // -- recorded by name now, while it is still known which
            // parameters were actually supplied, since the frame
            // this scope belongs to is the only place IsMissing can
            // later check it from. A Variant Optional parameter that
            // *does* have an explicit default (`Optional x As
            // Variant = 5`) reports IsMissing = False even when
            // omitted in real VB6, matching REQ-0206's own
            // documented fact: the default value counts as having
            // been supplied.
            if (parameter.is_optional && parameter.is_variant &&
                !parameter.has_default) {
                frame.missing_parameter_names.insert(parameter.name);
            }
            synthesized_argument.value =
                parameter.has_default
                    ? parameter.default_value
                    : (parameter.is_variant
                           ? Value{ErrorValue{kMissingArgument}}
                           : zero_value_for_index(parameter.type_index));
            argument_ptr = &synthesized_argument;
        }
        auto& argument = *argument_ptr;
        if (parameter.by_val || argument.byref_target == nullptr) {
            hold_object(argument.value);
        }
        if (parameter.is_object_reference) {
            if (!std::holds_alternative<Nothing>(argument.value) &&
                !std::holds_alternative<ObjectInstance>(argument.value)) {
                if (execute_) {
                    // A value that is no object: "Object required".
                    static_cast<void>(raise_runtime(424, "Object required",
                                                    identifier_offset));
                    return std::nullopt;
                }
                set_error("WFC0106",
                          "Object parameter requires an object reference",
                          identifier_offset);
                return std::nullopt;
            }
            // REQ-0228: a specific-class parameter (`As SomeClassName`,
            // `class_name` non-empty) requires the argument to match
            // exactly, the same check a class-typed field/return
            // already applies at its own assignment point. Threading
            // `class_name` into the callee's own `object_class_names`
            // (mirroring a class-typed field/return's identical
            // bookkeeping) means a `Set param = ...` inside the body is
            // then class-checked by the existing, unmodified Set
            // machinery too -- no separate enforcement needed there.
            if (!parameter.class_name.empty() &&
                std::holds_alternative<ObjectInstance>(argument.value) &&
                !class_satisfies(
                    std::get<ObjectInstance>(argument.value).data->class_name,
                    parameter.class_name)) {
                set_error(
                    "WFC0137",
                    "argument does not match the parameter's declared class",
                    identifier_offset);
                return std::nullopt;
            }
            if (execute_ && !com_to_class(argument.value, parameter.class_name,
                                          identifier_offset)) {
                return std::nullopt;
            }
            if (!parameter.class_name.empty() &&
                is_udt_class(parameter.class_name) &&
                (parameter.by_val || argument.byref_target == nullptr)) {
                // REQ-0241: a UDT passed ByVal is a private copy.
                if (const auto* udt =
                        std::get_if<ObjectInstance>(&argument.value)) {
                    argument.value =
                        Value{ObjectInstance{clone_udt(*udt->data)}};
                }
            }
            frame.variables.emplace(parameter.name, std::move(argument.value));
            frame.object_variables.insert(parameter.name);
            if (!parameter.class_name.empty()) {
                frame.object_class_names.emplace(parameter.name,
                                                 parameter.class_name);
            }
            continue;
        }
        if (parameter.is_array_parameter) {
            if (const auto* text = std::get_if<std::string>(&argument.value);
                text != nullptr && !argument.lent_array &&
                argument.byref_target == nullptr &&
                !parameter.is_variant_array_parameter &&
                !parameter.is_object_array_parameter &&
                parameter.type_index == Value{Byte{}}.index()) {
                // `k.Data = StrConv(...)`: a Byte array takes the bytes.
                ArrayValue bytes{};
                bytes.is_dynamic = true;
                bytes.element_type_index = parameter.type_index;
                for (const char byte : string_to_bytes(*text)) {
                    bytes.elements.emplace_back(static_cast<Byte>(byte));
                }
                argument.value = Value{std::move(bytes)};
            }
            const auto* array = std::get_if<ArrayValue>(
                argument.lent_array ? argument.byref_target : &argument.value);
            // REQ-0215: a Variant-/Object-element array parameter
            // matches only an argument array of that same element
            // kind (never a fixed-scalar-typed one, and vice versa);
            // a fixed-type parameter matches only a fixed-type
            // argument array with the same element type.
            const bool element_kind_matches =
                array != nullptr &&
                (parameter.is_variant_array_parameter
                     ? array->is_variant_element
                 : parameter.is_object_array_parameter
                     ? (array->is_object_element &&
                        (parameter.class_name.empty() ||
                         array->element_class_name == parameter.class_name))
                     : (!array->is_variant_element &&
                        !array->is_object_element &&
                        array->element_type_index == parameter.type_index));
            if (!element_kind_matches) {
                set_error("WFC0016", "argument type mismatch",
                          identifier_offset);
                return std::nullopt;
            }
            // An array that is not a variable (a function result such as
            // `Show Split(s)`) is a temporary the procedure may change
            // freely. A lent array moves in once the frame is in place.
            frame.variables.emplace(parameter.name, std::move(argument.value));
            continue;
        }
        if (parameter.is_variant) {
            frame.variables.emplace(parameter.name,
                                    copy_if_udt(std::move(argument.value)));
            frame.variant_variables.insert(parameter.name);
            continue;
        }
        if (argument.byref_target != nullptr && !parameter.by_val &&
            !argument.unknown_target &&
            argument.value.index() != parameter.type_index) {
            // VB6: "ByRef argument type mismatch" -- a variable passed by
            // reference must already have the parameter's exact type
            // (REQ-0270); convert it first (CLng(x)) or declare ByVal.
            set_error("WFC0016", "ByRef argument type mismatch",
                      identifier_offset);
            return std::nullopt;
        }
        if (const auto* array = std::get_if<ArrayValue>(&argument.value);
            array != nullptr &&
            parameter.type_index == Value{std::string{}}.index()) {
            // A Byte array for a String: its bytes.
            if (auto text = byte_array_text(*array)) {
                argument.value = Value{std::move(*text)};
            }
        }
        if (!coerce_numeric_value(argument.value, parameter.type_index,
                                  identifier_offset)) {
            return std::nullopt;
        }
        if (argument.value.index() != parameter.type_index) {
            set_error("WFC0016", "argument type mismatch", identifier_offset);
            return std::nullopt;
        }
        frame.variables.emplace(parameter.name, std::move(argument.value));
    }
    if (has_param_array) {
        const auto& param_array_parameter = parameters.back();
        std::vector<Value> elements;
        for (std::size_t index = fixed_and_optional_count;
             index < arguments.size(); ++index) {
            Value element_value = std::move(arguments[index].value);
            if (arguments[index].omitted) {
                // A place left empty in the list is a missing argument.
                element_value = Value{ErrorValue{kMissingArgument}};
            }
            if (!param_array_parameter.is_variant) {
                if (!coerce_numeric_value(element_value,
                                          param_array_parameter.type_index,
                                          identifier_offset)) {
                    return std::nullopt;
                }
                if (element_value.index() != param_array_parameter.type_index) {
                    set_error("WFC0016", "argument type mismatch",
                              identifier_offset);
                    return std::nullopt;
                }
            }
            elements.push_back(std::move(element_value));
        }
        ArrayValue param_array{std::move(elements), 0, /*is_dynamic=*/false,
                               /*is_allocated=*/true,
                               param_array_parameter.type_index};
        param_array.is_variant_element = param_array_parameter.is_variant;
        frame.variables.emplace(param_array_parameter.name,
                                Value{std::move(param_array)});
    }
    if (definition.is_function) {
        frame.is_function_frame = true;
        Value initial_return_value;
        if (definition.return_is_array) {
            // Starts as an unallocated dynamic array (REQ-0216), the
            // same as `Dim identifier() As Type`: the body may either
            // assign a whole array to its own name (`Foo = someArray`)
            // or `ReDim`/`ReDim Preserve` it directly, both through
            // existing, unmodified array machinery.
            ArrayValue returned{
                /*elements=*/{}, /*lower_bound=*/0, /*is_dynamic=*/true,
                /*is_allocated=*/false, definition.return_type_index};
            returned.is_variant_element = definition.return_is_variant;
            returned.is_object_element = definition.return_is_object;
            returned.element_class_name = definition.return_class_name;
            initial_return_value = std::move(returned);
        } else if (definition.return_is_object &&
                   !definition.return_class_name.empty() &&
                   is_udt_class(definition.return_class_name)) {
            auto fresh = instantiate_class(definition.return_class_name,
                                           identifier_offset);
            if (!fresh.has_value()) {
                return std::nullopt;
            }
            initial_return_value = std::move(*fresh);
        } else if (definition.return_is_object) {
            initial_return_value = Value{Nothing{}};
        } else if (definition.return_is_variant) {
            initial_return_value = Value{Empty{}};
        } else if (definition.return_is_array) {
            // Starts as an unallocated dynamic array (REQ-0216), the
            // same as `Dim identifier() As Type`: the body may either
            // assign a whole array to its own name (`Foo = someArray`)
            // or `ReDim`/`ReDim Preserve` it directly, both through
            // existing, unmodified array machinery.
            initial_return_value = ArrayValue{
                /*elements=*/{}, /*lower_bound=*/0, /*is_dynamic=*/true,
                /*is_allocated=*/false, definition.return_type_index};
        } else {
            initial_return_value =
                zero_value_for_index(definition.return_type_index);
        }
        frame.variables.emplace(binding_name, std::move(initial_return_value));
        if (definition.return_is_array) {
            // The array slot is neither a Variant nor an object variable.
        } else if (definition.return_is_variant) {
            frame.variant_variables.insert(binding_name);
        } else if (definition.return_is_object) {
            // The return-value slot behaves exactly like an Object-
            // typed local (REQ-0205): plain `Name = expr` inside the
            // body is rejected (WFC0108, via parse_assignment's
            // existing object_variables check) -- only `Set Name =
            // expr` may assign it, reusing REQ-0200's existing Set
            // machinery (including the class-match check when
            // return_class_name is non-empty) with no new code.
            frame.object_variables.insert(binding_name);
            if (!definition.return_class_name.empty()) {
                frame.object_class_names.emplace(binding_name,
                                                 definition.return_class_name);
            }
        }
    }

    // REQ-0206: a call of this procedure (on this object) that is still
    // running shares its Static variables with this one, as VB6 does: give
    // its current values to the persistent storage this call reads, and
    // take them back from there when this call ends (measured:
    // tests/native/100-static-recursion).
    frame.static_owner = &definition;
    frame.static_instance = instance;
    Scope& persistent_statics = instance != nullptr
                                    ? instance->static_scopes[&definition]
                                    : definition.statics;
    std::size_t sharing_frame = scopes_.size();
    for (std::size_t index = scopes_.size(); index-- > 0U;) {
        if (scopes_[index].static_owner == &definition &&
            scopes_[index].static_instance == instance) {
            sharing_frame = index;
            break;
        }
    }
    if (sharing_frame < scopes_.size()) {
        for (const auto& name : scopes_[sharing_frame].static_variable_names) {
            auto& persistent = persistent_statics.variables[name];
            if (!terminate_if_last_reference(persistent)) {
                return std::nullopt;
            }
            persistent = scopes_[sharing_frame].variables.at(name);
        }
    }

    if (instance != nullptr && binding_name != "class_terminate") {
        hold_object(Value{ObjectInstance{instance->shared_from_this()}});
    }
    const auto enclosing_held_base =
        std::exchange(held_base_, held_objects_.size());
    scopes_.push_back(std::move(frame));
    const std::size_t lent_before = lent_arrays_.size();
    for (std::size_t index = 0U;
         index < std::min(arguments.size(), fixed_and_optional_count);
         ++index) {
        auto& argument = arguments[index];
        // An array in a record stays there, so the record is whole while the
        // procedure runs: the parameter reaches it.
        const bool in_record =
            argument.byref_target != nullptr && argument.array_target &&
            (argument.lent_array ? reaches_record_array(argument.byref_target)
                                 : !parameters[index].by_val &&
                                       (parameters[index].is_array_parameter ||
                                        parameters[index].is_variant) &&
                                       std::holds_alternative<ArrayValue>(
                                           *argument.byref_target));
        if (!argument.lent_array && !in_record) {
            continue;
        }
        Value& slot = scopes_.back().variables.at(parameters[index].name);
        if (in_record) {
            argument.lent_array = true;  // nothing to give back
            lent_arrays_.push_back(
                LentArray{&slot, argument.byref_target, true,
                          !parameters[index].is_array_parameter, true});
            continue;
        }
        const auto earlier = std::find_if(
            lent_arrays_.begin() + static_cast<std::ptrdiff_t>(lent_before),
            lent_arrays_.end(), [&](const LentArray& lent) {
                return lent.variable == arguments[index].byref_target;
            });
        if (earlier != lent_arrays_.end()) {
            // The same array given twice: this parameter is the other one.
            earlier->to_variant =
                earlier->to_variant || parameters[index].is_variant;
            lent_arrays_.push_back(LentArray{&slot, earlier->parameter, true});
            continue;
        }
        slot = std::move(*arguments[index].byref_target);
        lent_arrays_.push_back(
            LentArray{arguments[index].byref_target, &slot, false,
                      !parameters[index].is_array_parameter});
    }
    instance_scopes_.push_back(instance);
    const auto saved_offset = offset_;
    const auto saved_source = source_;
    const auto enclosing_execution = execute_;
    const auto* const enclosing_procedure_def = current_procedure_def_;
    current_procedure_def_ = &definition;
    ++procedure_depth_;
    offset_ = definition.body_start;
    source_ = body_source;
    execute_ = true;
    const bool enclosing_declaration_permission = allow_declarations_;
    allow_declarations_ = true;
    // The callee's statements must not disturb the caller's expression state.
    const bool saved_variant_operand = variant_operand_seen_;
    const bool saved_variant_string = variant_string_seen_;
    const bool saved_variant_number = variant_number_seen_;
    // Erl counts the numbered lines of each procedure on its own.
    const Integer saved_erl = erl_;
    erl_ = 0;
    if (debug_hook_ != nullptr) {
        debug_hook_->enter(body_source, definition.body_start, binding_name,
                           debug_frame());
    }
    const bool ran_ok = run_procedure_body(definition.body_end);
    if (debug_hook_ != nullptr) {
        debug_hook_->leave(*this);
    }
    // The lent arrays go back to the caller's variables, changed or not.
    while (lent_arrays_.size() > lent_before) {
        const auto& lent = lent_arrays_.back();
        if (!lent.alias) {
            *lent.variable = std::move(*lent.parameter);
        }
        lent_arrays_.pop_back();
    }
    erl_ = saved_erl;
    variant_operand_seen_ = saved_variant_operand;
    variant_string_seen_ = saved_variant_string;
    variant_number_seen_ = saved_variant_number;
    allow_declarations_ = enclosing_declaration_permission;
    --procedure_depth_;
    execute_ = enclosing_execution;
    offset_ = saved_offset;
    source_ = saved_source;
    current_procedure_def_ = enclosing_procedure_def;
    instance_scopes_.pop_back();

    // REQ-0206: copy each Static variable's final value in this call's
    // frame back into the procedure's own persistent storage before the
    // frame itself is discarded, so the next call to this same
    // procedure sees it. Done regardless of ran_ok, on the same
    // reasoning Class_Terminate's drain does not run on a failed call:
    // once an error is fatal to the whole program anyway, whether a
    // Static happened to get one more write makes no observable
    // difference, so this simply is not reached for a failed call.
    const auto held_mark = std::exchange(held_base_, enclosing_held_base);
    bool statics_copy_back_ok = !ran_ok || release_held_objects(held_mark);
    if (ran_ok && statics_copy_back_ok) {
        for (const auto& name : scopes_.back().static_variable_names) {
            // REQ-0230: the persistent slot being overwritten here may
            // itself be the *last* reference to an ObjectInstance (a
            // `Static` Variant can already hold one via `Set`, REQ-0200)
            // -- for example after `Set v = New C` replaced the frame's
            // own copy mid-call, leaving only this persistent slot
            // holding the original instance. A plain assignment would
            // silently drop that last reference without ever running
            // `Class_Terminate`, the same class of bug REQ-0228 fixed
            // for a ByRef parameter's own write-back.
            auto& persistent = persistent_statics.variables[name];
            if (!terminate_if_last_reference(persistent)) {
                statics_copy_back_ok = false;
                break;
            }
            persistent = scopes_.back().variables.at(name);
        }
    }
    // The call of this procedure that called this one again goes on with
    // what this call left in the Static variables they share.
    if (ran_ok && statics_copy_back_ok && sharing_frame + 1U < scopes_.size()) {
        auto& sharing = scopes_[sharing_frame];
        for (const auto& name : sharing.static_variable_names) {
            const auto stored = persistent_statics.variables.find(name);
            if (stored == persistent_statics.variables.end()) {
                continue;
            }
            auto& slot = sharing.variables.at(name);
            if (!terminate_if_last_reference(slot)) {
                statics_copy_back_ok = false;
                break;
            }
            slot = stored->second;
        }
    }

    // What the procedure left in a parameter goes back to the variable given
    // for it, as VB6 does (measured: statement probe, "args byref variant" and
    // "args paramarray byref"; call-by-name probe).
    const auto give_back = [&](CallArgument& argument, Value left,
                               const bool is_variant) {
        Value* const target = argument.byref_target;
        if (target == nullptr || argument.lent_array) {
            return true;
        }
        const bool typed = argument.typed_target;
        if (is_variant && (typed || argument.declared_target)) {
            if (std::holds_alternative<ArrayValue>(*target)) {
                // An array in a record: what the procedure did to it.
                if (argument.array_target &&
                    std::holds_alternative<ArrayValue>(left)) {
                    *target = std::move(left);
                }
                return true;
            }
            const bool from_object = is_object_value(left);
            if (is_object_value(*target) != from_object) {
                // A variable of a fixed type takes no object. A value for a
                // variable that holds an object goes to the default member of
                // that object.
                if (from_object) {
                    static_cast<void>(raise_runtime(
                        13, vb_error_description(13), identifier_offset));
                    return false;
                }
                return late_default_member(*target, kCallLet, {}, &left, true,
                                           identifier_offset)
                    .has_value();
            }
        }
        if (is_variant && typed) {
            // Converted to the type of the variable; a value that does not
            // convert is the error of an assignment.
            if (left.index() != target->index()) {
                if (!coerce_numeric_value(left, target->index(),
                                          identifier_offset)) {
                    return false;
                }
                if (left.index() != target->index()) {
                    static_cast<void>(
                        raise_runtime(13, "Type mismatch", identifier_offset));
                    return false;
                }
            }
        }
        if (typed) {
            fit_target(argument, left);
            *target = std::move(left);
            return true;
        }
        // REQ-0228: the object the variable held ends first when this was its
        // last reference, as with `Set`. A COM object goes back through the
        // interface the variable is declared with (measured: error 13 when it
        // lacks that one, and the variable keeps what it held).
        if (!object_to_class(left, argument.target_class, identifier_offset) ||
            !terminate_if_last_reference(*target)) {
            return false;
        }
        *target = std::move(left);
        return true;
    };
    if (!ran_ok) {
        // A ByRef variable is the caller's own: what the procedure did to it
        // before the error stays (a handler of the caller may go on).
        for (std::size_t index = 0U;
             index < std::min(arguments.size(), fixed_and_optional_count);
             ++index) {
            const auto& parameter = parameters[index];
            if (parameter.by_val || arguments[index].byref_target == nullptr ||
                arguments[index].lent_array) {
                continue;
            }
            const auto found = scopes_.back().variables.find(parameter.name);
            if (found != scopes_.back().variables.end()) {
                Value left = found->second;
                if (parameter.is_variant && arguments[index].typed_target) {
                    // The error is the one raised, whatever this does.
                    auto raised = snapshot_error();
                    static_cast<void>(
                        give_back(arguments[index], std::move(left), true));
                    restore_error(std::move(raised));
                    continue;
                }
                if (parameter.is_variant && arguments[index].declared_target &&
                    !is_object_value(left) &&
                    !(arguments[index].array_target &&
                      std::holds_alternative<ArrayValue>(left))) {
                    continue;
                }
                fit_target(arguments[index], left);
                if (object_fits(left, arguments[index].target_class) &&
                    com_cast(left, arguments[index].target_class)) {
                    *arguments[index].byref_target = std::move(left);
                }
            }
        }
    }
    if (!ran_ok && has_param_array && parameters.back().is_variant) {
        const auto found =
            scopes_.back().variables.find(parameters.back().name);
        const auto* list = found != scopes_.back().variables.end()
                               ? std::get_if<ArrayValue>(&found->second)
                               : nullptr;
        auto raised = snapshot_error();
        for (std::size_t index = fixed_and_optional_count;
             list != nullptr && index < arguments.size() &&
             index - fixed_and_optional_count < list->elements.size();
             ++index) {
            if (!arguments[index].declared_target) {
                static_cast<void>(give_back(
                    arguments[index],
                    list->elements[index - fixed_and_optional_count], true));
            }
        }
        restore_error(std::move(raised));
    }
    if (!ran_ok || !statics_copy_back_ok) {
        if (!ran_ok) {
            // The objects held by the locals end (Class_Terminate runs) while
            // the error leaves the procedure; the error is the one raised.
            const auto raised = error_;
            const auto saved_execute = execute_;
            error_ = wfc::Evaluation{};
            execute_ = true;
            static_cast<void>(release_held_objects(held_mark));
            static_cast<void>(drain_scope_instances(scopes_.back()));
            execute_ = saved_execute;
            error_ = raised;
        }
        scopes_.pop_back();
        return std::nullopt;
    }

    std::optional<Value> result =
        definition.is_function ? scopes_.back().variables.at(binding_name)
                               : Value{Empty{}};
    // Bounded by fixed_and_optional_count, not arguments.size(): a
    // ParamArray's own collected elements (beyond that point) are
    // always ByVal, with no corresponding `parameters` entry per
    // argument to look up in the first place.
    bool write_back_ok = true;
    for (std::size_t index = 0U;
         write_back_ok &&
         index < std::min(arguments.size(), fixed_and_optional_count);
         ++index) {
        const auto& parameter = parameters[index];
        if (!parameter.by_val) {
            // The procedure has ended: an array moves back without a copy.
            Value& held = scopes_.back().variables.at(parameter.name);
            write_back_ok = give_back(arguments[index],
                                      std::holds_alternative<ArrayValue>(held)
                                          ? std::move(held)
                                          : held,
                                      parameter.is_variant);
        }
    }
    // The elements of a ParamArray are the caller's variables too.
    if (write_back_ok && has_param_array && parameters.back().is_variant) {
        const auto held = scopes_.back().variables.find(parameters.back().name);
        const auto* list = held != scopes_.back().variables.end()
                               ? std::get_if<ArrayValue>(&held->second)
                               : nullptr;
        for (std::size_t index = fixed_and_optional_count;
             write_back_ok && list != nullptr && index < arguments.size() &&
             index - fixed_and_optional_count < list->elements.size();
             ++index) {
            write_back_ok = give_back(
                arguments[index],
                list->elements[index - fixed_and_optional_count], true);
        }
    }
    // The return value and any ByRef write-backs above are already
    // copied out, bumping their use_count, so an instance among them
    // correctly survives this drain rather than being (wrongly) treated
    // as going out of scope here.
    const bool drained_ok =
        write_back_ok && drain_scope_instances(scopes_.back());
    if (scopes_.back().in_error_handler) {
        // A procedure that ends while its handler runs clears the Err object
        // (as Exit Sub, Exit Function and Resume do).
        err_number_ = 0;
        err_description_.clear();
        err_source_.clear();
        err_help_file_.clear();
        err_help_context_ = 0;
    }
    scopes_.pop_back();
    if (!drained_ok) {
        return std::nullopt;
    }
    if (result.has_value() && definition.is_function &&
        definition.return_is_variant) {
        note_variant_value(*result);
    }
    if (result.has_value()) {
        hold_object(*result);
        if (const auto* const array = std::get_if<ArrayValue>(&*result)) {
            // The objects in it end with the statement if nothing takes them.
            for (const auto& element : array->elements) {
                hold_object(element);
            }
        }
    }
    return result;
}

bool Interpreter::list_indexes_result(const ProcedureDef& definition) const {
    // The parameters of a Declare are not in the definition.
    if (definition.is_external || !definition.parameters.empty() ||
        definition.return_is_array ||
        !(definition.return_is_variant || definition.return_is_object)) {
        return false;
    }
    const auto list = source_.find_first_not_of(" \t", offset_);
    if (list == std::string_view::npos || source_[list] != '(') {
        return false;
    }
    const auto first = source_.find_first_not_of(" \t", list + 1U);
    return first != std::string_view::npos && source_[first] != ')';
}

std::optional<Value> Interpreter::call_procedure(
    const std::string& name, const std::size_t identifier_offset,
    const bool require_function) {
    const auto definition_iterator = procedures_.find(name);
    const auto& definition = definition_iterator->second;
    if (require_function && !definition.is_function) {
        set_error("WFC0122", "a Sub cannot be used in an expression",
                  identifier_offset);
        return std::nullopt;
    }
    if (constant_expression_) {
        set_error("WFC0074", "constant initializer cannot call a procedure",
                  identifier_offset);
        return std::nullopt;
    }
    if (require_function && list_indexes_result(definition)) {
        return invoke_definition(definition, name, {}, identifier_offset,
                                 main_source_, nullptr);
    }
    defer_array_arguments_ = true;
    auto arguments = parse_call_argument_list();
    if (!arguments.has_value()) {
        return std::nullopt;
    }
    return invoke_definition(definition, name, std::move(*arguments),
                             identifier_offset, main_source_, nullptr);
}

std::optional<Value> Interpreter::parse_procedure_call(
    const std::string& name, const std::size_t identifier_offset) {
    return call_procedure(name, identifier_offset, /*require_function=*/true);
}

InstanceData* Interpreter::current_instance() noexcept {
    return instance_scopes_.empty() ? nullptr : instance_scopes_.back();
}

const ClassDef* Interpreter::current_class_def() {
    auto* const instance = current_instance();
    if (instance == nullptr) {
        return nullptr;
    }
    const auto iterator = class_definitions_.find(instance->class_name);
    return iterator == class_definitions_.end() ? nullptr : &iterator->second;
}

const ProcedureDef* Interpreter::own_method(const std::string& name) {
    const auto* const class_def = current_class_def();
    if (class_def == nullptr || means_module(name)) {
        return nullptr;
    }
    const auto method = class_def->methods.find(name);
    return method == class_def->methods.end() ? nullptr : &method->second;
}

bool Interpreter::means_module(const std::string& name) const {
    return !of_module_.name.empty() && of_module_.name == name;
}

Scope* Interpreter::own_class_constants() {
    const auto* const instance = current_instance();
    if (instance == nullptr) {
        return scanned_class_constants_;
    }
    const auto found = class_constants_.find(instance->class_name);
    return found == class_constants_.end() ? nullptr : &found->second;
}

bool Interpreter::names_own_member(const std::string& name) {
    const auto* const class_def = current_class_def();
    return class_def != nullptr && !means_module(name) &&
           (class_def->methods.contains(name) ||
            class_def->property_get.contains(name) ||
            class_def->property_let.contains(name) ||
            class_def->property_set.contains(name) ||
            names_built_in_member(name));
}

const ProcedureDef* Interpreter::module_procedure(const std::string& name) {
    const auto procedure = procedures_.find(name);
    return procedure == procedures_.end() || names_own_member(name)
               ? nullptr
               : &procedure->second;
}

bool Interpreter::names_callable(const std::string& name) {
    return own_method(name) != nullptr || module_procedure(name) != nullptr;
}

std::optional<Value> Interpreter::call_unqualified(
    const std::string& name, const std::size_t identifier_offset,
    const bool require_function) {
    if (own_method(name) != nullptr) {
        return call_class_method(*current_instance(), *current_class_def(),
                                 name, identifier_offset, require_function);
    }
    return call_procedure(name, identifier_offset, require_function);
}

bool Interpreter::member_accessible(const ClassDef& class_def,
                                    const bool is_private,
                                    const bool bypass_for_interface_dispatch) {
    return !is_private || bypass_for_interface_dispatch ||
           current_class_def() == &class_def;
}

std::optional<Value> Interpreter::me_value(const std::size_t offset) {
    auto* const instance = current_instance();
    if (instance == nullptr) {
        set_error("WFC0138", "Me is only valid inside a class member", offset);
        return std::nullopt;
    }
    return Value{ObjectInstance{instance->shared_from_this()}};
}

void Interpreter::hold_object(const Value& value) {
    if (statement_depth_ > 0U &&
        std::holds_alternative<ObjectInstance>(value)) {
        held_objects_.push_back(value);
    }
}

bool Interpreter::release_held_objects(const std::size_t mark) {
    if (held_objects_.size() <= mark) {
        return true;
    }
    const auto first =
        held_objects_.begin() + static_cast<std::ptrdiff_t>(mark);
    // Class_Terminate runs statements, which note objects of their own.
    std::vector<Value> held(std::make_move_iterator(first),
                            std::make_move_iterator(held_objects_.end()));
    held_objects_.resize(mark);
    for (auto& value : held) {
        if (!terminate_if_last_reference(value)) {
            return false;
        }
        value = Value{Empty{}};
    }
    return true;
}

bool Interpreter::settle_held_objects() {
    if (held_objects_.size() <= held_base_ || !execute_ ||
        control_exit_requested()) {
        return true;
    }
    return release_held_objects(held_base_);
}

bool Interpreter::terminate_if_last_reference(Value& value) {
    if (auto* const array = std::get_if<ArrayValue>(&value)) {
        // The objects an array holds are released with the array.
        for (auto& element : array->elements) {
            if (!terminate_if_last_reference(element)) {
                return false;
            }
            if (std::holds_alternative<ObjectInstance>(element)) {
                element = Value{Nothing{}};
            }
        }
        return true;
    }
    const auto* const instance_value = std::get_if<ObjectInstance>(&value);
    if (instance_value == nullptr || instance_value->data.use_count() != 1) {
        return true;
    }
    InstanceData* const instance = instance_value->data.get();
    if (!terminate_released_form(*instance)) {
        return false;
    }
    const auto class_iterator = class_definitions_.find(instance->class_name);
    if (class_iterator != class_definitions_.end() && !instance->discarded) {
        const auto terminate_iterator =
            class_iterator->second.methods.find("class_terminate");
        if (terminate_iterator != class_iterator->second.methods.end()) {
            if (!invoke_definition(terminate_iterator->second,
                                   "class_terminate", {}, 0,
                                   class_iterator->second.source, instance)
                     .has_value()) {
                return false;
            }
        }
    }
    if (instance->store) {
        for (auto& stored : instance->store->values) {
            if (!terminate_if_last_reference(stored)) {
                return false;
            }
        }
        instance->store->values.clear();
    }
    return drain_scope_instances(instance->fields);
}

bool Interpreter::drain_scope_instances(Scope& scope) {
    for (auto& [name, value] : scope.variables) {
        if (!terminate_if_last_reference(value)) {
            return false;
        }
        if (std::holds_alternative<ObjectInstance>(value)) {
            value = Value{Empty{}};
        }
    }
    return true;
}

bool Interpreter::has_member(const InstanceData& instance,
                             const ClassDef& class_def, const std::string& name,
                             const std::string& via_interface_class) const {
    const auto has = [&](const std::string& member) {
        return class_def.methods.contains(member) ||
               class_def.property_get.contains(member) ||
               class_def.property_let.contains(member) ||
               class_def.property_set.contains(member);
    };
    return is_udt_class(instance.class_name) ||
           instance.fields.variables.contains(name) || has(name) ||
           (!via_interface_class.empty() &&
            has(via_interface_class + "_" + name));
}

std::optional<Value> Interpreter::call_class_method(
    InstanceData& instance, const ClassDef& class_def,
    const std::string& member_name, const std::size_t member_offset,
    const bool require_function, const bool bypass_for_interface_dispatch) {
    const auto method_iterator = class_def.methods.find(member_name);
    if (method_iterator == class_def.methods.end()) {
        set_error("WFC0135", "unknown member", member_offset);
        return std::nullopt;
    }
    if (!member_accessible(class_def, method_iterator->second.is_private,
                           bypass_for_interface_dispatch)) {
        set_error("WFC0142", "member is not accessible outside its class",
                  member_offset);
        return std::nullopt;
    }
    if (require_function && !method_iterator->second.is_function) {
        set_error("WFC0122", "a Sub cannot be used in an expression",
                  member_offset);
        return std::nullopt;
    }
    if (constant_expression_) {
        set_error("WFC0074", "constant initializer cannot call a procedure",
                  member_offset);
        return std::nullopt;
    }
    if (require_function && list_indexes_result(method_iterator->second)) {
        return invoke_definition(method_iterator->second, member_name, {},
                                 member_offset, class_def.source, &instance);
    }
    defer_array_arguments_ = true;
    auto arguments = parse_call_argument_list();
    if (!arguments.has_value()) {
        return std::nullopt;
    }
    return invoke_definition(method_iterator->second, member_name,
                             std::move(*arguments), member_offset,
                             class_def.source, &instance);
}

const std::vector<ProcedureParameter>* Interpreter::interface_parameters(
    const std::string& member, const std::size_t count,
    const InstanceData* const instance) const {
    if (instance == nullptr) {
        return nullptr;
    }
    const auto own = class_definitions_.find(instance->class_name);
    if (own == class_definitions_.end()) {
        return nullptr;
    }
    for (const auto& implemented : own->second.implements) {
        const auto face = class_definitions_.find(implemented);
        if (face == class_definitions_.end() ||
            member.rfind(implemented + "_", 0) != 0) {
            continue;
        }
        const std::string name = member.substr(implemented.size() + 1U);
        for (const auto* table :
             {&face->second.methods, &face->second.property_get,
              &face->second.property_let, &face->second.property_set}) {
            const auto found = table->find(name);
            if (found != table->end() &&
                found->second.parameters.size() == count) {
                return &found->second.parameters;
            }
        }
    }
    return nullptr;
}

std::optional<std::string> Interpreter::take_bang_key() {
    if (at_end() || current() != '!' || offset_ + 1 >= source_.size() ||
        !is_identifier_start(source_[offset_ + 1])) {
        return std::nullopt;
    }
    advance();
    std::string key;
    while (!at_end() && is_identifier_part(current())) {
        key.push_back(current());
        advance();
    }
    return key;
}

std::optional<Value> Interpreter::call_default_member_with(
    const ObjectInstance& holder, std::vector<CallArgument> arguments,
    const std::size_t member_offset) {
    if (holder.data->com != nullptr) {
        return com_get_member_with(*holder.data, std::string{}, arguments,
                                   member_offset);
    }
    if (holder.data->native != nullptr &&
        holder.data->class_name == "wfcnative") {
        return native_get_member_with(*holder.data, "_default", arguments,
                                      member_offset);
    }
    const auto held_class = class_definitions_.find(holder.data->class_name);
    if (held_class == class_definitions_.end() ||
        held_class->second.default_member.empty()) {
        set_error("WFC0135", "unknown member", member_offset);
        return std::nullopt;
    }
    const auto& class_def = held_class->second;
    const auto& member = class_def.default_member;
    if (const auto method = class_def.methods.find(member);
        method != class_def.methods.end()) {
        return invoke_definition(method->second, member, std::move(arguments),
                                 member_offset, class_def.source,
                                 holder.data.get());
    }
    if (const auto getter = class_def.property_get.find(member);
        getter != class_def.property_get.end()) {
        return invoke_definition(getter->second, member, std::move(arguments),
                                 member_offset, class_def.source,
                                 holder.data.get());
    }
    set_error("WFC0135", "unknown member", member_offset);
    return std::nullopt;
}

std::optional<Value> Interpreter::call_default_member(
    const ObjectInstance& holder, const std::size_t member_offset) {
    if (holder.data->com != nullptr) {
        return com_default_member(*holder.data, member_offset);
    }
    if (holder.data->native != nullptr &&
        holder.data->class_name == "wfcnative") {
        return native_get_member(*holder.data, "_default", member_offset);
    }
    const auto held_class = class_definitions_.find(holder.data->class_name);
    if (held_class == class_definitions_.end() ||
        held_class->second.default_member.empty()) {
        set_error("WFC0135", "unknown member", member_offset);
        return std::nullopt;
    }
    const auto& default_member = held_class->second.default_member;
    if (held_class->second.methods.contains(default_member)) {
        return call_class_method(*holder.data, held_class->second,
                                 default_member, member_offset,
                                 /*require_function=*/true);
    }
    const auto default_getter =
        held_class->second.property_get.find(default_member);
    if (default_getter != held_class->second.property_get.end()) {
        auto default_arguments = parse_call_argument_list();
        if (!default_arguments.has_value()) {
            return std::nullopt;
        }
        return invoke_definition(default_getter->second, default_member,
                                 std::move(*default_arguments), member_offset,
                                 held_class->second.source, holder.data.get());
    }
    set_error("WFC0135", "unknown member", member_offset);
    return std::nullopt;
}

std::optional<Value> Interpreter::parse_member_access_after_dot(
    const Value base, const std::size_t base_offset,
    const bool require_function, const std::string& via_interface_class) {
    if (!std::holds_alternative<Nothing>(base) &&
        !std::holds_alternative<ObjectInstance>(base)) {
        if (!execute_) {
            // A placeholder from a not-taken branch: parse through it.
            return parse_member_access_after_dot(Value{Nothing{}}, base_offset,
                                                 require_function,
                                                 via_interface_class);
        }
        set_error("WFC0136", "member access requires an object reference",
                  base_offset);
        return std::nullopt;
    }
    skip_horizontal_whitespace();
    const auto member_offset = offset_;
    char type_character{};
    auto member_name = parse_identifier(&type_character);
    if (!member_name.has_value() || type_character != '\0') {
        set_error("WFC0011", "expected member name after '.'", member_offset);
        return std::nullopt;
    }
    if (std::holds_alternative<Nothing>(base)) {
        if (!execute_) {
            // Dry-run parsing of a not-taken branch (REQ-0229): `base`
            // really is `Nothing` here, so unlike every dispatch
            // branch below (which always has a live instance's own
            // class to resolve against, dry-run or not), there is
            // nothing at all to resolve `.member` against. Still
            // parses through an optional `(args)` list, so the source
            // text and each argument's own shape are validated the
            // same as they would be for a live instance, but returns
            // a placeholder `Long` rather than erroring -- matching
            // this evaluator's established convention of not raising
            // a value-dependent runtime error for code that will not
            // actually execute, the same as an arithmetic overflow or
            // division by zero in a dead branch.
            skip_horizontal_whitespace();
            if (!at_end() && current() == '(') {
                if (!parse_call_argument_list().has_value()) {
                    return std::nullopt;
                }
            }
            return Value{Integer{}};
        }
        set_error("WFC0106", "Invalid use of Nothing", base_offset);
        return std::nullopt;
    }
    InstanceData& instance = *std::get<ObjectInstance>(base).data;
    if (instance.com != nullptr) {
        return com_get_member(instance, *member_name, member_offset);
    }
    if (instance.native != nullptr && native_owns(instance, *member_name)) {
        return native_get_member(instance, *member_name, member_offset);
    }
    const auto class_iterator = class_definitions_.find(instance.class_name);
    const ClassDef& class_def = class_iterator->second;
    if (!execute_ &&
        !has_member(instance, class_def, *member_name, via_interface_class)) {
        // A branch that does not run: the variable may hold another object
        // when it does.
        offset_ = member_offset;
        return parse_member_access_after_dot(Value{Nothing{}}, base_offset,
                                             require_function,
                                             via_interface_class);
    }

    // REQ-0233: dispatch through an interface-typed reference resolves
    // to the implementing class's own `InterfaceName_MemberName`, not
    // the bare member name (real VB6's mandatory interface-member
    // naming convention) -- but only when the live instance's own
    // class actually `Implements` that interface; a generic `Object`
    // reference, or one declared as a concrete class the instance
    // simply is, leaves `member_name` untouched and resolves normally.
    // REQ-0233: a `Private` interface-implementation method/property
    // (real VB6 practice -- `Private Sub IShape_Draw()` is the norm,
    // since it should only ever be reachable through the interface
    // reference, not directly) is accessible here despite being
    // `Private`, since reaching it through the interface reference is
    // exactly the sanctioned way to call it.
    bool dispatched_via_interface = false;
    if (!via_interface_class.empty()) {
        for (const auto& implemented : class_def.implements) {
            if (implemented == via_interface_class) {
                member_name = via_interface_class + "_" + *member_name;
                dispatched_via_interface = true;
                break;
            }
        }
    }

    make_new_field(instance, *member_name);
    skip_horizontal_whitespace();
    const bool with_list = !at_end() && current() == '(';
    if (MemberShape shape; is_late_member(instance, class_def, *member_name,
                                          via_interface_class, shape)) {
        // The object itself checks the call. A variable without arguments and
        // an array of the class are read below.
        const bool only_field =
            shape.field != MemberShape::Field::none &&
            (!with_list || (shape.field == MemberShape::Field::typed &&
                            std::holds_alternative<ArrayValue>(
                                instance.fields.variables.at(*member_name))));
        if (!only_field) {
            defer_array_arguments_ = true;
            auto arguments = parse_call_argument_list();
            if (!arguments.has_value()) {
                return std::nullopt;
            }
            return late_member(base, *member_name, kCallRead,
                               std::move(*arguments), nullptr, member_offset);
        }
    }
    if (with_list) {
        const auto list_is_empty = [this] {
            std::size_t at = offset_ + 1U;
            while (at < source_.size() &&
                   (source_[at] == ' ' || source_[at] == '\t')) {
                ++at;
            }
            return at < source_.size() && source_[at] == ')';
        };
        // `obj.Items(1)` where the function Items takes no argument: the
        // list is one for what it returns, as with a property below.
        const auto method = class_def.methods.find(*member_name);
        const bool through_method =
            method != class_def.methods.end() && method->second.is_function &&
            method->second.parameters.empty() && !list_is_empty();
        if (method != class_def.methods.end() && !through_method) {
            return call_class_method(instance, class_def, *member_name,
                                     member_offset, require_function,
                                     dispatched_via_interface);
        }
        // An indexed Property Get (REQ-0205): `obj.Name(args)` reaches
        // the same parenthesized-call shape a method call would, since
        // a class cannot declare both a method and a property under the
        // same name (see scan_class_body's WFC0128 check).
        const auto indexed_getter_iterator =
            through_method ? method : class_def.property_get.find(*member_name);
        if (through_method ||
            indexed_getter_iterator != class_def.property_get.end()) {
            if (!member_accessible(class_def,
                                   indexed_getter_iterator->second.is_private,
                                   dispatched_via_interface)) {
                set_error("WFC0142",
                          "member is not accessible outside its class",
                          member_offset);
                return std::nullopt;
            }
            if (constant_expression_) {
                set_error("WFC0074",
                          "constant initializer cannot call a procedure",
                          member_offset);
                return std::nullopt;
            }
            if (indexed_getter_iterator->second.parameters.empty()) {
                // `obj.Prop(i)` where Prop takes no index: apply the
                // parentheses to the object (or array) it returns.
                auto held = invoke_definition(indexed_getter_iterator->second,
                                              *member_name, {}, member_offset,
                                              class_def.source, &instance);
                if (!held.has_value()) {
                    return std::nullopt;
                }
                if (const auto* holder = std::get_if<ObjectInstance>(&*held)) {
                    const auto held_class =
                        class_definitions_.find(holder->data->class_name);
                    if (held_class != class_definitions_.end() &&
                        !held_class->second.default_member.empty()) {
                        const auto& default_member =
                            held_class->second.default_member;
                        if (held_class->second.methods.contains(
                                default_member)) {
                            return call_class_method(
                                *holder->data, held_class->second,
                                default_member, member_offset,
                                /*require_function=*/true);
                        }
                        const auto default_getter =
                            held_class->second.property_get.find(
                                default_member);
                        if (default_getter !=
                            held_class->second.property_get.end()) {
                            auto default_arguments = parse_call_argument_list();
                            if (!default_arguments.has_value()) {
                                return std::nullopt;
                            }
                            return invoke_definition(
                                default_getter->second, default_member,
                                std::move(*default_arguments), member_offset,
                                held_class->second.source, holder->data.get());
                        }
                    }
                } else if (std::holds_alternative<ArrayValue>(*held)) {
                    return parse_array_index(*held);
                }
                if (!execute_) {
                    // A not-taken branch: the getter returned only a
                    // placeholder, so parse through the parentheses.
                    if (!parse_call_argument_list().has_value()) {
                        return std::nullopt;
                    }
                    return Value{Empty{}};
                }
                set_error("WFC0135", "unknown member", member_offset);
                return std::nullopt;
            }
            auto arguments = parse_call_argument_list();
            if (!arguments.has_value()) {
                return std::nullopt;
            }
            return invoke_definition(indexed_getter_iterator->second,
                                     *member_name, std::move(*arguments),
                                     member_offset, class_def.source,
                                     &instance);
        }
        {
            // REQ-0251: `obj.arrayField(i)`.
            const auto array_field =
                instance.fields.variables.find(*member_name);
            if (array_field != instance.fields.variables.end() &&
                std::holds_alternative<ArrayValue>(array_field->second)) {
                const auto field_def_iterator =
                    class_def.fields.find(*member_name);
                if (field_def_iterator != class_def.fields.end() &&
                    !member_accessible(class_def,
                                       field_def_iterator->second.is_private)) {
                    set_error("WFC0142",
                              "member is not accessible outside its class",
                              member_offset);
                    return std::nullopt;
                }
                return parse_array_index(
                    array_field->second,
                    instance.fields.auto_new_variables.contains(*member_name));
            }
            // `obj.collectionField(key)`: the default member of the object
            // the field holds.
            if (array_field != instance.fields.variables.end() &&
                std::holds_alternative<ObjectInstance>(array_field->second)) {
                const auto field_def_iterator =
                    class_def.fields.find(*member_name);
                if (field_def_iterator != class_def.fields.end() &&
                    !member_accessible(class_def,
                                       field_def_iterator->second.is_private)) {
                    set_error("WFC0142",
                              "member is not accessible outside its class",
                              member_offset);
                    return std::nullopt;
                }
                return call_default_member(
                    std::get<ObjectInstance>(array_field->second),
                    member_offset);
            }
        }
        set_error("WFC0135", "unknown member", member_offset);
        return std::nullopt;
    }
    const auto getter_iterator = class_def.property_get.find(*member_name);
    if (getter_iterator != class_def.property_get.end()) {
        if (!member_accessible(class_def, getter_iterator->second.is_private,
                               dispatched_via_interface)) {
            set_error("WFC0142", "member is not accessible outside its class",
                      member_offset);
            return std::nullopt;
        }
        return invoke_definition(getter_iterator->second, *member_name, {},
                                 member_offset, class_def.source, &instance);
    }
    // `obj.Method` / `Call obj.Method` with no parentheses (REQ-0217):
    // a zero-argument dotted method call, checked after Property Get
    // (a class cannot declare both a method and a property under the
    // same name) and before a field, matching the with-parens branch
    // above's own method-then-property-then-unknown order.
    // call_class_method's own parse_call_argument_list tolerates the
    // missing '(' as zero arguments (REQ-0213), rejecting it with
    // WFC0072 if the method actually requires one or more.
    const auto method_iterator = class_def.methods.find(*member_name);
    if (method_iterator != class_def.methods.end()) {
        return call_class_method(instance, class_def, *member_name,
                                 member_offset, require_function,
                                 dispatched_via_interface);
    }
    const auto field_iterator = instance.fields.variables.find(*member_name);
    if (field_iterator != instance.fields.variables.end()) {
        const auto field_def_iterator = class_def.fields.find(*member_name);
        if (field_def_iterator != class_def.fields.end() &&
            !member_accessible(class_def,
                               field_def_iterator->second.is_private)) {
            set_error("WFC0142", "member is not accessible outside its class",
                      member_offset);
            return std::nullopt;
        }
        if (std::holds_alternative<ArrayValue>(field_iterator->second)) {
            const auto after_name = offset_;
            skip_horizontal_whitespace();
            if (!at_end() && current() == '(') {
                return parse_array_index(
                    field_iterator->second,
                    instance.fields.auto_new_variables.contains(*member_name));
            }
            offset_ = after_name;
        }
        if (instance.fields.variant_variables.contains(*member_name)) {
            note_variant_value(field_iterator->second);
        }
        return field_iterator->second;
    }
    set_error("WFC0135", "unknown member", member_offset);
    return std::nullopt;
}

}  // namespace wfc::detail
