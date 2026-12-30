// Calls of members found by name at run time, see member_call.hpp.

#include "member_call.hpp"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <utility>

namespace wfc::detail {

namespace {

using Parameters = std::vector<ProcedureParameter>;

// Puts arguments given by name in the order of the parameters.
[[nodiscard]] Integer order_by_name(const Parameters& parameters,
                                    const std::size_t count, const bool library,
                                    std::vector<CallArgument>& arguments) {
    if (std::none_of(
            arguments.begin(), arguments.end(),
            [](const CallArgument& one) { return !one.name.empty(); })) {
        return 0;
    }
    std::vector<CallArgument> ordered;
    std::vector<bool> given;
    for (auto& argument : arguments) {
        std::size_t at = ordered.size();
        if (!argument.name.empty()) {
            at = 0;
            while (at < count && (parameters[at].is_param_array ||
                                  parameters[at].name != argument.name)) {
                ++at;
            }
            if (at == count) {
                return 448;
            }
            if (at < given.size() && given[at]) {
                return library ? 450 : 448;
            }
        }
        while (ordered.size() <= at) {
            ordered.push_back(CallArgument{Value{Empty{}}, nullptr, true});
            given.push_back(false);
        }
        ordered[at] = std::move(argument);
        ordered[at].name.clear();
        given[at] = true;
    }
    for (std::size_t i = 0; i < given.size() && i < count; ++i) {
        if (!given[i] && !parameters[i].is_optional &&
            !parameters[i].is_param_array) {
            return 450;
        }
    }
    arguments = std::move(ordered);
    return 0;
}

// Whether the arguments fit the first `count` parameters.
[[nodiscard]] Integer check_count(const Parameters& parameters,
                                  const std::size_t count, const bool library,
                                  std::vector<CallArgument>& arguments) {
    const bool rest = count > 0U && parameters[count - 1U].is_param_array;
    if (!rest && arguments.size() > count) {
        return 450;
    }
    for (std::size_t i = 0; i < count; ++i) {
        const auto& parameter = parameters[i];
        if (parameter.is_optional || parameter.is_param_array) {
            continue;
        }
        if (i >= arguments.size()) {
            return library ? 450 : 449;
        }
        if (arguments[i].omitted) {
            if (!library || !parameter.is_variant) {
                return 449;
            }
            arguments[i] =
                CallArgument{Value{ErrorValue{kMissingArgument}}, nullptr};
        }
    }
    return 0;
}

// Whether each variable given for a ByRef parameter of a fixed type is of that
// type. A Variant is not, whatever it holds; a value is converted. An object
// parameter takes only objects.
[[nodiscard]] bool targets_fit(const Parameters& parameters,
                               const std::vector<CallArgument>& arguments) {
    for (std::size_t i = 0; i < parameters.size() && i < arguments.size();
         ++i) {
        const auto& parameter = parameters[i];
        const auto& argument = arguments[i];
        if (parameter.is_object_reference && !argument.omitted &&
            !argument.lent_array &&
            !std::holds_alternative<ObjectInstance>(argument.value) &&
            !std::holds_alternative<Nothing>(argument.value)) {
            return false;
        }
        if (parameter.by_val || parameter.is_variant ||
            parameter.is_param_array || parameter.is_array_parameter ||
            argument.byref_target == nullptr || argument.omitted ||
            argument.lent_array || argument.unknown_target) {
            continue;
        }
        if (parameter.is_object_reference
                ? !argument.declared_target
                : !argument.typed_target ||
                      argument.value.index() != parameter.type_index) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] Integer plan_call(const MemberShape& shape, const int flags,
                                std::vector<CallArgument>& arguments,
                                MemberPlan& plan) {
    constexpr Integer no_member = 438;
    constexpr Integer wrong_kind = 450;
    constexpr Integer not_settable = 451;
    const bool valid =
        (flags >= kCallMethod && flags <= kCallLet) || flags == kCallSet;
    if (!valid || !shape.known()) {
        return no_member;
    }
    plan = MemberPlan{};
    const Parameters* chosen = nullptr;
    if (flags == kCallLet || flags == kCallSet) {
        const bool is_let = flags == kCallLet;
        const Parameters* const own = is_let ? shape.let : shape.set;
        const Parameters* const other = is_let ? shape.set : shape.let;
        if (own != nullptr) {
            plan.access = is_let ? MemberAccess::let : MemberAccess::set;
            chosen = own;
        } else if (shape.field != MemberShape::Field::none) {
            plan.access = MemberAccess::field;
            if (shape.library) {
                return !is_let && shape.field == MemberShape::Field::typed
                           ? no_member
                           : Integer{0};
            }
            if (!arguments.empty()) {
                plan.through = true;
            } else if (is_let) {
                plan.through = shape.field == MemberShape::Field::object;
            } else if (shape.field == MemberShape::Field::typed) {
                return not_settable;
            }
            return 0;
        } else if (shape.methods_only) {
            return no_member;
        } else if (shape.library) {
            return is_let && shape.get != nullptr ? wrong_kind : no_member;
        } else if (is_let && shape.get != nullptr && shape.get->empty() &&
                   other == nullptr) {
            // Read only: the value is one for the object it gives.
            plan = MemberPlan{MemberAccess::get, true};
            return 0;
        } else {
            return wrong_kind;
        }
        const std::size_t count = chosen->empty() ? 0U : chosen->size() - 1U;
        if (const auto problem =
                order_by_name(*chosen, count, shape.library, arguments);
            problem != 0) {
            return problem;
        }
        if (count == 0U && !arguments.empty()) {
            if (shape.get == nullptr || !shape.get->empty()) {
                return wrong_kind;
            }
            plan = MemberPlan{MemberAccess::get, true};
            return 0;
        }
        return check_count(*chosen, count, shape.library, arguments);
    }
    const bool wants_method = (flags & kCallMethod) != 0;
    const bool wants_get = (flags & kCallGet) != 0;
    if (shape.method != nullptr && wants_method) {
        chosen = shape.method;
        plan.access = MemberAccess::method;
    } else if (shape.get != nullptr &&
               (shape.methods_only ? wants_method : wants_get)) {
        chosen = shape.get;
        plan.access = MemberAccess::get;
    } else if (shape.field != MemberShape::Field::none && wants_get) {
        plan.access = MemberAccess::field;
        plan.through = !arguments.empty();
        return 0;
    } else {
        return shape.library || shape.field != MemberShape::Field::none
                   ? no_member
                   : wrong_kind;
    }
    if (const auto problem =
            order_by_name(*chosen, chosen->size(), shape.library, arguments);
        problem != 0) {
        return problem;
    }
    if (chosen->empty() && !arguments.empty() &&
        (plan.access == MemberAccess::get || wants_get)) {
        plan.through = true;
        return 0;
    }
    return check_count(*chosen, chosen->size(), shape.library, arguments);
}

}  // namespace

Integer plan_member_call(const MemberShape& shape, const int flags,
                         std::vector<CallArgument>& arguments,
                         MemberPlan& plan) {
    if (const Integer problem = plan_call(shape, flags, arguments, plan);
        problem != 0) {
        return problem;
    }
    if (shape.library || plan.through || plan.access == MemberAccess::field) {
        return 0;
    }
    const Parameters* const chosen =
        plan.access == MemberAccess::method ? shape.method
        : plan.access == MemberAccess::get  ? shape.get
        : plan.access == MemberAccess::let  ? shape.let
                                            : shape.set;
    return chosen == nullptr || targets_fit(*chosen, arguments) ? 0 : 13;
}

Integer raised_error_number(const Integer number) {
    if (number >= 0) {
        return number > 0xFFFF ? 5 : number;
    }
    const auto code = static_cast<std::uint32_t>(number);
    if ((code & 0xFFFF0000U) == 0x800A0000U) {
        return static_cast<Integer>(code & 0xFFFFU);
    }
    // Measured (raised-hresults.txt of the call-by-name probe).
    static constexpr std::pair<std::uint32_t, Integer> known[] = {
#include "raised_errors.inc"
    };
    const auto* const found =
        std::find_if(std::begin(known), std::end(known),
                     [code](const auto& one) { return one.first == code; });
    return found != std::end(known) ? found->second : number;
}

Integer automation_error_number(const Integer number) {
    const Integer raised = raised_error_number(number);
    return raised < 0 ? 440 : raised;
}

MemberShape Interpreter::shape_of_member(const InstanceData& instance,
                                         const ClassDef& class_def,
                                         const std::string& member,
                                         const bool own_class) const {
    MemberShape shape;
    const auto parameters_in =
        [&](const std::unordered_map<std::string, ProcedureDef>& table)
        -> const std::vector<ProcedureParameter>* {
        const auto found = table.find(member);
        return found == table.end() ||
                       (!own_class &&
                        (found->second.is_private || found->second.is_friend))
                   ? nullptr
                   : &found->second.parameters;
    };
    shape.method = parameters_in(class_def.methods);
    shape.get = parameters_in(class_def.property_get);
    shape.let = parameters_in(class_def.property_let);
    shape.set = parameters_in(class_def.property_set);
    const auto field = class_def.fields.find(member);
    if (field != class_def.fields.end() &&
        (own_class || !field->second.is_private) &&
        instance.fields.variables.contains(member)) {
        shape.field = instance.fields.object_variables.contains(member)
                          ? MemberShape::Field::object
                      : instance.fields.variant_variables.contains(member)
                          ? MemberShape::Field::variant
                          : MemberShape::Field::typed;
    }
    shape.methods_only = instance.class_name == "collection";
    shape.library = shape.methods_only ||
                    is_library_collection(instance.class_name) ||
                    instance.class_name.starts_with("wfc");
    return shape;
}

bool Interpreter::late_value_fits(Value& value, const bool to_variant,
                                  const std::size_t offset) {
    if (std::holds_alternative<ObjectInstance>(value)) {
        if (let_value(value, offset)) {
            return true;
        }
        if (to_variant || runtime_error_number() == 0) {
            return false;
        }
        // Measured: a typed value takes the default property of the object,
        // and one that cannot be read is a type mismatch.
        return raise_runtime(13, vb_error_description(13), offset);
    }
    return !std::holds_alternative<Nothing>(value) ||
           raise_runtime(13, vb_error_description(13), offset);
}

std::optional<Value> Interpreter::late_field(
    InstanceData& instance, const std::string& member, const MemberShape& shape,
    const int flags, const Value* const assigned, const std::size_t offset) {
    const MemberShape::Field kind = shape.field;
    Value& field = instance.fields.variables.at(member);
    if (assigned == nullptr) {
        make_new_field(instance, member);
        if (kind == MemberShape::Field::variant) {
            note_variant_value(field);
        }
        return field;
    }
    Value value = *assigned;
    if (flags == kCallSet) {
        if (!set_takes(value, offset)) {
            return std::nullopt;
        }
        const auto declared = instance.fields.object_class_names.find(member);
        if (!assign_field_reference(
                instance, member, field,
                declared != instance.fields.object_class_names.end()
                    ? declared->second
                    : std::string{},
                std::move(value), offset)) {
            return std::nullopt;
        }
        return Value{Empty{}};
    }
    if (kind == MemberShape::Field::variant) {
        if (!let_value(value, offset) || !terminate_if_last_reference(field)) {
            return std::nullopt;
        }
        field = copy_if_udt(std::move(value));
        return Value{Empty{}};
    }
    if (std::holds_alternative<Null>(value) ||
        std::holds_alternative<ArrayValue>(field)) {
        static_cast<void>(raise_runtime(13, vb_error_description(13), offset));
        return std::nullopt;
    }
    if (!late_value_fits(value, false, offset) ||
        !coerce_numeric_value(value, field.index(), offset)) {
        return std::nullopt;
    }
    if (value.index() != field.index()) {
        static_cast<void>(raise_runtime(13, vb_error_description(13), offset));
        return std::nullopt;
    }
    if (const auto fixed = instance.fields.fixed_string_lengths.find(member);
        fixed != instance.fields.fixed_string_lengths.end()) {
        if (auto* const text = std::get_if<std::string>(&value)) {
            fit_to_units(*text, fixed->second);
        }
    }
    field = std::move(value);
    return Value{Empty{}};
}

std::optional<Value> Interpreter::late_default_member(
    const Value& holder, const int flags, std::vector<CallArgument> arguments,
    const Value* const assigned, const bool empty_field,
    const std::size_t offset) {
    if (std::holds_alternative<Nothing>(holder)) {
        // An Object variable without an object, and a value for it.
        const Integer number = empty_field ? 91 : 438;
        static_cast<void>(
            raise_runtime(number, vb_error_description(number), offset));
        return std::nullopt;
    }
    if (!std::holds_alternative<ObjectInstance>(holder)) {
        static_cast<void>(
            raise_runtime(451, vb_error_description(451), offset));
        return std::nullopt;
    }
    return late_member(holder, {}, flags, std::move(arguments), assigned,
                       offset);
}

std::optional<Value> Interpreter::late_member(
    const Value& object, std::string member, const int flags,
    std::vector<CallArgument> arguments, const Value* const assigned,
    const std::size_t offset) {
    // The object stays alive while its member runs.
    const auto keep = std::get<ObjectInstance>(object).data;
    InstanceData& instance = *keep;
    const auto fail = [&](const Integer number) -> std::optional<Value> {
        static_cast<void>(
            raise_runtime(number, vb_error_description(number), offset));
        return std::nullopt;
    };
    // A whole array is lent only to a procedure of the interpreter.
    const auto copy_lent = [&arguments] {
        for (auto& argument : arguments) {
            if (argument.lent_array) {
                argument.value = *argument.byref_target;
                argument.lent_array = false;
            }
        }
    };
    if (instance.com != nullptr) {
        copy_lent();
        if (flags == kCallRead) {
            return com_get_member_with(instance, member, arguments, offset);
        }
        if (assigned != nullptr) {
            arguments.push_back(CallArgument{*assigned, nullptr});
        }
        return com_call_by_name(instance, member, flags, arguments, offset);
    }
    NativeFailure failure;
    bool loose = false;
    const auto finish = [&](const bool known,
                            Value result) -> std::optional<Value> {
        if (!known) {
            return fail(438);
        }
        if (loose && failure.number == -1) {
            return std::nullopt;  // a control: the error is already there
        }
        if (failure.number != 0) {
            static_cast<void>(raise_failure(failure, offset));
            return std::nullopt;
        }
        return result;
    };
    if (instance.native != nullptr && native_owns(instance, member)) {
        copy_lent();
        MemberShape shape;
        if (!instance.native->member_shape(member, shape)) {
            // A form or a control: it does not say what its members are.
            loose = true;
            const std::string name = member.empty() ? "_default" : member;
            if (assigned != nullptr) {
                const bool known = instance.native->put(*this, name, arguments,
                                                        *assigned, failure);
                return finish(known, Value{Empty{}});
            }
            Value result{Empty{}};
            const bool known =
                instance.native->get(*this, name, arguments, result, failure);
            return finish(known, std::move(result));
        }
        MemberPlan plan;
        if (const Integer problem =
                plan_member_call(shape, flags, arguments, plan);
            problem != 0) {
            return fail(problem);
        }
        Value result{Empty{}};
        if (plan.through) {
            std::vector<CallArgument> none;
            const bool known = instance.native->call(
                *this, member, plan.access, none, nullptr, result, failure);
            auto holder = finish(known, std::move(result));
            if (!holder.has_value()) {
                return std::nullopt;
            }
            if (const auto* const array = std::get_if<ArrayValue>(&*holder);
                array != nullptr && shape.library && assigned == nullptr) {
                return late_element(*array, arguments, offset);
            }
            return late_default_member(
                *holder, flags, std::move(arguments), assigned,
                plan.access == MemberAccess::field && arguments.empty(),
                offset);
        }
        Value value = assigned != nullptr ? *assigned : Value{Empty{}};
        if (flags == kCallLet && !shape.methods_only) {
            const bool to_variant =
                plan.access == MemberAccess::field
                    ? shape.field == MemberShape::Field::variant
                    : shape.let->back().is_variant;
            if (plan.access == MemberAccess::field && to_variant
                    ? !let_value(value, offset)
                    : !late_value_fits(value, to_variant, offset)) {
                return std::nullopt;
            }
            if (!to_variant && std::holds_alternative<Null>(value)) {
                return fail(13);
            }
        } else if (flags == kCallSet) {
            const bool takes_object = plan.access == MemberAccess::field ||
                                      !shape.set->back().is_variant;
            if (takes_object && !set_takes(value, offset)) {
                return std::nullopt;
            }
        }
        const bool known = instance.native->call(
            *this, member, plan.access, arguments,
            assigned != nullptr ? &value : nullptr, result, failure);
        return finish(known, std::move(result));
    }
    const auto found = class_definitions_.find(instance.class_name);
    if (found == class_definitions_.end()) {
        return fail(438);
    }
    const ClassDef& class_def = found->second;
    if (member.empty()) {
        member = class_def.default_member;
    }
    const MemberShape shape = shape_of_member(
        instance, class_def, member, current_class_def() == &class_def);
    MemberPlan plan;
    if (const Integer problem = plan_member_call(shape, flags, arguments, plan);
        problem != 0) {
        return fail(problem);
    }
    const auto run = [&](const MemberAccess access,
                         std::vector<CallArgument> list) {
        const auto& table =
            access == MemberAccess::method ? class_def.methods
            : access == MemberAccess::get  ? class_def.property_get
            : access == MemberAccess::let  ? class_def.property_let
                                           : class_def.property_set;
        return invoke_definition(table.at(member), member, std::move(list),
                                 offset, class_def.source, &instance);
    };
    if (plan.through) {
        make_new_field(instance, member);
        auto holder =
            plan.access == MemberAccess::field
                ? std::optional<Value>(instance.fields.variables.at(member))
                : run(plan.access, {});
        if (!holder.has_value()) {
            return std::nullopt;
        }
        copy_lent();
        if (const auto* const array = std::get_if<ArrayValue>(&*holder);
            array != nullptr && shape.library && assigned == nullptr) {
            return late_element(*array, arguments, offset);
        }
        return late_default_member(
            *holder, flags, std::move(arguments), assigned,
            plan.access == MemberAccess::field && arguments.empty(), offset);
    }
    if (plan.access == MemberAccess::field) {
        return late_field(instance, member, shape, flags, assigned, offset);
    }
    if (assigned != nullptr) {
        Value value = *assigned;
        const auto& definition = plan.access == MemberAccess::let
                                     ? class_def.property_let.at(member)
                                     : class_def.property_set.at(member);
        const bool to_variant = !definition.parameters.empty() &&
                                definition.parameters.back().is_variant;
        if (plan.access == MemberAccess::let) {
            if (shape.library ? !let_value(value, offset)
                              : !late_value_fits(value, to_variant, offset)) {
                return std::nullopt;
            }
            if (!to_variant && std::holds_alternative<Null>(value)) {
                return fail(13);
            }
        } else if (!to_variant && !std::holds_alternative<Nothing>(value) &&
                   !std::holds_alternative<ObjectInstance>(value)) {
            if (!shape.library || shape.let == nullptr) {
                return fail(13);
            }
            plan.access = MemberAccess::let;  // the Dictionary takes any value
        }
        // The value is the last one, whatever was left out before it.
        while (arguments.size() + 1U < definition.parameters.size()) {
            arguments.push_back(CallArgument{Value{Empty{}}, nullptr, true});
        }
        arguments.push_back(CallArgument{std::move(value), nullptr});
    }
    return run(plan.access, std::move(arguments));
}

int Interpreter::late_put_kind(const InstanceData& instance,
                               const std::string& member,
                               const Value& value) const {
    const bool is_object = std::holds_alternative<ObjectInstance>(value) ||
                           std::holds_alternative<Nothing>(value);
    MemberShape shape;
    if (const auto found = class_definitions_.find(instance.class_name);
        found != class_definitions_.end()) {
        shape = shape_of_member(
            instance, found->second,
            member.empty() ? found->second.default_member : member, false);
    }
    if (shape.let != nullptr && shape.set == nullptr) {
        return kCallLet;
    }
    if (shape.set != nullptr && shape.let == nullptr) {
        return kCallSet;
    }
    return is_object && shape.field != MemberShape::Field::typed ? kCallSet
                                                                 : kCallLet;
}

std::optional<Value> Interpreter::late_element(
    const ArrayValue& array, const std::vector<CallArgument>& arguments,
    const std::size_t offset) {
    std::vector<std::pair<Integer, std::size_t>> indices;
    for (const auto& argument : arguments) {
        const auto index = coerce_long(argument.value, offset);
        if (!index.has_value()) {
            return std::nullopt;
        }
        indices.emplace_back(*index, offset);
    }
    if (indices.size() != std::max<std::size_t>(array.dimensions.size(), 1U)) {
        static_cast<void>(raise_runtime(9, vb_error_description(9), offset));
        return std::nullopt;
    }
    const auto at = array_flat_offset(array, indices);
    if (!at.has_value()) {
        return std::nullopt;
    }
    return array.elements.at(*at);
}

std::optional<Value> Interpreter::call_by_name(
    std::vector<CallArgument>& arguments, const std::size_t offset) {
    if (arguments.size() < 3U) {
        set_error("WFC0072", "function received the wrong number of arguments",
                  offset);
        return std::nullopt;
    }
    if (!execute_) {
        return Value{Empty{}};
    }
    const auto fail = [&](const Integer number) -> std::optional<Value> {
        static_cast<void>(
            raise_runtime(number, runtime_error_message(number), offset));
        return std::nullopt;
    };
    // The name may be any value that is text, the call type any number.
    const Value& named = arguments[1].value;
    double call_type = 0.0;
    bool typed = !std::holds_alternative<ObjectInstance>(named) &&
                 !std::holds_alternative<Nothing>(named) &&
                 !std::holds_alternative<Null>(named) &&
                 !std::holds_alternative<ArrayValue>(named);
    if (const auto* text = std::get_if<std::string>(&arguments[2].value)) {
        const auto number = parse_numeric_string(*text);
        typed = typed && number.status == NumericStringStatus::valid;
        call_type = number.value;
    } else if (is_number(arguments[2].value)) {
        call_type = as_double(arguments[2].value);
    } else {
        typed = false;
    }
    if (!typed) {
        return fail(13);
    }
    const Value object = arguments[0].value;
    const auto* const holder = std::get_if<ObjectInstance>(&object);
    if (holder == nullptr) {
        return fail(5);
    }
    std::string member = render(named);
    for (auto& c : member) {
        c = ascii_lower(c);
    }
    const int kind = static_cast<int>(call_type);
    std::vector<CallArgument> given(
        std::make_move_iterator(arguments.begin() + 3),
        std::make_move_iterator(arguments.end()));
    if (holder->data->com != nullptr) {
        return com_call_by_name(*holder->data, member, kind, given, offset);
    }
    std::optional<Value> assigned;
    if (kind == kCallLet || kind == kCallSet) {
        if (given.empty()) {
            return fail(446);
        }
        assigned = given.back().lent_array ? *given.back().byref_target
                                           : std::move(given.back().value);
        given.pop_back();
    }
    auto result =
        late_member(object, std::move(member), kind, std::move(given),
                    assigned.has_value() ? &*assigned : nullptr, offset);
    if (result.has_value()) {
        return result;
    }
    // Of the error only the number is kept.
    const Integer number = runtime_error_number();
    if (number == 0) {
        return std::nullopt;  // not one that a program can handle
    }
    return fail(automation_error_number(number));
}

bool Interpreter::is_late_member(const InstanceData& instance,
                                 const ClassDef& class_def,
                                 const std::string& member,
                                 const std::string& declared_class,
                                 MemberShape& shape) {
    if (!execute_ || constant_expression_ || !declared_class.empty() ||
        instance.native != nullptr || class_def.is_udt ||
        &instance == current_instance()) {
        return false;
    }
    shape = shape_of_member(instance, class_def, member,
                            current_class_def() == &class_def);
    return shape.known();
}

bool Interpreter::assignment_follows() const {
    const auto past_blanks = [this](std::size_t at) {
        while (at < source_.size() &&
               (source_[at] == ' ' || source_[at] == '\t')) {
            ++at;
        }
        return at;
    };
    std::size_t at = past_blanks(offset_);
    if (at < source_.size() && source_[at] == '(') {
        std::size_t depth = 0;
        bool in_string = false;
        for (; at < source_.size(); ++at) {
            const char ch = source_[at];
            if (ch == '\r' || ch == '\n') {
                return false;
            }
            if (ch == '"') {
                in_string = !in_string;
            } else if (!in_string && ch == '(') {
                ++depth;
            } else if (!in_string && ch == ')' && --depth == 0U) {
                ++at;
                break;
            }
        }
        at = past_blanks(at);
    }
    return at < source_.size() && source_[at] == '=';
}

bool Interpreter::parse_late_assignment(const Value& object,
                                        const std::string& member,
                                        const int flags,
                                        const std::size_t offset) {
    skip_horizontal_whitespace();
    auto arguments = parse_call_argument_list();
    if (!arguments.has_value()) {
        return false;
    }
    skip_horizontal_whitespace();
    if (!consume('=')) {
        set_error("WFC0014", "expected assignment operator", offset_);
        return false;
    }
    skip_horizontal_whitespace();
    const auto value = parse_expression();
    return value.has_value() &&
           late_member(object, member, flags, std::move(*arguments), &*value,
                       offset)
               .has_value();
}

}  // namespace wfc::detail
