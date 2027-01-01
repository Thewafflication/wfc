#include "lower.hpp"

#include "../interpreter/library_constants.hpp"
#include "../interpreter/vb_numeric.hpp"
#include "../interpreter/vb_text.hpp"
#include "../interpreter/vb_value.hpp"

#include "library.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>
#include <optional>
#include <set>
#include <utility>

namespace wfc::compiler {

namespace {

using ir::Check;
using ir::Condition;
using ir::Opcode;
using ir::Operand;
using ir::OperandKind;
using ir::Service;

struct LowerFailure final {
    std::string message;
    Position at;
};

[[noreturn]] void fail(const std::string& message, const Position at) {
    throw LowerFailure{message, at};
}

// A value and its VB type. A string value may be a temporary that this
// statement owns (it is released at the end of the statement).
struct Value final {
    Operand operand;
    VbType type{VbType::none};
    int cls{-1};  // the class when type is object (-1: any, or Nothing)
    // A Variant handle read from a variable declared as an object: as a value
    // it is the default member of the object, and Nothing has none (error 91).
    bool is_reference{};
    // A constant that is a Variant at run time: 'c' a Currency (the operand
    // holds its ten-thousandths), 'd' a Date (the bits of its serial). Only
    // `fold` makes these; `constant_value` turns one into a Variant.
    char constant{};
};

struct Variable final {
    Operand operand;
    VbType type{VbType::none};  // the element type of an array
    bool is_array{};
    // The index of the user-defined type when type is record, of the class
    // when type is object (-1: late bound).
    int udt{-1};
    // `Dim x As New Class`: created on first use; of an array, its elements.
    // An array that is a parameter makes none, whatever the caller declared.
    bool auto_new{};
    std::string event_prefix;  // a WithEvents variable: "name_"
    int fixed{};               // `String * n`: the length
    char coerce{};  // a Variant that keeps a type: 'd' Date, 'c' Currency, 'm'
                    // Decimal, 'o' an object
    std::string com_class{};  // its class, when com_class_of has that
    int object_cls{-1};       // an object held as a Variant: its declared class
    // The result of a function declared `As Byte()`, held as a Variant: the
    // type of the elements.
    std::optional<ir::ArrayResult> array_result{};
    // A ByRef Variant parameter: it may stand for an array of the caller.
    bool may_be_lent{};
    // `As New` with a class of the runtime (StdFont): what to make.
    std::string new_class{};
};

// The type a Variant variable keeps: Date, Currency and Decimal values are
// converted when they are stored.
[[nodiscard]] char coerce_kind(const std::string& type_name) {
    if (type_name == "date") {
        return 'd';
    }
    if (type_name == "currency") {
        return 'c';
    }
    if (type_name == "decimal") {
        return 'm';
    }
    // `As Object` and the classes of the runtime: held as a Variant.
    return type_name.empty() || type_name == "variant" ? '\0' : 'o';
}

// The type of the elements of an array; `coerce` is that of a Variant element.
[[nodiscard]] ir::ArrayResult array_result_of(const VbType type,
                                              const char coerce,
                                              const bool any_object) {
    switch (type) {
        case VbType::boolean:
            return ir::ArrayResult::boolean;
        case VbType::byte:
            return ir::ArrayResult::byte;
        case VbType::integer:
            return ir::ArrayResult::integer;
        case VbType::long_integer:
            return ir::ArrayResult::long_integer;
        case VbType::single_precision:
            return ir::ArrayResult::single_precision;
        case VbType::double_precision:
            return ir::ArrayResult::double_precision;
        case VbType::string:
            return ir::ArrayResult::string;
        case VbType::variant:
            switch (coerce) {
                case 'd':
                    return ir::ArrayResult::date;
                case 'c':
                    return ir::ArrayResult::currency;
                case '\0':
                    return ir::ArrayResult::variant;
                default:
                    return any_object ? ir::ArrayResult::object
                                      : ir::ArrayResult::other;
            }
        default:
            return ir::ArrayResult::other;
    }
}

// The type of the elements of the array that the function gives.
[[nodiscard]] ir::ArrayResult array_result_of(const Procedure& procedure) {
    return array_result_of(procedure.element_type,
                           coerce_kind(procedure.element_type_name),
                           procedure.element_type_name == "object");
}

// The letter of the type of a ByRef parameter in the class records: a variable
// given to it must have that type ('\0': any will do).
[[nodiscard]] char reference_letter(const Parameter& parameter) {
    if (parameter.by_value || parameter.is_array || parameter.is_param_array) {
        return '\0';
    }
    switch (parameter.type) {
        case VbType::boolean:
            return 'q';
        case VbType::byte:
            return 'b';
        case VbType::integer:
            return 'i';
        case VbType::long_integer:
            return 'l';
        case VbType::single_precision:
            return 'f';
        case VbType::double_precision:
            return 'd';
        case VbType::string:
            return 's';
        case VbType::object:
            return 'o';
        case VbType::variant: {
            const char kind = coerce_kind(parameter.type_name);
            return kind == 'd' ? 't' : kind;
        }
        default:
            return '\0';
    }
}

// A field of a user-defined type or a class and where it lies.
// The mark on the offset of a Variant handle among the offsets of the
// Strings of a record.
constexpr std::int64_t kVariantMark = 0x40000000;
constexpr std::int64_t kArrayMark = 0x20000000;  // a dynamic array handle

struct FieldInfo final {
    std::string name;
    std::string spelling;  // as written (debuggers)
    VbType type{VbType::none};
    int udt{-1};
    std::int64_t offset{};
    bool is_array{};
    bool dynamic{};  // an array dimensioned later: a handle
    bool is_public{};
    bool auto_new{};
    bool with_events{};
    char coerce{};                // see Variable
    int fixed{};                  // `String * n`: the length
    std::int64_t lower{};         // an array inside a record: first index,
    std::int64_t count{1};        // number of elements,
    std::int64_t element_size{};  // and the size of an element
    std::string com_class{};      // see Variable
    int object_cls{-1};           // see Variable
    std::string new_class{};      // see Variable
};

struct UdtInfo final {
    std::string name;
    std::string spelling;
    std::vector<FieldInfo> fields;
    std::int64_t size{};  // a multiple of 8
    // Offsets of the String handles inside, nested records included.
    std::vector<std::int64_t> string_offsets;
};

// A local record with String fields: they are released when the procedure
// ends.
struct OwnedRecord final {
    Operand slot;
    int udt{-1};
};

[[nodiscard]] Service assign_service(const VbType type) {
    return type == VbType::string    ? Service::string_assign
           : type == VbType::variant ? Service::variant_assign
                                     : Service::object_assign;
}

// Consecutive slots that hold handles for one statement.
struct Hold final {
    ir::Service release{ir::Service::string_release};
    std::vector<Operand> slots;
};

// A handle held by a variable of the procedure: released when it ends.
struct Owned final {
    Operand slot;
    ir::Service release{ir::Service::string_release};
};

struct Signature final {
    int index{};
    std::vector<Parameter> parameters;
    VbType return_type{VbType::none};
    int return_cls{-1};  // the class of an object result
    bool is_function{};
    // The classes of the parameters that are objects (-1 elsewhere).
    std::vector<int> parameter_cls;
    int owner{-1};  // the class it is a member of
};

// A compiled class: the layout of its fields behind the object header, its
// members and its record in the image.
struct ClassInfo final {
    std::string name;
    const Module* module{};
    UdtInfo layout;
    // Offset and ir::HandleKind of every field that holds a counted handle.
    std::vector<std::pair<std::int64_t, int>> handles;
    std::map<std::string, Signature> methods;  // Subs and Functions
    std::map<std::string, Signature> getters;
    std::map<std::string, Signature> letters;
    std::map<std::string, Signature> setters;
    int record{-1};
    int new_function{-1};
    int initialize{-1};
    int terminate{-1};
    std::string default_member;  // the member `x(args)` calls
    bool is_form{};              // names it does not declare are the form's
    bool is_interface{};         // another class `Implements` it
    std::set<std::string> implements;  // the interfaces it implements
};

[[nodiscard]] bool is_integral(const VbType type) {
    return type == VbType::boolean || type == VbType::byte ||
           type == VbType::integer || type == VbType::long_integer;
}

[[nodiscard]] bool is_float(const VbType type) {
    return type == VbType::single_precision || type == VbType::double_precision;
}

[[nodiscard]] bool is_numeric(const VbType type) {
    return is_integral(type) || is_float(type);
}

// A value held as a counted handle: a String, a Variant or an object.
[[nodiscard]] bool is_handle(const VbType type) {
    return type == VbType::string || type == VbType::variant ||
           type == VbType::object;
}

[[nodiscard]] Service release_service(const VbType type) {
    return type == VbType::string    ? Service::string_release
           : type == VbType::variant ? Service::variant_release
                                     : Service::object_release;
}

[[nodiscard]] Service addref_service(const VbType type) {
    return type == VbType::string    ? Service::string_addref
           : type == VbType::variant ? Service::variant_addref
                                     : Service::object_addref;
}

// Significant digits VB6 prints: 15 for a Double, 7 for a Single.
[[nodiscard]] int digits_of(const VbType type) {
    return type == VbType::single_precision ? 7 : 15;
}

// The bits of a double as an immediate operand.
[[nodiscard]] Operand double_immediate(const double value) {
    std::int64_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    return ir::immediate(bits);
}

[[nodiscard]] Check check_for(const VbType type) {
    return type == VbType::long_integer ? Check::int32
           : type == VbType::byte       ? Check::byte
                                        : Check::int16;
}

// The type a value has in arithmetic: a Boolean counts as an Integer.
[[nodiscard]] VbType arithmetic_type(const VbType type) {
    return type == VbType::boolean || type == VbType::byte ? VbType::integer
                                                           : type;
}

class FunctionBuilder final {
public:
    explicit FunctionBuilder(ir::Function& function) : function_(function) {}

    [[nodiscard]] Operand new_temp() {
        return ir::slot(function_.slot_count++);
    }
    [[nodiscard]] std::size_t position() const { return function_.code.size(); }
    [[nodiscard]] ir::Function& function() { return function_; }
    // Gives the instructions from `first` on that have no line yet `line`.
    void mark_line(const std::size_t first, const std::size_t line) {
        for (auto i = first; i < function_.code.size(); ++i) {
            if (function_.code[i].line == 0) {
                function_.code[i].line = static_cast<std::uint32_t>(line);
            }
        }
    }
    // Where a pending run-time error goes after a call or a service.
    void set_error_label(const int label) {
        error_label_ = label;
        function_.error_label = label;
    }
    // Whether the check after a call waits for a check_error of its own.
    void defer_checks(const bool deferred) { deferred_ = deferred; }
    void check_error() {
        if (error_label_ < 0 || deferred_) {
            return;
        }
        ir::Instruction instruction;
        instruction.op = Opcode::check_error;
        instruction.target = error_label_;
        function_.code.push_back(std::move(instruction));
    }
    [[nodiscard]] static bool may_raise(const Service service) {
        switch (service) {
            case Service::string_left:
            case Service::string_right:
            case Service::string_mid:
            case Service::string_chr:
            case Service::string_asc:
            case Service::string_instr:
            case Service::string_space:
            case Service::double_to_long:
            case Service::math_function:
            case Service::double_power:
            case Service::object_new:
            case Service::variant_to_object:
            case Service::variant_array_item:
            case Service::object_check:
            case Service::object_fits:
            case Service::inline_element:
            case Service::array_flat_element:
            case Service::string_mid_assign:
            case Service::thunk_arg:
            case Service::host_new:
            case Service::host_global:
            case Service::array_from_variant:
            case Service::array_result:
            case Service::variant_member_get:
            case Service::variant_member_put:
            case Service::variant_items:
            case Service::variant_items_more:
            case Service::variant_value_type:
            case Service::variant_let_default:
            case Service::run_forms:
            case Service::engine_statement:
            case Service::variant_call:
            case Service::variant_let:
            case Service::variant_set:
            case Service::variant_binary:
            case Service::variant_negate:
            case Service::variant_not:
            case Service::variant_to_long:
            case Service::variant_to_double:
            case Service::variant_to_string:
            case Service::variant_to_boolean:
            case Service::udt_to_engine:
            case Service::udt_from_engine:
            case Service::records_to_variant:
            case Service::records_from_variant:
            case Service::array_redim:
            case Service::array_element1:
            case Service::array_element2:
            case Service::array_element3:
            case Service::array_bound:
            case Service::error_raise:
            case Service::error_raise_help:
            case Service::error_assign:
            case Service::variant_take_back:
            case Service::array_lend:
            case Service::array_return:
            case Service::lent_array_check:
                return true;
            default:
                return false;
        }
    }
    // A slot that starts as the empty string or 0.0, set before the body.
    void insert_zero(const std::size_t index, const Operand slot) {
        ir::Instruction instruction;
        instruction.op = Opcode::move;
        instruction.dst = slot;
        instruction.a = ir::immediate(0);
        instruction.wide = true;
        function_.code.insert(
            function_.code.begin() + static_cast<std::ptrdiff_t>(index),
            std::move(instruction));
    }
    [[nodiscard]] int new_label() { return function_.label_count++; }
    void place(const int label) {
        ir::Instruction instruction;
        instruction.op = Opcode::label;
        instruction.target = label;
        function_.code.push_back(std::move(instruction));
    }
    void jump(const int label) {
        ir::Instruction instruction;
        instruction.op = Opcode::jump;
        instruction.target = label;
        function_.code.push_back(std::move(instruction));
    }
    void branch(const Opcode op, const Operand value, const int label) {
        ir::Instruction instruction;
        instruction.op = op;
        instruction.a = value;
        instruction.target = label;
        function_.code.push_back(std::move(instruction));
    }
    void emit(const Opcode op, const Operand dst, const Operand a,
              const Operand b = {}, const Check check = Check::none) {
        ir::Instruction instruction;
        instruction.op = op;
        instruction.dst = dst;
        instruction.a = a;
        instruction.b = b;
        instruction.check = check;
        function_.code.push_back(std::move(instruction));
    }
    void move_wide(const Operand dst, const Operand a) {
        ir::Instruction instruction;
        instruction.op = Opcode::move;
        instruction.dst = dst;
        instruction.a = a;
        instruction.wide = true;
        function_.code.push_back(std::move(instruction));
    }
    void compare(const Operand dst, const Operand a, const Operand b,
                 const Condition condition) {
        ir::Instruction instruction;
        instruction.op = Opcode::compare;
        instruction.dst = dst;
        instruction.a = a;
        instruction.b = b;
        instruction.condition = condition;
        function_.code.push_back(std::move(instruction));
    }
    void fcompare(const Operand dst, const Operand a, const Operand b,
                  const Condition condition) {
        ir::Instruction instruction;
        instruction.op = Opcode::fcompare;
        instruction.dst = dst;
        instruction.a = a;
        instruction.b = b;
        instruction.condition = condition;
        function_.code.push_back(std::move(instruction));
    }
    // A runtime service; `result` receives its value when given.
    void runtime(const Service service, std::vector<Operand> args,
                 const Operand result = {}, const bool wide = false,
                 const std::uint32_t double_args = 0,
                 const bool double_result = false) {
        ir::Instruction instruction;
        instruction.double_args = double_args;
        instruction.double_result = double_result;
        instruction.op = Opcode::runtime;
        instruction.target = static_cast<int>(service);
        instruction.args = std::move(args);
        instruction.dst = result;
        instruction.wide = wide;
        function_.code.push_back(std::move(instruction));
        if (may_raise(service)) {
            check_error();
        }
    }
    void print_text(const int string_index) {
        ir::Instruction instruction;
        instruction.op = Opcode::print_text;
        instruction.target = string_index;
        function_.code.push_back(std::move(instruction));
    }
    void call(const Operand dst, const int callee, std::vector<Operand> args,
              const bool wide, const std::uint32_t double_args = 0,
              const bool double_result = false) {
        ir::Instruction instruction;
        instruction.double_args = double_args;
        instruction.double_result = double_result;
        instruction.op = Opcode::call;
        instruction.dst = dst;
        instruction.target = callee;
        instruction.args = std::move(args);
        instruction.wide = wide;
        function_.code.push_back(std::move(instruction));
        check_error();
    }
    void ret() {
        ir::Instruction instruction;
        instruction.op = Opcode::ret;
        function_.code.push_back(std::move(instruction));
    }

private:
    ir::Function& function_;
    int error_label_{-1};
    bool deferred_{};
};

// A builtin function: its VB name, its arguments and the service behind it.
struct Builtin final {
    const char* name;
    int min_arguments;
    int max_arguments;
    Service service;
    VbType result;
    // The argument types: 's' string, 'n' number.
    const char* parameters;
};

constexpr Builtin kBuiltins[] = {
    {"len", 1, 1, Service::string_length, VbType::long_integer, "s"},
    {"left", 2, 2, Service::string_left, VbType::string, "sn"},
    {"right", 2, 2, Service::string_right, VbType::string, "sn"},
    {"mid", 2, 3, Service::string_mid, VbType::string, "snn"},
    {"ucase", 1, 1, Service::string_upper, VbType::string, "s"},
    {"lcase", 1, 1, Service::string_lower, VbType::string, "s"},
    {"trim", 1, 1, Service::string_trim, VbType::string, "s"},
    {"ltrim", 1, 1, Service::string_ltrim, VbType::string, "s"},
    {"rtrim", 1, 1, Service::string_rtrim, VbType::string, "s"},
    {"chr", 1, 1, Service::string_chr, VbType::string, "n"},
    {"asc", 1, 1, Service::string_asc, VbType::integer, "s"},
    {"space", 1, 1, Service::string_space, VbType::string, "n"},
};

class Lowerer final {
public:
    Lowerer(const Module& module, std::vector<const Module*> class_modules,
            const LowerOptions& options)
        : module_(module),
          options_(options),
          class_modules_(std::move(class_modules)) {}

    // Where the code being lowered is, for an error message.
    [[nodiscard]] std::string where() const { return context(); }

    ir::Program run() {
        register_externals();
        register_classes();
        mark_interfaces();
        declare_enums();
        declare_constants(module_.constants, constants_);
        declare_module_references();  // a class constant may name one
        declare_types();
        declare_class_layouts();
        declare_globals();
        declare_procedures();
        declare_module_references();
        declare_class_members();
        for (const auto& procedure : module_.procedures) {
            lower_procedure(procedure, -1);
        }
        for (std::size_t c = 0; c < classes_.size(); ++c) {
            for (const auto& procedure : classes_[c].module->procedures) {
                lower_procedure(procedure, static_cast<int>(c));
            }
            lower_class_new(c);
        }
        const auto main = signatures_.find("main");
        const bool has_main =
            main != signatures_.end() && !main->second.is_function;
        if (!has_main && !options_.has_forms && !options_.library) {
            fail("the project has no Sub Main", Position{1, 1});
        }
        record_debug_types();
        if (has_main) {
            program_.entry = main->second.index;
        }
        if (!global_arrays_.empty() || !global_objects_.empty() ||
            options_.has_forms || options_.library || !has_main ||
            module_.option_base != 0 || module_.option_compare_text ||
            !options_.text_compare_lines.empty()) {
            make_start_function(has_main ? main->second.index : -1);
        }
        if (options_.library) {
            make_finish_function();
        }
        return std::move(program_);
    }

    // The whole-number constants of the program, for the type library of an
    // ActiveX DLL (default values and enum members).
    [[nodiscard]] std::map<std::string, std::int64_t> whole_constants() {
        std::map<std::string, std::int64_t> result;
        const auto add = [&result](const std::map<std::string, Value>& from,
                                   const std::string& prefix) {
            for (const auto& [name, value] : from) {
                if (is_integral(value.type) && !name.starts_with(kOfModule) &&
                    value.operand.kind == OperandKind::immediate) {
                    result[prefix + name] = value.operand.value;
                }
            }
        };
        add(constants_, {});
        for (std::size_t c = 0; c < classes_.size(); ++c) {
            add(constants_of(static_cast<int>(c)), classes_[c].name + ":");
        }
        return result;
    }

private:
    // ----- Declarations ----------------------------------------------------

    static void require_type(const Declaration& declaration) {
        if (!declaration.type_given || declaration.type == VbType::none) {
            fail("'" + declaration.name +
                     "' needs an explicit type (Variant is not compiled yet)",
                 declaration.at);
        }
    }

    struct GlobalArray final {
        Variable variable;
        const Declaration* declaration;
    };

    // `__start`: allocates the module-level arrays, then runs Sub Main.
    void make_start_function(const int main_index) {
        ir::Function function;
        function.name = "__start";
        program_.functions.push_back(std::move(function));
        auto& start = program_.functions.back();
        FunctionBuilder builder(start);
        builder_ = &builder;
        const int finish = builder.new_label();
        builder.set_error_label(finish);
        temp_ranges_.clear();
        range_start_ = 0;
        if (module_.option_base != 0) {
            // The runtime's Array() and ReDim follow Option Base.
            static_cast<void>(
                emit_engine_statement("wfcoptionbase", {}, Position{1, 1}));
        }
        if (module_.option_compare_text ||
            !options_.text_compare_lines.empty()) {
            static_cast<void>(
                emit_engine_statement("wfcoptioncompare", {}, Position{1, 1}));
        }
        for (const auto& array : global_arrays_) {
            emit_array_allocation(array.variable, array.declaration->bounds,
                                  true, false, true);
        }
        if (main_index >= 0 && (options_.startup_form.empty() ||
                                options_.startup_form == "sub main")) {
            builder.call({}, main_index, {}, false);
        }
        if (!options_.library) {
            if (options_.has_forms) {
                builder.runtime(Service::run_forms, {});
            }
            // The module-level objects end with the program.
            for (const auto& object : global_objects_) {
                const auto handle =
                    builder.new_temp();  // handles go through a slot
                builder.move_wide(handle, object);
                builder.runtime(Service::object_release, {handle});
            }
        }
        builder.place(finish);
        builder.ret();
        release_temps_on_error();
        builder_ = nullptr;
        program_.entry = static_cast<int>(program_.functions.size()) - 1;
    }

    // `__finish` of an ActiveX DLL: the module-level variables give back what
    // they hold before the code goes away (objects first: the Terminate of a
    // class may still use the rest). Each is empty before its value goes.
    void make_finish_function() {
        ir::Function function;
        function.name = "__finish";
        program_.functions.push_back(std::move(function));
        FunctionBuilder builder(program_.functions.back());
        builder_ = &builder;
        const auto release = [&](const Operand& place, const Service service) {
            const auto handle = builder.new_temp();
            builder.move_wide(handle, place);
            builder.move_wide(place, ir::immediate(0));
            builder.runtime(service, {handle});
            // An error in Class_Terminate ends with it.
            builder.runtime(Service::error_acknowledge, {});
        };
        for (const bool objects : {true, false}) {
            for (const auto& variable : library_globals_) {
                const bool is_object =
                    variable.type == VbType::object && !variable.is_array;
                if (is_object != objects) {
                    continue;
                }
                if (is_object) {
                    release(variable.operand, Service::object_release);
                } else if (variable.is_array) {
                    release(variable.operand, Service::array_release);
                } else if (variable.type == VbType::variant) {
                    release(variable.operand, Service::variant_release);
                } else if (variable.type == VbType::string) {
                    release(variable.operand, Service::string_release);
                } else if (variable.type == VbType::record) {
                    const auto base = struct_pointer(variable);
                    for (const auto offset :
                         udts_[static_cast<std::size_t>(variable.udt)]
                             .string_offsets) {
                        const auto field = pointer_plus(
                            base, offset & ~(kVariantMark | kArrayMark));
                        release(ir::indirect(field.value),
                                (offset & kVariantMark) != 0
                                    ? Service::variant_release
                                : (offset & kArrayMark) != 0
                                    ? Service::array_release
                                    : Service::string_release);
                    }
                }
            }
        }
        builder.ret();
        builder_ = nullptr;
        program_.finish = static_cast<int>(program_.functions.size()) - 1;
    }

    // ----- User-defined types ----------------------------------------------

    [[nodiscard]] int find_udt(const std::string& name,
                               const Position at) const {
        const auto found = udt_index_.find(name);
        if (found == udt_index_.end()) {
            fail("the type '" + name + "' is not declared", at);
        }
        return found->second;
    }

    void declare_types() {
        std::vector<const TypeDecl*> declared;
        for (const auto& declaration : module_.types) {
            declared.push_back(&declaration);
        }
        // Types declared in a class (a form) are used by that class; they
        // share the namespace of the program, the first of a name wins.
        for (const Module* module : class_modules_) {
            for (const auto& declaration : module->types) {
                declared.push_back(&declaration);
            }
        }
        std::set<const TypeDecl*> in_module;
        for (const auto& declaration : module_.types) {
            in_module.insert(&declaration);
        }
        for (const TypeDecl* pointer : declared) {
            const auto& declaration = *pointer;
            if (udt_index_.contains(declaration.name)) {
                if (!in_module.contains(pointer)) {
                    continue;  // another class declared the name first
                }
                fail("the type '" + declaration.name + "' is declared twice",
                     declaration.at);
            }
            UdtInfo info;
            info.name = declaration.name;
            info.spelling = declaration.spelling;
            std::int64_t offset = 0;
            for (const auto& field : declaration.fields) {
                FieldInfo entry;
                entry.name = field.name;
                entry.spelling = field.spelling;
                entry.type = field.type;
                entry.auto_new = field.is_new;
                if (field.type == VbType::variant) {
                    entry.coerce = coerce_kind(field.type_name);
                    entry.com_class = com_class_of(field.type_name);
                    if (field.is_new) {
                        entry.new_class = field.type_name;
                    }
                } else if (field.type == VbType::object) {
                    const int cls = class_of(field.type_name, field.at);
                    if (field.is_array && field.dynamic) {
                        entry.udt = cls;
                    } else {
                        // An object of a class is held as `As Object` is.
                        entry.type = VbType::variant;
                        entry.coerce = 'o';
                        entry.object_cls = cls;
                    }
                }
                std::int64_t size = 4;
                if (field.type == VbType::record) {
                    entry.udt = find_udt(field.type_name, field.at);
                    size = udts_[static_cast<std::size_t>(entry.udt)].size;
                } else if (is_handle(entry.type) || is_float(entry.type)) {
                    size = 8;
                }
                entry.element_size = size;
                entry.fixed = field.fixed_length;
                if (field.is_array && field.dynamic) {
                    // A handle to an array that ReDim makes.
                    entry.is_array = true;
                    entry.dynamic = true;
                    if (field.type == VbType::record) {
                        entry.udt = find_udt(field.type_name, field.at);
                    }
                    entry.element_size = 8;
                    size = 8;
                } else if (field.is_array) {
                    const auto& bound = field.bounds.front();
                    const std::int64_t low =
                        bound.low ? fold_long(*bound.low) : module_.option_base;
                    const std::int64_t high = fold_long(*bound.high);
                    if (high < low || high - low > 1000000) {
                        fail("the bounds of the array '" + field.name +
                                 "' are not valid",
                             field.at);
                    }
                    entry.is_array = true;
                    entry.lower = low;
                    entry.count = high - low + 1;
                    size *= entry.count;
                }
                const bool in_place = field.is_array && !field.dynamic;
                const std::int64_t align =
                    entry.element_size >= 8 || in_place ? 8 : 4;
                offset = (offset + align - 1) / align * align;
                if (in_place) {
                    offset += ir::kInlineArrayHeader;
                }
                entry.offset = offset;
                if (entry.dynamic) {
                    info.string_offsets.push_back(offset | kArrayMark);
                }
                for (std::int64_t i = 0; i < entry.count && !entry.dynamic;
                     ++i) {
                    const std::int64_t at = offset + i * entry.element_size;
                    if (entry.type == VbType::string) {
                        info.string_offsets.push_back(at);
                    } else if (entry.type == VbType::variant) {
                        // A Variant handle: marked among the Strings.
                        info.string_offsets.push_back(at | kVariantMark);
                    } else if (entry.udt >= 0) {
                        for (const auto inner :
                             udts_[static_cast<std::size_t>(entry.udt)]
                                 .string_offsets) {
                            info.string_offsets.push_back(at + inner);
                        }
                    }
                }
                offset += size;
                info.fields.push_back(std::move(entry));
            }
            info.size = std::max<std::int64_t>(8, (offset + 7) / 8 * 8);
            udt_index_[declaration.name] = static_cast<int>(udts_.size());
            udts_.push_back(std::move(info));
        }
    }

    // The leaf fields of a record (nested records flattened): offset, type.
    void leaves_of(const int udt, const std::int64_t base,
                   std::vector<std::pair<std::int64_t, VbType>>& into) const {
        for (const auto& field : udts_[static_cast<std::size_t>(udt)].fields) {
            for (std::int64_t i = 0; i < field.count; ++i) {
                const std::int64_t at =
                    base + field.offset + i * field.element_size;
                if (field.dynamic) {
                    into.emplace_back(at, VbType::none);  // an array handle
                } else if (field.type == VbType::record) {
                    leaves_of(field.udt, at, into);
                } else {
                    into.emplace_back(at, field.type);
                }
            }
        }
    }

    // A slot holding the address of the record `variable` stands for.
    [[nodiscard]] Operand struct_pointer(const Variable& variable) {
        if (variable.operand.kind == OperandKind::indirect) {
            return ir::slot(variable.operand.value);
        }
        const auto pointer = builder_->new_temp();
        builder_->emit(Opcode::address, pointer, variable.operand);
        return pointer;
    }

    [[nodiscard]] Operand pointer_plus(const Operand& pointer,
                                       const std::int64_t offset) {
        if (offset == 0) {
            return pointer;
        }
        const auto moved = builder_->new_temp();
        builder_->emit(Opcode::pointer_add, moved, pointer,
                       ir::immediate(offset));
        return moved;
    }

    // An array of fixed size in a record, whose elements begin at `first`, as
    // an array like any other: the same memory, so what is done to it is done
    // to the record.
    [[nodiscard]] Variable array_in_place(const Operand& first,
                                          const FieldInfo& field) {
        Variable whole{builder_->new_temp(), field.type, true, field.udt};
        whole.fixed = field.fixed;
        whole.coerce = field.coerce;
        whole.com_class = field.com_class;
        whole.object_cls = field.object_cls;
        const auto layout = record_layout(whole);
        builder_->runtime(
            Service::array_in_place,
            {first, ir::immediate(allocation_flags(whole) | 0x100),
             ir::immediate(field.lower), ir::immediate(field.count),
             layout.first, layout.second},
            whole.operand, true);
        return whole;
    }

    // An element or a field is made on first use when its array or its type
    // says `As New`.
    template <typename Declared>
    static void made_as(Variable& place, const Declared& declared) {
        place.auto_new = declared.auto_new;
        place.new_class = declared.new_class;
    }

    // The place an expression stands for: a variable, an array element or a
    // field of a record.
    [[nodiscard]] Variable lower_place(const Expr& expression) {
        if (const int called = called_record(expression); called >= 0) {
            return record_place(lower_expression(expression), called,
                                expression.at);
        }
        switch (expression.kind) {
            case ExprKind::name:
                return find_variable(expression.text, expression.at);
            case ExprKind::call: {
                const auto array = find_array(expression.text);
                if (!array.has_value()) {
                    fail("'" + expression.text + "' is not an array",
                         expression.at);
                }
                Variable element{
                    element_address(*array, expression.operands, expression.at),
                    array->type, false, array->udt};
                element.com_class = array->com_class;
                element.fixed = array->fixed;
                element.coerce = array->coerce;
                made_as(element, *array);
                return element;
            }
            case ExprKind::with_target: {
                const auto& target = current_with(expression.at);
                if (target.object) {
                    fail("an object cannot be used as a record here",
                         expression.at);
                }
                if (target.may_lack) {
                    const int there = builder_->new_label();
                    builder_->branch(Opcode::branch_nonzero, target.there,
                                     there);
                    raise_number(91);
                    builder_->place(there);
                }
                return Variable{ir::indirect(target.operand.value),
                                VbType::record, false, target.index};
            }
            case ExprKind::member_call: {
                // `record.field(index)`: an element of an array in a record.
                const auto base = lower_place(*expression.operands[0]);
                if (base.type != VbType::record || base.is_array) {
                    fail("'." + expression.text + "' needs a record before it",
                         expression.at);
                }
                const auto& info = udts_[static_cast<std::size_t>(base.udt)];
                for (const auto& field : info.fields) {
                    if (field.name != expression.text) {
                        continue;
                    }
                    if (!field.is_array) {
                        fail("'" + expression.text + "' is not an array",
                             expression.at);
                    }
                    const bool whole = expression.operands.size() == 1U;
                    if (whole && !field.dynamic) {
                        return array_in_place(
                            pointer_plus(struct_pointer(base), field.offset),
                            field);
                    }
                    if (field.dynamic) {
                        // A dynamic array: its handle is in the record.
                        const auto where =
                            pointer_plus(struct_pointer(base), field.offset);
                        Variable handle{ir::indirect(where.value), field.type,
                                        true, field.udt};
                        if (whole) {
                            handle.fixed = field.fixed;
                            handle.coerce = field.coerce;
                            handle.com_class = field.com_class;
                            handle.object_cls = field.object_cls;
                            made_as(handle, field);
                            return handle;
                        }
                        std::vector<ExprPtr> indexes;
                        for (std::size_t i = 1; i < expression.operands.size();
                             ++i) {
                            indexes.push_back(
                                clone_expression(expression.operands[i].get()));
                        }
                        Variable element{
                            element_address(handle, indexes, expression.at),
                            field.type, false, field.udt};
                        element.com_class = field.com_class;
                        made_as(element, field);
                        return element;
                    }
                    if (expression.operands.size() != 2U) {
                        fail("an array in a record takes one index",
                             expression.at);
                    }
                    const auto first =
                        pointer_plus(struct_pointer(base), field.offset);
                    const auto index =
                        to_long(lower_expression(*expression.operands[1]),
                                expression.at);
                    const auto element = builder_->new_temp();
                    builder_->runtime(
                        Service::inline_element,
                        {first, index.operand, ir::immediate(field.lower),
                         ir::immediate(field.count),
                         ir::immediate(field.element_size)},
                        element, true);
                    Variable place{ir::indirect(element.value), field.type,
                                   false, field.udt};
                    place.coerce = field.coerce;
                    place.fixed = field.fixed;
                    place.com_class = field.com_class;
                    place.object_cls = field.object_cls;
                    made_as(place, field);
                    return place;
                }
                fail("the type '" + info.name + "' has no field '" +
                         expression.text + "'",
                     expression.at);
            }
            case ExprKind::member: {
                int object_cls = -1;
                if (object_class_of(*expression.operands[0], object_cls)) {
                    return lower_object_field(expression);
                }
                const auto base = lower_place(*expression.operands[0]);
                if (base.type != VbType::record || base.is_array) {
                    fail("'." + expression.text + "' needs a record before it",
                         expression.at);
                }
                const auto& info = udts_[static_cast<std::size_t>(base.udt)];
                for (const auto& field : info.fields) {
                    if (field.name == expression.text) {
                        const auto where =
                            pointer_plus(struct_pointer(base), field.offset);
                        if (field.is_array && !field.dynamic) {
                            return array_in_place(where, field);
                        }
                        const Operand place = where.kind == OperandKind::slot
                                                  ? ir::indirect(where.value)
                                                  : where;
                        Variable member{place, field.type, field.dynamic,
                                        field.udt};
                        member.fixed = field.fixed;
                        member.coerce = field.coerce;
                        member.com_class = field.com_class;
                        member.object_cls = field.object_cls;
                        made_as(member, field);
                        return member;
                    }
                }
                fail("the type '" + info.name + "' has no field '" +
                         expression.text + "'",
                     expression.at);
            }
            default:
                fail("this cannot be assigned to", expression.at);
        }
    }

    // The member of the program that a name, a call or `object.member` stands
    // for when that is a Function or a Property Get: the type of its record
    // (-1 when it gives no record, or is no call).
    [[nodiscard]] int called_record(const Expr& expression) {
        const Signature* signature = nullptr;
        switch (expression.kind) {
            case ExprKind::name:
            case ExprKind::call: {
                // `Deep(n + 1)` in Deep calls it; alone it is its result.
                const bool again = calls_itself(expression);
                if (has_variable(expression.text) && !again) {
                    return -1;
                }
                if (again && current_class_ >= 0) {
                    signature = member_signature(
                        classes_[static_cast<std::size_t>(current_class_)],
                        expression.text);
                } else {
                    signature = own_member(expression.text);
                }
                if (signature == nullptr) {
                    signature = module_procedure(expression.text);
                }
                break;
            }
            case ExprKind::member:
            case ExprKind::member_call: {
                int cls = -1;
                if (!object_class_of(*expression.operands[0], cls) || cls < 0) {
                    return -1;
                }
                const auto& info = classes_[static_cast<std::size_t>(cls)];
                for (const auto& field : info.layout.fields) {
                    if (field.name == expression.text) {
                        return -1;
                    }
                }
                signature = member_signature(info, expression.text);
                break;
            }
            default:
                break;
        }
        return signature != nullptr && signature->is_function &&
                       signature->return_type == VbType::record
                   ? signature->return_cls
                   : -1;
    }

    // A record for the program's own use in consecutive slots: empty when the
    // procedure starts, released when it ends.
    [[nodiscard]] Variable new_record(const int udt) {
        const auto& info = udts_[static_cast<std::size_t>(udt)];
        Operand last;
        for (std::int64_t i = 0; i < info.size / 8; ++i) {
            last = builder_->new_temp();
            late_zero_.push_back(last);
        }
        if (!info.string_offsets.empty()) {
            owned_records_.push_back(OwnedRecord{last, udt});
        }
        return Variable{last, VbType::record, false, udt};
    }

    // Gives back what such a record holds and makes it empty.
    void reset_record(const Variable& record) {
        const auto& info = udts_[static_cast<std::size_t>(record.udt)];
        release_record(OwnedRecord{record.operand, record.udt});
        for (std::int64_t i = 0; i < info.size / 8; ++i) {
            builder_->move_wide(ir::slot(record.operand.value - i),
                                ir::immediate(0));
        }
    }

    // The place of a record that an expression gave: the record itself, or
    // one made from the Variant that holds one (error 13 for anything else).
    [[nodiscard]] Variable record_place(const Value& value, const int udt,
                                        const Position at) {
        if (value.type == VbType::record) {
            return Variable{value.operand.kind == OperandKind::slot
                                ? ir::indirect(value.operand.value)
                                : value.operand,
                            VbType::record, false, value.cls};
        }
        if (value.type != VbType::variant || udt < 0) {
            fail("a record can only be assigned a record of its own type", at);
        }
        const auto record = new_record(udt);
        reset_record(record);
        pending_records_.push_back(record);
        const auto pointer = struct_pointer(record);
        builder_->runtime(
            Service::udt_from_engine,
            {ir::literal(record_descriptor(udt)), pointer, value.operand});
        return Variable{ir::indirect(pointer.value), VbType::record, false,
                        udt};
    }

    // The record an expression gives; `udt` is the type that is needed.
    [[nodiscard]] Variable record_source(const Expr& expression,
                                         const int udt) {
        if (place_type_of(expression) == VbType::record) {
            return lower_place(expression);
        }
        return record_place(lower_expression(expression), udt, expression.at);
    }

    // The value a place of record type gives: the address of the record.
    [[nodiscard]] Value record_value(const Variable& place) {
        return Value{struct_pointer(place), VbType::record, place.udt};
    }

    // `destination = source` for records of one type.
    void copy_record(const Variable& destination, const Variable& source,
                     const Position at) {
        if (source.type != VbType::record || source.udt != destination.udt ||
            source.is_array || destination.is_array) {
            fail("a record can only be assigned a record of its own type", at);
        }
        std::vector<std::pair<std::int64_t, VbType>> leaves;
        leaves_of(destination.udt, 0, leaves);
        const auto to = struct_pointer(destination);
        const auto from = struct_pointer(source);
        for (const auto& [offset, type] : leaves) {
            const auto target = ir::indirect(pointer_plus(to, offset).value);
            const auto origin = ir::indirect(pointer_plus(from, offset).value);
            if (type == VbType::string) {
                const auto handle = builder_->new_temp();
                builder_->move_wide(handle, origin);
                builder_->runtime(Service::string_assign,
                                  {ir::slot(target.value), handle});
            } else if (type == VbType::none) {
                // A dynamic array: a copy of it.
                const auto handle = builder_->new_temp();
                builder_->move_wide(handle, origin);
                builder_->runtime(Service::array_assign,
                                  {ir::slot(target.value), handle});
            } else if (type == VbType::variant) {
                const auto handle = builder_->new_temp();
                builder_->move_wide(handle, origin);
                builder_->runtime(Service::variant_assign,
                                  {ir::slot(target.value), handle});
            } else if (is_float(type)) {
                builder_->move_wide(target, origin);
            } else {
                builder_->emit(Opcode::move, target, origin);
            }
        }
    }

    // Releases the Strings inside a local record when its procedure ends.
    void release_record(const OwnedRecord& record) {
        const auto base = struct_pointer(Variable{record.slot, VbType::record});
        for (const auto offset :
             udts_[static_cast<std::size_t>(record.udt)].string_offsets) {
            const auto field =
                pointer_plus(base, offset & ~(kVariantMark | kArrayMark));
            const auto handle = builder_->new_temp();
            builder_->move_wide(handle, ir::indirect(field.value));
            builder_->runtime(
                (offset & kVariantMark) != 0 ? Service::variant_release
                : (offset & kArrayMark) != 0 ? Service::array_release
                                             : Service::string_release,
                {handle});
        }
    }

    void declare_globals() {
        // The numbered line that ran last and the one an error happened on.
        for (const char* hidden : {"wfcerl"}) {
            globals_[hidden] = Variable{
                ir::global(static_cast<std::int64_t>(program_.globals.size())),
                VbType::long_integer, false, -1, false};
            program_.globals.push_back(ir::Global{hidden});
        }
        for (const auto& declaration : module_.globals) {
            if (declaration.fixed_length > 0) {
                fail(
                    "a fixed-length String outside a procedure is not "
                    "compiled yet",
                    declaration.at);
            }
            require_type(declaration);
            if (globals_.contains(declaration.name)) {
                fail("'" + declaration.name + "' is already declared",
                     declaration.at);
            }
            int record = -1;
            std::int64_t slots = 1;
            if (declaration.type == VbType::record) {
                record = find_udt(declaration.type_name, declaration.at);
                if (!declaration.is_array) {
                    slots = udts_[static_cast<std::size_t>(record)].size / 8;
                }
            } else if (declaration.type == VbType::object) {
                record = class_of(declaration.type_name, declaration.at);
            }
            auto variable = Variable{
                ir::global(static_cast<std::int64_t>(program_.globals.size())),
                declaration.type, declaration.is_array, record,
                declaration.is_new};
            if (declaration.type == VbType::variant) {
                variable.com_class = com_class_of(declaration.type_name);
                variable.coerce = coerce_kind(declaration.type_name);
                variable.new_class = new_class_of(declaration);
            }
            globals_[declaration.name] = variable;
            global_spellings_[declaration.name] = declaration.spelling;
            if (declaration.type == VbType::object) {
                global_objects_.push_back(variable.operand);
            }
            library_globals_.push_back(variable);
            for (std::int64_t i = 0; i < slots; ++i) {
                program_.globals.push_back(ir::Global{declaration.name});
            }
            if (declaration.is_array && !declaration.bounds.empty()) {
                global_arrays_.push_back(GlobalArray{variable, &declaration});
            }
        }
    }

    void declare_procedures() {
        for (const auto& procedure : module_.procedures) {
            if (procedure.property == PropertyKind::let ||
                procedure.property == PropertyKind::set) {
                // `Count = 5` calls the Property Let of the module, `Set
                // Count = x` its Property Set.
                const bool is_set = procedure.property == PropertyKind::set;
                auto& table = is_set ? module_object_setters_ : module_setters_;
                if (table.contains(procedure.name) ||
                    globals_.contains(procedure.name)) {
                    fail("'" + procedure.spelling + "' is already declared",
                         procedure.at);
                }
                table[procedure.name] = declare_function(
                    procedure, (is_set ? "set_" : "let_") + procedure.name,
                    false);
                continue;
            }
            if (signatures_.contains(procedure.name) ||
                globals_.contains(procedure.name)) {
                fail("'" + procedure.spelling + "' is already declared",
                     procedure.at);
            }
            signatures_[procedure.name] =
                declare_function(procedure, procedure.name, false);
        }
    }

    // `Module.Name` in a class or a procedure that has a Name of its own: the
    // parser marks such a name, and the marked one means what the module
    // declares.
    void declare_module_references() {
        const auto declare = [](auto& table, const std::string& name) {
            if (const auto found = table.find(name); found != table.end()) {
                table.emplace(std::string(kOfModule) + name, found->second);
            }
        };
        const auto declare_all = [&](const Module& module) {
            for (const auto& name : module.module_references) {
                declare(globals_, name);
                declare(signatures_, name);
                declare(module_setters_, name);
                declare(module_object_setters_, name);
                declare(constants_, name);
                declare(externals_, name);
                // `Module.Enum.Member`.
                for (const auto& declaration : module_.enums) {
                    if (declaration.name == name) {
                        for (const auto& member : declaration.members) {
                            declare(constants_, name + "." + member.name);
                        }
                    }
                }
            }
        };
        declare_all(module_);
        for (const auto* module : class_modules_) {
            declare_all(*module);
        }
    }

    // The signature and the empty IR function of a procedure; a method gets the
    // object (Me) before its parameters.
    [[nodiscard]] Signature declare_function(const Procedure& procedure,
                                             const std::string& name,
                                             const bool method) {
        Signature signature;
        for (const auto& parameter : procedure.parameters) {
            if (parameter.type == VbType::none) {
                fail("the parameter '" + parameter.name + "' needs a type",
                     procedure.at);
            }
            if (parameter.type == VbType::record) {
                if (parameter.by_value) {
                    fail("a record parameter must be passed ByRef",
                         procedure.at);
                }
            }
            signature.parameter_cls.push_back(
                parameter.type == VbType::object
                    ? class_of(parameter.type_name, procedure.at)
                : parameter.type == VbType::record
                    ? find_udt(parameter.type_name, procedure.at)
                    : -1);
        }
        signature.index = static_cast<int>(program_.functions.size());
        signature.parameters = procedure.parameters;
        signature.return_type = procedure.return_type;
        signature.is_function = procedure.is_function;
        if (procedure.return_type == VbType::object) {
            signature.return_cls =
                class_of(procedure.return_type_name, procedure.at);
        } else if (procedure.return_type == VbType::record) {
            signature.return_cls =
                find_udt(procedure.return_type_name, procedure.at);
        }
        ir::Function function;
        function.name = name;
        if (method) {
            function.parameters.push_back(ir::Parameter{true, true, false});
        }
        for (const auto& parameter : procedure.parameters) {
            function.parameters.push_back(
                ir::Parameter{parameter.by_value,
                              !parameter.by_value || is_handle(parameter.type),
                              parameter.by_value && is_float(parameter.type)});
        }
        if (procedure.return_type == VbType::record) {
            // The caller gives the (empty) record that takes the result.
            function.parameters.push_back(ir::Parameter{true, true, false});
        }
        program_.functions.push_back(std::move(function));
        return signature;
    }

    // ----- Enums -----------------------------------------------------------

    // The members of an Enum are Long constants, also reached as Enum.Member.
    void declare_enum(const EnumDecl& declaration,
                      std::map<std::string, Value>& into) {
        std::int64_t next = 0;
        for (const auto& member : declaration.members) {
            std::int64_t value = next;
            if (member.value) {
                const auto folded = fold(*member.value);
                if (!is_integral(folded.type)) {
                    fail("an Enum value must be a whole number", member.at);
                }
                value = folded.operand.value;
            }
            const Value constant{ir::immediate(value), VbType::long_integer};
            into[member.name] = constant;
            into[declaration.name + "." + member.name] = constant;
            next = value + 1;
        }
    }

    // Those of the standard modules, and the Public ones of the classes: the
    // whole program sees them, after what a module calls so. The class itself
    // has all of its own (constants_of).
    void declare_enums() {
        std::set<std::string> of_modules;
        for (const auto& constant : module_.constants) {
            of_modules.insert(constant.name);
        }
        for (const auto& declaration : module_.enums) {
            declare_enum(declaration, constants_);
        }
        for (const Module* module : class_modules_) {
            for (const auto& declaration : module->enums) {
                if (declaration.is_public) {
                    auto members = std::exchange(local_constants_, {});
                    declare_enum(declaration, local_constants_);
                    members.swap(local_constants_);
                    std::erase_if(members, [&](const auto& member) {
                        return of_modules.contains(member.first);
                    });
                    constants_.merge(members);
                }
            }
        }
    }

    // ----- Classes ---------------------------------------------------------

    void register_externals() {
        const auto add = [&](const Module& module) {
            for (const auto& declared : module.declares) {
                externals_[declared.name] = declared;
            }
        };
        add(module_);
        for (const Module* module : class_modules_) {
            add(*module);
        }
    }

    void register_classes() {
        for (const Module* module : class_modules_) {
            ClassInfo info;
            info.name = module->name;
            info.module = module;
            info.is_form = module->is_form;
            info.default_member = module->default_member;
            info.implements.insert(module->implements.begin(),
                                   module->implements.end());
            class_index_[info.name] = static_cast<int>(classes_.size());
            classes_.push_back(std::move(info));
        }
    }

    // Which classes are interfaces: some class implements them.
    void mark_interfaces() {
        for (const auto& info : classes_) {
            for (const auto& name : info.implements) {
                if (const auto found = class_index_.find(name);
                    found != class_index_.end()) {
                    classes_[static_cast<std::size_t>(found->second)]
                        .is_interface = true;
                }
            }
        }
    }

    [[nodiscard]] int find_class(const std::string& name,
                                 const Position at) const {
        const auto found = class_index_.find(name);
        if (found == class_index_.end()) {
            fail("the class '" + name + "' is not declared", at);
        }
        return found->second;
    }

    // The class a type name stands for (-1 for plain Object).
    [[nodiscard]] int class_of(const std::string& type_name,
                               const Position at) const {
        return type_name.empty() ? -1 : find_class(type_name, at);
    }

    static void collect_statics(const std::vector<StmtPtr>& statements,
                                std::vector<const Declaration*>& into) {
        for (const auto& statement : statements) {
            if (statement->kind == StmtKind::dim) {
                for (const auto& declaration : statement->declarations) {
                    if (declaration.is_static) {
                        into.push_back(&declaration);
                    }
                }
            }
            for (const auto& block : statement->blocks) {
                collect_statics(block, into);
            }
            collect_statics(statement->body, into);
        }
    }

    // The layout of the fields of every class and its record in the image.
    void declare_class_layouts() {
        for (auto& info : classes_) {
            std::int64_t offset = 0;
            const auto layout_field = [&](const Declaration& declaration,
                                          const std::string& field_name) {
                if (declaration.fixed_length > 0) {
                    fail("a fixed-length String in a class is not compiled yet",
                         declaration.at);
                }
                FieldInfo entry;
                entry.name = field_name;
                entry.spelling = declaration.spelling;
                entry.type = declaration.type;
                entry.is_array = declaration.is_array;
                entry.is_public = declaration.is_public;
                entry.auto_new = declaration.is_new;
                entry.with_events = declaration.with_events;
                if (declaration.type == VbType::variant) {
                    entry.com_class = com_class_of(declaration.type_name);
                    entry.coerce = coerce_kind(declaration.type_name);
                    entry.new_class = new_class_of(declaration);
                }
                std::int64_t size = 4;
                int kind = -1;
                std::vector<std::int64_t> inner_strings;
                if (declaration.is_array) {
                    if (declaration.type == VbType::record) {
                        entry.udt =
                            find_udt(declaration.type_name, declaration.at);
                    } else if (declaration.type == VbType::object) {
                        entry.udt =
                            class_of(declaration.type_name, declaration.at);
                    }
                    size = 8;
                    kind = static_cast<int>(ir::HandleKind::array);
                } else if (declaration.type == VbType::record) {
                    entry.udt = find_udt(declaration.type_name, declaration.at);
                    const auto& inner =
                        udts_[static_cast<std::size_t>(entry.udt)];
                    size = inner.size;
                    inner_strings = inner.string_offsets;
                } else if (declaration.type == VbType::object) {
                    entry.udt = class_of(declaration.type_name, declaration.at);
                    size = 8;
                    kind = static_cast<int>(ir::HandleKind::object);
                } else if (declaration.type == VbType::string) {
                    size = 8;
                    kind = static_cast<int>(ir::HandleKind::string);
                } else if (declaration.type == VbType::variant) {
                    size = 8;
                    kind = static_cast<int>(ir::HandleKind::variant);
                } else if (is_float(declaration.type)) {
                    size = 8;
                }
                const std::int64_t align = size >= 8 ? 8 : 4;
                offset = (offset + align - 1) / align * align;
                entry.offset = offset;
                if (kind >= 0) {
                    info.handles.emplace_back(offset, kind);
                }
                for (const auto inner : inner_strings) {
                    info.handles.emplace_back(
                        offset + (inner & ~(kVariantMark | kArrayMark)),
                        static_cast<int>((inner & kVariantMark) != 0
                                             ? ir::HandleKind::variant
                                         : (inner & kArrayMark) != 0
                                             ? ir::HandleKind::array
                                             : ir::HandleKind::string));
                }
                offset += size;
                info.layout.fields.push_back(std::move(entry));
            };
            for (const auto& declaration : info.module->globals) {
                layout_field(declaration, declaration.name);
            }
            // The Static variables of the methods live in the object: they
            // belong to one instance, not to the class.
            for (const auto& procedure : info.module->procedures) {
                std::vector<const Declaration*> statics;
                collect_statics(procedure.body, statics);
                for (const auto* declaration : statics) {
                    if (!declaration->is_array &&
                        declaration->type != VbType::record) {
                        layout_field(*declaration, "static:" + procedure.name +
                                                       ":" + declaration->name);
                    }
                }
            }
            info.layout.size = std::max<std::int64_t>(8, (offset + 7) / 8 * 8);
            // The record: size, the offset of Terminate (filled in later), the
            // counted handles.
            std::string blob;
            const auto put = [&blob](const std::int32_t value) {
                blob.append(reinterpret_cast<const char*>(&value),
                            sizeof(value));
            };
            const std::string& shown = info.module->display_name.empty()
                                           ? info.name
                                           : info.module->display_name;
            put(static_cast<std::int32_t>(info.layout.size));
            put(-1);
            put(static_cast<std::int32_t>(info.handles.size()));
            put(static_cast<std::int32_t>(shown.size()));
            for (const auto& [at, kind] : info.handles) {
                put(static_cast<std::int32_t>(at));
                put(kind);
            }
            blob += shown;
            program_.strings.push_back(std::move(blob));
            info.record = static_cast<int>(program_.strings.size() - 1U);
            program_.classes.push_back(
                ir::Class{info.name, shown, info.record, -1});
        }
    }

    void declare_class_members() {
        for (std::size_t c = 0; c < classes_.size(); ++c) {
            auto& info = classes_[c];
            for (const auto& procedure : info.module->procedures) {
                auto signature = declare_function(
                    procedure, info.name + "." + procedure.name, true);
                signature.owner = static_cast<int>(c);
                auto* table = &info.methods;
                switch (procedure.property) {
                    case PropertyKind::get:
                        table = &info.getters;
                        break;
                    case PropertyKind::let:
                        table = &info.letters;
                        break;
                    case PropertyKind::set:
                        table = &info.setters;
                        break;
                    case PropertyKind::none:
                        break;
                }
                if (!table->emplace(procedure.name, signature).second) {
                    fail("'" + procedure.spelling + "' is already declared",
                         procedure.at);
                }
                if (procedure.is_default) {
                    info.default_member = procedure.name;
                }
                if (procedure.name == "class_initialize") {
                    info.initialize = signature.index;
                }
                if (procedure.name == "class_terminate") {
                    info.terminate = signature.index;
                }
            }
            ir::Function function;
            function.name = info.name + ".__new";
            info.new_function = static_cast<int>(program_.functions.size());
            program_.functions.push_back(std::move(function));
            declare_member_table(c);
            program_.classes[c].terminate = info.terminate;
        }
    }

    // The members the shared runtime may call are the thunks that compile.cpp
    // added ("wfcthunk_<kind>_<name>"): they go into the class record.
    void declare_member_table(const std::size_t c) {
        auto& info = classes_[c];
        std::string& blob =
            program_.strings[static_cast<std::size_t>(info.record)];
        const auto put = [&blob](const std::int32_t value) {
            blob.append(reinterpret_cast<const char*>(&value), sizeof(value));
        };
        std::vector<ir::ClassMember> members;
        const std::string prefix = "wfcthunk_";
        for (const auto& procedure : info.module->procedures) {
            if (procedure.name.rfind(prefix, 0) != 0) {
                continue;
            }
            const auto rest = procedure.name.substr(prefix.size());
            const auto split = rest.find('_');
            if (split == std::string::npos) {
                continue;
            }
            ir::ClassMember member;
            member.key = rest.substr(0, split) + ":" + rest.substr(split + 1);
            member.function = info.methods.at(procedure.name).index;
            members.push_back(std::move(member));
        }
        // The interfaces the class implements are known by their markers.
        for (const auto& name : info.implements) {
            ir::ClassMember marker;
            marker.key = "implements:" + name;
            members.push_back(std::move(marker));
        }
        // How the shared runtime makes an object of the class (a form).
        ir::ClassMember made;
        made.key = "new:";
        made.function = info.new_function;
        members.push_back(std::move(made));
        put(static_cast<std::int32_t>(members.size()));
        for (auto& member : members) {
            put(static_cast<std::int32_t>(member.key.size()));
            member.patch_at = blob.size();
            put(-1);
            blob += member.key;
        }
        // The members and their parameters, which a call by name is checked
        // against: "call:add(name,price?,qty~?)" (`~` marks a Variant, `?` an
        // Optional one, `*` a ParamArray, which no name reaches, `&l` a ByRef
        // one of a fixed type, see reference_letter, `&O` an object by value).
        // A `-` before
        // it: not Public. "field:obj(o)" is a variable: an object, a Variant
        // (`v`) or of another type (`t`). "default:item()" names the default
        // member.
        std::vector<std::string> shapes;
        std::string default_member = info.module->default_member;
        for (const auto& field : info.module->globals) {
            if (!field.is_public || field.is_array ||
                field.type == VbType::record ||
                !info.methods.contains(prefix + "get_" + field.name)) {
                continue;
            }
            shapes.push_back(
                "field:" + field.name +
                (declares_object(field.type, field.type_name) ? "(o)"
                 : field.type == VbType::variant && field.type_name.empty()
                     ? "(v)"
                     : "(t)"));
        }
        for (const auto& procedure : info.module->procedures) {
            if (procedure.name.rfind(prefix, 0) == 0) {
                continue;
            }
            if (procedure.is_default) {
                default_member = procedure.name;
            }
            const std::string kind =
                procedure.property == PropertyKind::get   ? "get"
                : procedure.property == PropertyKind::let ? "let"
                : procedure.property == PropertyKind::set ? "set"
                                                          : "call";
            if (!info.methods.contains(prefix + kind + "_" + procedure.name)) {
                continue;
            }
            std::string shape =
                procedure.is_public && !procedure.is_friend ? "" : "-";
            shape += kind + ":" + procedure.name + "(";
            for (const auto& parameter : procedure.parameters) {
                if (shape.back() != '(') {
                    shape += ',';
                }
                shape += parameter.is_param_array ? "*" : parameter.name;
                shape += parameter.type == VbType::none ||
                                 (parameter.type == VbType::variant &&
                                  (parameter.type_name.empty() ||
                                   parameter.type_name == "variant"))
                             ? "~"
                             : "";
                if (const char letter = reference_letter(parameter);
                    letter != '\0') {
                    shape += '&';
                    shape += letter;
                } else if (parameter.by_value &&
                           declares_object(parameter.type,
                                           parameter.type_name)) {
                    shape += "&O";
                }
                shape += parameter.is_optional ? "?" : "";
            }
            shapes.push_back(shape + ")");
        }
        if (!default_member.empty()) {
            shapes.push_back("default:" + default_member + "()");
        }
        put(static_cast<std::int32_t>(shapes.size()));
        for (const auto& shape : shapes) {
            put(static_cast<std::int32_t>(shape.size()));
            blob += shape;
        }
        program_.classes[c].members = std::move(members);
    }

    // `Class.__new`: makes an object and runs Class_Initialize.
    void lower_class_new(const std::size_t c) {
        auto& info = classes_[c];
        auto& function =
            program_.functions[static_cast<std::size_t>(info.new_function)];
        FunctionBuilder builder(function);
        builder_ = &builder;
        const auto result = builder.new_temp();
        function.result_slot = static_cast<int>(result.value);
        function.result_wide = true;
        const int failed = builder.new_label();
        builder.set_error_label(failed);
        temp_ranges_.clear();
        range_start_ = 0;
        builder.move_wide(result, ir::immediate(0));
        builder.runtime(Service::object_new, {ir::literal(info.record)}, result,
                        true);
        // The fixed-size arrays of the fields.
        see_constants_of(static_cast<int>(c));
        current_class_ = static_cast<int>(c);
        for (std::size_t i = 0; i < info.module->globals.size(); ++i) {
            const auto& declaration = info.module->globals[i];
            if (!declaration.is_array || declaration.bounds.empty()) {
                continue;
            }
            const auto& field = info.layout.fields[i];
            const auto where =
                pointer_plus(result, ir::kObjectHeader + field.offset);
            Variable array{ir::indirect(where.value), field.type, true,
                           field.udt};
            array.coerce = field.coerce;
            emit_array_allocation(array, declaration.bounds, true, false, true);
        }
        current_class_ = -1;
        if (info.initialize >= 0) {
            builder.call({}, info.initialize, {result}, false);
        }
        builder.ret();
        builder.place(failed);
        builder.runtime(Service::object_discard, {result});
        builder.move_wide(result, ir::immediate(0));
        builder.ret();
        release_temps_on_error();
        builder_ = nullptr;
    }

    [[nodiscard]] const Signature& class_signature(
        const int cls, const Procedure& procedure) const {
        const auto& info = classes_[static_cast<std::size_t>(cls)];
        const auto& table =
            procedure.property == PropertyKind::get   ? info.getters
            : procedure.property == PropertyKind::let ? info.letters
            : procedure.property == PropertyKind::set ? info.setters
                                                      : info.methods;
        return table.at(procedure.name);
    }

    // The fields of the class as places behind the object pointer, computed
    // once when a method starts.
    void materialize_fields(const int cls) {
        const auto& info = classes_[static_cast<std::size_t>(cls)];
        for (const auto& field : info.layout.fields) {
            const auto where =
                pointer_plus(me_, ir::kObjectHeader + field.offset);
            fields_[field.name] =
                Variable{ir::indirect(where.value),
                         field.type,
                         field.is_array,
                         field.udt,
                         field.auto_new,
                         field.with_events ? field.name + "_" : std::string{},
                         0,
                         field.coerce,
                         field.com_class};
            fields_[field.name].new_class = field.new_class;
        }
    }

    // ----- Procedures ------------------------------------------------------

    struct Loop final {
        std::string kind;  // "for" or "do"
        int exit_label{};
    };

    // Every Dim of a procedure belongs to the procedure's scope: it is
    // declared (and zeroed) when the procedure starts, as in VB6.
    void declare_locals_of(const std::vector<StmtPtr>& statements) {
        for (const auto& statement : statements) {
            if (statement->kind == StmtKind::const_decl) {
                // Array bounds may name it.
                declare_constants(statement->constants, local_constants_);
            }
            if (statement->kind == StmtKind::dim) {
                for (const auto& declaration : statement->declarations) {
                    declare_local(declaration);
                }
            }
            for (const auto& block : statement->blocks) {
                declare_locals_of(block);
            }
            declare_locals_of(statement->body);
        }
    }

    void lower_procedure(const Procedure& procedure, const int cls) {
        // The functions compile.cpp makes pass objects on as they are.
        in_thunk_ = procedure.name.rfind("wfcthunk_", 0) == 0;
        const auto& signature =
            cls < 0 ? (procedure.property == PropertyKind::let
                           ? module_setters_.at(procedure.name)
                       : procedure.property == PropertyKind::set
                           ? module_object_setters_.at(procedure.name)
                           : signatures_.at(procedure.name))
                    : class_signature(cls, procedure);
        auto& function =
            program_.functions[static_cast<std::size_t>(signature.index)];
        function.module =
            cls < 0
                ? std::string{}
                : classes_[static_cast<std::size_t>(cls)].module->display_name;
        function.spelling = procedure.spelling;
        function.line = static_cast<std::uint32_t>(procedure.at.line);
        FunctionBuilder builder(function);
        builder_ = &builder;
        locals_.clear();
        spellings_.clear();
        loops_.clear();
        owned_slots_.clear();
        with_slots_.clear();
        owned_records_.clear();
        pending_.clear();
        pending_records_.clear();
        temp_ranges_.clear();
        range_start_ = 0;
        holds_.clear();
        active_holds_.clear();
        free_holds_.clear();
        fields_.clear();
        current_ = &procedure;
        current_class_ = cls;
        result_variable_.reset();
        me_ = {};
        if (cls >= 0) {
            me_ = ir::slot(function.slot_count++);  // the object comes first
        }
        // Parameters occupy the next slots.
        for (std::size_t i = 0; i < procedure.parameters.size(); ++i) {
            const auto& parameter = procedure.parameters[i];
            if (locals_.contains(parameter.name)) {
                fail("the parameter '" + parameter.name + "' is declared twice",
                     procedure.at);
            }
            const auto index = function.slot_count++;
            spellings_[parameter.name] = parameter.spelling;
            locals_[parameter.name] = Variable{
                parameter.by_value ? ir::slot(index) : ir::indirect(index),
                parameter.type, parameter.is_array,
                parameter.type == VbType::record
                    ? find_udt(parameter.type_name, procedure.at)
                : parameter.type == VbType::object ? signature.parameter_cls[i]
                                                   : -1};
            if (parameter.type == VbType::variant) {
                locals_[parameter.name].com_class =
                    com_class_of(parameter.type_name);
                locals_[parameter.name].coerce =
                    coerce_kind(parameter.type_name);
                locals_[parameter.name].may_be_lent =
                    !parameter.by_value && !parameter.is_array &&
                    !parameter.is_param_array &&
                    locals_[parameter.name].coerce == char{};
            }
            if (parameter.by_value && is_handle(parameter.type)) {
                // The callee owns its copy of a handle parameter.
                builder.runtime(addref_service(parameter.type),
                                {ir::slot(index)});
                owned_slots_.push_back(
                    Owned{ir::slot(index), release_service(parameter.type)});
            }
        }
        if (procedure.is_function && procedure.return_type == VbType::record) {
            result_variable_ =
                Variable{ir::indirect(function.slot_count++), VbType::record,
                         false, signature.return_cls};
        } else if (procedure.is_function) {
            const auto result = builder.new_temp();
            function.result_slot = static_cast<int>(result.value);
            function.result_wide = is_handle(procedure.return_type);
            function.result_double = is_float(procedure.return_type);
            zero(result, procedure.return_type);
            if (procedure.return_type == VbType::variant &&
                coerce_kind(procedure.return_type_name) == 'o') {
                builder.runtime(Service::variant_nothing, {}, result, true);
            }
            result_variable_ = Variable{result, procedure.return_type, false,
                                        signature.return_cls};
            if (procedure.return_type == VbType::variant) {
                result_variable_->coerce =
                    coerce_kind(procedure.return_type_name);
                result_variable_->com_class =
                    com_class_of(procedure.return_type_name);
                if (procedure.returns_array) {
                    result_variable_->coerce = char{};
                    result_variable_->array_result = array_result_of(procedure);
                }
                if (const int kind = zero_kind(result_variable_->coerce);
                    kind != 0) {
                    // A Date starts as the date 0, a Currency as 0.
                    const auto start = builder.new_temp();
                    builder.runtime(Service::variant_zero,
                                    {ir::immediate(kind)}, start, true);
                    builder.runtime(Service::variant_assign,
                                    {address_of(result), start});
                }
            }
        }
        end_label_ = builder.new_label();
        builder.set_error_label(end_label_);
        error_label_ = end_label_;
        leave_label_ = end_label_;
        if (result_variable_ && result_variable_->array_result.has_value() &&
            *result_variable_->array_result != ir::ArrayResult::other) {
            // An array of the type declared, without elements yet.
            builder.runtime(
                Service::array_result,
                {ir::immediate(0),
                 ir::immediate(
                     static_cast<int>(*result_variable_->array_result) |
                     ir::kArrayResultStart)},
                result_variable_->operand, true);
        }
        entry_index_ = builder.position();
        if (options_.trace_calls) {
            program_.strings.push_back(
                (cls >= 0 ? classes_[static_cast<std::size_t>(cls)].name + "."
                          : std::string{}) +
                procedure.name);
            builder.runtime(Service::trace_call,
                            {ir::literal(static_cast<std::int64_t>(
                                program_.strings.size() - 1U))});
        }
        late_zero_.clear();
        range_start_ = entry_index_;
        see_constants_of(cls);
        labels_.clear();
        defined_labels_.clear();
        sub_returns_.clear();
        sub_stack_.reset();
        sub_table_.reset();
        setup_error_handling(procedure, builder);
        if (cls >= 0) {
            materialize_fields(cls);
        }
        declare_locals_of(procedure.body);
        lower_block(procedure.body);
        lower_sub_table();
        if (uses_errors_) {
            emit_leave_handler();
            emit_error_dispatch();
        }
        for (const auto& [name, id] : labels_) {
            static_cast<void>(id);
            if (!defined_labels_.contains(name)) {
                fail("the label '" + name + "' is not defined", procedure.at);
            }
        }
        // Hidden slots that hold strings across statements start empty.
        for (std::size_t i = 0; i < late_zero_.size(); ++i) {
            builder.insert_zero(entry_index_ + i, late_zero_[i]);
        }
        for (auto& range : temp_ranges_) {  // they lie behind that now
            range.start += late_zero_.size();
            range.end += late_zero_.size();
        }
        builder.place(end_label_);
        for (const auto& owned : with_slots_) {
            builder.runtime(owned.release, {owned.slot});
        }
        for (const auto& owned : owned_slots_) {
            builder.runtime(owned.release, {owned.slot});
        }
        for (const auto& record : owned_records_) {
            release_record(record);
        }
        // What an error left held (empty otherwise).
        for (const auto& hold : holds_) {
            builder.runtime(hold.release, {hold.slot});
        }
        record_debug_locals(function);
        builder.ret();
        release_temps_on_error();
        builder_ = nullptr;
    }

    // What a variable is for a debugger (ADR-0013): Boolean and Integer are
    // 16-bit integers, Byte unsigned 8 bits, Long 32 bits, Single and Double
    // doubles (a Single is kept as a rounded double); a String is its handle
    // to the runtime's string block; a Variant, object or array its handle.
    [[nodiscard]] ir::DebugType debug_type(const VbType type,
                                           const bool is_array,
                                           const int udt) const {
        ir::DebugType result;
        if (is_array) {
            // The handle to an array of elements of the type.
            result = debug_type(type, false, udt);
            result.array = true;
            return result;
        }
        switch (type) {
            case VbType::boolean:
            case VbType::integer:
                result.builtin = 0x0011;  // T_SHORT
                break;
            case VbType::byte:
                result.builtin = 0x0020;  // T_UCHAR
                break;
            case VbType::long_integer:
                result.builtin = 0x0074;  // T_INT4
                break;
            case VbType::single_precision:
            case VbType::double_precision:
                result.builtin = 0x0041;  // T_REAL64
                break;
            case VbType::string:
                result.string = true;
                break;
            case VbType::variant:
                result.variant = true;
                break;
            case VbType::object:
                // An object of a class the program declares: its fields;
                // otherwise (Object, a form, a control) the handle.
                if (udt >= 0 &&
                    static_cast<std::size_t>(udt) < classes_.size() &&
                    !classes_[static_cast<std::size_t>(udt)].is_form) {
                    result.object_class = udt;
                } else {
                    result.builtin = 0x0603;  // T_64PVOID
                }
                break;
            case VbType::record:
                result.record = udt;
                break;
            default:
                break;
        }
        return result;
    }

    [[nodiscard]] static bool known(const ir::DebugType& type) {
        return type.builtin != 0 || type.string || type.variant ||
               type.record >= 0 || type.object_class >= 0;
    }

    // The variables a debugger shows, as the interpreter lists them: a
    // Function's result, then the parameters (a ByRef one by its address)
    // and the locals in the order they are declared (their slots).
    void record_debug_locals(ir::Function& function) const {
        std::vector<ir::DebugLocal> declared;
        const auto add = [&](const std::string& name,
                             const Variable& variable) {
            const auto kind = variable.operand.kind;
            if (kind != ir::OperandKind::slot &&
                kind != ir::OperandKind::indirect) {
                return;
            }
            auto type =
                debug_type(variable.type, variable.is_array, variable.udt);
            if (type.string && !type.array) {
                type.fixed_length = variable.fixed;
            }
            if (known(type)) {
                declared.push_back({name, variable.operand.value,
                                    kind == ir::OperandKind::indirect, type});
            }
        };
        if (current_class_ >= 0 && me_.kind == ir::OperandKind::slot &&
            !classes_[static_cast<std::size_t>(current_class_)].is_form) {
            ir::DebugType me;
            me.object_class = current_class_;
            function.locals.push_back({"Me", me_.value, false, me});
        }
        if (result_variable_) {
            add(current_ != nullptr ? current_->spelling : function.name,
                *result_variable_);
            function.locals.insert(function.locals.end(), declared.begin(),
                                   declared.end());
            declared.clear();
        }
        for (const auto& [name, variable] : locals_) {
            const auto spelled = spellings_.find(name);
            add(spelled != spellings_.end() && !spelled->second.empty()
                    ? spelled->second
                    : name,
                variable);
        }
        std::stable_sort(declared.begin(), declared.end(),
                         [](const ir::DebugLocal& a, const ir::DebugLocal& b) {
                             return a.slot < b.slot;
                         });
        function.locals.insert(function.locals.end(), declared.begin(),
                               declared.end());
    }

    // The user-defined types (in the order of udts_) and the module-level
    // variables, for the PDB.
    void record_debug_types() {
        for (const auto& info : udts_) {
            ir::DebugRecord record;
            record.name = info.spelling.empty() ? info.name : info.spelling;
            record.size = info.size;
            for (const auto& field : info.fields) {
                auto type = debug_type(field.type, field.dynamic, field.udt);
                if (field.is_array && !field.dynamic) {
                    type.count = field.count;
                }
                if (known(type)) {
                    record.fields.push_back(
                        {field.spelling.empty() ? field.name : field.spelling,
                         field.offset, type});
                }
            }
            program_.debug_records.push_back(std::move(record));
        }
        for (const auto& info : classes_) {
            ir::DebugRecord record;
            record.name = info.module->display_name.empty()
                              ? info.name
                              : info.module->display_name;
            record.size = ir::kObjectHeader + info.layout.size;
            record.opaque = info.is_form;
            for (const auto& field : info.layout.fields) {
                if (field.name.starts_with("static:")) {
                    continue;  // a method's Static variable
                }
                auto type = debug_type(field.type, field.is_array, field.udt);
                if (known(type)) {
                    record.fields.push_back(
                        {field.spelling.empty() ? field.name : field.spelling,
                         ir::kObjectHeader + field.offset, type});
                }
            }
            program_.debug_classes.push_back(std::move(record));
        }
        const auto first_global = program_.debug_globals.size();
        for (const auto& [name, variable] : globals_) {
            if (name.starts_with("wfc") ||
                variable.operand.kind != ir::OperandKind::global) {
                continue;
            }
            const auto type =
                debug_type(variable.type, variable.is_array, variable.udt);
            const auto spelled = global_spellings_.find(name);
            if (known(type)) {
                program_.debug_globals.push_back(
                    {spelled != global_spellings_.end() &&
                             !spelled->second.empty()
                         ? spelled->second
                         : name,
                     variable.operand.value, type});
            }
        }
        // In the order they are declared (their offsets), as the
        // interpreter lists them.
        std::stable_sort(
            program_.debug_globals.begin() +
                static_cast<std::ptrdiff_t>(first_global),
            program_.debug_globals.end(),
            [](const ir::DebugGlobal& a, const ir::DebugGlobal& b) {
                return a.index < b.index;
            });
    }

    // ----- Error handling --------------------------------------------------
    //
    // A procedure with `On Error` keeps its handler (0 none, 1 Resume Next,
    // 2 and up the GoTo handlers) and the number of the running statement in
    // slots. Every pending error goes to one dispatch, which acts on them.

    static bool contains_on_error(const std::vector<StmtPtr>& statements) {
        for (const auto& statement : statements) {
            if (statement->kind == StmtKind::on_error) {
                return true;
            }
            for (const auto& block : statement->blocks) {
                if (contains_on_error(block)) {
                    return true;
                }
            }
            for (const auto& block : statement->cases) {
                if (contains_on_error(block.body)) {
                    return true;
                }
            }
            if (contains_on_error(statement->body)) {
                return true;
            }
        }
        return false;
    }

    void setup_error_handling(const Procedure& procedure,
                              FunctionBuilder& builder) {
        uses_errors_ = contains_on_error(procedure.body);
        builder.function().handles_errors = uses_errors_;
        start_labels_.clear();
        end_labels_.clear();
        handler_labels_.clear();
        current_id_ = -1;
        if (!uses_errors_) {
            return;
        }
        handler_slot_ = builder.new_temp();
        saved_handler_slot_ = builder.new_temp();
        stmt_id_slot_ = builder.new_temp();
        error_stmt_slot_ = builder.new_temp();
        in_handler_slot_ = builder.new_temp();
        line_slot_ = builder.new_temp();
        for (const auto& slot :
             {handler_slot_, saved_handler_slot_, stmt_id_slot_,
              error_stmt_slot_, in_handler_slot_, line_slot_}) {
            builder.emit(Opcode::move, slot, ir::immediate(0));
        }
        leave_label_ = builder.new_label();
        dispatch_label_ = builder.new_label();
        resume_next_label_ = builder.new_label();
        resume_retry_label_ = builder.new_label();
        builder.set_error_label(dispatch_label_);
        error_label_ = dispatch_label_;
    }

    // What follows is a statement of its own for `On Error`: after an error
    // `Resume Next` goes on at `next` (a condition that fails enters the block,
    // as in Visual Basic).
    void resume_at(const int next) {
        if (!uses_errors_) {
            return;
        }
        const int id = static_cast<int>(start_labels_.size());
        start_labels_.push_back(builder_->new_label());
        end_labels_.push_back(next);
        builder_->place(start_labels_.back());
        touch_statement(id);
    }

    // Marks the statement that is running (errors resume relative to it).
    void touch_statement(const int id) {
        if (uses_errors_ && id >= 0) {
            builder_->emit(Opcode::move, stmt_id_slot_, ir::immediate(id));
        }
    }

    // Jumps to `labels[k]` when the running statement is k.
    void dispatch_on_statement(const std::vector<int>& labels) {
        for (std::size_t k = 0; k < labels.size(); ++k) {
            const auto same = builder_->new_temp();
            builder_->compare(same, error_stmt_slot_,
                              ir::immediate(static_cast<std::int64_t>(k)),
                              Condition::equal);
            builder_->branch(Opcode::branch_nonzero, same, labels[k]);
        }
        builder_->jump(end_label_);
    }

    // `On Error` and `Resume` clear Err, as leaving a procedure from its
    // handler does (measured from VB6: corpus 267).
    void clear_err() {
        builder_->runtime(Service::error_clear, {});
        builder_->emit(Opcode::move, in_handler_slot_, ir::immediate(0));
    }

    // The way out of the procedure with no error pending.
    void emit_leave_handler() {
        builder_->place(leave_label_);
        const auto outside = builder_->new_temp();
        builder_->compare(outside, in_handler_slot_, ir::immediate(0),
                          Condition::equal);
        builder_->branch(Opcode::branch_nonzero, outside, end_label_);
        builder_->runtime(Service::error_clear, {});
        builder_->jump(end_label_);
    }

    void emit_error_dispatch() {
        builder_->place(dispatch_label_);
        // The statement that failed: a Resume goes back to or past it.
        builder_->emit(Opcode::move, error_stmt_slot_, stmt_id_slot_);
        builder_->emit(Opcode::move, globals_.at("wfcerl").operand, line_slot_);
        const auto none = builder_->new_temp();
        builder_->compare(none, handler_slot_, ir::immediate(0),
                          Condition::equal);
        // No handler: the error stays pending and leaves the procedure.
        builder_->branch(Opcode::branch_nonzero, none, end_label_);
        builder_->runtime(Service::error_acknowledge, {});
        // The statement that failed did not get to let go of what it held.
        for (const auto& hold : holds_) {
            release_hold(hold);
        }
        const auto resume_next = builder_->new_temp();
        builder_->compare(resume_next, handler_slot_, ir::immediate(1),
                          Condition::equal);
        builder_->branch(Opcode::branch_nonzero, resume_next,
                         resume_next_label_);
        // A GoTo handler runs with the handler off until a Resume.
        const auto which = builder_->new_temp();
        builder_->emit(Opcode::move, which, handler_slot_);
        builder_->emit(Opcode::move, handler_slot_, ir::immediate(0));
        builder_->emit(Opcode::move, in_handler_slot_, ir::immediate(1));
        for (std::size_t i = 0; i < handler_labels_.size(); ++i) {
            const auto matches = builder_->new_temp();
            builder_->compare(matches, which,
                              ir::immediate(static_cast<std::int64_t>(i + 2U)),
                              Condition::equal);
            builder_->branch(Opcode::branch_nonzero, matches,
                             handler_labels_[i]);
        }
        builder_->jump(end_label_);
        builder_->place(resume_next_label_);
        dispatch_on_statement(end_labels_);
        builder_->place(resume_retry_label_);
        dispatch_on_statement(start_labels_);
    }

    void lower_on_error(const Stmt& statement) {
        if (statement.text == "-1") {
            // The handler that runs is off until now.
            const int outside = builder_->new_label();
            builder_->branch(Opcode::branch_zero, in_handler_slot_, outside);
            builder_->emit(Opcode::move, handler_slot_, saved_handler_slot_);
            builder_->place(outside);
            clear_err();
            return;
        }
        const int busy = builder_->new_label();
        const bool to_label =
            statement.text != "resume next" && statement.text != "0";
        if (to_label) {
            // Inside a handler the one of the procedure stays, and the next
            // error leaves the procedure.
            builder_->runtime(Service::error_clear, {});
            builder_->branch(Opcode::branch_nonzero, in_handler_slot_, busy);
        } else {
            clear_err();
        }
        std::int64_t handler = 0;
        if (statement.text == "resume next") {
            handler = 1;
        } else if (statement.text != "0") {
            const int target = label_for(statement.text);
            std::size_t index = 0;
            while (index < handler_labels_.size() &&
                   handler_labels_[index] != target) {
                ++index;
            }
            if (index == handler_labels_.size()) {
                handler_labels_.push_back(target);
            }
            handler = static_cast<std::int64_t>(index) + 2;
        }
        builder_->emit(Opcode::move, handler_slot_, ir::immediate(handler));
        if (handler != 0) {
            builder_->emit(Opcode::move, saved_handler_slot_,
                           ir::immediate(handler));
        }
        builder_->place(busy);
    }

    void lower_resume(const Stmt& statement) {
        const int active = builder_->new_label();
        if (uses_errors_) {
            builder_->branch(Opcode::branch_nonzero, in_handler_slot_, active);
        }
        raise_number(20);
        if (!uses_errors_) {
            return;
        }
        builder_->place(active);
        // Resume switches the handler on again.
        clear_err();
        builder_->emit(Opcode::move, handler_slot_, saved_handler_slot_);
        if (statement.text.empty()) {
            builder_->jump(resume_retry_label_);
        } else if (statement.text == "next") {
            builder_->jump(resume_next_label_);
        } else {
            builder_->jump(label_for(statement.text));
        }
    }

    // `Err.Number`, `Err.Description`, `Err.Source`.
    [[nodiscard]] Value lower_err_member(const Expr& expression) {
        const std::string member = expression.text.substr(4);
        Value result;
        if (member == "number") {
            result.type = VbType::long_integer;
            result.operand = builder_->new_temp();
            builder_->runtime(Service::error_number, {}, result.operand);
            return result;
        }
        if (member == "description" || member == "source") {
            result.type = VbType::string;
            result.operand = new_owned_string();
            builder_->runtime(member == "description"
                                  ? Service::error_description
                                  : Service::error_source,
                              {}, result.operand, true);
            return result;
        }
        if (member == "helpfile") {
            result.type = VbType::string;
            result.operand = new_owned_string();
            builder_->runtime(Service::error_help_file, {}, result.operand,
                              true);
            return result;
        }
        if (member == "helpcontext") {
            result.type = VbType::long_integer;
            result.operand = builder_->new_temp();
            builder_->runtime(Service::error_help_context, {}, result.operand);
            return result;
        }
        if (member == "lastdllerror") {
            // Declare calls run in the shared runtime, which keeps the error.
            std::vector<EngineArgument> list;
            list.push_back(EngineArgument{nullptr, 'i', std::nullopt});
            const auto outputs = emit_engine_statement(
                "wfcarg0 = Err.LastDllError", list, expression.at);
            result.type = VbType::variant;
            result.operand = outputs[0];
            return result;
        }
        fail("Err." + member + " is not compiled yet", expression.at);
    }

    // `Err.Number = n`, `Err.Source = s` and the other properties.
    void lower_err_assignment(const Stmt& statement) {
        const std::string member = statement.target->text.substr(4);
        static const char* const fields[] = {"number", "source", "description",
                                             "helpfile", "helpcontext"};
        int field = -1;
        for (int i = 0; i < 5; ++i) {
            if (member == fields[i]) {
                field = i;
            }
        }
        if (field < 0) {
            fail("Err." + member + " cannot be assigned", statement.at);
        }
        const auto value = lower_expression(*statement.expr);
        Operand number = ir::immediate(0);
        Operand text = ir::immediate(0);
        if (field == 0 || field == 4) {
            number = to_long(value, statement.at).operand;
        } else {
            text = to_string_value(value, statement.at).operand;
        }
        builder_->runtime(Service::error_assign,
                          {ir::immediate(field), number, text});
    }

    // `Err.Clear` and `Err.Raise number [, source [, description]]`.
    void lower_err_statement(const Stmt& statement) {
        if (statement.text == "err.clear") {
            builder_->runtime(Service::error_clear, {});
            return;
        }
        if (statement.text != "err.raise" || statement.items.empty() ||
            statement.items.size() > 5U) {
            fail(statement.text + " is not compiled yet", statement.at);
        }
        std::vector<Operand> arguments;
        const auto number = lower_expression(*statement.items[0]);
        arguments.push_back(to_long(number, statement.at).operand);
        if (statement.error_statement) {
            // `Error number`, which the runtime knows by the help context.
            const Operand none = ir::immediate(0);
            arguments.insert(arguments.end(),
                             {none, none, none, ir::immediate(-2)});
            builder_->runtime(Service::error_raise_help, std::move(arguments));
            return;
        }
        for (std::size_t i = 1; i < 3U; ++i) {
            if (i < statement.items.size() && statement.items[i]) {
                const auto text = lower_expression(*statement.items[i]);
                if (text.type != VbType::string) {
                    fail("Err.Raise needs String arguments here",
                         statement.items[i]->at);
                }
                arguments.push_back(text.operand);
            } else {
                arguments.push_back(ir::immediate(0));
            }
        }
        if (statement.items.size() > 3U) {
            // The help file and the help context.
            if (statement.items[3]) {
                const auto file = lower_expression(*statement.items[3]);
                if (file.type != VbType::string) {
                    fail("Err.Raise needs String arguments here",
                         statement.items[3]->at);
                }
                arguments.push_back(file.operand);
            } else {
                arguments.push_back(ir::immediate(0));
            }
            if (statement.items.size() > 4U && statement.items[4]) {
                arguments.push_back(
                    to_long(lower_expression(*statement.items[4]), statement.at)
                        .operand);
            } else {
                arguments.push_back(ir::immediate(0));
            }
            builder_->runtime(Service::error_raise_help, std::move(arguments));
            return;
        }
        builder_->runtime(Service::error_raise, std::move(arguments));
    }

    void zero(const Operand slot, const VbType type) {
        if (is_handle(type) || is_float(type)) {
            builder_->move_wide(slot, ir::immediate(0));
        } else {
            builder_->emit(Opcode::move, slot, ir::immediate(0));
        }
    }

    // A Static variable keeps its value between calls: a cell of the globals
    // area that only this procedure names.
    void declare_static(const Declaration& declaration) {
        if (declaration.is_array && !declaration.bounds.empty() &&
            declaration.type == VbType::record) {
            fail("a fixed-size Static array of records is not compiled yet",
                 declaration.at);
        }
        if (current_class_ >= 0 && !declaration.is_array &&
            declaration.type != VbType::record) {
            // In a class the variable lives in the object.
            const auto& info =
                classes_[static_cast<std::size_t>(current_class_)];
            const std::string key =
                "static:" + current_->name + ":" + declaration.name;
            for (const auto& field : info.layout.fields) {
                if (field.name == key) {
                    auto place =
                        field_place(Value{me_, VbType::object, current_class_},
                                    field, declaration.at);
                    place.coerce = field.coerce;
                    place.com_class = field.com_class;
                    place.new_class = field.new_class;
                    locals_[declaration.name] = place;
                    return;
                }
            }
        }
        int record = -1;
        std::int64_t cells = 1;
        if (declaration.type == VbType::record) {
            record = find_udt(declaration.type_name, declaration.at);
            if (!declaration.is_array) {
                cells = udts_[static_cast<std::size_t>(record)].size / 8;
            }
        } else if (declaration.type == VbType::object) {
            record = class_of(declaration.type_name, declaration.at);
        }
        auto variable = Variable{
            ir::global(static_cast<std::int64_t>(program_.globals.size())),
            declaration.type, declaration.is_array, record, declaration.is_new};
        if (declaration.is_array) {
            variable.fixed = declaration.fixed_length;
            if (declaration.type == VbType::variant) {
                variable.com_class = com_class_of(declaration.type_name);
                variable.coerce = coerce_kind(declaration.type_name);
                variable.new_class = new_class_of(declaration);
            }
        } else if (declaration.is_new && declaration.type == VbType::variant) {
            variable.com_class = com_class_of(declaration.type_name);
            variable.coerce = coerce_kind(declaration.type_name);
            variable.new_class = new_class_of(declaration);
        }
        locals_[declaration.name] = variable;
        for (std::int64_t i = 0; i < cells; ++i) {
            program_.globals.push_back(ir::Global{declaration.name});
        }
        if (declaration.is_array && !declaration.bounds.empty()) {
            // A fixed-size one is allocated once, when the program starts,
            // as a module-level array is (its bounds are constants).
            global_arrays_.push_back(GlobalArray{variable, &declaration});
        }
    }

    void declare_local(const Declaration& declaration) {
        require_type(declaration);
        spellings_[declaration.name] = declaration.spelling;
        if (locals_.contains(declaration.name) ||
            (result_variable_.has_value() &&
             declaration.name == current_->name)) {
            fail("'" + declaration.name + "' is already declared",
                 declaration.at);
        }
        if (declaration.is_static) {
            declare_static(declaration);
            return;
        }
        if (declaration.type == VbType::object && !declaration.is_array) {
            const auto slot = builder_->new_temp();
            // Owned slots start as zero at entry: a pending error may jump
            // past this declaration to the release of every owned slot.
            late_zero_.push_back(slot);
            builder_->move_wide(slot, ir::immediate(0));
            locals_[declaration.name] =
                Variable{slot, VbType::object, false,
                         class_of(declaration.type_name, declaration.at),
                         declaration.is_new};
            owned_slots_.push_back(Owned{slot, Service::object_release});
            return;
        }
        if (declaration.type == VbType::record && declaration.is_array) {
            // An array of records: a handle like any array.
            const int record = find_udt(declaration.type_name, declaration.at);
            const auto handle = builder_->new_temp();
            late_zero_.push_back(handle);
            builder_->move_wide(handle, ir::immediate(0));
            const auto variable =
                Variable{handle, VbType::record, true, record};
            locals_[declaration.name] = variable;
            owned_slots_.push_back(Owned{handle, Service::array_release});
            if (!declaration.bounds.empty()) {
                const bool constant = bounds_constant(declaration.bounds);
                emit_array_allocation(variable, declaration.bounds, constant,
                                      false, constant);
            }
            return;
        }
        if (declaration.type == VbType::record) {
            const int record = find_udt(declaration.type_name, declaration.at);
            const auto slots = udts_[static_cast<std::size_t>(record)].size / 8;
            // The record lives in consecutive slots; its first byte is in the
            // last one (memory runs up while slot numbers run down).
            Operand last;
            const bool owns =
                !udts_[static_cast<std::size_t>(record)].string_offsets.empty();
            for (std::int64_t i = 0; i < slots; ++i) {
                last = builder_->new_temp();
                if (owns) {
                    late_zero_.push_back(last);
                }
                builder_->move_wide(last, ir::immediate(0));
            }
            locals_[declaration.name] =
                Variable{last, VbType::record, false, record};
            if (!udts_[static_cast<std::size_t>(record)]
                     .string_offsets.empty()) {
                owned_records_.push_back(OwnedRecord{last, record});
            }
            return;
        }
        const auto slot = builder_->new_temp();
        if (declaration.is_array || declaration.type == VbType::string ||
            declaration.type == VbType::variant) {
            late_zero_.push_back(slot);  // see above
        }
        if (declaration.is_array) {
            // An array is a handle; a fixed-size one is allocated now.
            builder_->move_wide(slot, ir::immediate(0));
            auto variable =
                Variable{slot, declaration.type, true,
                         declaration.type == VbType::object
                             ? class_of(declaration.type_name, declaration.at)
                             : -1};
            variable.fixed = declaration.fixed_length;
            variable.auto_new = declaration.is_new;
            variable.new_class = new_class_of(declaration);
            if (declaration.type == VbType::variant) {
                variable.com_class = com_class_of(declaration.type_name);
                variable.coerce = coerce_kind(declaration.type_name);
            }
            locals_[declaration.name] = variable;
            owned_slots_.push_back(Owned{slot, Service::array_release});
            if (!declaration.bounds.empty()) {
                const bool constant = bounds_constant(declaration.bounds);
                emit_array_allocation(variable, declaration.bounds, constant,
                                      false, constant);
            }
            return;
        }
        zero(slot, declaration.type);
        locals_[declaration.name] = Variable{slot, declaration.type};
        if (declaration.type == VbType::variant) {
            locals_[declaration.name].coerce =
                coerce_kind(declaration.type_name);
            locals_[declaration.name].com_class =
                com_class_of(declaration.type_name);
            locals_[declaration.name].auto_new = declaration.is_new;
            locals_[declaration.name].new_class = new_class_of(declaration);
            if (const char kind = locals_[declaration.name].coerce;
                kind != 0 && kind != 'o') {
                // A Date starts as the date 0, a Currency as 0.
                store_value(locals_[declaration.name],
                            Value{ir::immediate(0), VbType::integer},
                            declaration.at);
            }
        }
        if (declaration.type == VbType::string) {
            owned_slots_.push_back(Owned{slot, Service::string_release});
            if (declaration.fixed_length > 0) {
                // It always has its length: null characters to begin with.
                locals_[declaration.name].fixed = declaration.fixed_length;
                program_.strings.push_back(std::string(
                    static_cast<std::size_t>(declaration.fixed_length), '\0'));
                builder_->runtime(
                    Service::string_assign,
                    {address_of(slot), ir::literal(static_cast<std::int64_t>(
                                           program_.strings.size() - 1U))});
            }
        } else if (declaration.type == VbType::variant) {
            owned_slots_.push_back(Owned{slot, Service::variant_release});
            if (coerce_kind(declaration.type_name) == 'o' &&
                !declaration.is_new) {
                // An Object variable starts as Nothing.
                builder_->runtime(Service::variant_nothing, {}, slot, true);
            }
        } else if (declaration.type == VbType::object) {
            owned_slots_.push_back(Owned{slot, Service::object_release});
        }
    }

    // Which zero `variant_zero` gives for the type a Variant keeps; 0: none.
    [[nodiscard]] static int zero_kind(const char coerce) {
        return coerce == 'd' ? 1 : coerce == 'c' ? 2 : coerce == 'm' ? 3 : 0;
    }

    [[nodiscard]] static int element_kind(const VbType type) {
        return type == VbType::record    ? 3
               : type == VbType::variant ? 4
               : type == VbType::object  ? 5
               : type == VbType::string  ? 2
                                         : (is_float(type) ? 1 : 0);
    }

    // The String offsets of a record type as a read-only blob of the image: a
    // count and the offsets (int32); it is stored like a String literal.
    [[nodiscard]] int descriptor_of(const int udt) {
        const auto found = descriptors_.find(udt);
        if (found != descriptors_.end()) {
            return found->second;
        }
        const auto& offsets =
            udts_[static_cast<std::size_t>(udt)].string_offsets;
        std::string blob;
        const auto put = [&blob](const std::int32_t value) {
            blob.append(reinterpret_cast<const char*>(&value), sizeof(value));
        };
        put(static_cast<std::int32_t>(offsets.size()));
        for (const auto offset : offsets) {
            put(static_cast<std::int32_t>(offset));
        }
        program_.strings.push_back(std::move(blob));
        const int index = static_cast<int>(program_.strings.size() - 1U);
        descriptors_[udt] = index;
        return index;
    }

    // Whether every bound folds to a constant (otherwise the array is
    // dimensioned from the values of the bounds at run time).
    [[nodiscard]] bool bounds_constant(const std::vector<ArrayBound>& bounds) {
        for (const auto& bound : bounds) {
            for (const Expr* expression : {bound.low.get(), bound.high.get()}) {
                if (expression == nullptr) {
                    continue;
                }
                try {
                    static_cast<void>(fold(*expression));
                } catch (const LowerFailure&) {
                    return false;
                }
            }
        }
        return true;
    }

    // Dimensions an array: the bounds are constants (`constant`) or
    // expressions evaluated now (ReDim).
    void emit_array_allocation(const Variable& variable,
                               const std::vector<ArrayBound>& bounds,
                               const bool fixed, const bool preserve,
                               const bool constant) {
        const auto dims = static_cast<int>(bounds.size());
        if (dims < 1 || dims > 3) {
            fail("arrays of one to three dimensions are compiled so far",
                 Position{});
        }
        // The bounds go to consecutive slots; the service reads them upwards
        // in memory, which is downwards in slot numbers.
        const auto count = 2 * dims;
        std::vector<Operand> slots;
        for (int i = 0; i < count; ++i) {
            slots.push_back(builder_->new_temp());
        }
        const auto place = [&](const int index) {
            return slots[static_cast<std::size_t>(count - 1 - index)];
        };
        for (int k = 0; k < dims; ++k) {
            const auto& bound = bounds[static_cast<std::size_t>(k)];
            for (int side = 0; side < 2; ++side) {
                const Expr* expression =
                    side == 0 ? bound.low.get() : bound.high.get();
                Operand value =
                    ir::immediate(side == 0 ? module_.option_base : 0);
                if (expression != nullptr) {
                    if (constant) {
                        const auto folded = fold(*expression);
                        value = fold_convert(folded, VbType::long_integer,
                                             expression->at)
                                    .operand;
                    } else {
                        value = to_long(lower_expression(*expression),
                                        expression->at)
                                    .operand;
                    }
                }
                builder_->emit(Opcode::move, place(2 * k + side), value);
            }
        }
        const auto block = builder_->new_temp();
        builder_->emit(Opcode::address, block, place(0));
        const auto [record_size, record_strings] = record_layout(variable);
        builder_->runtime(
            Service::array_redim,
            {address_of(variable.operand),
             ir::immediate(allocation_flags(variable) | (fixed ? 0x100 : 0)),
             ir::immediate(dims), block, ir::immediate(preserve ? 1 : 0),
             record_size, record_strings});
    }

    // The kind of the elements and what a new one is, for the runtime.
    [[nodiscard]] static int allocation_flags(const Variable& array) {
        return element_kind(array.type) |
               ((array.type == VbType::variant ? zero_kind(array.coerce)
                                               : array.fixed)
                << 16);
    }

    // For an array of records, the size of one and where its handles are.
    [[nodiscard]] std::pair<Operand, Operand> record_layout(
        const Variable& array) {
        if (array.type != VbType::record) {
            return {ir::immediate(0), ir::immediate(0)};
        }
        // The bytes of the descriptor start after the 8-byte string header.
        const auto handle = builder_->new_temp();
        builder_->move_wide(handle, ir::literal(descriptor_of(array.udt)));
        return {ir::immediate(udts_[static_cast<std::size_t>(array.udt)].size),
                pointer_plus(handle, 8)};
    }

    [[nodiscard]] Variable find_variable(const std::string& name,
                                         const Position at) {
        if (const auto found = locals_.find(name); found != locals_.end()) {
            return found->second;
        }
        if (result_variable_.has_value() && name == current_->name) {
            return *result_variable_;
        }
        if (const auto* field = field_of_me(name)) {
            return *field;
        }
        if (const auto* variable = module_variable(name)) {
            return *variable;
        }
        if (class_declares(current_class_, name)) {
            // A Property without a Get, or a Sub, Function or Property Get
            // that is given a value.
            fail("'" + name + "' of the class cannot be used like this", at);
        }
        if (current_ != nullptr && !class_index_.contains(name)) {
            if (explicit_at(at)) {
                fail("variable '" + name + "' is not defined", at);
            }
            // Visual Basic declares a variable by its first use.
            return declare_implicit(name);
        }
        fail("'" + name + "' is not declared", at);
    }

    // Whether the class declares a Sub, Function or Property of the name.
    [[nodiscard]] bool class_declares(const int cls,
                                      const std::string& name) const {
        if (cls < 0) {
            return false;
        }
        const auto& info = classes_[static_cast<std::size_t>(cls)];
        return info.methods.contains(name) || info.getters.contains(name) ||
               info.letters.contains(name) || info.setters.contains(name);
    }

    // Whether the running procedure or its class declares the name as a
    // constant, or the class has it as a member (a form also as a built-in
    // one or a control): what a standard module calls by that name is out of
    // reach then.
    [[nodiscard]] bool hides_module_name(const std::string& name) const {
        if (local_constants_.contains(name) ||
            class_declares(current_class_, name) || is_host_member(name)) {
            return true;
        }
        const auto constants = class_constants_.find(constant_class_);
        return constants != class_constants_.end() &&
               constants->second.contains(name);
    }

    // The field of Me that the name means; a constant of the procedure comes
    // before it.
    [[nodiscard]] const Variable* field_of_me(const std::string& name) const {
        const auto found = fields_.find(name);
        return found != fields_.end() && !local_constants_.contains(name)
                   ? &found->second
                   : nullptr;
    }

    // The variable of a standard module that the name means here.
    [[nodiscard]] const Variable* module_variable(
        const std::string& name) const {
        const auto found = globals_.find(name);
        return found != globals_.end() && !hides_module_name(name)
                   ? &found->second
                   : nullptr;
    }

    // The Sub, Function or Property Get of a standard module, likewise.
    [[nodiscard]] const Signature* module_procedure(
        const std::string& name) const {
        const auto found = signatures_.find(name);
        return found != signatures_.end() && !hides_module_name(name)
                   ? &found->second
                   : nullptr;
    }

    // Whether a `Declare` of the program is what the name means here.
    [[nodiscard]] bool names_external(const std::string& name) const {
        return externals_.contains(name) && !hides_module_name(name);
    }

    // Whether the name is a procedure of a standard module: a variable of the
    // running procedure or a field of its class with that name hides it.
    [[nodiscard]] bool names_procedure(const std::string& name) const {
        return module_procedure(name) != nullptr && !locals_.contains(name) &&
               !fields_.contains(name);
    }

    // Whether the name is a variable, a field or the result of the procedure.
    [[nodiscard]] bool has_variable(const std::string& name) const {
        return locals_.contains(name) || field_of_me(name) != nullptr ||
               module_variable(name) != nullptr ||
               (result_variable_.has_value() && name == current_->name);
    }

    // A string temporary owned by the current statement.
    [[nodiscard]] Operand new_owned_string() {
        const auto temp = builder_->new_temp();
        pending_.push_back(Owned{temp, Service::string_release});
        return temp;
    }

    // A Variant temporary owned by the current statement.
    [[nodiscard]] Operand new_owned_variant() {
        const auto temp = builder_->new_temp();
        pending_.push_back(Owned{temp, Service::variant_release});
        return temp;
    }

    // Releases the temporaries of the statement that just ended.
    void flush_temps() {
        if (!pending_.empty()) {
            temp_ranges_.push_back(
                TempRange{range_start_, builder_->position(), pending_});
        }
        for (const auto& temp : pending_) {
            builder_->runtime(temp.release, {temp.slot});
        }
        pending_.clear();
        for (const auto& record : pending_records_) {
            if (!udts_[static_cast<std::size_t>(record.udt)]
                     .string_offsets.empty()) {
                reset_record(record);
            }
        }
        pending_records_.clear();
        for (auto& hold : active_holds_) {
            for (const auto& slot : hold.slots) {
                release_hold(Owned{slot, hold.release});
            }
            free_holds_[{hold.release, hold.slots.size()}].push_back(
                std::move(hold.slots));
        }
        active_holds_.clear();
        range_start_ = builder_->position();
    }

    // ----- Temporaries of a statement that fails -----------------------------
    //
    // An error leaves a statement before `flush_temps` releases its
    // temporaries. Each place where that can happen goes through code behind
    // the procedure that releases those made so far, in the order they were
    // made, and then to where the error was going. Statements that do not fail
    // run none of it.

    // The temporaries that the code from `start` to `end` makes. Their releases
    // follow from `end` on, one instruction each.
    struct TempRange final {
        std::size_t start{};
        std::size_t end{};
        std::vector<Owned> temps;
    };

    // One of them, and the instruction that gives it its first value.
    struct MadeTemp final {
        Owned owned;
        std::size_t made{};
    };

    // Arithmetic that can raise an error (6 or 11).
    [[nodiscard]] static bool may_fail(const ir::Instruction& instruction) {
        switch (instruction.op) {
            case Opcode::divide:
            case Opcode::modulo:
            case Opcode::fadd:
            case Opcode::fsub:
            case Opcode::fmul:
            case Opcode::fdivide:
            case Opcode::round_single:
            case Opcode::narrow:
                return true;
            case Opcode::add:
            case Opcode::sub:
            case Opcode::mul:
            case Opcode::negate:
                return instruction.check != Check::none;
            default:
                return false;
        }
    }

    // Where the labels of a procedure are, and the first and the last jump to
    // each.
    struct LabelUse final {
        std::size_t at{};
        std::size_t first_jump{SIZE_MAX};
        std::size_t last_jump{};
    };
    [[nodiscard]] static std::vector<LabelUse> label_uses(
        const ir::Function& function) {
        std::vector<LabelUse> uses(
            static_cast<std::size_t>(function.label_count));
        for (std::size_t i = 0; i < function.code.size(); ++i) {
            const auto& instruction = function.code[i];
            switch (instruction.op) {
                case Opcode::label:
                    uses[static_cast<std::size_t>(instruction.target)].at = i;
                    break;
                case Opcode::jump:
                case Opcode::branch_zero:
                case Opcode::branch_nonzero:
                case Opcode::check_error: {
                    auto& use =
                        uses[static_cast<std::size_t>(instruction.target)];
                    use.first_jump = std::min(use.first_jump, i);
                    use.last_jump = std::max(use.last_jump, i);
                    break;
                }
                default:
                    break;
            }
        }
        std::sort(
            uses.begin(), uses.end(),
            [](const LabelUse& a, const LabelUse& b) { return a.at < b.at; });
        return uses;
    }

    // Whether a jump from elsewhere reaches the code from `from` to `to`.
    [[nodiscard]] static bool is_entered(const std::vector<LabelUse>& labels,
                                         const std::size_t from,
                                         const std::size_t to) {
        auto label =
            std::upper_bound(labels.begin(), labels.end(), from,
                             [](const std::size_t at, const LabelUse& use) {
                                 return at < use.at;
                             });
        for (; label != labels.end() && label->at < to; ++label) {
            if (label->first_jump != SIZE_MAX &&
                (label->first_jump < from || label->last_jump >= to)) {
                return true;
            }
        }
        return false;
    }

    // Runs when the code of the procedure is complete.
    void release_temps_on_error() {
        if (temp_ranges_.empty()) {
            return;
        }
        auto& code = builder_->function().code;
        const auto labels = label_uses(builder_->function());
        // Temporaries that a jump can pass by: they start empty and are made
        // empty again after the release at this place.
        std::vector<std::pair<std::size_t, Operand>> emptied;
        std::vector<std::pair<TempRange, std::vector<MadeTemp>>> ranges;
        for (const auto& range : temp_ranges_) {
            std::map<std::int64_t, std::size_t> made;  // by slot
            for (auto i = range.start; i < range.end; ++i) {
                if (code[i].dst.kind == OperandKind::slot) {
                    made.try_emplace(code[i].dst.value, i);
                }
            }
            std::vector<MadeTemp> temps;
            for (std::size_t i = 0; i < range.temps.size(); ++i) {
                const auto& owned = range.temps[i];
                const auto found = made.find(owned.slot.value);
                const auto at =
                    found != made.end() ? found->second : range.start;
                if (found == made.end() || is_entered(labels, at, range.end)) {
                    emptied.emplace_back(range.end + i, owned.slot);
                }
                temps.push_back(MadeTemp{owned, at});
            }
            std::stable_sort(temps.begin(), temps.end(),
                             [](const MadeTemp& a, const MadeTemp& b) {
                                 return a.made < b.made;
                             });
            ranges.emplace_back(range, std::move(temps));
        }
        for (const auto& [range, temps] : ranges) {
            release_range_on_error(range, temps);
        }
        if (emptied.empty()) {
            return;
        }
        const auto empty = [](const Operand& slot) {
            ir::Instruction instruction;
            instruction.op = Opcode::move;
            instruction.dst = slot;
            instruction.a = ir::immediate(0);
            instruction.wide = true;
            return instruction;
        };
        std::vector<ir::Instruction> whole;
        whole.reserve(code.size() + 2U * emptied.size());
        for (const auto& [at, slot] : emptied) {
            whole.push_back(empty(slot));
        }
        auto next = emptied.begin();
        for (std::size_t i = 0; i < code.size(); ++i) {
            const auto line = code[i].line;
            whole.push_back(std::move(code[i]));
            for (; next != emptied.end() && next->first == i; ++next) {
                whole.push_back(empty(next->second));
                whole.back().line = line;
            }
        }
        code = std::move(whole);
    }

    void release_range_on_error(const TempRange& range,
                                const std::vector<MadeTemp>& temps) {
        // A way in: how many temporaries there are, and which of them is the
        // result of the call that failed (it goes first, as in Visual Basic).
        struct Entry final {
            std::size_t count{};
            std::optional<std::size_t> result;
            int label{};
        };
        std::vector<Entry> entries;
        std::set<std::size_t> counts;
        const int leave = builder_->function().error_label;
        std::size_t count = 0;
        for (auto i = range.start; i < range.end; ++i) {
            // An operation that fails gives no value; a call that does has
            // one, which the check behind it finds.
            const auto& code = builder_->function().code;
            const bool is_check =
                code[i].op == Opcode::check_error && code[i].target == leave;
            if (count > 0 && (is_check || may_fail(code[i]))) {
                std::optional<std::size_t> result;
                if (is_check && code[i - 1].op == Opcode::call &&
                    code[i - 1].dst.kind == OperandKind::slot &&
                    temps[count - 1].owned.slot.value ==
                        code[i - 1].dst.value) {
                    result = count - 1;
                }
                auto entry = std::find_if(
                    entries.begin(), entries.end(), [&](const Entry& known) {
                        return known.count == count && known.result == result;
                    });
                if (entry == entries.end()) {
                    entries.push_back(
                        Entry{count, result, builder_->new_label()});
                    entry = std::prev(entries.end());
                    counts.insert(count);
                }
                auto& instruction = builder_->function().code[i];
                (is_check ? instruction.target : instruction.error_target) =
                    entry->label;
            }
            while (count < temps.size() && temps[count].made <= i) {
                ++count;
            }
        }
        if (entries.empty()) {
            return;
        }
        const int shared = builder_->new_label();
        const auto present = builder_->new_temp();
        for (const auto& entry : entries) {
            builder_->place(entry.label);
            if (entry.result.has_value()) {
                release_hold(temps[*entry.result].owned);
            }
            if (counts.size() > 1U) {
                builder_->emit(
                    Opcode::move, present,
                    ir::immediate(static_cast<std::int64_t>(entry.count)));
            }
            if (&entry != &entries.back()) {
                builder_->jump(shared);
            }
        }
        builder_->place(shared);
        std::size_t done = 0;
        for (const auto until : counts) {
            if (done > 0) {
                const auto more = builder_->new_temp();
                builder_->compare(
                    more, present,
                    ir::immediate(static_cast<std::int64_t>(done)),
                    Condition::greater);
                builder_->branch(Opcode::branch_zero, more, leave);
            }
            for (; done < until; ++done) {
                release_hold(temps[done].owned);
            }
        }
        builder_->jump(leave);
    }

    // ----- Holding values during a call ------------------------------------
    //
    // A handle read from a variable is borrowed: the variable owns it. Code
    // that runs before the handle is used for the last time (a later argument,
    // the called procedure) can give the variable another value, which would
    // free the one in use. The statement then holds a reference of its own.
    // Unlike the temporaries in `pending_`, held slots are zeroed at entry and
    // after each use, so the error dispatch can release all of them, and later
    // statements use them again.

    // `count` consecutive slots that own handles until the statement ends.
    [[nodiscard]] std::vector<Operand> take_hold(const Service release,
                                                 const std::size_t count) {
        std::vector<Operand> slots;
        auto& free = free_holds_[{release, count}];
        if (!free.empty()) {
            slots = std::move(free.back());
            free.pop_back();
        } else {
            for (std::size_t i = 0; i < count; ++i) {
                slots.push_back(builder_->new_temp());
                late_zero_.push_back(slots.back());
                holds_.push_back(Owned{slots.back(), release});
            }
        }
        active_holds_.push_back(Hold{release, slots});
        return slots;
    }

    void release_hold(const Owned& hold) {
        builder_->runtime(hold.release, {hold.slot});
        builder_->move_wide(hold.slot, ir::immediate(0));
    }

    // Whether the handle lives to the end of the statement by itself: it is
    // Nothing or a literal, a temporary of the statement, Me (the caller holds
    // it) or the object of a With block.
    [[nodiscard]] bool outlives_statement(const Operand& operand) const {
        if (operand.kind == OperandKind::immediate ||
            operand.kind == OperandKind::literal) {
            return true;
        }
        const auto same = [&operand](const Operand& other) {
            return operand.kind == other.kind && operand.value == other.value;
        };
        return same(me_) ||
               std::any_of(
                   pending_.begin(), pending_.end(),
                   [&](const Owned& owned) { return same(owned.slot); }) ||
               std::any_of(
                   with_targets_.begin(), with_targets_.end(),
                   [&](const WithTarget& with) { return same(with.operand); });
    }

    // The value, with a reference of the statement's own when it needs one.
    [[nodiscard]] Value held(Value value) {
        if (!is_handle(value.type) || outlives_statement(value.operand)) {
            return value;
        }
        Operand source = value.operand;
        if (source.kind != OperandKind::slot) {
            source = builder_->new_temp();  // handles are read through a slot
            builder_->move_wide(source, value.operand);
        }
        value.operand = take_hold(release_service(value.type), 1U).front();
        builder_->runtime(assign_service(value.type),
                          {address_of(value.operand), source});
        return value;
    }

    // Whether evaluating the expression (none: an omitted argument) and
    // converting its value runs no code that could change a variable. A
    // Variant or an object can run its default member.
    [[nodiscard]] bool is_inert(const Expr* expression) {
        if (expression == nullptr) {
            return true;
        }
        const auto operands_inert = [&] {
            return std::all_of(expression->operands.begin(),
                               expression->operands.end(),
                               [&](const ExprPtr& operand) {
                                   return is_inert(operand.get());
                               });
        };
        switch (expression->kind) {
            case ExprKind::integer_literal:
            case ExprKind::real_literal:
            case ExprKind::string_literal:
            case ExprKind::date_literal:
            case ExprKind::boolean_literal:
                return true;
            case ExprKind::unary:
            case ExprKind::binary:
                return operands_inert();
            case ExprKind::name: {
                if (!has_variable(expression->text)) {
                    return false;
                }
                const auto type =
                    find_variable(expression->text, expression->at).type;
                return type == VbType::string || is_numeric(type);
            }
            case ExprKind::call: {
                if (const auto array = find_array(expression->text)) {
                    return (array->type == VbType::string ||
                            is_numeric(array->type)) &&
                           operands_inert();
                }
                return !has_variable(expression->text) &&
                       module_procedure(expression->text) == nullptr &&
                       own_member(expression->text) == nullptr &&
                       std::any_of(std::begin(kBuiltins), std::end(kBuiltins),
                                   [&](const Builtin& builtin) {
                                       return expression->text == builtin.name;
                                   }) &&
                       operands_inert();
            }
            default:
                return false;
        }
    }

    [[nodiscard]] bool are_inert(const std::vector<const Expr*>& expressions,
                                 const std::size_t first = 0) {
        for (std::size_t i = first; i < expressions.size(); ++i) {
            if (!is_inert(expressions[i])) {
                return false;
            }
        }
        return true;
    }

    // The object of a call. The called code can reach every variable but a
    // local one, which only the arguments can change.
    [[nodiscard]] Value held_receiver(
        const Value& object, const std::vector<const Expr*>& arguments) {
        const bool is_local =
            object.operand.kind == OperandKind::slot &&
            std::any_of(locals_.begin(), locals_.end(), [&](const auto& local) {
                return local.second.operand.kind == OperandKind::slot &&
                       local.second.operand.value == object.operand.value;
            });
        return is_local && are_inert(arguments) ? object : held(object);
    }

    // The value of `name(items) = value`, which is evaluated before the items.
    [[nodiscard]] Value held_for_items(const Stmt& statement) {
        const auto value = lower_expression(*statement.expr);
        const bool inert = std::all_of(
            statement.items.begin(), statement.items.end(),
            [&](const ExprPtr& item) { return is_inert(item.get()); });
        return inert ? value : held(value);
    }

    // The value assigned to `target` (`object.member(arguments)`), which is
    // evaluated before the object and the arguments.
    [[nodiscard]] Value held_for_target(const Value& value,
                                        const Expr& target) {
        const Expr& object = *target.operands[0];
        bool inert = object.kind == ExprKind::with_target ||
                     (object.kind == ExprKind::name &&
                      (object.text == "me" ||
                       (has_variable(object.text) &&
                        !find_variable(object.text, object.at).auto_new)));
        for (std::size_t i = 1; i < target.operands.size(); ++i) {
            inert = inert && is_inert(target.operands[i].get());
        }
        return inert ? value : held(value);
    }

    // ----- Statements ------------------------------------------------------

    void lower_block(const std::vector<StmtPtr>& statements) {
        for (const auto& statement : statements) {
            lower_statement(*statement);
        }
    }

    void lower_statement(const Stmt& statement) {
        // The instructions of this statement that a nested statement has not
        // claimed get its line (ADR-0013).
        const auto first = builder_->position();
        lower_statement_lines(statement);
        builder_->mark_line(first, statement.at.line);
    }

    void lower_statement_lines(const Stmt& statement) {
        int id = -1;
        if (uses_errors_) {
            id = static_cast<int>(start_labels_.size());
            start_labels_.push_back(builder_->new_label());
            end_labels_.push_back(builder_->new_label());
            builder_->place(start_labels_.back());
            current_id_ = id;
            touch_statement(id);
        }
        lower_statement_body(statement);
        flush_temps();
        if (id >= 0) {
            builder_->place(end_labels_[static_cast<std::size_t>(id)]);
        }
    }

    void lower_statement_body(const Stmt& statement) {
        switch (statement.kind) {
            case StmtKind::dim:
                break;  // declared when the procedure starts
            case StmtKind::assign:
                lower_assignment(statement);
                break;
            case StmtKind::print:
                lower_print(statement);
                break;
            case StmtKind::if_block:
                lower_if(statement);
                break;
            case StmtKind::for_loop:
                lower_for(statement);
                break;
            case StmtKind::do_loop:
                lower_do(statement);
                break;
            case StmtKind::while_loop:
                lower_while(statement);
                break;
            case StmtKind::call:
                lower_call_statement(statement);
                break;
            case StmtKind::set_object:
                lower_set(statement);
                break;
            case StmtKind::with_block:
                lower_with(statement);
                break;
            case StmtKind::for_each:
                lower_for_each(statement);
                break;
            case StmtKind::engine:
                lower_engine_statement(statement);
                break;
            case StmtKind::call_member:
                static_cast<void>(lower_object_call(*statement.expr, false));
                break;
            case StmtKind::exit:
                lower_exit(statement);
                break;
            case StmtKind::select_case:
                lower_select(statement);
                break;
            case StmtKind::const_decl:
                break;  // declared with the locals of the procedure
            case StmtKind::label: {
                if (statement.maybe_call &&
                    (module_procedure(statement.text) != nullptr ||
                     (current_class_ >= 0 &&
                      classes_[static_cast<std::size_t>(current_class_)]
                          .methods.contains(statement.text)))) {
                    // `Name : ...` where Name is a procedure: a call.
                    static_cast<void>(
                        lower_call(statement.text, {}, statement.at, false));
                    break;
                }
                if (!defined_labels_.insert(statement.text).second) {
                    fail("the label '" + statement.text + "' is defined twice",
                         statement.at);
                }
                builder_->place(label_for(statement.text));
                if (uses_errors_ && statement.text.starts_with("line")) {
                    builder_->emit(
                        Opcode::move, line_slot_,
                        ir::immediate(std::stoll(statement.text.substr(4))));
                }
                break;
            }
            case StmtKind::go_to:
                builder_->jump(label_for(statement.text));
                break;
            case StmtKind::align:
                lower_align(statement);
                break;
            case StmtKind::go_sub:
                lower_go_sub(statement);
                break;
            case StmtKind::sub_return:
                lower_sub_return();
                break;
            case StmtKind::on_goto: {
                const auto chosen = lower_label_number(statement);
                std::size_t start = 0;
                std::int64_t number = 1;
                while (start <= statement.text.size()) {
                    auto end = statement.text.find(',', start);
                    if (end == std::string::npos) {
                        end = statement.text.size();
                    }
                    const auto name = statement.text.substr(start, end - start);
                    const auto same = builder_->new_temp();
                    builder_->compare(same, chosen.operand,
                                      ir::immediate(number), Condition::equal);
                    builder_->branch(Opcode::branch_nonzero, same,
                                     label_for(name));
                    start = end + 1U;
                    ++number;
                }
                break;
            }
            case StmtKind::on_error:
                lower_on_error(statement);
                break;
            case StmtKind::resume:
                lower_resume(statement);
                break;
            case StmtKind::redim:
                lower_redim(statement);
                break;
            case StmtKind::erase:
                for (const auto& item : statement.items) {
                    if (item->kind == ExprKind::name &&
                        has_variable(item->text)) {
                        const auto held = find_variable(item->text, item->at);
                        if (!held.is_array && held.type == VbType::variant) {
                            // The array that a Variant holds.
                            static_cast<void>(emit_engine_statement(
                                "Erase wfcarg1",
                                {EngineArgument{nullptr, 'i', std::nullopt},
                                 EngineArgument{item.get(), 'b', std::nullopt}},
                                item->at));
                            continue;
                        }
                    }
                    const auto variable = lower_place(*item);
                    if (!variable.is_array) {
                        fail("'" + item->text + "' is not an array", item->at);
                    }
                    builder_->runtime(Service::array_erase,
                                      {address_of(variable.operand)});
                }
                break;
        }
    }

    void lower_assignment(const Stmt& statement) {
        if (statement.target && statement.target->kind == ExprKind::name &&
            statement.target->text.rfind("err.", 0) == 0) {
            lower_err_assignment(statement);
            return;
        }
        if (!statement.target && statement.items.empty() &&
            (statement.text == "date" || statement.text == "time" ||
             statement.text == "calendar") &&
            !has_variable(statement.text)) {
            // `Date = x`, `Time = x` (the system clock) and `Calendar = x`
            // belong to the shared runtime.
            std::vector<EngineArgument> list;
            list.push_back(
                EngineArgument{statement.expr.get(), 'i', std::nullopt});
            static_cast<void>(emit_engine_statement(
                statement.text + " = wfcarg0", list, statement.at));
            return;
        }
        if (!has_variable(statement.text) &&
            declared_constant(statement.text) != nullptr) {
            fail("'" + statement.text + "' is a constant", statement.at);
        }
        if (statement.target) {
            // `a.b.c = expr`
            lower_place_assignment(statement);
            return;
        }
        if (statement.text == "midb" && statement.items.size() >= 2U &&
            !has_variable("midb") && !signatures_.contains("midb")) {
            // `MidB(text, start[, length]) = bytes`
            std::vector<EngineArgument> list;
            std::string text = "MidB(";
            for (const auto& item : statement.items) {
                text += (list.empty() ? "wfcarg" : ", wfcarg") +
                        std::to_string(list.size());
                list.push_back(EngineArgument{
                    item.get(), list.empty() ? 'b' : 'i', std::nullopt});
            }
            text += ") = wfcarg" + std::to_string(list.size());
            list.push_back(
                EngineArgument{statement.expr.get(), 'i', std::nullopt});
            static_cast<void>(emit_engine_statement(text, list, statement.at));
            return;
        }
        if (statement.text == "mid" && !statement.items.empty() &&
            !has_variable("mid") && !signatures_.contains("mid")) {
            lower_mid_statement(statement);
            return;
        }
        if (is_host_member(statement.text) && !has_variable(statement.text)) {
            std::vector<const Expr*> indexes;
            for (const auto& item : statement.items) {
                indexes.push_back(item.get());
            }
            late_put(host_of_me(statement.at), statement.text, indexes,
                     lower_expression(*statement.expr), false, statement.at);
            return;
        }
        if (!statement.target && statement.items.empty() &&
            own_member(statement.text) == nullptr) {
            if (const int global = global_namespace_class(statement.text);
                global >= 0) {
                // `Level = 7` where Level belongs to a global name space.
                Stmt moved;
                moved.kind = StmtKind::assign;
                moved.at = statement.at;
                auto member = std::make_unique<Expr>();
                member->kind = ExprKind::member;
                member->text = statement.text;
                member->at = statement.at;
                auto holder = std::make_unique<Expr>();
                holder->kind = ExprKind::name;
                holder->text = classes_[static_cast<std::size_t>(global)].name;
                holder->at = statement.at;
                member->operands.push_back(std::move(holder));
                moved.target = std::move(member);
                moved.expr = clone_expression(statement.expr.get());
                lower_assignment(moved);
                return;
            }
        }
        if (!has_variable(statement.text) &&
            !hides_module_name(statement.text) &&
            module_setters_.contains(statement.text)) {
            // A Property Let of a standard module.
            const auto value = held_for_items(statement);
            std::vector<const Expr*> arguments;
            for (const auto& item : statement.items) {
                arguments.push_back(item.get());
            }
            static_cast<void>(emit_call(module_setters_.at(statement.text),
                                        statement.text, arguments, std::nullopt,
                                        &value, statement.at));
            return;
        }
        if (current_class_ >= 0 && !statement.target &&
            !has_variable(statement.text)) {
            const auto& letters =
                classes_[static_cast<std::size_t>(current_class_)].letters;
            if (const auto found = letters.find(statement.text);
                found != letters.end()) {
                // A Property Let of the class itself: `Place = value`.
                const auto value = held_for_items(statement);
                std::vector<const Expr*> arguments;
                for (const auto& item : statement.items) {
                    arguments.push_back(item.get());
                }
                static_cast<void>(emit_call(found->second, statement.text,
                                            arguments, me_, &value,
                                            statement.at));
                return;
            }
        }
        if (!statement.items.empty()) {
            auto called = std::make_unique<Expr>();
            called->kind = ExprKind::call;
            called->text = statement.text;
            called->at = statement.at;
            for (const auto& item : statement.items) {
                called->operands.push_back(clone_expression(item.get()));
            }
            if (gives_indexed(*called)) {
                Stmt moved;
                moved.kind = StmtKind::assign;
                moved.at = statement.at;
                moved.target = std::move(called);
                moved.expr = clone_expression(statement.expr.get());
                lower_index_assignment(moved);
                return;
            }
        }
        auto target = find_variable(statement.text, statement.at);
        if (target.type == VbType::object && !target.is_array &&
            target.udt >= 0 && !statement.items.empty() &&
            !classes_[static_cast<std::size_t>(target.udt)]
                 .default_member.empty()) {
            // `obj(i) = value` sets the default member of the object.
            const auto& info = classes_[static_cast<std::size_t>(target.udt)];
            if (const auto found = info.letters.find(info.default_member);
                found != info.letters.end()) {
                const auto value = held_for_items(statement);
                if (target.auto_new) {
                    ensure_object(target);
                }
                const auto handle = builder_->new_temp();
                builder_->move_wide(handle, target.operand);
                builder_->runtime(Service::object_check, {handle});
                std::vector<const Expr*> indexes;
                for (const auto& item : statement.items) {
                    indexes.push_back(item.get());
                }
                static_cast<void>(emit_call(found->second, info.default_member,
                                            indexes, handle, &value,
                                            statement.at));
                return;
            }
        }
        if (target.type == VbType::object && !target.is_array &&
            target.udt >= 0 && statement.items.empty() &&
            !classes_[static_cast<std::size_t>(target.udt)]
                 .default_member.empty()) {
            // `obj = value` sets the default member of the object.
            const auto& info = classes_[static_cast<std::size_t>(target.udt)];
            const auto value =
                default_value(lower_expression(*statement.expr), statement.at);
            if (target.auto_new) {
                ensure_object(target);
            }
            const auto handle = builder_->new_temp();
            builder_->move_wide(handle, target.operand);
            const Value base{handle, VbType::object, target.udt};
            builder_->runtime(Service::object_check, {base.operand});
            for (const auto& field : info.layout.fields) {
                if (field.name == info.default_member) {
                    store_value(field_place(base, field, statement.at), value,
                                statement.at);
                    return;
                }
            }
            if (const auto found = info.letters.find(info.default_member);
                found != info.letters.end()) {
                static_cast<void>(emit_call(found->second, info.default_member,
                                            {}, base.operand, &value,
                                            statement.at));
                return;
            }
            fail("the default member of '" + info.name + "' cannot be set",
                 statement.at);
        }
        const bool source_is_array =
            statement.expr->kind == ExprKind::name &&
            has_variable(statement.expr->text) &&
            find_variable(statement.expr->text, statement.at).is_array;
        if (!target.is_array && target.type == VbType::string &&
            statement.items.empty() && source_is_array &&
            find_variable(statement.expr->text, statement.at).type ==
                VbType::byte) {
            // `text = bytes`: the bytes are UTF-16 units.
            const auto original =
                find_variable(statement.expr->text, statement.at);
            const auto handle = builder_->new_temp();
            builder_->move_wide(handle, original.operand);
            Value text;
            text.type = VbType::string;
            text.operand = new_owned_string();
            builder_->runtime(Service::string_from_array, {handle},
                              text.operand, true);
            store_value(target, text, statement.at);
            return;
        }
        if (target.is_array && statement.items.empty()) {
            assign_array(target, *statement.expr, statement.at);
            return;
        }
        if (target.type == VbType::record) {
            const auto source = record_source(*statement.expr, target.udt);
            if (!statement.items.empty()) {
                if (!target.is_array) {
                    fail("'" + statement.text + "' is not an array",
                         statement.at);
                }
                target = Variable{
                    element_address(target, statement.items, statement.at),
                    VbType::record, false, target.udt};
            } else if (target.is_array) {
                fail("the array '" + statement.text + "' needs an index",
                     statement.at);
            }
            copy_record(target, source, statement.at);
            return;
        }
        if (!statement.items.empty() && !target.is_array &&
            target.type == VbType::variant) {
            // `d(key) = value` on an object: its default member is set.
            std::string text = "wfcarg1(";
            std::vector<EngineArgument> list;
            list.push_back(EngineArgument{nullptr, 'i', std::nullopt});
            Expr self;
            self.kind = ExprKind::name;
            self.text = statement.text;
            self.at = statement.at;
            list.push_back(EngineArgument{&self, 'b', std::nullopt});
            for (std::size_t i = 0; i < statement.items.size(); ++i) {
                text += (i == 0 ? "" : ", ") + std::string("wfcarg") +
                        std::to_string(i + 2);
                list.push_back(EngineArgument{statement.items[i].get(), 'i',
                                              std::nullopt});
            }
            text += ") = wfcarg" + std::to_string(statement.items.size() + 2);
            list.push_back(
                EngineArgument{statement.expr.get(), 'i', std::nullopt});
            static_cast<void>(emit_engine_statement(text, list, statement.at));
            return;
        }
        if (!statement.items.empty() && target.is_array &&
            has_default_member(target)) {
            // `a(i) = value` sets the default member of the element.
            auto element = std::make_unique<Expr>();
            element->kind = ExprKind::call;
            element->text = statement.text;
            element->at = statement.at;
            for (const auto& item : statement.items) {
                element->operands.push_back(clone_expression(item.get()));
            }
            assign_default_member(std::move(element), target.udt, statement);
            return;
        }
        const auto value = held_for_items(statement);
        if (!statement.items.empty()) {
            if (!target.is_array) {
                fail("'" + statement.text + "' is not an array", statement.at);
            }
            const int element_fixed = target.fixed;
            const char element_coerce = target.coerce;
            target =
                Variable{element_address(target, statement.items, statement.at),
                         target.type, false, target.udt};
            target.fixed = element_fixed;
            target.coerce = element_coerce;
        } else if (target.is_array) {
            fail("the array '" + statement.text + "' needs an index",
                 statement.at);
        }
        if (puts_default(target)) {
            put_default(target, value, statement.at);
            return;
        }
        const auto given = let_value(target, value, statement.at);
        if (statement.items.empty() && target.array_result.has_value()) {
            // `F = value` in a function declared `As Byte()`.
            Value whole;
            whole.type = VbType::variant;
            whole.operand = new_owned_variant();
            builder_->runtime(
                Service::array_result,
                {to_variant(given, statement.at).operand,
                 ir::immediate(static_cast<int>(*target.array_result))},
                whole.operand, true);
            store_value(target, whole, statement.at);
            return;
        }
        store_value(target, given, statement.at);
    }

    // Whether the place (or the elements of the array) holds an object of a
    // class of the project with a default member.
    [[nodiscard]] bool has_default_member(const Variable& place) const {
        return place.type == VbType::object && place.udt >= 0 &&
               !classes_[static_cast<std::size_t>(place.udt)]
                    .default_member.empty();
    }

    // `holder = value`, where the holder is an object: `holder.Default =
    // value`.
    void assign_default_member(ExprPtr holder, const int cls,
                               const Stmt& statement) {
        Stmt moved;
        moved.kind = StmtKind::assign;
        moved.at = statement.at;
        moved.target = std::make_unique<Expr>();
        moved.target->kind = ExprKind::member;
        moved.target->text =
            classes_[static_cast<std::size_t>(cls)].default_member;
        moved.target->at = statement.at;
        moved.target->operands.push_back(std::move(holder));
        moved.expr = clone_expression(statement.expr.get());
        lower_object_assignment(moved);
    }

    // Whether `target = value` goes to the default member of the object that
    // the target holds: it is declared `As Object` or as a class of the
    // runtime.
    [[nodiscard]] bool puts_default(const Variable& target) const {
        return !in_thunk_ && !target.is_array &&
               target.type == VbType::variant && target.coerce == 'o';
    }

    void put_default(const Variable& target, const Value& value,
                     const Position at) {
        builder_->runtime(Service::variant_let_default,
                          {read_handle(target), to_variant(value, at).operand});
    }

    // `record.field`, or `record.field()`, which names a whole array too.
    [[nodiscard]] static bool is_plain_member(const Expr& expression) {
        return expression.kind == ExprKind::member ||
               (expression.kind == ExprKind::member_call &&
                expression.operands.size() == 1U);
    }

    // Whether the expression names a whole array: a variable, or an array in a
    // record (no code is generated).
    [[nodiscard]] bool names_array(const Expr& expression) {
        if (expression.kind == ExprKind::name) {
            return has_variable(expression.text) &&
                   find_variable(expression.text, expression.at).is_array;
        }
        int udt = -1;
        if (!is_plain_member(expression) ||
            !base_udt_of(*expression.operands[0], udt) || udt < 0) {
            return false;
        }
        const auto& fields = udts_[static_cast<std::size_t>(udt)].fields;
        return std::any_of(
            fields.begin(), fields.end(), [&](const FieldInfo& field) {
                return field.name == expression.text && field.is_array;
            });
    }

    // Whether `record.field`, a whole array, has a fixed size.
    [[nodiscard]] bool names_fixed_field(const Expr& expression) {
        int udt = -1;
        if (!is_plain_member(expression) ||
            !base_udt_of(*expression.operands[0], udt) || udt < 0) {
            return false;
        }
        const auto& fields = udts_[static_cast<std::size_t>(udt)].fields;
        return std::any_of(fields.begin(), fields.end(),
                           [&](const FieldInfo& field) {
                               return field.name == expression.text &&
                                      field.is_array && !field.dynamic;
                           });
    }

    // The elements of the array that the Variant `source` holds become those
    // of the array at the address `where`. A Byte array takes the bytes of a
    // String the Variant holds (`bytes = StrConv(text, vbFromUnicode)`):
    // element kind 6.
    // With `same_type` the array must be of the type of the target (error 13).
    void fill_array(const Operand& where, const Variable& target,
                    const Operand& source, const bool from_text,
                    const bool same_type = false) {
        if (target.type == VbType::record) {
            builder_->runtime(
                Service::records_from_variant,
                {where, source, ir::literal(record_descriptor(target.udt))});
            return;
        }
        const int wanted = same_type ? static_cast<int>(array_result_of(
                                           target.type, target.coerce, false))
                                     : 0;
        builder_->runtime(
            Service::array_from_variant,
            {where, source,
             ir::immediate((from_text && target.type == VbType::byte
                                ? 6
                                : element_kind(target.type)) |
                           (wanted << 8))});
    }

    // A whole array as a value: the array a Variant holds.
    [[nodiscard]] Value array_value(const Variable& array,
                                    const bool with_elements = true) {
        const auto handle = builder_->new_temp();
        builder_->move_wide(handle, array.operand);
        Value whole;
        whole.type = VbType::variant;
        whole.operand = new_owned_variant();
        if (array.type == VbType::record) {
            builder_->runtime(
                Service::records_to_variant,
                {handle, ir::literal(record_descriptor(array.udt))},
                whole.operand, true);
        } else {
            builder_->runtime(
                Service::array_to_variant,
                {handle,
                 ir::immediate(array_type_code(array) |
                               (with_elements ? 0 : ir::kArrayShapeOnly))},
                whole.operand, true);
        }
        return whole;
    }

    // `target = expression` for a whole array.
    void assign_array(const Variable& target, const Expr& expression,
                      const Position at) {
        if (names_array(expression)) {
            // `copy = original`: the whole array.
            const auto original = lower_place(expression);
            if (original.type != target.type ||
                ((target.type == VbType::record ||
                  target.type == VbType::object) &&
                 original.udt != target.udt)) {
                fail("the arrays are not of the same type", at);
            }
            const auto handle = builder_->new_temp();
            builder_->move_wide(handle, original.operand);
            builder_->runtime(Service::array_assign,
                              {address_of(target.operand), handle});
            return;
        }
        // `words = Split(text)`: the array a Variant holds.
        const auto source = lower_expression(expression);
        if (source.type == VbType::string && target.type == VbType::byte) {
            // `bytes = text`: the UTF-16 bytes of the text.
            builder_->runtime(Service::array_from_string,
                              {address_of(target.operand), source.operand});
            return;
        }
        if (source.type != VbType::variant) {
            fail("an array can only be assigned an array", at);
        }
        fill_array(address_of(target.operand), target, source.operand, true,
                   /*same_type=*/true);
    }

    // `r.v(0)` where `v` is a Variant in a record: an element of the array the
    // Variant holds.
    [[nodiscard]] bool indexes_variant_field(const Expr& expression) {
        int udt = -1;
        if (expression.kind != ExprKind::member_call ||
            !base_udt_of(*expression.operands[0], udt) || udt < 0) {
            return false;
        }
        const auto& fields = udts_[static_cast<std::size_t>(udt)].fields;
        return std::any_of(
            fields.begin(), fields.end(), [&](const FieldInfo& field) {
                return field.name == expression.text && !field.is_array &&
                       field.type == VbType::variant && field.coerce == '\0';
            });
    }

    // The field itself, `r.v`.
    [[nodiscard]] static ExprPtr variant_field(const Expr& indexed) {
        auto field = clone_expression(&indexed);
        field->kind = ExprKind::member;
        field->operands.resize(1U);
        return field;
    }

    // Whether the expression is `Made(1)` where the list indexes what the
    // Function or Property Get gives.
    [[nodiscard]] bool gives_indexed(const Expr& expression) const {
        if (expression.kind != ExprKind::call ||
            has_variable(expression.text)) {
            return false;
        }
        const Signature* signature = own_member(expression.text);
        if (signature == nullptr) {
            signature = module_procedure(expression.text);
        }
        return signature != nullptr &&
               indexes_result(*signature, expression.operands.size());
    }

    // `jag(2)(0) = x`, `Set v(1)(0) = x`: the runtime gets what the first part
    // of the target names and all the lists of indexes. A Variant (also an
    // element or a field of a record) is changed where it is; anything else is
    // a value, so an array in it is a copy, as in Visual Basic 6.
    void lower_index_assignment(const Stmt& statement) {
        const bool is_set = statement.kind == StmtKind::set_object;
        const Expr* base = statement.target.get();
        std::vector<std::vector<const Expr*>> lists;
        const auto add_list = [&](const Expr& part, const std::size_t first) {
            auto& list = lists.emplace_back();
            for (std::size_t i = first; i < part.operands.size(); ++i) {
                if (!part.operands[i]) {
                    fail("an index cannot be omitted", statement.at);
                }
                list.push_back(part.operands[i].get());
            }
        };
        while (base->kind == ExprKind::index_of) {
            add_list(*base, 1U);
            base = base->operands[0].get();
        }
        ExprPtr named;  // the variable or field without its first list
        ExprPtr made;   // the call without its list
        bool in_place = false;
        if (indexes_variant_field(*base)) {
            add_list(*base, 1U);
            named = variant_field(*base);
        } else if (base->kind == ExprKind::call && has_variable(base->text) &&
                   !find_array(base->text)) {
            const auto variable = find_variable(base->text, statement.at);
            if (variable.type == VbType::variant && variable.coerce == '\0') {
                add_list(*base, 0U);
                named = clone_expression(base);
                named->kind = ExprKind::name;
                named->operands.clear();
            }
        } else if (gives_indexed(*base)) {
            // `Made(1) = x`: the list belongs to the value of Made.
            add_list(*base, 0U);
            made = clone_expression(base);
            made->operands.clear();
        }
        if (made != nullptr) {
            base = made.get();
        } else if (named != nullptr) {
            base = named.get();
            in_place = true;
        } else if (place_type_of(*base) == VbType::variant) {
            const auto array = base->kind == ExprKind::call
                                   ? find_array(base->text)
                                   : std::nullopt;
            in_place = !array || array->coerce == '\0';
        }
        const bool inert =
            is_inert(statement.expr.get()) && is_inert(base) &&
            std::all_of(lists.begin(), lists.end(),
                        [&](const auto& list) { return are_inert(list); });
        const auto taken = [&](const Expr& expression) {
            const auto value = lower_expression(expression);
            if (is_set && &expression == statement.expr.get() &&
                value.type != VbType::object && value.type != VbType::variant) {
                fail("Set needs an object", statement.at);
            }
            const auto boxed = to_variant(value, statement.at);
            return EngineArgument{nullptr, 'i', inert ? boxed : held(boxed)};
        };
        // The order of Visual Basic 6: the last list, the value, then the
        // other lists back to the first.
        std::vector<std::vector<EngineArgument>> indexes;
        std::optional<EngineArgument> value;
        for (const auto& list : lists) {
            auto& given = indexes.emplace_back();
            for (const Expr* index : list) {
                given.push_back(taken(*index));
            }
            if (!value) {
                value = taken(*statement.expr);
            }
        }
        std::string text = is_set ? "Set wfcarg1" : "wfcarg1";
        std::vector<EngineArgument> list;
        list.push_back(EngineArgument{nullptr, 'i'});
        list.push_back(in_place ? EngineArgument{base, 'b'} : taken(*base));
        for (auto part = indexes.rbegin(); part != indexes.rend(); ++part) {
            const char* separator = "(";
            for (const auto& index : *part) {
                text += separator + std::string("wfcarg") +
                        std::to_string(list.size());
                separator = ", ";
                list.push_back(index);
            }
            text += part->empty() ? "()" : ")";
        }
        text += " = wfcarg" + std::to_string(list.size());
        list.push_back(*value);
        static_cast<void>(emit_engine_statement(text, list, statement.at));
    }

    [[nodiscard]] static ExprPtr clone_expression(const Expr* expression) {
        if (expression == nullptr) {
            return nullptr;
        }
        auto copy = std::make_unique<Expr>();
        copy->kind = expression->kind;
        copy->at = expression->at;
        copy->number = expression->number;
        copy->real = expression->real;
        copy->long_literal = expression->long_literal;
        copy->single_literal = expression->single_literal;
        copy->parenthesized = expression->parenthesized;
        copy->suffix = expression->suffix;
        copy->text = expression->text;
        copy->arg_name = expression->arg_name;
        for (const auto& operand : expression->operands) {
            copy->operands.push_back(clone_expression(operand.get()));
        }
        return copy;
    }

    // The class of the project whose object a field of a record, or an element
    // of an array in one, holds; -1 for any other place.
    [[nodiscard]] int class_in_record(const Expr& expression) {
        int udt = -1;
        if ((expression.kind != ExprKind::member &&
             expression.kind != ExprKind::member_call) ||
            !base_udt_of(*expression.operands[0], udt) || udt < 0) {
            return -1;
        }
        const bool indexed = expression.operands.size() > 1U;
        for (const auto& field : udts_[static_cast<std::size_t>(udt)].fields) {
            if (field.name == expression.text && field.is_array == indexed) {
                return field.type == VbType::object ? field.udt
                                                    : field.object_cls;
            }
        }
        return -1;
    }

    void lower_place_assignment(const Stmt& statement) {
        const Expr& target_expression = *statement.target;
        if (target_expression.kind == ExprKind::index_of ||
            indexes_variant_field(target_expression)) {
            lower_index_assignment(statement);
            return;
        }
        if (target_expression.kind == ExprKind::member ||
            target_expression.kind == ExprKind::member_call) {
            if (!is_record_place(*target_expression.operands[0])) {
                lower_object_assignment(statement);
                return;
            }
        }
        if (names_array(*statement.target)) {
            if (names_fixed_field(*statement.target)) {
                // Visual Basic does not compile this either.
                fail("an array of fixed size cannot be assigned", statement.at);
            }
            assign_array(lower_place(*statement.target), *statement.expr,
                         statement.at);
            return;
        }
        if (const int cls = class_in_record(target_expression);
            cls >= 0 &&
            !classes_[static_cast<std::size_t>(cls)].default_member.empty()) {
            // `record.Field = value`: the default member of the object.
            assign_default_member(clone_expression(&target_expression), cls,
                                  statement);
            return;
        }
        // The value is evaluated first: it may change what the place is.
        const auto probe = statement.expr.get();
        const auto destination_type = place_type_of(*statement.target);
        if (destination_type == VbType::record) {
            int udt = -1;
            static_cast<void>(base_udt_of(*statement.target, udt));
            const auto source = record_source(*probe, udt);
            const auto destination = lower_place(*statement.target);
            copy_record(destination, source, statement.at);
            return;
        }
        const auto value = lower_expression(*probe);
        const auto target = lower_place(*statement.target);
        if (puts_default(target)) {
            put_default(target, value, statement.at);
            return;
        }
        store_value(target, let_value(target, value, statement.at),
                    statement.at);
    }

    // What an assignment without Set puts in a Variant: an object gives its
    // default member.
    [[nodiscard]] Value let_value(const Variable& target, const Value& value,
                                  const Position at) {
        if (in_thunk_ || target.type != VbType::variant ||
            (value.type != VbType::variant && value.type != VbType::object)) {
            return value;
        }
        if (value.type == VbType::object && value.cls >= 0) {
            const auto& info = classes_[static_cast<std::size_t>(value.cls)];
            const Signature* signature =
                member_signature(info, info.default_member);
            if (!info.default_member.empty() &&
                (signature == nullptr || signature->parameters.empty() ||
                 signature->parameters.front().is_optional)) {
                return default_value(value, at);
            }
        }
        return taken_value(value, at);
    }

    // The default member of an object that is found at run time.
    [[nodiscard]] Value taken_value(const Value& value, const Position at) {
        Value taken;
        taken.type = VbType::variant;
        taken.operand = new_owned_variant();
        builder_->runtime(Service::variant_let, {to_variant(value, at).operand},
                          taken.operand, true);
        return taken;
    }

    // `target = value` for a place that is not a record or an array.
    void store_value(const Variable& target, const Value& value,
                     const Position at) {
        if (target.type == VbType::object) {
            fail("Set is needed to assign an object", at);
        }
        if (target.type == VbType::variant) {
            auto boxed =
                to_variant(value.type == VbType::object && value.cls >= 0
                               ? default_value(value, at)
                               : value,
                           at);
            if (target.coerce != 0 && target.coerce != 'o') {
                boxed = emit_library_call(target.coerce == 'd'   ? "cdate"
                                          : target.coerce == 'c' ? "ccur"
                                                                 : "cdec",
                                          {boxed});
            }
            check_lent(target, boxed.operand, -1);
            builder_->runtime(Service::variant_assign,
                              {address_of(target.operand), boxed.operand});
            return;
        }
        if (target.type == VbType::string) {
            auto text = to_string_value(value, at);
            if (target.fixed > 0) {
                Value fitted;
                fitted.type = VbType::string;
                fitted.operand = new_owned_string();
                builder_->runtime(Service::string_fixed,
                                  {text.operand, ir::immediate(target.fixed)},
                                  fitted.operand, true);
                text = fitted;
            }
            builder_->runtime(Service::string_assign,
                              {address_of(target.operand), text.operand});
            return;
        }
        const auto converted = convert(value, target.type, at);
        if (is_float(target.type)) {
            builder_->move_wide(target.operand, converted.operand);
        } else {
            builder_->emit(Opcode::move, target.operand, converted.operand);
        }
    }

    // A ByRef Variant parameter that stands for an array of the caller takes
    // only what that array takes (`lent_array_check`).
    void check_lent(const Variable& target, const Operand& value,
                    const int code) {
        if (target.may_be_lent) {
            builder_->runtime(
                Service::lent_array_check,
                {address_of(target.operand), value, ir::immediate(code)});
        }
    }

    // The type of a place without generating code for it.
    [[nodiscard]] VbType place_type_of(const Expr& expression) {
        if (called_record(expression) >= 0) {
            return VbType::record;
        }
        switch (expression.kind) {
            case ExprKind::name:
                // Me, a constant or a function is not a place.
                return has_variable(expression.text)
                           ? find_variable(expression.text, expression.at).type
                           : VbType::none;
            case ExprKind::call: {
                const auto array = find_array(expression.text);
                return array.has_value() ? array->type : VbType::none;
            }
            case ExprKind::member:
            case ExprKind::member_call: {
                int udt = -1;
                if (base_udt_of(expression, udt) && udt >= 0) {
                    return VbType::record;
                }
                udt = -1;
                const auto base = base_udt_of(*expression.operands[0], udt);
                if (!base || udt < 0) {
                    return VbType::none;
                }
                for (const auto& field :
                     udts_[static_cast<std::size_t>(udt)].fields) {
                    if (field.name == expression.text) {
                        return field.type;
                    }
                }
                return VbType::none;
            }
            default:
                return VbType::none;
        }
    }

    // The record type a place of record type has (no code is generated).
    [[nodiscard]] bool base_udt_of(const Expr& expression, int& udt) {
        if (const int called = called_record(expression); called >= 0) {
            udt = called;
            return true;
        }
        switch (expression.kind) {
            case ExprKind::name: {
                if (!has_variable(expression.text)) {
                    udt = -1;  // a function, a constant or an engine object
                    return true;
                }
                const auto variable =
                    find_variable(expression.text, expression.at);
                udt = variable.type == VbType::record ? variable.udt : -1;
                return true;
            }
            case ExprKind::with_target:
                udt = !with_targets_.empty() && !with_targets_.back().object
                          ? with_targets_.back().index
                          : -1;
                return true;
            case ExprKind::call: {
                const auto array = find_array(expression.text);
                udt = array.has_value() && array->type == VbType::record
                          ? array->udt
                          : -1;
                return true;
            }
            case ExprKind::member:
            case ExprKind::member_call: {
                int cls = -1;
                if (expression.kind == ExprKind::member &&
                    object_class_of(*expression.operands[0], cls)) {
                    // A record in a field of an object.
                    for (const auto& field :
                         cls < 0 ? std::vector<FieldInfo>{}
                                 : classes_[static_cast<std::size_t>(cls)]
                                       .layout.fields) {
                        if (field.name == expression.text &&
                            field.type == VbType::record && !field.is_array) {
                            udt = field.udt;
                            return true;
                        }
                    }
                    return false;
                }
                int outer = -1;
                if (!base_udt_of(*expression.operands[0], outer) || outer < 0) {
                    return false;
                }
                for (const auto& field :
                     udts_[static_cast<std::size_t>(outer)].fields) {
                    if (field.name == expression.text) {
                        udt = field.type == VbType::record ? field.udt : -1;
                        return true;
                    }
                }
                return false;
            }
            default:
                return false;
        }
    }

    // The address of a variable (a slot, a global, or a ByRef parameter).
    [[nodiscard]] Operand address_of(const Operand& variable) {
        if (variable.kind == OperandKind::indirect) {
            return ir::slot(variable.value);  // already a pointer
        }
        const auto pointer = builder_->new_temp();
        builder_->emit(Opcode::address, pointer, variable);
        return pointer;
    }

    // A Print evaluates all its items first and then writes them, so a
    // function called by a later item cannot change what an earlier one shows.
    void lower_print(const Stmt& statement) {
        struct Item final {
            int literal{-1};
            bool empty{};
            Value value;
            char position{};  // 't' Tab(n), 's' Spc(n), 'z' Tab
        };
        std::vector<Item> items;
        for (const auto& expression : statement.items) {
            Item item;
            if (!expression) {
                item.empty = true;
            } else if (expression->kind == ExprKind::name &&
                       expression->text == "tab" && !has_variable("tab")) {
                item.position = 'z';
            } else if (expression->kind == ExprKind::call &&
                       (expression->text == "tab" ||
                        expression->text == "spc") &&
                       expression->operands.size() == 1U &&
                       !find_array(expression->text).has_value()) {
                item.position = expression->text == "tab" ? 't' : 's';
                item.value = to_long(lower_expression(*expression->operands[0]),
                                     expression->at);
            } else if (expression->kind == ExprKind::string_literal) {
                program_.strings.push_back(expression->text);
                item.literal = static_cast<int>(program_.strings.size() - 1U);
            } else {
                item.value = snapshot(default_value(
                    lower_expression(*expression), expression->at));
                if (item.value.type == VbType::object && item.value.cls < 0) {
                    // An object of the runtime: its default member prints.
                    item.value = to_variant(item.value, expression->at);
                }
                if (item.value.type == VbType::object) {
                    fail("an object cannot be printed", expression->at);
                }
            }
            items.push_back(item);
        }
        for (std::size_t i = 0; i < items.size(); ++i) {
            const auto& item = items[i];
            if (item.empty) {
                // nothing to write before the separator
            } else if (item.position == 'z') {
                builder_->runtime(Service::print_zone, {});
            } else if (item.position != 0) {
                builder_->runtime(item.position == 't' ? Service::print_tab
                                                       : Service::print_spc,
                                  {item.value.operand});
            } else if (item.literal >= 0) {
                builder_->print_text(item.literal);
            } else if (is_float(item.value.type)) {
                builder_->runtime(Service::print_double,
                                  {item.value.operand,
                                   ir::immediate(digits_of(item.value.type))},
                                  {}, false, 1U);
            } else {
                const Service service =
                    item.value.type == VbType::boolean  ? Service::print_boolean
                    : item.value.type == VbType::string ? Service::print_string
                    : item.value.type == VbType::variant
                        ? Service::variant_print
                        : Service::print_number;
                builder_->runtime(service, {item.value.operand});
            }
            if (i < statement.separators.size() &&
                statement.separators[i] == ',') {
                builder_->runtime(Service::print_zone, {});
            }
        }
        if (statement.newline) {
            builder_->runtime(Service::print_newline, {});
        }
    }

    // A copy of a variable's value as it is now (a String keeps a reference).
    [[nodiscard]] Value snapshot(const Value& given) {
        const Value value = given.type == VbType::record
                                ? to_variant(given, Position{})
                                : given;
        const auto kind = value.operand.kind;
        const bool is_variable = kind == OperandKind::slot ||
                                 kind == OperandKind::global ||
                                 kind == OperandKind::indirect;
        if (!is_variable) {
            return value;
        }
        const auto copy = builder_->new_temp();
        if (is_handle(value.type)) {
            builder_->move_wide(copy, value.operand);
            builder_->runtime(addref_service(value.type), {copy});
            pending_.push_back(Owned{copy, release_service(value.type)});
        } else if (is_float(value.type)) {
            builder_->move_wide(copy, value.operand);
        } else {
            builder_->emit(Opcode::move, copy, value.operand);
        }
        return Value{copy, value.type};
    }

    // A condition is true when its value is not zero. The temporaries of
    // its evaluation are released before the branch.
    [[nodiscard]] Operand lower_condition(const Expr& expression) {
        auto value = lower_expression(expression);
        if (value.type == VbType::string) {
            // `If "1" Then`: the text as CBool reads it.
            value = to_variant(value, expression.at);
        }
        if (value.type == VbType::variant) {
            value = from_variant(value, VbType::boolean, expression.at);
        }
        if (!is_numeric(value.type)) {
            fail("a condition needs a numeric or Boolean value", expression.at);
        }
        if (is_float(value.type)) {
            value = convert(value, VbType::boolean, expression.at);
        }
        flush_temps();
        return value.operand;
    }

    // The code a loop runs at its closing line (`Next`, `Loop`, `Wend`):
    // the step and the test again, as the interpreter runs them there.
    void mark_closing_line(const std::size_t first, const Stmt& loop) {
        if (loop.end_at.line > 0) {
            builder_->mark_line(first, loop.end_at.line);
        }
    }

    void lower_if(const Stmt& statement) {
        const int end = builder_->new_label();
        for (std::size_t i = 0; i < statement.conditions.size(); ++i) {
            const int next = builder_->new_label();
            const int block = builder_->new_label();
            resume_at(block);
            const auto condition = lower_condition(*statement.conditions[i]);
            builder_->branch(Opcode::branch_zero, condition, next);
            builder_->place(block);
            lower_block(statement.blocks[i]);
            builder_->jump(end);
            builder_->place(next);
        }
        if (statement.has_else) {
            lower_block(statement.blocks.back());
        }
        builder_->place(end);
    }

    void lower_while(const Stmt& statement) {
        const int top = builder_->new_label();
        const int done = builder_->new_label();
        loops_.push_back(Loop{"do", done});
        builder_->place(top);
        const int body = builder_->new_label();
        resume_at(body);
        const auto condition = lower_condition(*statement.expr);
        builder_->branch(Opcode::branch_zero, condition, done);
        builder_->place(body);
        lower_block(statement.body);
        // `Wend` tests again and goes back into the body.
        const auto tail = builder_->position();
        resume_at(body);
        const auto again = lower_condition(*statement.expr);
        builder_->branch(Opcode::branch_nonzero, again, body);
        mark_closing_line(tail, statement);
        builder_->place(done);
        loops_.pop_back();
    }

    void lower_do(const Stmt& statement) {
        const int top = builder_->new_label();
        const int done = builder_->new_label();
        loops_.push_back(Loop{"do", done});
        const int id = current_id_;
        builder_->place(top);
        touch_statement(id);
        if (!statement.expr || statement.test_after) {
            // A `Do` that tests nothing still has code of its line, so a
            // debugger stops there as the interpreter does (ADR-0013).
            builder_->emit(Opcode::move, builder_->new_temp(),
                           ir::immediate(0));
        }
        const int body = builder_->new_label();
        if (statement.expr && !statement.test_after) {
            resume_at(body);
            const auto condition = lower_condition(*statement.expr);
            builder_->branch(
                statement.until ? Opcode::branch_nonzero : Opcode::branch_zero,
                condition, done);
        }
        builder_->place(body);
        lower_block(statement.body);
        // `Loop` tests (either form) and goes back into the body.
        const auto tail = builder_->position();
        if (statement.expr) {
            if (statement.test_after) {
                touch_statement(id);
            } else {
                resume_at(body);
            }
            // While repeats while true; Until repeats while false.
            const auto condition = lower_condition(*statement.expr);
            builder_->branch(
                statement.until ? Opcode::branch_zero : Opcode::branch_nonzero,
                condition, body);
        } else {
            builder_->jump(body);
        }
        mark_closing_line(tail, statement);
        builder_->place(done);
        loops_.pop_back();
    }

    // The header of a loop is a statement of its own for `On Error`: when it
    // fails and the error is resumed, the body runs once and `Next` finds a
    // loop that never began.
    struct LoopHeader {
        int body{-1};      // the label of the body
        bool guarded{};    // the header can fail and the error be resumed
        Operand failed{};  // when guarded: 1 until the header has run
    };

    [[nodiscard]] LoopHeader begin_header(const bool can_fail = true) {
        LoopHeader header;
        header.body = builder_->new_label();
        header.guarded = can_fail && uses_errors_;
        if (header.guarded) {
            header.failed = builder_->new_temp();
            builder_->emit(Opcode::move, header.failed, ir::immediate(1));
            resume_at(header.body);
        }
        return header;
    }

    void end_header(const LoopHeader& header) {
        flush_temps();
        if (header.guarded) {
            builder_->emit(Opcode::move, header.failed, ir::immediate(0));
        }
    }

    // At the `Next` of a For whose bounds failed: the loop is over.
    void leave_failed_loop(const LoopHeader& header, const int done) {
        if (header.guarded) {
            builder_->branch(Opcode::branch_nonzero, header.failed, done);
        }
    }

    // Whether a bound of a For cannot fail: a whole number, or a variable of
    // a type that the counter (an Integer or a Long) takes as it is.
    [[nodiscard]] bool is_safe_bound(const Expr* expression,
                                     const VbType counter) {
        if (expression == nullptr) {
            return true;
        }
        if (expression->kind == ExprKind::unary && expression->text == "-") {
            return expression->operands[0]->kind == ExprKind::integer_literal &&
                   is_safe_bound(expression->operands[0].get(), counter);
        }
        if (expression->kind == ExprKind::integer_literal) {
            return expression->number >= 0 && expression->number <= 32767;
        }
        if (expression->kind != ExprKind::name ||
            !has_variable(expression->text)) {
            return false;
        }
        const auto variable = find_variable(expression->text, expression->at);
        return !variable.is_array && (variable.type == VbType::byte ||
                                      variable.type == VbType::integer ||
                                      (variable.type == VbType::long_integer &&
                                       counter == VbType::long_integer));
    }

    void lower_for(const Stmt& statement) {
        const auto variable = find_variable(statement.text, statement.at);
        if (variable.is_array || variable.type == VbType::record ||
            variable.type == VbType::string ||
            variable.type == VbType::boolean ||
            variable.type == VbType::object) {
            fail("the loop variable '" + statement.text +
                     "' must be a number or a Variant",
                 statement.at);
        }
        if (variable.type != VbType::integer &&
            variable.type != VbType::long_integer) {
            lower_for_general(statement, variable);
            return;
        }
        const auto header =
            begin_header(!is_safe_bound(statement.expr.get(), variable.type) ||
                         !is_safe_bound(statement.limit.get(), variable.type) ||
                         !is_safe_bound(statement.step.get(), variable.type));
        Operand start = convert(lower_expression(*statement.expr),
                                variable.type, statement.at)
                            .operand;
        if (start.kind != OperandKind::immediate) {
            const auto kept = builder_->new_temp();
            builder_->emit(Opcode::move, kept, start);
            start = kept;
        }
        // The limit and the step are evaluated once, before the counter
        // changes.
        const auto limit_value = convert(lower_expression(*statement.limit),
                                         variable.type, statement.at);
        const auto limit = builder_->new_temp();
        builder_->emit(Opcode::move, limit, limit_value.operand);
        Operand step = ir::immediate(1);
        if (statement.step) {
            const auto step_value = convert(lower_expression(*statement.step),
                                            variable.type, statement.at);
            if (step_value.operand.kind == OperandKind::immediate) {
                step = step_value.operand;
            } else {
                step = builder_->new_temp();
                builder_->emit(Opcode::move, step, step_value.operand);
            }
        }
        builder_->emit(Opcode::move, variable.operand, start);
        end_header(header);
        const int top = builder_->new_label();
        const int done = builder_->new_label();
        loops_.push_back(Loop{"for", done});
        const int id = current_id_;
        builder_->place(top);
        touch_statement(id);
        const auto keep_going = builder_->new_temp();
        const auto test_round = [&] {
            if (step.kind == OperandKind::immediate) {
                builder_->compare(keep_going, variable.operand, limit,
                                  step.value >= 0 ? Condition::less_equal
                                                  : Condition::greater_equal);
            } else {
                const int negative = builder_->new_label();
                const int test = builder_->new_label();
                const auto up = builder_->new_temp();
                builder_->compare(up, step, ir::immediate(0),
                                  Condition::greater_equal);
                builder_->branch(Opcode::branch_zero, up, negative);
                builder_->compare(keep_going, variable.operand, limit,
                                  Condition::less_equal);
                builder_->jump(test);
                builder_->place(negative);
                builder_->compare(keep_going, variable.operand, limit,
                                  Condition::greater_equal);
                builder_->place(test);
            }
            builder_->branch(Opcode::branch_zero, keep_going, done);
        };
        test_round();
        builder_->place(header.body);
        lower_block(statement.body);
        // `Next` steps, tests and goes back into the body.
        const auto tail = builder_->position();
        touch_statement(id);
        leave_failed_loop(header, done);
        builder_->emit(Opcode::add, variable.operand, variable.operand, step,
                       check_for(variable.type));
        test_round();
        builder_->jump(header.body);
        mark_closing_line(tail, statement);
        builder_->place(done);
        loops_.pop_back();
    }

    // A For loop whose variable is a Byte, a Single or a Double: the variable
    // itself counts, so the body can change it.
    void lower_for_general(const Stmt& statement, const Variable& variable) {
        if (variable.type == VbType::variant) {
            lower_for_variant(statement, variable);
            return;
        }
        const Position at = statement.at;
        const bool floating = is_float(variable.type);
        const VbType type = floating ? variable.type : VbType::long_integer;
        const auto put = [&](const Operand& dst, const Operand& value) {
            if (floating) {
                builder_->move_wide(dst, value);
            } else {
                builder_->emit(Opcode::move, dst, value);
            }
        };
        const auto kept = [&](const Expr& expression) {
            Value value = lower_expression(expression);
            if (value.type == VbType::variant) {
                value = from_variant(value, type, at);
            }
            const auto slot = builder_->new_temp();
            put(slot, convert(value, type, at).operand);
            return slot;
        };
        const auto header = begin_header();
        const Value start{kept(*statement.expr), type};
        const auto limit = kept(*statement.limit);
        const auto step = statement.step ? kept(*statement.step)
                          : floating     ? double_immediate(1.0)
                                         : ir::immediate(1);
        store_value(variable, start, at);
        end_header(header);
        const auto compare = [&](const Operand& a, const Operand& b,
                                 const Condition condition) {
            const auto result = builder_->new_temp();
            if (floating) {
                builder_->fcompare(result, a, b, condition);
            } else {
                builder_->compare(result, a, b, condition);
            }
            return result;
        };
        const auto up =
            compare(step, floating ? double_immediate(0.0) : ir::immediate(0),
                    Condition::greater_equal);
        for_rounds(
            statement, header, up,
            [&](const bool upwards) {
                return compare(
                    value_in(variable).operand, limit,
                    upwards ? Condition::less_equal : Condition::greater_equal);
            },
            [&] {
                const auto sum = builder_->new_temp();
                builder_->emit(floating ? Opcode::fadd : Opcode::add, sum,
                               value_in(variable).operand, step,
                               floating ? Check::none : Check::int32);
                if (type == VbType::single_precision) {
                    builder_->emit(Opcode::round_single, sum, sum);
                }
                store_value(variable, Value{sum, type}, at);
            });
    }

    // A For loop whose variable is a Variant, a Date or a Currency. A Variant
    // counts in the widest type of its bounds and step.
    void lower_for_variant(const Stmt& statement, const Variable& variable) {
        const Position at = statement.at;
        const auto kept = [&](const Value& value) {
            const auto slot = reserve_owned_variant_slot();
            builder_->runtime(
                Service::variant_assign,
                {address_of(slot), to_variant(value, at).operand});
            return Value{slot, VbType::variant};
        };
        const auto bound = [&](const Expr& expression) {
            Value value = default_value(lower_expression(expression), at);
            if (value.type == VbType::string) {
                value = from_variant(to_variant(value, at),
                                     VbType::double_precision, at);
            }
            return kept(variable.coerce == 'c'
                            ? emit_library_call("ccur", {to_variant(value, at)})
                            : value);
        };
        const Value one{ir::immediate(1), VbType::integer};
        const Value none{ir::immediate(0), VbType::integer};
        const auto header = begin_header();
        auto start = bound(*statement.expr);
        const auto limit = bound(*statement.limit);
        const auto step = statement.step ? bound(*statement.step) : kept(one);
        if (variable.coerce == '\0') {
            for (const auto& other : {limit, step}) {
                start = variant_operation(
                    "+", start, variant_operation("*", other, none, at), at);
            }
        }
        store_value(variable, start, at);
        const auto up = builder_->new_temp();
        builder_->emit(Opcode::move, up,
                       from_variant(variant_operation(">=", step, none, at),
                                    VbType::boolean, at)
                           .operand);
        end_header(header);
        const bool typed = variable.coerce != '\0';
        for_rounds(
            statement, header, up,
            [&](const bool upwards) {
                return from_variant(
                           variant_operation(upwards ? "<=" : ">=",
                                             value_in(variable), limit, at),
                           VbType::boolean, at)
                    .operand;
            },
            [&] {
                store_value(variable,
                            variant_operation("+", value_in(variable), step, at,
                                              false, typed, typed),
                            at);
            });
    }

    // The rounds of a For loop: `up` tells whether it counts upwards, `goes_on`
    // compares the counter with the limit and `advance` adds the step.
    template <typename GoesOn, typename Advance>
    void for_rounds(const Stmt& statement, const LoopHeader& header,
                    const Operand& up, const GoesOn& goes_on,
                    const Advance& advance) {
        const int done = builder_->new_label();
        loops_.push_back(Loop{"for", done});
        const int id = current_id_;
        const auto keep_going = builder_->new_temp();
        const auto test_round = [&] {
            const int negative = builder_->new_label();
            const int test = builder_->new_label();
            builder_->branch(Opcode::branch_zero, up, negative);
            builder_->emit(Opcode::move, keep_going, goes_on(true));
            flush_temps();
            builder_->jump(test);
            builder_->place(negative);
            builder_->emit(Opcode::move, keep_going, goes_on(false));
            flush_temps();
            builder_->place(test);
            builder_->branch(Opcode::branch_zero, keep_going, done);
        };
        touch_statement(id);
        test_round();
        builder_->place(header.body);
        lower_block(statement.body);
        // `Next` steps, tests and goes back into the body.
        const auto tail = builder_->position();
        touch_statement(id);
        leave_failed_loop(header, done);
        advance();
        flush_temps();
        test_round();
        builder_->jump(header.body);
        mark_closing_line(tail, statement);
        builder_->place(done);
        loops_.pop_back();
    }

    // An error of the language, with its own text (`Err.Raise` would keep the
    // one that Err holds).
    void raise_number(const int number) {
        const Operand none = ir::immediate(0);
        builder_->runtime(
            Service::error_raise_help,
            {ir::immediate(number), none, none, none, ir::immediate(-2)});
    }

    // The number of `On n GoTo` and `On n GoSub`: error 5 outside 0 to 255.
    [[nodiscard]] Value lower_label_number(const Stmt& statement) {
        Value chosen = to_long(lower_expression(*statement.expr), statement.at);
        const auto copy = builder_->new_temp();
        builder_->emit(Opcode::move, copy, chosen.operand);
        chosen.operand = copy;
        flush_temps();
        const int bad = builder_->new_label();
        const int good = builder_->new_label();
        const auto test = builder_->new_temp();
        builder_->compare(test, copy, ir::immediate(0), Condition::less);
        builder_->branch(Opcode::branch_nonzero, test, bad);
        builder_->compare(test, copy, ir::immediate(255),
                          Condition::less_equal);
        builder_->branch(Opcode::branch_nonzero, test, good);
        builder_->place(bad);
        raise_number(5);
        builder_->place(good);
        return chosen;
    }

    // ----- GoSub -----------------------------------------------------------
    //
    // The places to return to are numbered. A procedure with GoSub keeps the
    // numbers of the running ones in a hidden String, the last one first, three
    // digits each; `Return` takes one off and jumps to a table of branches at
    // the end of the procedure.

    void lower_go_sub(const Stmt& statement) {
        std::optional<Value> chosen;
        if (statement.expr) {
            chosen = lower_label_number(statement);
        }
        const auto id = static_cast<int>(sub_returns_.size());
        if (id > 999) {
            fail("too many GoSub statements in a procedure", statement.at);
        }
        const int back = builder_->new_label();
        sub_returns_.push_back(back);
        const std::string digits = std::to_string(1000 + id).substr(1);
        std::size_t start = 0;
        std::int64_t number = 1;
        while (start <= statement.text.size()) {
            const auto end = std::min(statement.text.find(',', start),
                                      statement.text.size());
            const int next = builder_->new_label();
            if (chosen.has_value()) {
                const auto same = builder_->new_temp();
                builder_->compare(same, chosen->operand, ir::immediate(number),
                                  Condition::equal);
                builder_->branch(Opcode::branch_zero, same, next);
            }
            const auto stack = sub_stack();
            const auto pushed =
                concatenate(string_constant(digits),
                            Value{stack, VbType::string}, statement.at);
            builder_->runtime(Service::string_assign,
                              {address_of(stack), pushed.operand});
            flush_temps();
            builder_->jump(
                label_for(statement.text.substr(start, end - start)));
            builder_->place(next);
            start = end + 1U;
            ++number;
        }
        builder_->place(back);
    }

    void lower_sub_return() {
        const auto stack = sub_stack();
        const auto length = builder_->new_temp();
        builder_->runtime(Service::string_length, {stack}, length);
        const int some = builder_->new_label();
        builder_->branch(Opcode::branch_nonzero, length, some);
        raise_number(3);
        builder_->place(some);
        if (!sub_table_.has_value()) {
            sub_table_ = builder_->new_label();
        }
        builder_->jump(*sub_table_);
    }

    [[nodiscard]] Operand sub_stack() {
        if (!sub_stack_.has_value()) {
            sub_stack_ = reserve_owned_slot();
        }
        return *sub_stack_;
    }

    // The branches of `Return`, after the body of the procedure.
    void lower_sub_table() {
        if (!sub_table_.has_value()) {
            return;
        }
        const int past = builder_->new_label();
        builder_->jump(past);
        builder_->place(*sub_table_);
        const auto stack = sub_stack();
        // Three digits as one number: the codes of the characters.
        const auto id = builder_->new_temp();
        builder_->emit(Opcode::move, id, ir::immediate(0));
        for (int i = 0; i < 3; ++i) {
            const Value digit{new_owned_string(), VbType::string};
            builder_->runtime(Service::string_mid,
                              {stack, ir::immediate(i + 1), ir::immediate(1)},
                              digit.operand, true);
            const auto code = builder_->new_temp();
            builder_->runtime(Service::string_asc, {digit.operand}, code);
            builder_->emit(Opcode::mul, id, id, ir::immediate(10));
            builder_->emit(Opcode::add, id, id, code);
        }
        const Value rest{new_owned_string(), VbType::string};
        builder_->runtime(Service::string_mid,
                          {stack, ir::immediate(4), ir::immediate(INT32_MIN)},
                          rest.operand, true);
        builder_->runtime(Service::string_assign,
                          {address_of(stack), rest.operand});
        flush_temps();
        for (std::size_t i = 0; i < sub_returns_.size(); ++i) {
            const auto same = builder_->new_temp();
            builder_->compare(
                same, id,
                ir::immediate(111 * '0' + static_cast<std::int64_t>(i)),
                Condition::equal);
            builder_->branch(Opcode::branch_nonzero, same, sub_returns_[i]);
        }
        builder_->place(past);
    }

    [[nodiscard]] int label_for(const std::string& name) {
        const auto found = labels_.find(name);
        if (found != labels_.end()) {
            return found->second;
        }
        const int id = builder_->new_label();
        labels_[name] = id;
        return id;
    }

    // The operand that reads or writes element `indices` of an array: the
    // service checks the bounds (error 9) and returns the element's address.
    [[nodiscard]] Operand element_address(const Variable& array,
                                          const std::vector<ExprPtr>& indices,
                                          const Position at) {
        if (indices.empty() || indices.size() > 3U) {
            fail("an array needs one to three indices", at);
        }
        std::vector<Operand> arguments;
        const auto handle = builder_->new_temp();
        builder_->move_wide(handle, array.operand);
        arguments.push_back(handle);
        for (const auto& index : indices) {
            auto value = lower_expression(*index);
            if (value.type == VbType::variant) {
                value = from_variant(value, VbType::long_integer, index->at);
            }
            if (value.type == VbType::string) {
                // `a("2")`: error 13 when the text is no number.
                value = from_variant(to_variant(value, index->at),
                                     VbType::long_integer, index->at);
            }
            if (!is_numeric(value.type)) {
                fail("an array index must be a number", index->at);
            }
            arguments.push_back(to_long(value, index->at).operand);
        }
        const auto pointer = builder_->new_temp();
        const Service service = indices.size() == 1U ? Service::array_element1
                                : indices.size() == 2U
                                    ? Service::array_element2
                                    : Service::array_element3;
        builder_->runtime(service, std::move(arguments), pointer, true);
        return ir::indirect(pointer.value);
    }

    // The value of `array(indices)`.
    [[nodiscard]] Value element_value(const Variable& array,
                                      const std::vector<ExprPtr>& indices,
                                      const Position at) {
        const auto operand = element_address(array, indices, at);
        if (array.type == VbType::record) {
            return record_value(
                Variable{operand, VbType::record, false, array.udt});
        }
        if (is_handle(array.type)) {
            // A handle is read through a slot.
            Variable element{operand, array.type, false, array.udt};
            element.coerce = array.coerce;
            made_as(element, array);
            if (element.auto_new) {
                ensure_object(element);
            }
            return Value{read_handle(element), array.type,
                         array.type == VbType::object ? array.udt : -1,
                         array.coerce == 'o'};
        }
        return Value{operand, array.type};
    }

    [[nodiscard]] std::optional<Variable> find_array(
        const std::string& name) const {
        if (const auto found = locals_.find(name); found != locals_.end()) {
            return found->second.is_array
                       ? std::optional<Variable>(found->second)
                       : std::nullopt;
        }
        if (const auto* field = field_of_me(name)) {
            return field->is_array ? std::optional<Variable>(*field)
                                   : std::nullopt;
        }
        if (const auto* variable = module_variable(name)) {
            return variable->is_array ? std::optional<Variable>(*variable)
                                      : std::nullopt;
        }
        return std::nullopt;
    }

    void lower_redim(const Stmt& statement) {
        for (const auto& declaration : statement.declarations) {
            const auto variable =
                declaration.target
                    ? lower_place(*declaration.target)
                    : find_variable(declaration.name, declaration.at);
            if (!variable.is_array && variable.type == VbType::variant &&
                !declaration.bounds.empty()) {
                // `ReDim v(1 To 3) As String` on a Variant: the runtime makes
                // the array the Variant holds.
                std::string type_text = "Variant";
                int type_code = -2;
                if (declaration.type_given) {
                    static const std::map<VbType, std::string> names = {
                        {VbType::boolean, "Boolean"},
                        {VbType::byte, "Byte"},
                        {VbType::integer, "Integer"},
                        {VbType::long_integer, "Long"},
                        {VbType::single_precision, "Single"},
                        {VbType::double_precision, "Double"},
                        {VbType::string, "String"},
                        {VbType::variant, "Variant"}};
                    const auto found = names.find(declaration.type);
                    if (found == names.end()) {
                        fail(
                            "ReDim of a Variant to this type is not compiled "
                            "yet",
                            declaration.at);
                    }
                    type_text = found->second;
                    type_code = static_cast<int>(
                        array_result_of(declaration.type, char{}, false));
                }
                std::vector<EngineArgument> list;
                list.push_back(EngineArgument{nullptr, 'i', std::nullopt});
                Expr self;
                self.kind = ExprKind::name;
                self.text = declaration.name;
                self.at = declaration.at;
                list.push_back(EngineArgument{&self, 'b', std::nullopt});
                std::string text = statement.preserve
                                       ? "ReDim Preserve wfcarg1("
                                       : "ReDim wfcarg1(";
                for (std::size_t i = 0; i < declaration.bounds.size(); ++i) {
                    const auto& bound = declaration.bounds[i];
                    text += i == 0 ? "" : ", ";
                    if (bound.low) {
                        list.push_back(
                            EngineArgument{bound.low.get(), 'i', std::nullopt});
                        text += "wfcarg" + std::to_string(list.size() - 1U) +
                                " To ";
                    }
                    list.push_back(
                        EngineArgument{bound.high.get(), 'i', std::nullopt});
                    text += "wfcarg" + std::to_string(list.size() - 1U);
                }
                text += ")";
                if (declaration.type_given) {
                    text += " As " + type_text;
                }
                check_lent(variable, ir::immediate(0), type_code);
                static_cast<void>(
                    emit_engine_statement(text, list, declaration.at));
                continue;
            }
            if (!variable.is_array) {
                fail("'" + declaration.name + "' is not an array",
                     declaration.at);
            }
            if (declaration.type_given && declaration.type != variable.type) {
                fail("ReDim cannot change the type of '" + declaration.name +
                         "'",
                     declaration.at);
            }
            emit_array_allocation(variable, declaration.bounds, false,
                                  statement.preserve, false);
        }
    }

    // The argument of an array parameter: the address of the array variable.
    // `cls` is the record type or class of its elements.
    [[nodiscard]] Operand array_argument(const Expr& argument,
                                         const VbType type, const int cls) {
        Variable elements;
        elements.type = type;
        elements.udt = cls;
        const auto from_variant_to = [&](const Operand& held) {
            const auto slot = builder_->new_temp();
            builder_->move_wide(slot, ir::immediate(0));
            pending_.push_back(Owned{slot, Service::array_release});
            fill_array(address_of(slot), elements, held, false);
            return slot;
        };
        if (argument.kind != ExprKind::name && names_array(argument)) {
            const auto place = lower_place(argument);  // a field of a record
            if (place.type != type ||
                ((type == VbType::record || type == VbType::object) &&
                 place.udt != cls)) {
                fail("'." + argument.text +
                         "' is not an array of the type needed",
                     argument.at);
            }
            return address_of(place.operand);
        }
        // `F(bytes())` names the whole array, as `F(bytes)` does.
        const bool whole =
            (argument.kind == ExprKind::name && has_variable(argument.text)) ||
            (argument.kind == ExprKind::call && argument.operands.empty() &&
             !argument.parenthesized && has_variable(argument.text) &&
             find_variable(argument.text, argument.at).is_array);
        if (!whole) {
            // `Show inv.Items`: a Variant that holds an array (the result of
            // a call), copied into an array for the call.
            const auto held = lower_expression(argument);
            if (held.type == VbType::variant) {
                return address_of(from_variant_to(held.operand));
            }
            fail("an array argument must be the name of an array", argument.at);
        }
        const auto variable = find_variable(argument.text, argument.at);
        if (!variable.is_array && variable.type == VbType::variant) {
            // A Variant that holds an array, passed as `a() As Variant`: the
            // elements go to an array for the call and back afterwards.
            const auto held = lower_expression(argument);
            const auto slot = from_variant_to(held.operand);
            array_backs_.push_back(ArrayBack{slot, variable, elements});
            return address_of(slot);
        }
        if (!variable.is_array || variable.type != type ||
            ((type == VbType::record || type == VbType::object) &&
             variable.udt != cls)) {
            fail("'" + argument.text + "' is not an array of the type needed",
                 argument.at);
        }
        return address_of(variable.operand);
    }

    // `object.Data = bytes` where the Property Let takes an array: it gets a
    // copy, and what it changes in that does not come back (measured). An
    // array of another type is error 13.
    [[nodiscard]] Operand array_of_value(const Value& value,
                                         const Parameter& parameter,
                                         const int cls, const Position at) {
        const auto type =
            array_result_of(parameter.type, coerce_kind(parameter.type_name),
                            parameter.type_name == "object");
        Value whole{new_owned_variant(), VbType::variant};
        builder_->runtime(Service::array_result,
                          {to_variant(value, at).operand,
                           ir::immediate(static_cast<int>(type))},
                          whole.operand, true);
        const auto slot = builder_->new_temp();
        builder_->move_wide(slot, ir::immediate(0));
        pending_.push_back(Owned{slot, Service::array_release});
        Variable elements;
        elements.type = parameter.type;
        elements.udt = cls;
        fill_array(address_of(slot), elements, whole.operand, false);
        return address_of(slot);
    }

    // The arrays made from Variants for a call, to be put back into them.
    struct ArrayBack final {
        Operand slot;
        Variable variable;
        Variable elements;  // their type
    };
    std::vector<ArrayBack> array_backs_;
    // The same for objects given with another interface.
    std::vector<ArrayBack> interface_backs_;
    // The same for variables of another class of the project.
    struct ObjectBack final {
        Operand slot;
        VbType type{VbType::object};  // of the parameter
        int cls{-1};                  // and its class
        Variable variable;
    };
    std::vector<ObjectBack> object_backs_;

    // A variable passed to a ByRef Variant parameter (or a `String * n` to one
    // that is a String) through a copy: what the procedure leaves in that goes
    // back, converted. The elements of a ParamArray do too.
    struct ValueBack final {
        Operand slot;     // the copy, or the ParamArray
        int element{-1};  // of the ParamArray
        Operand before;   // the object an object variable held
        Variable variable;
        bool is_string{};      // a String parameter
        bool after_success{};  // not when the procedure failed
        bool whole_array{};    // `variable` is an array, lent for the call
        const Expr* source{};  // and how the argument names it
        Operand place;         // the address of the Variant that stands for it
    };
    std::vector<ValueBack> value_backs_;
    // Where the entries of the call begin whose arguments are evaluated.
    std::size_t first_back_of_call_{};

    // LBound(array [, dimension]) and UBound.
    [[nodiscard]] Value lower_bound(const bool upper,
                                    const std::vector<ExprPtr>& arguments,
                                    const Position at) {
        if (arguments.empty() || arguments.size() > 2U) {
            fail("LBound and UBound need an array and a dimension", at);
        }
        if (!names_array(*arguments[0])) {
            // A Variant that holds an array, or an array the runtime owns.
            const auto answer =
                lower_library_call(upper ? "ubound" : "lbound", arguments, at);
            return from_variant(answer, VbType::long_integer, at);
        }
        const auto variable = lower_place(*arguments[0]);
        const auto handle = builder_->new_temp();
        builder_->move_wide(handle, variable.operand);
        Operand dimension = ir::immediate(1);
        if (arguments.size() == 2U) {
            dimension =
                to_long(lower_expression(*arguments[1]), arguments[1]->at)
                    .operand;
        }
        Value result;
        result.type = VbType::long_integer;
        result.operand = builder_->new_temp();
        builder_->runtime(Service::array_bound,
                          {handle, dimension, ir::immediate(upper ? 1 : 0)},
                          result.operand);
        return result;
    }

    // A slot that owns a string for the whole procedure.
    [[nodiscard]] Operand reserve_owned_slot() {
        const auto slot = builder_->new_temp();
        late_zero_.push_back(slot);
        owned_slots_.push_back(Owned{slot, Service::string_release});
        return slot;
    }

    [[nodiscard]] Operand reserve_owned_variant_slot() {
        const auto slot = builder_->new_temp();
        late_zero_.push_back(slot);
        owned_slots_.push_back(Owned{slot, Service::variant_release});
        return slot;
    }

    // Whether the code at `at` compares Strings as `Option Compare Text`:
    // the option belongs to one module of the program.
    [[nodiscard]] bool text_compare_at(const Position at) const {
        if (module_.option_compare_text) {
            return true;
        }
        for (const auto& [first, last] : options_.text_compare_lines) {
            if (at.line >= first && at.line <= last) {
                return true;
            }
        }
        return false;
    }

    // Whether the code at `at` is under `Option Explicit`, which belongs to
    // one module of the program.
    [[nodiscard]] bool explicit_at(const Position at) const {
        if (current_class_ >= 0) {
            return classes_[static_cast<std::size_t>(current_class_)]
                .module->option_explicit;
        }
        if (module_.option_explicit) {
            return true;
        }
        for (const auto& [first, last] : options_.explicit_lines) {
            if (at.line >= first && at.line <= last) {
                return true;
            }
        }
        return false;
    }

    // The subject of a Select Case against a Case value. Two operands of one
    // type compare as the operator does; any other pair has Visual Basic's
    // rules for Select Case (the Case value is converted to the type of the
    // subject, a Variant compares as a Variant), which the runtime knows.
    [[nodiscard]] Value case_compare(const std::string& op,
                                     const Value& subject,
                                     const bool subject_typed, Value value,
                                     const bool value_typed,
                                     const Position at) {
        value = default_value(value, at);
        if (subject.type == value.type && subject.type != VbType::variant &&
            subject.type != VbType::object && subject.type != VbType::record) {
            return compare_values(op, subject, value, at);
        }
        return from_variant(variant_operation(op, subject, value, at, true,
                                              subject_typed, value_typed),
                            VbType::boolean, at);
    }

    // A Date or Currency (a literal or a variable) is held as a Variant, but
    // it is typed for the comparison of a Select Case.
    [[nodiscard]] bool is_typed_variant(const Expr& expression) const {
        if (expression.kind == ExprKind::date_literal) {
            return true;
        }
        if (expression.kind == ExprKind::call &&
            (expression.text == "wfcliteral" ||
             ((expression.text == "ccur" || expression.text == "cdate" ||
               expression.text == "cbyte") &&
              module_procedure(expression.text) == nullptr &&
              own_member(expression.text) == nullptr &&
              !has_variable(expression.text)))) {
            return true;
        }
        if (expression.kind == ExprKind::name &&
            !has_variable(expression.text)) {
            const auto constant = find_constant(expression.text);
            return constant.has_value() && constant->constant != '\0';
        }
        if (expression.kind == ExprKind::name) {
            const auto found = locals_.find(expression.text);
            if (found != locals_.end()) {
                return found->second.coerce == 'd' ||
                       found->second.coerce == 'c';
            }
            if (const auto* field = field_of_me(expression.text)) {
                return field->coerce == 'd' || field->coerce == 'c';
            }
            if (const auto* global = module_variable(expression.text)) {
                return global->coerce == 'd' || global->coerce == 'c';
            }
        }
        return false;
    }

    // One test of a Case against the subject; true when it matches.
    [[nodiscard]] Value case_test(const CaseClause& clause,
                                  const Value& subject,
                                  const bool subject_typed, const Position at) {
        if (clause.kind == CaseClause::Kind::range) {
            const auto low = case_compare(">=", subject, subject_typed,
                                          lower_expression(*clause.low),
                                          is_typed_variant(*clause.low), at);
            const auto high = case_compare("<=", subject, subject_typed,
                                           lower_expression(*clause.high),
                                           is_typed_variant(*clause.high), at);
            const auto both = builder_->new_temp();
            builder_->emit(Opcode::bit_and, both, low.operand, high.operand);
            return Value{both, VbType::boolean};
        }
        const std::string op =
            clause.kind == CaseClause::Kind::relation ? clause.op : "=";
        return case_compare(op, subject, subject_typed,
                            lower_expression(*clause.low),
                            is_typed_variant(*clause.low), at);
    }

    void lower_select(const Stmt& statement) {
        const int otherwise = builder_->new_label();
        resume_at(otherwise);  // a subject that fails matches no Case
        const bool subject_typed = is_typed_variant(*statement.expr);
        auto subject =
            default_value(lower_expression(*statement.expr), statement.at);
        if (subject.type == VbType::string) {
            // The subject is read by every test: keep it in a slot of its own.
            const auto slot = reserve_owned_slot();
            builder_->runtime(Service::string_assign,
                              {address_of(slot), subject.operand});
            subject = Value{slot, VbType::string};
        } else if (is_numeric(subject.type)) {
            const auto copy = builder_->new_temp();
            if (is_float(subject.type)) {
                builder_->move_wide(copy, subject.operand);
            } else {
                builder_->emit(Opcode::move, copy, subject.operand);
            }
            subject = Value{copy, subject.type};
        } else if (subject.type == VbType::variant) {
            // A Variant is kept in a slot of its own too.
            const auto slot = reserve_owned_variant_slot();
            builder_->runtime(Service::variant_assign,
                              {address_of(slot), subject.operand});
            subject = Value{slot, VbType::variant};
        } else {
            fail("Select Case needs a number or a String", statement.at);
        }
        flush_temps();
        const int end = builder_->new_label();
        for (const auto& block : statement.cases) {
            const int body = builder_->new_label();
            const int next = builder_->new_label();
            resume_at(body);
            for (const auto& clause : block.clauses) {
                const auto test =
                    case_test(clause, subject, subject_typed, statement.at);
                flush_temps();
                builder_->branch(Opcode::branch_nonzero, test.operand, body);
            }
            builder_->jump(next);
            builder_->place(body);
            lower_block(block.body);
            builder_->jump(end);
            builder_->place(next);
        }
        builder_->place(otherwise);
        if (statement.has_else) {
            lower_block(statement.body);
        }
        builder_->place(end);
    }

    // ----- Constants -------------------------------------------------------

    void declare_constants(const std::vector<ConstantDecl>& declarations,
                           std::map<std::string, Value>& into) {
        for (const auto& declaration : declarations) {
            if (into.contains(declaration.name)) {
                fail("'" + declaration.name + "' is already declared",
                     declaration.at);
            }
            auto value = fold(*declaration.value);
            if (declaration.type_given) {
                value = fold_convert(value, declaration.type, declaration.at,
                                     coerce_kind(declaration.type_name));
            }
            into[declaration.name] = value;
        }
    }

    // The constants a class declares for its members; none for -1, a module.
    [[nodiscard]] const std::map<std::string, Value>& constants_of(
        const int cls) {
        const auto [entry, is_new] = class_constants_.try_emplace(cls);
        if (is_new && cls >= 0) {
            const auto* module = classes_[static_cast<std::size_t>(cls)].module;
            if (module != nullptr) {
                // They see each other, not those of the procedure being
                // lowered.
                const int seen = std::exchange(constant_class_, -1);
                auto procedure = std::exchange(local_constants_, {});
                for (const auto& declaration : module->enums) {
                    declare_enum(declaration, local_constants_);
                }
                declare_constants(module->constants, local_constants_);
                entry->second =
                    std::exchange(local_constants_, std::move(procedure));
                constant_class_ = seen;
            }
        }
        return entry->second;
    }

    // From here on names mean the constants of this class (-1: none) and the
    // module-level ones, until a procedure declares its own.
    void see_constants_of(const int cls) {
        static_cast<void>(constants_of(cls));
        constant_class_ = cls;
        local_constants_.clear();
    }

    // The constant of the program that the name means here.
    [[nodiscard]] const Value* declared_constant(
        const std::string& name) const {
        const auto of_class = class_constants_.find(constant_class_);
        for (const auto* constants :
             {&local_constants_,
              of_class != class_constants_.end() ? &of_class->second : nullptr,
              // A member of the class comes before a module's constant.
              class_declares(constant_class_, name) ||
                      has_host_member(constant_class_, name)
                  ? nullptr
                  : &constants_}) {
            if (constants == nullptr) {
                continue;
            }
            if (const auto found = constants->find(name);
                found != constants->end()) {
                return &found->second;
            }
        }
        return nullptr;
    }

    // `Color.Red`: a member of an Enum.
    [[nodiscard]] std::optional<Value> enum_member(
        const Expr& expression) const {
        if (expression.operands[0]->kind == ExprKind::name) {
            if (const auto* found = declared_constant(
                    expression.operands[0]->text + "." + expression.text)) {
                return *found;
            }
        }
        return std::nullopt;
    }

    // The constants of the other libraries (vbSrcCopy, tabTabs) are left out
    // when `name` stands after the name of a class.
    [[nodiscard]] std::optional<Value> find_constant(
        const std::string& name, const bool libraries = true) const {
        if (const auto* found = declared_constant(name)) {
            return *found;
        }
        // The constants of the language: vbCrLf, vbYesNo, vbRed, ... The
        // numbers are members of enumerations, which are Long.
        if (const auto number = wfc::detail::vba_constant_value(name)) {
            return Value{ir::immediate(*number), VbType::long_integer};
        }
        if (const auto text = wfc::detail::vba_string_constant(name)) {
            auto* self = const_cast<Lowerer*>(this);
            self->program_.strings.push_back(*text);
            return Value{ir::literal(static_cast<std::int64_t>(
                             program_.strings.size() - 1)),
                         VbType::string};
        }
        if (libraries) {
            if (const auto number = wfc::detail::library_constant(name)) {
                return Value{ir::immediate(*number), VbType::long_integer};
            }
        }
        return std::nullopt;
    }

    [[nodiscard]] static double double_of(const Value& value) {
        if (value.constant == 'c') {
            return static_cast<double>(value.operand.value) / 10000.0;
        }
        if (is_float(value.type) || value.constant == 'd') {
            double result = 0;
            const auto bits = value.operand.value;
            std::memcpy(&result, &bits, sizeof(result));
            return result;
        }
        return static_cast<double>(value.operand.value);
    }

    [[nodiscard]] Value float_constant(const double number, const VbType type) {
        const double stored =
            type == VbType::single_precision
                ? static_cast<double>(static_cast<float>(number))
                : number;
        if (std::isinf(stored) || std::isnan(stored)) {
            fail("the constant overflows", Position{});
        }
        return Value{double_immediate(stored), type};
    }

    [[nodiscard]] static Value currency_constant(
        const std::optional<std::int64_t> units, const Position at) {
        if (!units.has_value() || *units == INT64_MIN) {
            fail("the constant overflows a Currency", at);
        }
        Value value{ir::immediate(*units), VbType::variant};
        value.constant = 'c';
        return value;
    }

    [[nodiscard]] static Value date_constant(const double serial,
                                             const Position at) {
        if (!(serial > -657435.0 && serial < 2958466.0)) {
            fail("the constant overflows a Date", at);
        }
        Value value{double_immediate(serial), VbType::variant};
        value.constant = 'd';
        return value;
    }

    // The ten-thousandths of a number constant.
    [[nodiscard]] static std::optional<std::int64_t> units_of_constant(
        const Value& value) {
        if (value.constant == 'c') {
            return value.operand.value;
        }
        if (is_integral(value.type)) {
            return value.operand.value * 10000;
        }
        return wfc::detail::currency_from_double(double_of(value));
    }

    [[nodiscard]] static std::string currency_text(const std::int64_t units) {
        const std::int64_t size = units < 0 ? -units : units;
        std::string text =
            (units < 0 ? "-" : "") + std::to_string(size / 10000);
        if (size % 10000 != 0) {
            std::string fraction = std::to_string(size % 10000);
            fraction.insert(0, 4U - fraction.size(), '0');
            fraction.erase(fraction.find_last_not_of('0') + 1U);
            text += "." + fraction;
        }
        return text;
    }

    [[nodiscard]] static bool is_number_constant(const Value& value) {
        return is_numeric(value.type) || value.constant != '\0';
    }

    // A constant as the code reads it.
    [[nodiscard]] Value constant_value(const Value& value, const Position at) {
        if (value.constant == 'd') {
            return date_value(double_of(value), at);
        }
        if (value.constant == 'c') {
            return currency_value(currency_text(value.operand.value) + "@", at);
        }
        return value;
    }

    [[nodiscard]] Value date_value(const double serial, const Position at) {
        return emit_library_call("cdate",
                                 {to_variant(Value{double_immediate(serial),
                                                   VbType::double_precision},
                                             at)});
    }

    // A literal the runtime reads itself (`1.5@`, a Currency).
    [[nodiscard]] Value currency_value(const std::string& text,
                                       const Position at) {
        const std::vector<EngineArgument> list{EngineArgument{nullptr, 'i'}};
        const auto outputs =
            emit_engine_statement("wfcarg0 = " + text, list, at);
        return Value{outputs[0], VbType::variant};
    }

    [[nodiscard]] std::int64_t fold_long(const Expr& expression) {
        return fold_convert(fold(expression), VbType::long_integer,
                            expression.at)
            .operand.value;
    }

    [[nodiscard]] Value integer_constant(const std::int64_t number,
                                         const VbType type, const Position at) {
        if (type == VbType::byte && (number < 0 || number > 255)) {
            fail("the constant overflows a Byte", at);
        }
        if (type == VbType::integer && (number < -32768 || number > 32767)) {
            fail("the constant overflows an Integer", at);
        }
        if (type == VbType::long_integer &&
            (number < -2147483648LL || number > 2147483647LL)) {
            fail("the constant overflows a Long", at);
        }
        return Value{ir::immediate(number), type};
    }

    [[nodiscard]] std::string literal_text(const Value& value) const {
        if (value.type == VbType::string) {
            return program_
                .strings[static_cast<std::size_t>(value.operand.value)];
        }
        if (value.type == VbType::boolean) {
            return value.operand.value != 0 ? "True" : "False";
        }
        if (value.constant == 'c') {
            return currency_text(value.operand.value);
        }
        if (is_float(value.type)) {
            return wfc::detail::float_text(double_of(value),
                                           digits_of(value.type));
        }
        return std::to_string(value.operand.value);
    }

    [[nodiscard]] Value string_constant(const std::string& text) {
        program_.strings.push_back(text);
        return Value{ir::literal(static_cast<std::int64_t>(
                         program_.strings.size() - 1U)),
                     VbType::string};
    }

    // Evaluates a constant expression at compile time.
    [[nodiscard]] Value fold(const Expr& expression) {
        switch (expression.kind) {
            case ExprKind::integer_literal: {
                const bool is_long = expression.long_literal ||
                                     expression.number > 32767 ||
                                     expression.number < -32768;
                return Value{ir::immediate(expression.number),
                             is_long ? VbType::long_integer : VbType::integer};
            }
            case ExprKind::real_literal:
                return float_constant(expression.real,
                                      expression.single_literal
                                          ? VbType::single_precision
                                          : VbType::double_precision);
            case ExprKind::boolean_literal:
                return Value{ir::immediate(expression.number), VbType::boolean};
            case ExprKind::string_literal:
                return string_constant(expression.text);
            case ExprKind::name: {
                if (const auto found = find_constant(expression.text)) {
                    return *found;
                }
                fail("'" + expression.text + "' is not a constant",
                     expression.at);
            }
            case ExprKind::member:
                if (const auto found = enum_member(expression)) {
                    return *found;
                }
                break;
            case ExprKind::date_literal:
                return date_constant(expression.real, expression.at);
            case ExprKind::call:
                if (expression.text == "wfcliteral") {
                    std::string digits = expression.operands[0]->text;
                    digits.pop_back();  // the `@`
                    auto units =
                        wfc::detail::currency_from_decimal_text(digits);
                    if (!units.has_value()) {
                        units = wfc::detail::currency_from_double(
                            std::strtod(digits.c_str(), nullptr));
                    }
                    return currency_constant(units, expression.at);
                }
                fail("a function call is not a constant expression",
                     expression.at);
            case ExprKind::unary:
                return fold_unary(expression);
            case ExprKind::binary:
                return fold_binary(expression);
            default:
                break;
        }
        fail("unsupported constant expression", expression.at);
    }

    [[nodiscard]] Value fold_unary(const Expr& expression) {
        const auto operand = fold(*expression.operands[0]);
        const Position at = expression.at;
        if (!is_number_constant(operand)) {
            fail("the operator " + expression.text + " needs a number", at);
        }
        if (expression.text == "not") {
            const std::int64_t whole = whole_constant(operand, at);
            if (operand.type == VbType::byte) {
                return Value{ir::immediate(~whole & 0xFF), VbType::byte};
            }
            return Value{ir::immediate(~whole), is_integral(operand.type)
                                                    ? operand.type
                                                    : VbType::long_integer};
        }
        if (operand.constant == 'c') {
            return currency_constant(-operand.operand.value, at);
        }
        if (operand.constant == 'd') {
            return date_constant(-double_of(operand), at);
        }
        if (is_float(operand.type)) {
            return float_constant(-double_of(operand), operand.type);
        }
        return integer_constant(-operand.operand.value,
                                arithmetic_type(operand.type), at);
    }

    // A number constant rounded to a Long.
    [[nodiscard]] Value long_constant(const Value& value, const Position at) {
        if (is_integral(value.type)) {
            return integer_constant(value.operand.value, VbType::long_integer,
                                    at);
        }
        const double rounded = std::nearbyint(double_of(value));
        if (!(rounded >= -2147483648.0 && rounded <= 2147483647.0)) {
            fail("the constant overflows a Long", at);
        }
        return Value{ir::immediate(static_cast<std::int64_t>(rounded)),
                     VbType::long_integer};
    }

    [[nodiscard]] std::int64_t whole_constant(const Value& value,
                                              const Position at) {
        return long_constant(value, at).operand.value;
    }

    // The type of a whole result: a Byte for two Bytes, an Integer for types
    // no wider than that, a Long otherwise.
    [[nodiscard]] static VbType whole_type(const Value& left,
                                           const Value& right) {
        const auto narrow = [](const Value& value) {
            return is_integral(value.type) &&
                   value.type != VbType::long_integer;
        };
        if (left.type == VbType::byte && right.type == VbType::byte) {
            return VbType::byte;
        }
        return narrow(left) && narrow(right) ? VbType::integer
                                             : VbType::long_integer;
    }

    // `+ - *` where the result is not a whole number; the types are those of
    // `add_type` in the interpreter (evidence/reference/arithmetic-probe).
    [[nodiscard]] Value fold_sum(const std::string& op, const Value& left,
                                 const Value& right, const Position at) {
        const double a = double_of(left);
        const double b = double_of(right);
        const double result = op == "+" ? a + b : op == "-" ? a - b : a * b;
        if (left.constant == 'd' || right.constant == 'd') {
            const bool both = left.constant == right.constant;
            if (op == "*" || (op == "-" && both)) {
                return float_constant(result, VbType::double_precision);
            }
            return date_constant(result, at);
        }
        if (left.constant == 'c' || right.constant == 'c') {
            if (op == "*" && (is_float(left.type) || is_float(right.type))) {
                return float_constant(result, VbType::double_precision);
            }
            const auto x = units_of_constant(left);
            const auto y = units_of_constant(right);
            if (!x.has_value() || !y.has_value()) {
                fail("the constant overflows a Currency", at);
            }
            if (op == "*") {
                return currency_constant(wfc::detail::currency_multiply(*x, *y),
                                         at);
            }
            // The Double tells an overflow, for the units would wrap.
            if (!wfc::detail::currency_from_double(result).has_value()) {
                fail("the constant overflows a Currency", at);
            }
            const auto units = op == "+" ? static_cast<std::uint64_t>(*x) +
                                               static_cast<std::uint64_t>(*y)
                                         : static_cast<std::uint64_t>(*x) -
                                               static_cast<std::uint64_t>(*y);
            return currency_constant(static_cast<std::int64_t>(units), at);
        }
        return float_constant(result, float_type(left, right));
    }

    // Single beside a Single, an Integer, a Byte or a Boolean; else Double.
    [[nodiscard]] static VbType float_type(const Value& left,
                                           const Value& right) {
        const auto small = [](const Value& value) {
            return value.constant == '\0' &&
                   value.type != VbType::double_precision &&
                   value.type != VbType::long_integer;
        };
        const bool any_single = left.type == VbType::single_precision ||
                                right.type == VbType::single_precision;
        return any_single && small(left) && small(right)
                   ? VbType::single_precision
                   : VbType::double_precision;
    }

    [[nodiscard]] Value fold_binary(const Expr& expression) {
        const std::string& op = expression.text;
        const auto left = fold(*expression.operands[0]);
        const auto right = fold(*expression.operands[1]);
        const Position at = expression.at;
        const bool is_comparison = op == "=" || op == "<>" || op == "<" ||
                                   op == ">" || op == "<=" || op == ">=";
        if (op == "&" || (op == "+" && left.type == VbType::string &&
                          right.type == VbType::string)) {
            if (left.constant == 'd' || right.constant == 'd') {
                // Its text follows the settings of the PC that runs it.
                fail("the text of a Date is not a constant", at);
            }
            return string_constant(literal_text(left) + literal_text(right));
        }
        if (left.type == VbType::string || right.type == VbType::string) {
            if (is_comparison && left.type == right.type) {
                const int order =
                    literal_text(left).compare(literal_text(right));
                return Value{ir::immediate(compare_result(op, order) ? -1 : 0),
                             VbType::boolean};
            }
            fail("the operator " + op + " is not allowed on these constants",
                 at);
        }
        if (!is_number_constant(left) || !is_number_constant(right)) {
            fail("the operator " + op + " needs numbers", at);
        }
        if (is_comparison) {
            int order = 0;
            if (left.constant == 'c' && right.constant == 'c') {
                order = left.operand.value < right.operand.value   ? -1
                        : left.operand.value > right.operand.value ? 1
                                                                   : 0;
            } else {
                // Beside a Byte, True is the Byte 255.
                const auto number = [](const Value& value, const Value& other) {
                    return value.type == VbType::boolean &&
                                   other.type == VbType::byte
                               ? static_cast<double>(value.operand.value & 0xFF)
                               : double_of(value);
                };
                const double a = number(left, right);
                const double b = number(right, left);
                order = a < b ? -1 : (a > b ? 1 : 0);
            }
            return Value{ir::immediate(compare_result(op, order) ? -1 : 0),
                         VbType::boolean};
        }
        if (op == "and" || op == "or" || op == "xor" || op == "eqv" ||
            op == "imp") {
            const auto a = whole_constant(left, at);
            const auto b = whole_constant(right, at);
            auto bits = op == "and"   ? (a & b)
                        : op == "or"  ? (a | b)
                        : op == "xor" ? (a ^ b)
                        : op == "eqv" ? ~(a ^ b)
                                      : (~a | b);
            const VbType type =
                left.type == VbType::boolean && right.type == VbType::boolean
                    ? VbType::boolean
                    : whole_type(left, right);
            if (type == VbType::byte) {
                bits &= 0xFF;
            }
            return Value{ir::immediate(bits), type};
        }
        if (op == "^") {
            const double a = double_of(left);
            const double b = double_of(right);
            if (a == 0.0 && b < 0.0) {
                fail("division by zero in a constant", at);
            }
            const double result = std::pow(a, b);
            if (!std::isfinite(result)) {
                fail("overflow in a constant", at);
            }
            return float_constant(result, VbType::double_precision);
        }
        if (op == "/") {
            const double b = double_of(right);
            if (b == 0.0) {
                fail("division by zero in a constant", at);
            }
            return float_constant(double_of(left) / b, float_type(left, right));
        }
        const bool is_sum = op == "+" || op == "-" || op == "*";
        if (is_sum && !(is_integral(left.type) && is_integral(right.type))) {
            return fold_sum(op, left, right, at);
        }
        const auto a = whole_constant(left, at);
        const auto b = whole_constant(right, at);
        const VbType type = whole_type(left, right);
        if (op == "\\" || op == "mod") {
            if (b == 0) {
                fail("division by zero in a constant", at);
            }
            return integer_constant(op == "mod" ? a % b : a / b, type, at);
        }
        if (!is_sum) {
            fail("the operator " + op + " is not compiled in a constant", at);
        }
        return integer_constant(op == "+"   ? a + b
                                : op == "-" ? a - b
                                            : a * b,
                                type, at);
    }

    [[nodiscard]] static bool compare_result(const std::string& op,
                                             const int order) {
        return op == "="    ? order == 0
               : op == "<>" ? order != 0
               : op == "<"  ? order < 0
               : op == ">"  ? order > 0
               : op == "<=" ? order <= 0
                            : order >= 0;
    }

    // Converts a constant to the declared type at compile time; `kind` is
    // that of `coerce_kind` for a type held as a Variant.
    [[nodiscard]] Value fold_convert(const Value& given, const VbType to,
                                     const Position at, const char kind = 0) {
        if (to == VbType::variant && kind != 'c' && kind != 'd') {
            fail("a constant of this type is not compiled yet", at);
        }
        if (to == VbType::string) {
            if (given.constant == 'd') {
                fail("the text of a Date is not a constant", at);
            }
            return given.type == VbType::string
                       ? given
                       : string_constant(literal_text(given));
        }
        Value value = given;
        if (given.type == VbType::string) {
            const std::string text = literal_text(given);
            if (kind == 'c') {
                if (const auto units =
                        wfc::detail::currency_from_decimal_text(text)) {
                    return currency_constant(units, at);
                }
            }
            if (to == VbType::boolean && (text == "True" || text == "False")) {
                return Value{ir::immediate(text == "True" ? -1 : 0),
                             VbType::boolean};
            }
            const auto number = wfc::detail::parse_numeric_string(text);
            if (number.status != wfc::detail::NumericStringStatus::valid) {
                fail("a constant of this type needs a numeric value", at);
            }
            value = float_constant(number.value, VbType::double_precision);
        }
        if (!is_number_constant(value)) {
            fail("a numeric constant needs a numeric value", at);
        }
        if (kind == 'c') {
            return currency_constant(units_of_constant(value), at);
        }
        if (kind == 'd') {
            return date_constant(double_of(value), at);
        }
        if (is_float(to)) {
            return float_constant(double_of(value), to);
        }
        if (to == VbType::boolean) {
            return Value{ir::immediate(double_of(value) != 0.0 ? -1 : 0),
                         VbType::boolean};
        }
        return integer_constant(whole_constant(value, at), to, at);
    }

    void lower_exit(const Stmt& statement) {
        if (statement.text == "property") {
            builder_->jump(leave_label_);
            return;
        }
        if (statement.text == "sub" || statement.text == "function") {
            if ((statement.text == "function") != current_->is_function) {
                fail("Exit " + statement.text + " is outside a " +
                         statement.text,
                     statement.at);
            }
            builder_->jump(leave_label_);
            return;
        }
        if (statement.text == "end") {
            if (options_.library) {
                fail(
                    "End cannot be used in an ActiveX DLL: it would end the "
                    "program that uses it",
                    statement.at);
            }
            builder_->runtime(Service::end_program, {});
            return;
        }
        if (statement.text == "stop") {
            builder_->runtime(Service::stop_statement, {});
            return;
        }
        if (statement.text == "assert") {
            const int holds = builder_->new_label();
            const auto condition = lower_condition(*statement.expr);
            builder_->branch(Opcode::branch_nonzero, condition, holds);
            builder_->runtime(Service::assertion_failed, {});
            builder_->place(holds);
            return;
        }
        for (auto it = loops_.rbegin(); it != loops_.rend(); ++it) {
            if (it->kind == statement.text) {
                builder_->jump(it->exit_label);
                return;
            }
        }
        fail("Exit " + statement.text + " is outside a loop", statement.at);
    }

    // ----- Calls -----------------------------------------------------------

    [[nodiscard]] static bool is_special_builtin(const std::string& name) {
        static const char* const names[] = {
            "cstr",      "instr",  "str",      "cint",    "clng",   "cdbl",
            "csng",      "int",    "fix",      "abs",     "sgn",    "sqr",
            "sin",       "cos",    "tan",      "atn",     "log",    "exp",
            "lbound",    "ubound", "typename", "vartype", "isnull", "isempty",
            "isnumeric", "cvar",   "ismissing"};
        for (const char* candidate : names) {
            if (name == candidate) {
                return true;
            }
        }
        return false;
    }

    [[nodiscard]] const Builtin* find_builtin(const std::string& name) const {
        for (const auto& builtin : kBuiltins) {
            if (name == builtin.name) {
                return &builtin;
            }
        }
        return nullptr;
    }

    // Whether the list of `Made(1)` belongs to what Made gives: it has no
    // parameters, and its value is a Variant or an object.
    [[nodiscard]] static bool indexes_result(const Signature& signature,
                                             const std::size_t given) {
        return given > 0U && signature.parameters.empty() &&
               signature.is_function &&
               (signature.return_type == VbType::variant ||
                signature.return_type == VbType::object);
    }

    // Lowers a call; the returned operand holds the function's value (an
    // unused temporary for a Sub).
    [[nodiscard]] Value lower_call(const std::string& name,
                                   const std::vector<ExprPtr>& arguments,
                                   const Position at, const bool want_value,
                                   const char suffix = '\0') {
        const Signature* own = own_member(name);
        if (own == nullptr && current_class_ >= 0 && result_variable_ &&
            name == current_->name && !result_variable_->is_array) {
            // `Deep = Deep(n + 1)`, `Deep().Add 1`: with a list the name of
            // the function calls it again; alone it is the variable of its
            // result.
            own = member_signature(
                classes_[static_cast<std::size_t>(current_class_)], name);
        }
        if (own != nullptr) {
            if (want_value && !own->is_function) {
                fail("'" + name + "' is a Sub and has no value", at);
            }
            std::vector<const Expr*> own_arguments;
            for (const auto& argument : arguments) {
                own_arguments.push_back(argument.get());
            }
            if (want_value && indexes_result(*own, arguments.size())) {
                return index_value(emit_call(*own, name, {}, me_, nullptr, at),
                                   own_arguments, at);
            }
            return emit_call(*own, name, own_arguments, me_, nullptr, at);
        }
        const Signature* const found = module_procedure(name);
        if (found == nullptr && is_control(name)) {
            std::vector<const Expr*> pointers;
            for (const auto& argument : arguments) {
                pointers.push_back(argument.get());
            }
            return late_get(host_of_me(at), name, pointers, at);
        }
        if (found == nullptr) {
            // A method of the window (`PopupMenu m, , x`) is found by the
            // runtime, which takes names and omitted arguments.
            const bool of_window =
                (is_host_member(name) || in_form()) &&
                !is_library_function(name) && !names_external(name) &&
                find_builtin(name) == nullptr && !is_special_builtin(name) &&
                name != "callbyname" && name.rfind("wfc", 0) != 0 &&
                global_namespace_class(name) < 0;
            for (const auto& argument : arguments) {
                if (of_window) {
                    break;
                }
                if (argument && !argument->arg_name.empty()) {
                    fail("a named argument is not compiled for '" + name +
                             "' yet",
                         at);
                }
                if (!argument && !is_library_function(name) &&
                    !names_external(name)) {
                    fail("an omitted argument is not compiled for '" + name +
                             "' yet",
                         at);
                }
            }
            if (const auto external = externals_.find(name);
                names_external(name)) {
                return lower_external_call(external->second, arguments, at);
            }
            if (name.rfind("wfcraise_", 0) == 0) {
                if (current_class_ < 0) {
                    fail("RaiseEvent belongs in a class", at);
                }
                std::vector<const Expr*> list;
                for (const auto& argument : arguments) {
                    list.push_back(argument.get());
                }
                const auto boxed = box_arguments(list, at);
                std::vector<Operand> slots;
                const Operand block = argument_block(boxed, &slots);
                builder_->runtime(
                    Service::raise_event,
                    {me_, name_literal(name.substr(9)),
                     ir::immediate(static_cast<std::int64_t>(boxed.size())),
                     block});
                write_back_arguments(slots, list, at);
                return Value{builder_->new_temp(), VbType::none};
            }
            if (name == "wfcaddressof") {
                return lower_address_of(arguments[0]->text, at);
            }
            if (name == "wfcliteral") {
                return currency_value(arguments[0]->text, at);
            }
            if (name == "wfcdebugprint") {
                for (const auto& argument : arguments) {
                    static_cast<void>(snapshot(lower_expression(*argument)));
                }
                return Value{builder_->new_temp(), VbType::none};
            }
            if (name == "wfcargcount" || name == "wfcarg" ||
                name == "wfcstorearg" || name == "wfcomitted" ||
                name == "wfcdefault") {
                return lower_thunk_intrinsic(name, arguments, at);
            }
            if (name == "error" && arguments.empty()) {
                // The text of the number that Err holds.
                std::vector<ExprPtr> number;
                number.push_back(std::make_unique<Expr>());
                number[0]->kind = ExprKind::name;
                number[0]->text = "err.number";
                number[0]->at = at;
                return lower_library_call(name, number, at);
            }
            if (name == "isarray" && arguments.size() == 1U && arguments[0] &&
                names_array(*arguments[0])) {
                return Value{ir::immediate(-1), VbType::boolean};
            }
            if (name == "lenb" && arguments.size() == 1U && arguments[0] &&
                arguments[0]->kind == ExprKind::name &&
                is_fixed_string(*arguments[0])) {
                return Value{
                    ir::immediate(2 *
                                  find_variable(arguments[0]->text, at).fixed),
                    VbType::integer};
            }
            if ((name == "len" || name == "lenb") && arguments.size() == 1U &&
                arguments[0] &&
                place_type_of(*arguments[0]) == VbType::record) {
                // Len(record): the bytes of the fields as a file holds them;
                // LenB: the bytes in memory.
                int udt = -1;
                if (base_udt_of(*arguments[0], udt) && udt < 0) {
                    udt = -1;
                }
                const auto place = lower_place(*arguments[0]);
                return Value{
                    ir::immediate(name == "len"
                                      ? record_byte_size(place.udt)
                                      : record_memory(place.udt).first),
                    VbType::integer};
            }
            if ((name == "len" || name == "lenb") && arguments.size() == 1U &&
                arguments[0]) {
                // The size of a variable that is not a String or a Variant.
                if (const int size = variable_size(*arguments[0]); size > 0) {
                    static_cast<void>(lower_expression(*arguments[0]));
                    return Value{ir::immediate(size), VbType::integer};
                }
            }
            bool any_omitted = false;
            for (const auto& argument : arguments) {
                any_omitted = any_omitted || !argument;
            }
            if (const auto* builtin = find_builtin(name);
                builtin != nullptr && !any_omitted) {
                Value value = lower_builtin(*builtin, arguments, at);
                if (suffix == '$' && builtin->result == VbType::string &&
                    value.type == VbType::variant) {
                    // `LTrim$(Null)` is error 94: the result is a String.
                    value = from_variant(value, VbType::string, at);
                }
                return value;
            }
            if (is_special_builtin(name) && !any_omitted) {
                const Value value = lower_special_builtin(name, arguments, at);
                // `Str$(Null)` is error 94: the result is a String.
                return suffix == '$' && value.type == VbType::variant
                           ? from_variant(value, VbType::string, at)
                           : value;
            }
            if (name == "callbyname" && arguments.size() >= 3U) {
                // The runtime finds the member; the arguments after the call
                // type go to it by reference.
                std::vector<const Expr*> list;
                for (std::size_t i = 1; i < arguments.size(); ++i) {
                    list.push_back(arguments[i].get());
                }
                if (!arguments[0]) {
                    fail("Argument not optional", at);
                }
                return late_get(lower_expression(*arguments[0]),
                                ir::kCallByNameMark, list, at);
            }
            if (is_library_function(name)) {
                // `Date$` and `Left$` are other functions than `Date`, `Left`.
                const std::string spelled =
                    suffix == '$' && is_library_function(name + "$")
                        ? name + "$"
                        : name;
                return lower_library_call(spelled, arguments, at);
            }
            if (const int global = global_namespace_class(name); global >= 0) {
                return lower_global_member(global, name, arguments, at,
                                           want_value);
            }
            if (is_host_member(name) || in_form()) {
                // A method of the window: the runtime finds it.
                std::vector<const Expr*> pointers;
                for (const auto& argument : arguments) {
                    pointers.push_back(argument.get());
                }
                return late_get(host_of_me(at), name, pointers, at);
            }
            fail("'" + name + "' is not a Sub or Function of the project", at);
        }
        const auto& signature = *found;
        if (want_value && !signature.is_function) {
            fail("'" + name + "' is a Sub and has no value", at);
        }
        std::vector<const Expr*> pointers;
        for (const auto& argument : arguments) {
            pointers.push_back(argument.get());
        }
        if (want_value && indexes_result(signature, arguments.size())) {
            return index_value(
                emit_call(signature, name, {}, std::nullopt, nullptr, at),
                pointers, at);
        }
        return emit_call(signature, name, pointers, std::nullopt, nullptr, at);
    }

    // Whether a routine of a DLL that gets an element of an array of this type
    // reaches the elements after it.
    [[nodiscard]] static bool is_buffer(const VbType type, const char coerce) {
        return type == VbType::byte || type == VbType::integer ||
               type == VbType::long_integer || type == VbType::boolean ||
               is_float(type) || type == VbType::record ||
               (type == VbType::variant && (coerce == 'c' || coerce == 'd'));
    }

    // The type code of an array of numbers handed to such a routine: a Single
    // is told from a Double, an array without elements has a type too.
    [[nodiscard]] static int buffer_type_code(const VbType type) {
        const int code = array_type_code(type);
        return type == VbType::single_precision ? 5 : code == 0 ? 6 : code;
    }

    // An array whose element is given to a routine of a DLL, `bytes(0)` or
    // `record.bytes(0)`: the whole array goes to the runtime and comes back,
    // so the routine gets the address of an element in it (a buffer).
    struct ArrayArgument final {
        std::size_t index{};
        const Expr* expr{};
        Variable array;     // `bytes(0)`
        int descriptor{};   // of the records, or of the record and the field
        bool field{};       // `record.bytes(0)`:
        Operand pointer{};  // the address of the record
    };

    // The array that the argument is an element of, when it is a buffer.
    [[nodiscard]] std::optional<ArrayArgument> array_argument(
        const Expr& argument) {
        const auto& operands = argument.operands;
        if (argument.parenthesized || argument.by_value ||
            std::any_of(operands.begin(), operands.end(),
                        [](const ExprPtr& operand) { return !operand; })) {
            return std::nullopt;
        }
        ArrayArgument result;
        result.expr = &argument;
        if (argument.kind == ExprKind::call && !operands.empty() &&
            has_variable(argument.text)) {
            result.array = find_variable(argument.text, argument.at);
            if (!result.array.is_array ||
                !is_buffer(result.array.type, result.array.coerce)) {
                return std::nullopt;
            }
            if (result.array.type == VbType::record) {
                static_cast<void>(
                    api_descriptor_of(result.array.udt, argument.at));
                result.descriptor = record_descriptor(
                    result.array.udt, is_packed(result.array.udt));
            }
            return result;
        }
        int udt = -1;
        if (argument.kind != ExprKind::member_call || operands.size() < 2U ||
            is_member_of_object(argument) || !base_udt_of(*operands[0], udt) ||
            udt < 0) {
            return std::nullopt;
        }
        for (const auto& field : udts_[static_cast<std::size_t>(udt)].fields) {
            if (field.name != argument.text) {
                continue;
            }
            if (!field.is_array || !is_buffer(field.type, field.coerce)) {
                return std::nullopt;
            }
            if (field.type == VbType::record) {
                static_cast<void>(api_descriptor_of(field.udt, argument.at));
            }
            result.descriptor = field_descriptor(udt, field);
            result.field = true;
            return result;
        }
        return std::nullopt;
    }

    // Whether a record has only fields that the runtime takes as bytes (see
    // `write_shape`), many times quicker than as a record of its own.
    [[nodiscard]] bool is_packed(const int udt) const {
        const auto& fields = udts_[static_cast<std::size_t>(udt)].fields;
        return std::all_of(
            fields.begin(), fields.end(), [](const FieldInfo& field) {
                return !field.is_array &&
                       (is_float(field.type) || field.type == VbType::byte ||
                        field.type == VbType::integer ||
                        field.type == VbType::long_integer ||
                        field.type == VbType::boolean);
            });
    }

    // Whether two expressions are written the same.
    [[nodiscard]] static bool same_text(const Expr& one, const Expr& other) {
        return one.kind == other.kind && one.text == other.text &&
               one.number == other.number && one.real == other.real &&
               std::equal(one.operands.begin(), one.operands.end(),
                          other.operands.begin(), other.operands.end(),
                          [](const ExprPtr& a, const ExprPtr& b) {
                              return a && b ? same_text(*a, *b) : a == b;
                          });
    }

    // Whether both arguments are elements of one array.
    [[nodiscard]] bool same_array(const ArrayArgument& one,
                                  const ArrayArgument& other) {
        return one.field == other.field && one.expr->text == other.expr->text &&
               (!one.field ||
                (is_inert_field(*one.expr->operands[0]) &&
                 same_text(*one.expr->operands[0], *other.expr->operands[0])));
    }

    // The array as the runtime has it: itself, or the record it is in with
    // nothing else in it.
    [[nodiscard]] Value array_to_engine(const ArrayArgument& argument) {
        Value whole;
        whole.type = VbType::variant;
        whole.operand = new_owned_variant();
        if (argument.field) {
            builder_->runtime(
                Service::udt_to_engine,
                {ir::literal(argument.descriptor), argument.pointer},
                whole.operand, true);
            return whole;
        }
        const auto handle = builder_->new_temp();
        builder_->move_wide(handle, argument.array.operand);
        if (argument.array.type == VbType::record) {
            builder_->runtime(Service::records_to_variant,
                              {handle, ir::literal(argument.descriptor)},
                              whole.operand, true);
        } else {
            builder_->runtime(
                Service::array_to_variant,
                {handle, ir::immediate(buffer_type_code(argument.array.type))},
                whole.operand, true);
        }
        return whole;
    }

    void array_from_engine(const ArrayArgument& argument, const Operand& held) {
        if (argument.field) {
            builder_->runtime(
                Service::udt_from_engine,
                {ir::literal(argument.descriptor), argument.pointer, held});
        } else if (argument.array.type == VbType::record) {
            builder_->runtime(Service::records_from_variant,
                              {address_of(argument.array.operand), held,
                               ir::literal(argument.descriptor)});
        } else {
            fill_array(address_of(argument.array.operand), argument.array, held,
                       false);
        }
    }

    // A routine of a DLL: the shared runtime calls it with the arguments; a
    // variable passed to it gets its value back.
    [[nodiscard]] Value lower_external_call(
        const DeclareDecl& declared, const std::vector<ExprPtr>& arguments,
        const Position at) {
        std::string text = declared.is_function ? "wfcarg0 = " : "";
        text += declared.name;
        std::vector<EngineArgument> list;
        list.push_back(EngineArgument{nullptr, 'i', std::nullopt});
        struct RecordArgument final {
            std::size_t index;
            int descriptor;
            Operand pointer;
        };
        std::vector<RecordArgument> records;
        std::vector<ArrayArgument> array_arguments;
        for (std::size_t i = 0; i < arguments.size(); ++i) {
            if (!arguments[i]) {
                fail("an omitted argument is not compiled for '" +
                         declared.name + "' yet",
                     at);
            }
            const Expr& argument = *arguments[i];
            char mode = 'i';
            const std::string separator =
                i == 0 ? (declared.is_function ? "(" : " ") : ", ";
            const std::string slot =
                std::string("wfcarg") + std::to_string(list.size());
            const bool by_value =
                i < declared.by_value.size() && declared.by_value[i];
            if (auto array = by_value ? std::nullopt : array_argument(argument);
                array.has_value()) {
                // `Copy a(1), a(0), n`: both are places in one array.
                auto given = std::find_if(
                    array_arguments.begin(), array_arguments.end(),
                    [&](const auto& one) { return same_array(one, *array); });
                if (given == array_arguments.end()) {
                    array->index = list.size();
                    if (array->field) {
                        array->pointer =
                            struct_pointer(lower_place(*argument.operands[0]));
                    }
                    array_arguments.push_back(*array);
                    given = array_arguments.end() - 1;
                    // The other arguments may still change the array.
                    list.push_back(
                        EngineArgument{nullptr, 'i', std::nullopt, *array});
                }
                text += separator + "wfcarg" + std::to_string(given->index) +
                        (array->field ? "." + argument.text : "");
                for (std::size_t k = array->field ? 1U : 0U;
                     k < argument.operands.size(); ++k) {
                    text += (k == (array->field ? 1U : 0U) ? "(wfcarg"
                                                           : ", wfcarg") +
                            std::to_string(list.size());
                    list.push_back(EngineArgument{argument.operands[k].get(),
                                                  'i', std::nullopt});
                }
                text += ")";
                continue;
            }
            text += separator + (argument.by_value ? "ByVal " : "") + slot;
            if (argument.kind == ExprKind::name && !argument.parenthesized &&
                has_variable(argument.text)) {
                const auto variable = find_variable(argument.text, at);
                if (variable.type == VbType::record && !variable.is_array) {
                    // A record: the runtime gets a value built from it and
                    // the record gets the fields back.
                    const auto descriptor = api_descriptor_of(variable.udt, at);
                    const auto pointer = struct_pointer(variable);
                    Value made;
                    made.type = VbType::variant;
                    made.operand = new_owned_variant();
                    builder_->runtime(Service::udt_to_engine,
                                      {ir::literal(descriptor), pointer},
                                      made.operand, true);
                    records.push_back(
                        RecordArgument{list.size(), descriptor, pointer});
                    list.push_back(EngineArgument{nullptr, 'i', made});
                    continue;
                }
                if (variable.type == VbType::object || variable.is_array) {
                    fail(
                        "an argument of this type is not compiled for the "
                        "routine '" +
                            declared.name + "' yet",
                        at);
                }
                mode = 'b';
            } else if (argument.kind != ExprKind::name &&
                       (is_typed_place(argument) ||
                        is_record_in_place(argument))) {
                mode = 'b';  // an element or a field of a record
            }
            list.push_back(EngineArgument{&argument, mode, std::nullopt});
        }
        if (declared.is_function && arguments.empty()) {
            text += "()";
        } else if (declared.is_function) {
            text += ")";
        }
        const auto outputs = emit_engine_statement(
            text, list, at, [&](const std::vector<Operand>& after) {
                for (const auto& record : records) {
                    builder_->runtime(Service::udt_from_engine,
                                      {ir::literal(record.descriptor),
                                       record.pointer, after[record.index]});
                }
                for (const auto& array : array_arguments) {
                    array_from_engine(array, after[array.index]);
                }
            });
        if (!declared.is_function) {
            return Value{builder_->new_temp(), VbType::none};
        }
        Value result;
        result.type = VbType::variant;
        result.operand = outputs[0];
        if (declared.return_type == VbType::none ||
            declared.return_type == VbType::variant) {
            return result;
        }
        return from_variant(result, declared.return_type, at);
    }

    // How a record is handed to a routine of a DLL or a file: as one the
    // runtime has, but with neither arrays nor records inside.
    [[nodiscard]] int api_descriptor_of(const int udt, const Position at) {
        for (const auto& field : udts_[static_cast<std::size_t>(udt)].fields) {
            if (field.is_array || field.type == VbType::record) {
                fail(
                    "a record with an array or a record inside cannot be "
                    "handed to a routine of a DLL yet",
                    at);
            }
        }
        return record_descriptor(udt);
    }

    // How the runtime reads and writes a record (`shape_of` there): its type
    // name, its size, the offsets of its handles (as `descriptor_of` has
    // them) and each field with its name, kind and offset. The kinds are
    // 1 Integer, 2 Long, 3 Byte, 4 Boolean, 5 Single, 6 Double, 7 String,
    // 8 Variant, 9 a record (its shape follows), 10 an array in place (its
    // first index, its length, the size and the kind of an element follow)
    // and 11 a dynamic array (its element kind and type code follow).
    // `packed`: the runtime gets the record as its bytes in memory.
    [[nodiscard]] int record_descriptor(const int udt,
                                        const bool packed = false) {
        const auto key = std::make_pair(udt, packed);
        if (const auto found = record_descriptors_.find(key);
            found != record_descriptors_.end()) {
            return found->second;
        }
        std::string blob;
        write_shape(blob, udt, nullptr, packed);
        program_.strings.push_back(std::move(blob));
        const int index = static_cast<int>(program_.strings.size() - 1U);
        record_descriptors_[key] = index;
        return index;
    }

    // The same of a record with this field only.
    [[nodiscard]] int field_descriptor(const int udt, const FieldInfo& field) {
        const auto key = std::make_pair(udt, field.name);
        if (const auto found = field_descriptors_.find(key);
            found != field_descriptors_.end()) {
            return found->second;
        }
        std::string blob;
        write_shape(blob, udt, &field);
        program_.strings.push_back(std::move(blob));
        const int index = static_cast<int>(program_.strings.size() - 1U);
        field_descriptors_[key] = index;
        return index;
    }

    // `only`: the one field to describe, for a routine of a DLL.
    void write_shape(std::string& blob, const int udt,
                     const FieldInfo* only = nullptr,
                     const bool packed = false) const {
        const auto& info = udts_[static_cast<std::size_t>(udt)];
        const auto put = [&blob](const std::int32_t value) {
            blob.append(reinterpret_cast<const char*>(&value), sizeof(value));
        };
        const auto put_text = [&](const std::string& text) {
            put(static_cast<std::int32_t>(text.size()));
            blob += text;
            blob.resize((blob.size() + 3U) / 4U * 4U, '\0');
        };
        const auto kind_of = [](const VbType type) {
            return type == VbType::integer            ? 1
                   : type == VbType::long_integer     ? 2
                   : type == VbType::byte             ? 3
                   : type == VbType::boolean          ? 4
                   : type == VbType::single_precision ? 5
                   : type == VbType::double_precision ? 6
                   : type == VbType::variant          ? 8
                   : type == VbType::record           ? 9
                                                      : 7;
        };
        put_text(packed ? "\1" + info.name : info.name);
        put(static_cast<std::int32_t>(info.size));
        put(static_cast<std::int32_t>(info.string_offsets.size()));
        for (const auto offset : info.string_offsets) {
            put(static_cast<std::int32_t>(offset));
        }
        put(only != nullptr ? 1
                            : static_cast<std::int32_t>(info.fields.size()));
        for (const auto& field : info.fields) {
            if (only != nullptr && field.name != only->name) {
                continue;
            }
            put_text(field.name);
            put(field.dynamic ? 11 : field.is_array ? 10 : kind_of(field.type));
            put(static_cast<std::int32_t>(field.offset));
            if (field.dynamic) {
                put(element_kind(field.type));
                put(buffer_type_code(field.type));
            } else if (field.is_array) {
                put(static_cast<std::int32_t>(field.lower));
                put(static_cast<std::int32_t>(field.count));
                put(static_cast<std::int32_t>(field.element_size));
                put(kind_of(field.type));
            }
            if (field.type == VbType::record) {
                write_shape(blob, field.udt, nullptr,
                            only != nullptr && is_packed(field.udt));
            }
        }
    }

    // `AddressOf Proc` (REQ-0307): the runtime hands out a routine that runs
    // the procedure through its forwarder in the class WfcCallbacks, which
    // compile.cpp adds. Each parameter is described by how it is passed
    // ('v' ByVal, 'r' ByRef) and its type (l, i, b, o, s, d).
    [[nodiscard]] Value lower_address_of(const std::string& name,
                                         const Position at) {
        const auto found = signatures_.find(name);
        if (found == signatures_.end() || current_class_ >= 0) {
            fail("AddressOf " + name + " is not compiled yet", at);
        }
        std::string shape;
        for (const auto& parameter : found->second.parameters) {
            char type = 0;
            switch (parameter.type) {
                case VbType::long_integer:
                    type = 'l';
                    break;
                case VbType::integer:
                    type = 'i';
                    break;
                case VbType::byte:
                    type = 'b';
                    break;
                case VbType::boolean:
                    type = 'o';
                    break;
                case VbType::single_precision:
                    type = 's';
                    break;
                case VbType::double_precision:
                    type = 'd';
                    break;
                default:
                    fail("AddressOf " + name +
                             ": a parameter of this type is not compiled yet",
                         at);
            }
            if (parameter.is_array || parameter.is_optional ||
                parameter.is_param_array ||
                (parameter.by_value && (type == 's' || type == 'd'))) {
                fail("AddressOf " + name +
                         ": a parameter of this kind is not compiled yet",
                     at);
            }
            shape += parameter.by_value ? 'v' : 'r';
            shape += type;
        }
        Value result;
        result.type = VbType::long_integer;
        result.operand = builder_->new_temp();
        builder_->runtime(Service::callback_address,
                          {name_literal(name), name_literal(shape)},
                          result.operand);
        return result;
    }

    // WfcArgCount(), WfcArg(i) and WfcStoreArg i, value: how a thunk reaches
    // the arguments of the call that the shared runtime made. WfcOmitted(i)
    // says one was left out, WfcDefault(i) is what the member gets then.
    [[nodiscard]] Value lower_thunk_intrinsic(
        const std::string& name, const std::vector<ExprPtr>& arguments,
        const Position at) {
        if (name == "wfcargcount") {
            Value result;
            result.type = VbType::long_integer;
            result.operand = builder_->new_temp();
            builder_->runtime(Service::thunk_count, {}, result.operand);
            return result;
        }
        if (arguments.empty() || !arguments[0]) {
            fail("the thunk intrinsic needs an index", at);
        }
        const auto index = to_long(lower_expression(*arguments[0]), at);
        if (name == "wfcarg") {
            Value result;
            result.type = VbType::variant;
            result.operand = new_owned_variant();
            builder_->runtime(Service::thunk_arg, {index.operand},
                              result.operand, true);
            return result;
        }
        if (name == "wfcomitted") {
            const auto handle = new_owned_variant();
            builder_->runtime(Service::thunk_arg, {index.operand}, handle,
                              true);
            Value result;
            result.type = VbType::boolean;
            result.operand = builder_->new_temp();
            builder_->runtime(Service::variant_is_missing, {handle},
                              result.operand);
            return result;
        }
        if (name == "wfcdefault") {
            // "wfcthunk_call_add": the parameter of Add.
            const auto key = current_->name.substr(9);
            const auto split = key.find('_');
            const auto kind = key.substr(0, split);
            const auto& info =
                classes_[static_cast<std::size_t>(current_class_)];
            const auto& table = kind == "get"   ? info.getters
                                : kind == "let" ? info.letters
                                : kind == "set" ? info.setters
                                                : info.methods;
            const auto& target = table.at(key.substr(split + 1U));
            return omitted_value(
                target, static_cast<std::size_t>(arguments[0]->number), at);
        }
        if (arguments.size() < 2U || !arguments[1]) {
            fail("WfcStoreArg needs a value", at);
        }
        const auto value = to_variant(lower_expression(*arguments[1]), at);
        builder_->runtime(Service::thunk_store, {index.operand, value.operand});
        return Value{builder_->new_temp(), VbType::none};
    }

    // A temporary owned by the statement, released by its type.
    [[nodiscard]] Operand new_owned(const VbType type) {
        return type == VbType::string    ? new_owned_string()
               : type == VbType::variant ? new_owned_variant()
                                         : new_owned_object();
    }

    [[nodiscard]] Operand new_owned_object() {
        const auto temp = builder_->new_temp();
        pending_.push_back(Owned{temp, Service::object_release});
        return temp;
    }

    // Whether every object a variable of the class `from` can hold fits one of
    // the class `to` (-1: any). A variable of an interface holds objects of
    // other classes.
    [[nodiscard]] bool always_fits(const int from, const int to) const {
        if (to < 0 || from == to) {
            return true;
        }
        if (from < 0) {
            return false;
        }
        const auto& info = classes_[static_cast<std::size_t>(from)];
        return !info.is_interface &&
               info.implements.contains(
                   classes_[static_cast<std::size_t>(to)].name);
    }

    // An object on its way into a parameter or variable of the class `cls`
    // (-1: any): error 13 when it runs if it is of another class.
    void require_class(const int cls, const Value& value, const Position at) {
        if (value.type != VbType::object) {
            fail("an object is needed here", at);
        }
        if (value.operand.kind == OperandKind::immediate ||  // Nothing
            always_fits(value.cls, cls)) {
            return;
        }
        builder_->runtime(
            Service::object_fits,
            {value.operand,
             ir::literal(classes_[static_cast<std::size_t>(cls)].record)});
    }

    // A member of an interface is called by name on whatever object holds it:
    // the object implements it as Interface_Member, or is of the interface
    // class itself.
    [[nodiscard]] bool by_interface(const Value& base) const {
        // Me is of the class itself: its members are called directly.
        const bool is_me = current_class_ >= 0 &&
                           base.operand.kind == me_.kind &&
                           base.operand.value == me_.value;
        return base.type == VbType::object && base.cls >= 0 && !is_me &&
               classes_[static_cast<std::size_t>(base.cls)].is_interface;
    }

    [[nodiscard]] std::string interface_member(const Value& base,
                                               const std::string& name) const {
        return classes_[static_cast<std::size_t>(base.cls)].name + "_" + name +
               "|" + name;
    }

    // The arguments of a call through an interface: their names are those of
    // the interface, not of the class behind it.
    [[nodiscard]] static std::vector<const Expr*> interface_arguments(
        const Signature* signature, const std::vector<const Expr*>& arguments,
        bool& by_name) {
        if (signature != nullptr) {
            if (auto ordered = in_parameter_order(*signature, arguments)) {
                by_name = false;  // each is in its place now
                return std::move(*ordered);
            }
        }
        return arguments;  // the runtime reports the name
    }

    // The class of a type library, or the form of the project, that a type
    // name stands for, or nothing.
    [[nodiscard]] std::string com_class_of(const std::string& type_name) const {
        const auto own = class_index_.find(type_name);
        const bool is_form =
            own != class_index_.end() &&
            classes_[static_cast<std::size_t>(own->second)].is_form;
        return is_form || options_.library_classes.contains(type_name)
                   ? type_name
                   : std::string{};
    }

    // An object on its way into a variable of such a class: its reference to
    // the interface of that class, or the form (error 13 when it is another).
    [[nodiscard]] Value with_interface(const Value& value,
                                       const std::string& com_class) {
        if (com_class.empty()) {
            return value;
        }
        return emit_library_call(
            "wfcsetas",
            {value, to_variant(string_constant(com_class), Position{})});
    }

    // The operand a ByVal parameter receives.
    [[nodiscard]] Operand pass_value(const Parameter& parameter, const int cls,
                                     const Value& value, const Position at) {
        if (parameter.type == VbType::variant && !parameter.is_array) {
            const char kind = coerce_kind(parameter.type_name);
            if (kind == 'o' && value.type == VbType::variant) {
                // `As Object` takes only objects. The reference is held: it is
                // released when the called procedure fails, too.
                const auto object =
                    take_hold(Service::variant_release, 1U).front();
                builder_->runtime(Service::variant_set,
                                  {value.operand, ir::immediate(424)}, object,
                                  true);
                return with_interface(Value{object, VbType::variant},
                                      com_class_of(parameter.type_name))
                    .operand;
            }
            if (kind != '\0' && kind != 'o') {
                return emit_library_call(kind == 'd'   ? "cdate"
                                         : kind == 'c' ? "ccur"
                                                       : "cdec",
                                         {to_variant(value, at)})
                    .operand;
            }
        }
        if (parameter.type == VbType::variant) {
            return with_interface(to_variant(value, at),
                                  parameter.is_array
                                      ? std::string{}
                                      : com_class_of(parameter.type_name))
                .operand;
        }
        if (parameter.type == VbType::string) {
            const auto text = value.type == VbType::variant
                                  ? from_variant(value, VbType::string, at)
                              : is_numeric(value.type)
                                  ? to_string_value(value, at)
                                  : value;
            if (text.type != VbType::string) {
                fail("a String argument is needed here", at);
            }
            return text.operand;
        }
        if (parameter.type == VbType::object) {
            const auto object = value.type == VbType::variant
                                    ? from_variant(value, VbType::object, at)
                                    : value;
            require_class(cls, object, at);
            return object.operand;
        }
        return convert(value, parameter.type, at).operand;
    }

    // The value an omitted Optional parameter receives.
    [[nodiscard]] Value omitted_value(const Signature& signature,
                                      const std::size_t index,
                                      const Position at) {
        const Parameter& parameter = signature.parameters.at(index);
        if (!parameter.is_optional) {
            fail("Argument not optional", at);
        }
        // `As Object = Nothing` is what it is without a default.
        if (parameter.default_value &&
            (parameter.default_value->kind != ExprKind::name ||
             parameter.default_value->text != "nothing")) {
            // It names constants of the module that declares the procedure,
            // not those of the calling one.
            const int caller = constant_class_;
            auto constants = std::exchange(local_constants_, {});
            see_constants_of(signature.owner);
            const auto value = fold(*parameter.default_value);
            constant_class_ = caller;
            local_constants_ = std::move(constants);
            return constant_value(value, at);
        }
        switch (parameter.type) {
            case VbType::variant: {
                if (const char kind = coerce_kind(parameter.type_name);
                    kind != '\0') {
                    // Nothing for an Object, the zero of a Date or Currency.
                    Value start;
                    start.type = VbType::variant;
                    // The runtime keeps the zeros: they are not released.
                    start.operand = kind == 'o' ? new_owned_variant()
                                                : builder_->new_temp();
                    if (kind == 'o') {
                        builder_->runtime(Service::variant_nothing, {},
                                          start.operand, true);
                    } else {
                        builder_->runtime(Service::variant_zero,
                                          {ir::immediate(zero_kind(kind))},
                                          start.operand, true);
                    }
                    return start;
                }
                Value missing;
                missing.type = VbType::variant;
                missing.operand = new_owned_variant();
                builder_->runtime(Service::variant_missing, {}, missing.operand,
                                  true);
                return missing;
            }
            case VbType::string:
                return string_constant("");
            case VbType::single_precision:
            case VbType::double_precision:
                return float_constant(0.0, parameter.type);
            case VbType::object:
                return Value{ir::immediate(0), VbType::object, -1};
            default:
                return Value{ir::immediate(0), parameter.type};
        }
    }

    // Calls a procedure: `me` is the object of a method, `trailing` an
    // already evaluated last argument (the value of a Property Let or Set).
    // Arguments given by name (`times := 3`) are put in the order of the
    // parameters; a name that no parameter has is a run-time error (448).
    [[nodiscard]] Value emit_call(const Signature& signature,
                                  const std::string& name,
                                  const std::vector<const Expr*>& arguments,
                                  const std::optional<Operand>& me,
                                  const Value* trailing, const Position at) {
        bool named = false;
        for (const auto* argument : arguments) {
            named =
                named || (argument != nullptr && !argument->arg_name.empty());
        }
        if (!named) {
            return emit_call_ordered(signature, name, arguments, me, trailing,
                                     at);
        }
        const auto ordered = in_parameter_order(signature, arguments);
        if (!ordered.has_value()) {
            builder_->runtime(
                Service::error_raise,
                {ir::immediate(448), ir::immediate(0), ir::immediate(0)});
            return Value{builder_->new_temp(), signature.return_type,
                         signature.return_cls};
        }
        return emit_call_ordered(signature, name, *ordered, me, trailing, at);
    }

    // The arguments in the order of the parameters, null for one that is left
    // out; nothing when one has a name that no parameter has.
    [[nodiscard]] static std::optional<std::vector<const Expr*>>
    in_parameter_order(const Signature& signature,
                       const std::vector<const Expr*>& arguments) {
        std::vector<const Expr*> ordered;
        for (const auto* argument : arguments) {
            if (argument == nullptr || argument->arg_name.empty()) {
                ordered.push_back(argument);
                continue;
            }
            std::size_t index = signature.parameters.size();
            for (std::size_t i = 0; i < signature.parameters.size(); ++i) {
                if (signature.parameters[i].name == argument->arg_name) {
                    index = i;
                }
            }
            if (index == signature.parameters.size() ||
                signature.parameters[index].is_param_array) {
                return std::nullopt;
            }
            if (ordered.size() <= index) {
                ordered.resize(index + 1U, nullptr);
            }
            ordered[index] = argument;
        }
        return ordered;
    }

    [[nodiscard]] Value emit_call_ordered(
        const Signature& signature, const std::string& name,
        const std::vector<const Expr*>& arguments,
        const std::optional<Operand>& me, const Value* trailing,
        const Position at) {
        if (trailing != nullptr &&
            arguments.size() + 1U < signature.parameters.size() &&
            signature.parameters[arguments.size()].is_optional) {
            // The value of a Property Let or Set is the last argument,
            // whatever was left out before it.
            auto padded = arguments;
            padded.resize(signature.parameters.size() - 1U, nullptr);
            return emit_call_ordered(signature, name, padded, me, trailing, at);
        }
        const std::size_t backs_before = array_backs_.size();
        const std::size_t interfaces_before = interface_backs_.size();
        const std::size_t objects_before = object_backs_.size();
        const std::size_t values_before = value_backs_.size();
        const std::size_t outer_backs =
            std::exchange(first_back_of_call_, values_before);
        const std::size_t given =
            arguments.size() + (trailing != nullptr ? 1U : 0U);
        const bool has_rest = !signature.parameters.empty() &&
                              signature.parameters.back().is_param_array;
        // Omitted trailing arguments must be Optional.
        std::size_t required = signature.parameters.size();
        while (required > 0 &&
               signature.parameters[required - 1U].is_optional) {
            --required;
        }
        if ((given > signature.parameters.size() && !has_rest) ||
            given < required) {
            fail("'" + name + "' takes " +
                     std::to_string(signature.parameters.size()) +
                     " argument(s), not " + std::to_string(given),
                 at);
        }
        std::vector<Operand> passed;
        std::uint32_t double_args = 0;
        std::optional<std::pair<Operand, Operand>> thunk_rest;
        const std::size_t shift = me.has_value() ? 1U : 0U;
        if (me.has_value()) {
            passed.push_back(
                held_receiver(Value{*me, VbType::object}, arguments).operand);
        }
        for (std::size_t i = 0; i < signature.parameters.size(); ++i) {
            const auto& parameter = signature.parameters[i];
            const bool is_trailing = i >= arguments.size();
            if (parameter.is_param_array) {
                std::vector<const Expr*> rest;
                for (std::size_t k = i; k < arguments.size(); ++k) {
                    rest.push_back(arguments[k]);
                }
                if (rest.size() == 1U && rest[0] != nullptr &&
                    rest[0]->kind == ExprKind::call &&
                    rest[0]->text == "wfcrest") {
                    // A thunk: the rest of the arguments of the caller.
                    const auto index =
                        to_long(lower_expression(*rest[0]->operands[0]), at);
                    const auto made = builder_->new_temp();
                    builder_->runtime(Service::thunk_rest, {index.operand},
                                      made, true);
                    pending_.push_back(Owned{made, Service::array_release});
                    passed.push_back(address_of(made));
                    const auto first = builder_->new_temp();
                    builder_->emit(Opcode::sub, first, ir::immediate(-1),
                                   index.operand);
                    thunk_rest = {first, made};
                    continue;
                }
                passed.push_back(rest_array(rest, at));
                continue;
            }
            if (i >= given || (!is_trailing && arguments[i] == nullptr)) {
                // An omitted Optional argument takes its default.
                if (parameter.by_value && is_float(parameter.type)) {
                    double_args |= 1U << (i + shift);
                }
                const auto value = omitted_value(signature, i, at);
                passed.push_back(
                    parameter.by_value
                        ? pass_value(parameter, signature.parameter_cls[i],
                                     value, at)
                        : reference_to_value(value, parameter.type, -1, at));
                continue;
            }
            if (parameter.is_array) {
                if (is_trailing) {
                    passed.push_back(array_of_value(
                        *trailing, parameter, signature.parameter_cls[i], at));
                    continue;
                }
                passed.push_back(array_argument(*arguments[i], parameter.type,
                                                signature.parameter_cls[i]));
                continue;
            }
            if (parameter.by_value && is_float(parameter.type)) {
                double_args |= 1U << (i + shift);
            }
            if (parameter.by_value) {
                const auto value =
                    is_trailing ? *trailing : lower_expression(*arguments[i]);
                const Value given_value{
                    pass_value(parameter, signature.parameter_cls[i], value,
                               is_trailing ? at : arguments[i]->at),
                    parameter.type};
                passed.push_back(are_inert(arguments, i + 1U)
                                     ? given_value.operand
                                     : held(given_value).operand);
                continue;
            }
            if (const auto com_class = parameter.type == VbType::variant
                                           ? com_class_of(parameter.type_name)
                                           : std::string{};
                !com_class.empty()) {
                passed.push_back(
                    interface_reference(is_trailing ? nullptr : arguments[i],
                                        trailing, com_class, at));
                continue;
            }
            passed.push_back(
                is_trailing
                    ? reference_to_value(*trailing, parameter.type,
                                         signature.parameter_cls[i], at)
                    : by_reference(*arguments[i], parameter.type,
                                   signature.parameter_cls[i],
                                   parameter.type == VbType::variant &&
                                       parameter.type_name == "object"));
        }
        Value result;
        result.type = signature.return_type;
        result.cls = signature.return_cls;
        first_back_of_call_ = outer_backs;
        lend_arrays(values_before);
        builder_->defer_checks(value_backs_.size() > values_before);
        if (signature.return_type == VbType::record) {
            // The result goes into a record of the statement.
            const auto record = new_record(signature.return_cls);
            reset_record(record);
            pending_records_.push_back(record);
            result.operand = struct_pointer(record);
            passed.push_back(result.operand);
            builder_->call({}, signature.index, std::move(passed), false,
                           double_args);
        } else {
            const bool wide = is_handle(signature.return_type);
            result.operand =
                wide ? new_owned(signature.return_type) : builder_->new_temp();
            builder_->call(result.operand, signature.index, std::move(passed),
                           wide, double_args, is_float(signature.return_type));
        }
        if (value_backs_.size() > values_before) {
            // What a procedure that failed did to its arguments stays too.
            for (std::size_t k = values_before; k < value_backs_.size(); ++k) {
                if (!value_backs_[k].after_success) {
                    take_value_back(value_backs_[k], at);
                }
            }
            builder_->defer_checks(false);
            builder_->check_error();
        }
        if (thunk_rest.has_value()) {
            // The elements of a ParamArray go back to the caller.
            builder_->runtime(Service::thunk_store,
                              {thunk_rest->first, thunk_rest->second});
        }
        for (std::size_t k = backs_before; k < array_backs_.size(); ++k) {
            Variable array = array_backs_[k].elements;
            array.operand = array_backs_[k].slot;
            if (array.type != VbType::record) {
                array.type = VbType::variant;
            }
            builder_->runtime(Service::variant_assign,
                              {address_of(array_backs_[k].variable.operand),
                               array_value(array).operand});
        }
        array_backs_.resize(backs_before);
        for (std::size_t k = interfaces_before; k < interface_backs_.size();
             ++k) {
            const auto back = interface_backs_[k];
            Value left;
            left.type = VbType::variant;
            left.operand = builder_->new_temp();
            builder_->move_wide(left.operand, back.slot);
            left = with_interface(left, back.variable.com_class);
            builder_->runtime(
                Service::variant_assign,
                {address_of(back.variable.operand), left.operand});
        }
        interface_backs_.resize(interfaces_before);
        for (std::size_t k = objects_before; k < object_backs_.size(); ++k) {
            const auto back = object_backs_[k];
            const Value left{builder_->new_temp(), back.type, back.cls};
            builder_->move_wide(left.operand, back.slot);
            take_object_back(back.variable, left, at);
        }
        object_backs_.resize(objects_before);
        const std::vector<ValueBack> values(
            value_backs_.begin() + static_cast<std::ptrdiff_t>(values_before),
            value_backs_.end());
        value_backs_.resize(values_before);
        for (const auto& back : values) {
            if (back.after_success) {
                take_value_back(back, at);
            }
        }
        return result;
    }

    // Just before the call, when nothing else can fail or change them, the
    // arrays given to Variant parameters get the Variants that stand for them.
    void lend_arrays(const std::size_t first) {
        int lent = 0;
        for (std::size_t k = first; k < value_backs_.size(); ++k) {
            const auto& back = value_backs_[k];
            if (!back.whole_array) {
                continue;
            }
            const auto& array = back.variable;
            const auto type = array_result_of(
                array.type, array.coerce,
                array.com_class.empty() && array.object_cls < 0);
            builder_->runtime(Service::array_lend,
                              {back.place, address_of(array.operand),
                               ir::immediate(ir::lent_array_code(
                                   type, element_kind(array.type))),
                               ir::immediate(lent)});
            ++lent;
        }
    }

    // The array that the argument names, when it can be lent to a Variant
    // parameter (records cannot, as in VB6).
    [[nodiscard]] std::optional<Variable> array_given(const Expr& argument) {
        if (argument.parenthesized || !names_array(argument)) {
            return std::nullopt;
        }
        hold_field_owner_ = true;
        const auto array = lower_place(argument);
        hold_field_owner_ = false;
        return array.type == VbType::record ? std::nullopt
                                            : std::optional<Variable>(array);
    }

    // The ByRef argument of a Variant parameter from a whole array.
    [[nodiscard]] Operand array_reference(const Variable& array,
                                          const Expr& argument) {
        for (std::size_t k = first_back_of_call_; k < value_backs_.size();
             ++k) {
            // The same array twice in one call: both are the same Variant.
            const auto& other = value_backs_[k];
            if (other.whole_array && other.element < 0 &&
                ((other.variable.operand.kind == array.operand.kind &&
                  array.operand.kind != OperandKind::indirect &&
                  other.variable.operand.value == array.operand.value) ||
                 (is_plain_member(argument) &&
                  same_text(*other.source, argument) &&
                  is_inert_field(*argument.operands[0])))) {
                return other.place;
            }
        }
        ValueBack back;
        back.slot = builder_->new_temp();
        back.variable = array;
        back.whole_array = true;
        back.source = &argument;
        builder_->move_wide(back.slot, ir::immediate(0));
        pending_.push_back(Owned{back.slot, Service::variant_release});
        back.place = address_of(back.slot);
        value_backs_.push_back(back);
        return back.place;
    }

    void take_value_back(const ValueBack& back, const Position at) {
        const auto& variable = back.variable;
        Value after{builder_->new_temp(),
                    back.is_string ? VbType::string : VbType::variant};
        if (back.element < 0) {
            builder_->move_wide(after.operand, back.slot);
        } else {
            after.operand = new_owned_variant();
            builder_->runtime(Service::rest_item,
                              {back.slot, ir::immediate(back.element)},
                              after.operand, true);
        }
        if (back.whole_array) {
            builder_->runtime(Service::array_return,
                              {back.place, after.operand});
            return;
        }
        if (back.is_string ||
            (variable.type == VbType::variant && variable.coerce == '\0')) {
            store_value(variable, after, at);
            return;
        }
        if (!is_object_variable(variable)) {
            builder_->runtime(
                Service::variant_store,
                {address_of(variable.operand),
                 ir::immediate(store_kind(variable) | (variable.fixed << 8)),
                 after.operand});
            return;
        }
        Value taken{new_owned_variant(), VbType::variant};
        builder_->runtime(Service::variant_take_back,
                          {back.before, after.operand}, taken.operand, true);
        take_object_back(variable, taken, at);
    }

    [[nodiscard]] static bool is_object_variable(const Variable& variable) {
        return variable.type == VbType::object || variable.coerce == 'o';
    }

    // The object that a procedure left in a ByRef argument goes back to the
    // variable.
    void take_object_back(const Variable& variable, Value left,
                          const Position at) {
        if (variable.type != VbType::object) {
            assign_object(variable, left, at);
            return;
        }
        if (left.type == VbType::variant) {
            left = from_variant(left, VbType::object, at);
        }
        // A variable the procedure left alone stays as it is. (What the
        // branch skips must not make temporaries of the statement.)
        const auto now = builder_->new_temp();
        builder_->move_wide(now, variable.operand);
        const auto same = builder_->new_temp();
        builder_->runtime(Service::object_is, {left.operand, now}, same);
        const int done = builder_->new_label();
        builder_->branch(Opcode::branch_nonzero, same, done);
        assign_object(variable, left, at);
        builder_->place(done);
    }

    // The ByRef argument of a parameter of a class of a type library. A
    // variable of another class goes there as a copy with that interface, and
    // what the procedure leaves in it goes back through its own.
    [[nodiscard]] Operand interface_reference(const Expr* const argument,
                                              const Value* const trailing,
                                              const std::string& com_class,
                                              const Position at) {
        if (argument == nullptr) {
            return reference_to_value(
                with_interface(to_variant(*trailing, at), com_class),
                VbType::variant, -1, at);
        }
        std::optional<Variable> place;
        const bool is_place = !argument->parenthesized &&
                              place_type_of(*argument) == VbType::variant &&
                              holds_object(*argument);
        if (is_place) {
            hold_field_owner_ = true;
            place = lower_place(*argument);
            hold_field_owner_ = false;
            if (place->auto_new && !place->is_array) {
                ensure_object(*place);  // `As New`: made when referenced
            }
            if (place->com_class == com_class) {
                return address_of(place->operand);
            }
        }
        Value value;
        if (place.has_value()) {
            value.type = VbType::variant;
            value.operand = builder_->new_temp();
            builder_->move_wide(value.operand, place->operand);
        } else {
            value = to_variant(lower_expression(*argument), argument->at);
        }
        const auto temp = builder_->new_temp();
        const auto held = with_interface(value, com_class);
        builder_->move_wide(temp, ir::immediate(0));
        builder_->runtime(Service::variant_assign,
                          {address_of(temp), held.operand});
        pending_.push_back(Owned{temp, Service::variant_release});
        if (place.has_value()) {
            interface_backs_.push_back(ArrayBack{temp, *place});
        }
        return address_of(temp);
    }

    // The value of an omitted argument.
    [[nodiscard]] Value missing_argument() {
        Value missing;
        missing.type = VbType::variant;
        missing.operand = new_owned_variant();
        builder_->runtime(Service::variant_missing, {}, missing.operand, true);
        return missing;
    }

    // The arguments that a ParamArray takes: an array of Variants made for the
    // call; the result is the address of the variable that holds it.
    [[nodiscard]] Operand rest_array(const std::vector<const Expr*>& rest,
                                     const Position at) {
        const auto slot = builder_->new_temp();
        builder_->move_wide(slot, ir::immediate(0));
        pending_.push_back(Owned{slot, Service::array_release});
        // The bounds are read upwards in memory: the lower bound has the
        // higher slot number, which lies lower.
        const auto upper = builder_->new_temp();
        const auto lower = builder_->new_temp();
        builder_->emit(Opcode::move, lower, ir::immediate(0));
        builder_->emit(
            Opcode::move, upper,
            ir::immediate(static_cast<std::int64_t>(rest.size()) - 1));
        const auto block = builder_->new_temp();
        builder_->emit(Opcode::address, block, lower);
        builder_->runtime(
            Service::array_redim,
            {address_of(slot), ir::immediate(4 | 0x200), ir::immediate(1),
             block, ir::immediate(0), ir::immediate(0), ir::immediate(0)});
        for (std::size_t k = 0; k < rest.size(); ++k) {
            if (const auto array =
                    rest[k] != nullptr ? array_given(*rest[k]) : std::nullopt) {
                ValueBack back;
                back.slot = slot;
                back.element = static_cast<int>(k);
                back.variable = *array;
                back.whole_array = true;
                back.place = builder_->new_temp();
                builder_->runtime(
                    Service::array_element1,
                    {slot, ir::immediate(static_cast<std::int64_t>(k))},
                    back.place, true);
                value_backs_.push_back(back);
                continue;
            }
            const auto place =
                rest[k] != nullptr ? variable_given(*rest[k]) : std::nullopt;
            const auto value =
                rest[k] == nullptr
                    ? missing_argument()
                    : to_variant(place.has_value() ? value_in(*place)
                                                   : lower_expression(*rest[k]),
                                 at);
            if (place.has_value()) {
                ValueBack back;
                back.slot = slot;
                back.element = static_cast<int>(k);
                back.before = held(value).operand;
                back.variable = *place;
                back.after_success = is_object_variable(*place);
                value_backs_.push_back(back);
            }
            const auto element = builder_->new_temp();
            builder_->runtime(
                Service::array_element1,
                {slot, ir::immediate(static_cast<std::int64_t>(k))}, element,
                true);
            builder_->runtime(Service::variant_assign,
                              {element, value.operand});
        }
        return address_of(slot);
    }

    // Whether the argument is a member of an object, or a field of a record
    // that is one: a property to the code that names it.
    [[nodiscard]] bool is_member_of_object(const Expr& argument) {
        if (argument.kind != ExprKind::member &&
            argument.kind != ExprKind::member_call) {
            return false;
        }
        const auto& owner = *argument.operands[0];
        return !is_record_place(owner) || called_record(owner) >= 0 ||
               is_member_of_object(owner);
    }

    // Whether the argument is a variable, an element or a field of a record
    // that holds one object or Variant.
    [[nodiscard]] bool holds_object(const Expr& argument) {
        const auto type = place_type_of(argument);
        return (type == VbType::object || type == VbType::variant) &&
               !names_array(argument) &&
               (argument.kind != ExprKind::name ||
                (!names_procedure(argument.text) &&
                 !find_array(argument.text).has_value()));
    }

    // How `variant_store` converts a value for the place.
    [[nodiscard]] static int store_kind(const Variable& place) {
        switch (place.type) {
            case VbType::integer:
                return 1;
            case VbType::byte:
                return 3;
            case VbType::boolean:
                return 4;
            case VbType::single_precision:
                return 5;
            case VbType::double_precision:
                return 6;
            case VbType::string:
                return 7;
            case VbType::variant:
                return place.coerce == 'd'   ? 100
                       : place.coerce == 'c' ? 101
                                             : 102;
            default:
                return 2;
        }
    }

    // Whether naming the field of a record again runs no code.
    [[nodiscard]] bool is_inert_field(const Expr& place) {
        const auto inert_from = [&](const std::size_t first) {
            return std::all_of(
                place.operands.begin() + static_cast<std::ptrdiff_t>(first),
                place.operands.end(),
                [&](const ExprPtr& index) { return is_inert(index.get()); });
        };
        switch (place.kind) {
            case ExprKind::name:
            case ExprKind::with_target:
                return true;
            case ExprKind::call:
                return inert_from(0);
            case ExprKind::member:
            case ExprKind::member_call:
                return is_inert_field(*place.operands[0]) && inert_from(1);
            default:
                return false;
        }
    }

    // Whether the argument is a variable, an element or a field of a record
    // that holds one number, string, date or the like.
    [[nodiscard]] bool is_typed_place(const Expr& argument) {
        if (argument.parenthesized || names_array(argument) ||
            is_member_of_object(argument)) {
            return false;
        }
        if (argument.kind == ExprKind::name
                ? names_procedure(argument.text) ||
                      find_array(argument.text).has_value()
                : argument.kind == ExprKind::call &&
                      argument.operands.empty()) {
            return false;
        }
        const auto type = place_type_of(argument);
        return type == VbType::variant ||
               (type != VbType::none && type != VbType::record &&
                type != VbType::object);
    }

    // Whether the argument is an element of an array or a field of a record
    // that is a record itself.
    [[nodiscard]] bool is_record_in_place(const Expr& argument) {
        return !argument.parenthesized && !names_array(argument) &&
               called_record(argument) < 0 && !is_member_of_object(argument) &&
               place_type_of(argument) == VbType::record;
    }

    // The address argument of a ByRef parameter.
    // `as_object`: a Variant parameter declared `As Object`.
    [[nodiscard]] Operand by_reference(const Expr& argument, const VbType type,
                                       const int cls,
                                       const bool as_object = false) {
        if (type == VbType::record && called_record(argument) < 0 &&
            is_member_of_object(argument)) {
            return reference_to_value(lower_expression(argument), type, cls,
                                      argument.at);
        }
        if (type == VbType::record) {
            // The address is inside the object of a field: the object stays.
            hold_field_owner_ = called_record(argument) < 0;
            const auto place = record_source(argument, cls);
            hold_field_owner_ = false;
            if (place.type != type || place.is_array || place.udt != cls) {
                fail("ByRef argument type mismatch", argument.at);
            }
            return struct_pointer(place);
        }
        if (type == VbType::variant && !as_object) {
            if (const auto array = array_given(argument)) {
                return array_reference(*array, argument);
            }
            if (const auto place = variable_given(argument);
                place.has_value()) {
                return place->type == VbType::variant && place->coerce == '\0'
                           ? address_of(place->operand)
                           : value_reference(*place, argument.at);
            }
        }
        if (type == VbType::string && is_fixed_string(argument)) {
            // So does a String of fixed length, cut or filled to it.
            if (const auto place = variable_given(argument);
                place.has_value()) {
                ValueBack back;
                back.slot = builder_->new_temp();
                back.variable = *place;
                back.is_string = true;
                const auto address = reference_to_value(
                    value_in(*place), type, -1, argument.at, &back.slot);
                value_backs_.push_back(back);
                return address;
            }
        }
        const bool is_element =
            argument.kind == ExprKind::call && find_array(argument.text);
        // Anything but a Variant place goes to a Variant parameter through a
        // temporary; so does a whole array (a ParamArray too), which the
        // Variant then holds.
        const bool through_temporary =
            type == VbType::variant &&
            (place_type_of(argument) != type ||
             (argument.kind == ExprKind::name &&
              find_array(argument.text).has_value()));
        int argument_cls = -1;
        const bool record_member =
            argument.kind == ExprKind::member_call &&
            !object_class_of(*argument.operands[0], argument_cls) &&
            place_type_of(argument) != VbType::none;  // not a late-bound call
        // `object.Name` gives a value, a public field of a class or a form
        // too (measured, `Me.Name` as well): what the procedure leaves does
        // not come back.
        const bool member_is_value = is_member_of_object(argument);
        if (as_object && !argument.parenthesized && holds_object(argument)) {
            // A variable of a class given to an `As Object` parameter.
            hold_field_owner_ = true;
            const auto place = lower_place(argument);
            hold_field_owner_ = false;
            if (place.auto_new && !place.is_array) {
                ensure_object(place);  // `As New`: made when referenced
            }
            return place.type == VbType::object || place.object_cls >= 0 ||
                           (!place.com_class.empty() &&
                            place.event_prefix.empty())
                       ? object_reference(place, type, cls, argument.at)
                       : address_of(place.operand);
        }
        if (!argument.parenthesized && !through_temporary && !member_is_value &&
            (argument.kind == ExprKind::member || record_member ||
             is_element)) {
            // The address is inside the object of a field: the object stays.
            hold_field_owner_ = true;
            const auto place = lower_place(argument);
            hold_field_owner_ = false;
            if (place.auto_new && !place.is_array) {
                ensure_object(place);  // `As New`: made when referenced
            }
            if (type == VbType::object &&
                (place.type == VbType::variant ||
                 (place.type == type && place.udt != cls))) {
                return object_reference(place, type, cls, argument.at);
            }
            if (place.type != type) {
                fail("ByRef argument type mismatch", argument.at);
            }
            return address_of(place.operand);
        }
        if (!argument.parenthesized && !through_temporary &&
            argument.kind == ExprKind::name &&
            !names_procedure(argument.text) && has_variable(argument.text)) {
            const auto variable = find_variable(argument.text, argument.at);
            if (type == VbType::object && variable.type == VbType::variant &&
                !variable.is_array && variable.coerce == 'o') {
                // `As Object`, or a class of the runtime.
                return object_reference(variable, type, cls, argument.at);
            }
            if (variable.type != type) {
                fail("ByRef argument type mismatch for '" + argument.text + "'",
                     argument.at);
            }
            if (type == VbType::object && variable.udt != cls) {
                return object_reference(variable, type, cls, argument.at);
            }
            if (variable.auto_new) {
                ensure_object(variable);  // `As New`: made when referenced
            }
            return address_of(variable.operand);
        }
        // An expression is passed by reference through a temporary.
        return reference_to_value(lower_expression(argument), type, cls,
                                  argument.at);
    }

    // Whether the argument is a variable, an element or a field declared as
    // `String * n`.
    [[nodiscard]] bool is_fixed_string(const Expr& argument) {
        if (argument.kind == ExprKind::name) {
            return has_variable(argument.text) &&
                   find_variable(argument.text, argument.at).fixed > 0;
        }
        if (argument.kind == ExprKind::call) {
            const auto array = find_array(argument.text);
            return array.has_value() && array->fixed > 0;
        }
        int udt = -1;
        int cls = -1;
        if (argument.kind != ExprKind::member ||
            object_class_of(*argument.operands[0], cls) ||
            !base_udt_of(*argument.operands[0], udt) || udt < 0) {
            return false;
        }
        const auto& fields = udts_[static_cast<std::size_t>(udt)].fields;
        return std::any_of(fields.begin(), fields.end(), [&](const auto& one) {
            return one.name == argument.text && !one.is_array && one.fixed > 0;
        });
    }

    // The variable, the element of an array or the field of a record that the
    // argument is: what a procedure can give another value.
    [[nodiscard]] std::optional<Variable> variable_given(const Expr& argument) {
        if (argument.parenthesized || is_member_of_object(argument) ||
            called_record(argument) >= 0) {
            return std::nullopt;
        }
        switch (argument.kind) {
            case ExprKind::name: {
                if (names_procedure(argument.text) ||
                    !has_variable(argument.text)) {
                    return std::nullopt;
                }
                break;
            }
            case ExprKind::call:
                if (!find_array(argument.text).has_value()) {
                    return std::nullopt;
                }
                break;
            case ExprKind::member:
            case ExprKind::member_call: {
                int cls = -1;
                if (object_class_of(*argument.operands[0], cls)) {
                    return std::nullopt;
                }
                break;
            }
            default:
                return std::nullopt;
        }
        const auto type = place_type_of(argument);
        if (type == VbType::none || type == VbType::record ||
            names_array(argument)) {
            return std::nullopt;
        }
        hold_field_owner_ = true;
        const auto place = lower_place(argument);
        hold_field_owner_ = false;
        return place.is_array ? std::nullopt : std::optional<Variable>(place);
    }

    // The value in a place.
    [[nodiscard]] Value value_in(const Variable& place) {
        if (place.auto_new && !place.is_array) {
            ensure_object(place);  // `As New`: made when referenced
        }
        return Value{is_handle(place.type) ? read_handle(place) : place.operand,
                     place.type, place.type == VbType::object ? place.udt : -1};
    }

    // The ByRef argument of a Variant parameter from a variable of a fixed
    // type: a Variant with its value, which goes back after the call.
    [[nodiscard]] Operand value_reference(const Variable& place,
                                          const Position at) {
        ValueBack back;
        back.slot = builder_->new_temp();
        back.variable = place;
        const auto address = reference_to_value(
            value_in(place), VbType::variant, -1, at, &back.slot);
        if (is_object_variable(place)) {
            // Held: the procedure may give the copy another value.
            Value before{builder_->new_temp(), VbType::variant};
            builder_->move_wide(before.operand, back.slot);
            back.before = held(before).operand;
            back.after_success = true;
        }
        value_backs_.push_back(back);
        return address;
    }

    // The ByRef argument of an object parameter (of the class `cls`, or a
    // Variant for `As Object`) from a variable declared with another class or
    // held in a Variant: a copy, which goes back after the call.
    [[nodiscard]] Operand object_reference(const Variable& place,
                                           const VbType type, const int cls,
                                           const Position at) {
        if (place.auto_new && !place.is_array) {
            ensure_object(place);  // `As New`: made when referenced
        }
        const auto held = builder_->new_temp();
        builder_->move_wide(held, place.operand);
        const auto temp = builder_->new_temp();
        const auto address = reference_to_value(
            Value{held, place.type,
                  place.type == VbType::object ? place.udt : -1},
            type, cls, at, &temp);
        object_backs_.push_back(ObjectBack{temp, type, cls, place});
        return address;
    }

    // The address of a temporary that holds `value`, for a ByRef parameter.
    [[nodiscard]] Operand reference_to_value(const Value& value,
                                             const VbType type, const int cls,
                                             const Position at,
                                             const Operand* slot = nullptr) {
        if (type == VbType::record) {
            const auto place = record_place(value, cls, at);
            if (place.udt != cls) {
                fail("ByRef argument type mismatch", at);
            }
            if (in_thunk_) {
                return struct_pointer(place);  // it comes back to the caller
            }
            const auto copy = new_record(cls);
            reset_record(copy);
            pending_records_.push_back(copy);
            copy_record(copy, place, at);
            return struct_pointer(copy);
        }
        const auto temp = slot != nullptr ? *slot : builder_->new_temp();
        if (type == VbType::object) {
            const auto object = value.type == VbType::variant
                                    ? from_variant(value, VbType::object, at)
                                    : value;
            require_class(cls, object, at);
            builder_->move_wide(temp, ir::immediate(0));
            builder_->runtime(Service::object_assign,
                              {address_of(temp), object.operand});
            pending_.push_back(Owned{temp, Service::object_release});
        } else if (type == VbType::string) {
            const auto text = to_string_value(value, at);
            // The temporary holds its own reference until the call ends.
            builder_->move_wide(temp, ir::immediate(0));
            builder_->runtime(Service::string_assign,
                              {address_of(temp), text.operand});
            pending_.push_back(Owned{temp, Service::string_release});
        } else if (type == VbType::variant) {
            const auto boxed = to_variant(value, at);
            builder_->move_wide(temp, ir::immediate(0));
            builder_->runtime(Service::variant_assign,
                              {address_of(temp), boxed.operand});
            pending_.push_back(Owned{temp, Service::variant_release});
        } else if (is_float(type)) {
            builder_->move_wide(temp, convert(value, type, at).operand);
        } else {
            builder_->emit(Opcode::move, temp,
                           convert(value, type, at).operand);
        }
        return address_of(temp);
    }

    void lower_call_statement(const Stmt& statement) {
        if (statement.text.rfind("err.", 0) == 0) {
            lower_err_statement(statement);
            return;
        }
        if (statement.text == "randomize" &&
            !signatures_.contains("randomize")) {
            lower_randomize(statement);
            return;
        }
        if ((statement.text == "sleep" || statement.text == "sound" ||
             statement.text == "play" || statement.text == "write") &&
            module_procedure(statement.text) == nullptr &&
            !names_external(statement.text)) {
            // The PDS statements (ADR-0011) run in the shared runtime, unless
            // the program has a procedure of that name (`Declare Sub Sleep`).
            std::vector<EngineArgument> list;
            std::string text = statement.text;
            text[0] = static_cast<char>(text[0] - 'a' + 'A');
            for (std::size_t i = 0; i < statement.items.size(); ++i) {
                if (!statement.items[i]) {
                    fail("an argument is missing", statement.at);
                }
                text += (i == 0 ? " " : ", ") + std::string("wfcarg") +
                        std::to_string(i);
                list.push_back(EngineArgument{statement.items[i].get(), 'i'});
            }
            static_cast<void>(emit_engine_statement(text, list, statement.at));
            return;
        }
        static_cast<void>(
            lower_call(statement.text, statement.items, statement.at, false));
    }

    void lower_randomize(const Stmt& statement) {
        if (statement.items.size() > 1U) {
            fail("Randomize takes one argument", statement.at);
        }
        Operand seed = double_immediate(0.0);
        std::int64_t has_seed = 0;
        std::int64_t is_timer = 0;
        if (!statement.items.empty() && statement.items[0]) {
            const Expr& argument = *statement.items[0];
            const auto value = lower_expression(argument);
            seed = to_double(value.type == VbType::boolean
                                 ? convert(value, VbType::integer, statement.at)
                                 : value)
                       .operand;
            has_seed = 1;
            is_timer =
                argument.kind == ExprKind::name && argument.text == "timer";
        }
        builder_->runtime(
            Service::randomize,
            {ir::immediate(has_seed), seed, ir::immediate(is_timer)}, {}, false,
            2U);
    }

    // For Each over an object that lists its items (a Collection).
    void lower_for_each_object(const Stmt& statement, const int cls) {
        const auto& info = classes_[static_cast<std::size_t>(cls)];
        const auto lister = info.methods.find("wfcitems");
        const auto enumerator = info.methods.find("newenum");
        if (lister == info.methods.end() && (enumerator == info.methods.end() ||
                                             !enumerator->second.is_function)) {
            fail("For Each needs a collection here", statement.at);
        }
        const auto header = begin_header();
        const auto base = lower_expression(*statement.expr);
        const auto unset = builder_->new_temp();
        builder_->runtime(Service::object_is_null, {base.operand}, unset);
        const int good = builder_->new_label();
        builder_->branch(Opcode::branch_zero, unset, good);
        raise_number(424);
        builder_->place(good);
        if (lister == info.methods.end()) {
            // A class with a NewEnum (VB_UserMemId = -4) lists its items
            // through the enumerator it returns.
            const auto listed = emit_call(enumerator->second, "newenum", {},
                                          base.operand, nullptr, statement.at);
            for_each_value(statement, header, listed);
            return;
        }
        const auto boxed = to_variant(base, statement.at);
        const auto items = emit_call(lister->second, "wfcitems", {},
                                     base.operand, nullptr, statement.at);
        for_each_items(statement, header, boxed, items);
    }

    // For Each over what a Variant holds: the runtime lists the items.
    void for_each_value(const Stmt& statement, const LoopHeader& header,
                        const Value& value) {
        const auto boxed = to_variant(value, statement.at);
        Value items;
        items.type = VbType::variant;
        items.operand = new_owned_variant();
        builder_->runtime(Service::variant_items, {boxed.operand},
                          items.operand, true);
        for_each_items(statement, header, boxed, items);
    }

    // The loop over a Variant array of items, which `source` listed.
    void for_each_items(const Stmt& statement, const LoopHeader& header,
                        const Value& source, const Value& items) {
        const auto control = find_variable(statement.text, statement.at);
        if (control.is_array || control.type == VbType::record) {
            fail("this For Each variable is not compiled yet", statement.at);
        }
        // The loop keeps the object and the list of its items alive.
        const auto owner = reserve_owned_variant_slot();
        builder_->runtime(Service::variant_assign,
                          {address_of(owner), source.operand});
        const auto holder = reserve_owned_variant_slot();
        builder_->runtime(Service::variant_assign,
                          {address_of(holder), items.operand});
        const auto count = builder_->new_temp();
        builder_->runtime(Service::variant_array_count, {holder}, count);
        const auto index = builder_->new_temp();
        builder_->emit(Opcode::move, index, ir::immediate(0));
        end_header(header);
        const int top = builder_->new_label();
        const int done = builder_->new_label();
        loops_.push_back(Loop{"for", done});
        const int id = current_id_;
        builder_->place(top);
        touch_statement(id);
        const auto finished = builder_->new_temp();
        builder_->compare(finished, index, count, Condition::greater_equal);
        const int ended = builder_->new_label();
        builder_->branch(Opcode::branch_nonzero, finished, ended);
        const int fetch = builder_->new_label();
        builder_->place(fetch);
        Value element;
        element.type = VbType::variant;
        element.operand = new_owned_variant();
        builder_->runtime(Service::variant_array_item, {holder, index},
                          element.operand, true);
        if (control.type == VbType::object) {
            assign_object(control, element, statement.at);
        } else {
            store_loop_value(control, element, statement.at);
        }
        flush_temps();
        // Which item comes next is settled before the body runs, as in Visual
        // Basic: one that the body adds to a Collection is visited unless the
        // item that was the last is running.
        const auto next = builder_->new_temp();
        builder_->emit(Opcode::add, next, index, ir::immediate(1));
        builder_->compare(finished, next, count, Condition::greater_equal);
        builder_->branch(Opcode::branch_zero, finished, header.body);
        const auto more = new_owned_variant();
        builder_->runtime(Service::variant_items_more, {owner, count}, more,
                          true);
        const auto present = builder_->new_temp();
        builder_->runtime(Service::variant_array_count, {more}, present);
        builder_->compare(finished, next, present, Condition::greater_equal);
        const int same = builder_->new_label();
        builder_->branch(Opcode::branch_nonzero, finished, same);
        builder_->runtime(Service::variant_assign, {address_of(holder), more});
        builder_->emit(Opcode::move, count, present);
        builder_->place(same);
        flush_temps();
        builder_->place(header.body);
        lower_block(statement.body);
        // `Next` steps, tests and goes back into the body.
        const auto tail = builder_->position();
        touch_statement(id);
        if (header.guarded) {
            // There was nothing to go through: error 92.
            const int begun = builder_->new_label();
            builder_->branch(Opcode::branch_zero, header.failed, begun);
            raise_number(92);
            builder_->place(begun);
        }
        builder_->emit(Opcode::add, index, index, ir::immediate(1));
        builder_->compare(finished, index, count, Condition::greater_equal);
        builder_->branch(Opcode::branch_zero, finished, fetch);
        builder_->place(ended);
        empty_loop_variable(control);
        mark_closing_line(tail, statement);
        builder_->place(done);
        for (const auto& slot : {holder, owner}) {
            builder_->runtime(Service::variant_assign,
                              {address_of(slot), ir::immediate(0)});
        }
        loops_.pop_back();
    }

    // For Each over an array.
    void lower_for_each(const Stmt& statement) {
        int object_cls = -1;
        if (object_class_of(*statement.expr, object_cls) && object_cls >= 0) {
            lower_for_each_object(statement, object_cls);
            return;
        }
        const auto array = statement.expr->kind == ExprKind::name
                               ? find_array(statement.expr->text)
                               : std::nullopt;
        if (!array.has_value() || array->type == VbType::record) {
            if (array.has_value()) {
                fail("For Each over records is not compiled yet", statement.at);
            }
            // An object of the engine (the Controls of a form) or a Variant
            // that holds an array: the runtime lists the items.
            const auto header = begin_header();
            const auto base = lower_expression(*statement.expr);
            if (base.type != VbType::variant && !late_bound(base)) {
                fail("For Each needs a collection or an array here",
                     statement.at);
            }
            for_each_value(statement, header, base);
            return;
        }
        const auto control = find_variable(statement.text, statement.at);
        if (control.is_array || control.type == VbType::record) {
            fail("this For Each variable is not compiled yet", statement.at);
        }
        const auto handle = builder_->new_temp();
        builder_->move_wide(handle, array->operand);
        // An array without elements yet is error 92, at Next too.
        const int body = builder_->new_label();
        const auto check_array = [&] {
            const auto unset = builder_->new_temp();
            builder_->runtime(Service::object_is_null, {handle}, unset);
            const int good = builder_->new_label();
            builder_->branch(Opcode::branch_zero, unset, good);
            raise_number(92);
            builder_->place(good);
        };
        const auto index = builder_->new_temp();
        builder_->emit(Opcode::move, index, ir::immediate(0));
        const auto count = builder_->new_temp();
        builder_->emit(Opcode::move, count, ir::immediate(0));
        const int id = current_id_;
        resume_at(body);
        check_array();
        builder_->runtime(Service::array_count, {handle}, count);
        const int top = builder_->new_label();
        const int done = builder_->new_label();
        loops_.push_back(Loop{"for", done});
        builder_->place(top);
        touch_statement(id);
        const auto finished = builder_->new_temp();
        builder_->compare(finished, index, count, Condition::greater_equal);
        const int ended = builder_->new_label();
        builder_->branch(Opcode::branch_nonzero, finished, ended);
        const int fetch = builder_->new_label();
        builder_->place(fetch);
        const auto address = builder_->new_temp();
        builder_->runtime(Service::array_flat_element, {handle, index}, address,
                          true);
        Value element{ir::indirect(address.value), array->type};
        if (is_handle(array->type)) {
            Variable place{element.operand, array->type};
            place.coerce = array->coerce;
            element.operand = read_handle(place);
            element.is_reference = array->coerce == 'o';
            if (array->type == VbType::object) {
                element.cls = array->udt;
            }
        }
        if (control.type == VbType::object) {
            assign_object(control, element, statement.at);
        } else {
            store_loop_value(control, element, statement.at);
        }
        flush_temps();
        builder_->place(body);
        lower_block(statement.body);
        // `Next` steps, tests and goes back into the body.
        const auto tail = builder_->position();
        touch_statement(id);
        check_array();
        builder_->emit(Opcode::add, index, index, ir::immediate(1));
        builder_->compare(finished, index, count, Condition::greater_equal);
        builder_->branch(Opcode::branch_zero, finished, fetch);
        builder_->place(ended);
        empty_loop_variable(control);
        mark_closing_line(tail, statement);
        builder_->place(done);
        loops_.pop_back();
    }

    // A Variant is Empty after a For Each that came to its end.
    void empty_loop_variable(const Variable& control) {
        if (control.type == VbType::variant && control.coerce == '\0' &&
            control.com_class.empty()) {
            builder_->runtime(Service::variant_assign,
                              {address_of(control.operand), ir::immediate(0)});
        }
    }

    // Assigns the next element to the variable of a For Each.
    void store_loop_value(const Variable& control, const Value& element,
                          const Position at) {
        if (control.type == VbType::variant) {
            const auto boxed =
                with_interface(to_variant(element, at), control.com_class);
            builder_->runtime(Service::variant_assign,
                              {address_of(control.operand), boxed.operand});
            return;
        }
        store_value(control, element, at);
    }

    // ----- Builtin functions -----------------------------------------------

    [[nodiscard]] Value lower_builtin(const Builtin& builtin,
                                      const std::vector<ExprPtr>& arguments,
                                      const Position at) {
        const auto count = static_cast<int>(arguments.size());
        if (count < builtin.min_arguments || count > builtin.max_arguments) {
            fail(std::string(builtin.name) + " takes " +
                     std::to_string(builtin.min_arguments) + " to " +
                     std::to_string(builtin.max_arguments) + " argument(s)",
                 at);
        }
        std::vector<Operand> passed;
        std::vector<Value> lowered;
        bool any_variant = false;
        for (int i = 0; i < count; ++i) {
            lowered.push_back(default_value(
                lower_expression(*arguments[static_cast<std::size_t>(i)]), at));
            any_variant = any_variant ||
                          lowered.back().type == VbType::variant ||
                          (lowered.back().type == VbType::object &&
                           lowered.back().cls < 0);
        }
        for (int i = 0; i < count; ++i) {
            // A number where text is wanted (`Left(12345, 2)`): the library
            // converts it.
            const auto given = lowered[static_cast<std::size_t>(i)].type;
            any_variant =
                any_variant ||
                (builtin.parameters[i] == 's' && given != VbType::string) ||
                (builtin.parameters[i] == 'n' && !is_numeric(given));
        }
        if (any_variant) {
            // A Variant may hold Null (Len(Null) is Null) or text that is
            // not a number: the library works on Variants.
            std::vector<Value> boxed;
            for (const auto& value : lowered) {
                boxed.push_back(to_variant(value, at));
            }
            return emit_library_call(builtin.name, boxed, at);
        }
        for (int i = 0; i < count; ++i) {
            const auto& argument = *arguments[static_cast<std::size_t>(i)];
            auto value = lowered[static_cast<std::size_t>(i)];
            if (builtin.parameters[i] == 's') {
                if (value.type != VbType::string) {
                    fail(std::string(builtin.name) +
                             " needs a String argument here",
                         argument.at);
                }
            } else if (!is_numeric(value.type)) {
                fail(std::string(builtin.name) +
                         " needs a numeric argument here",
                     argument.at);
            }
            // A number argument is a 32-bit integer (Left, Mid, Chr, Space).
            passed.push_back(builtin.parameters[i] == 'n'
                                 ? to_long(value, argument.at).operand
                                 : value.operand);
        }
        if (builtin.service == Service::string_mid && count == 2) {
            passed.push_back(ir::immediate(INT32_MIN));  // length omitted
        }
        Value result;
        result.type = builtin.result;
        const bool wide = builtin.result == VbType::string;
        result.operand = wide ? new_owned_string() : builder_->new_temp();
        builder_->runtime(builtin.service, std::move(passed), result.operand,
                          wide);
        return result;
    }

    // The bytes of a variable of a type with a fixed size, 0 for others.
    [[nodiscard]] int variable_size(const Expr& expression) {
        switch (place_type_of(expression)) {
            case VbType::byte:
                return 1;
            case VbType::boolean:
            case VbType::integer:
                return 2;
            case VbType::long_integer:
            case VbType::single_precision:
                return 4;
            case VbType::double_precision:
                return 8;
            case VbType::variant:
                return is_typed_variable(expression) ? 8 : 0;
            default:
                return 0;
        }
    }

    // A variable declared as Date or Currency.
    [[nodiscard]] bool is_typed_variable(const Expr& expression) const {
        return expression.kind == ExprKind::name &&
               has_variable(expression.text) && is_typed_variant(expression);
    }

    // CStr, InStr and the numeric conversion and math functions.
    [[nodiscard]] Value lower_special_builtin(
        const std::string& name, const std::vector<ExprPtr>& arguments,
        const Position at) {
        if (name == "instr") {
            return lower_instr(arguments, at);
        }
        if (name == "lbound" || name == "ubound") {
            return lower_bound(name == "ubound", arguments, at);
        }
        if (arguments.size() != 1U) {
            fail(name + " takes 1 argument", at);
        }
        if (name == "typename" || name == "vartype" || name == "isnull" ||
            name == "isempty" || name == "isnumeric" || name == "cvar") {
            return lower_variant_function(name, *arguments[0], at);
        }
        if (name == "ismissing") {
            // IsMissing(parameter): true for an omitted Optional Variant.
            const auto value = lower_expression(*arguments[0]);
            Value result;
            result.type = VbType::boolean;
            result.operand = builder_->new_temp();
            if (value.type == VbType::variant) {
                builder_->runtime(Service::variant_is_missing, {value.operand},
                                  result.operand);
            } else {
                builder_->emit(Opcode::move, result.operand, ir::immediate(0));
            }
            return result;
        }
        auto value = lower_expression(*arguments[0]);
        if (name == "str" &&
            (value.type == VbType::boolean ||
             (value.type == VbType::variant &&
              is_typed_variable(*arguments[0]) &&
              find_variable(arguments[0]->text, at).coerce == 'd'))) {
            // The blank of the sign stands before a Boolean or a Date only
            // when the argument is a variable (statement probe).
            const auto text = to_string_value(value, at);
            return place_type_of(*arguments[0]) == VbType::none
                       ? text
                       : concatenate(string_constant(" "), text, at);
        }
        if (value.type == VbType::variant && name != "cstr" && name != "clng" &&
            name != "cint" && name != "csng" && name != "cdbl") {
            // Abs, Int, Sqr... of a Variant: the library keeps its type
            // (and Null).
            return emit_library_call(name, {value});
        }
        if (value.type == VbType::variant) {
            // Unlike an assignment, a conversion function takes an error
            // value: `CLng(CVErr(11))` is 11.
            Value taken;
            taken.type = VbType::variant;
            taken.operand = new_owned_variant();
            builder_->runtime(
                Service::variant_error_value,
                {value.operand, ir::immediate(name == "cstr" ? 1 : 0)},
                taken.operand, true);
            value = from_variant(taken,
                                 name == "cstr"   ? VbType::string
                                 : name == "clng" ? VbType::long_integer
                                 : name == "cint" ? VbType::integer
                                 : name == "csng" ? VbType::single_precision
                                                  : VbType::double_precision,
                                 at);
        }
        if (name == "cstr") {
            return to_string_value(value, at);
        }
        if (value.type == VbType::string) {
            // A numeric String reaches the conversion and math functions.
            return emit_library_call(name, {to_variant(value, at)});
        }
        if (name == "str") {
            if (!is_numeric(value.type)) {
                fail("Str needs a numeric argument", at);
            }
            Value result;
            result.type = VbType::string;
            result.operand = new_owned_string();
            if (is_float(value.type)) {
                builder_->runtime(
                    Service::string_from_double,
                    {value.operand, ir::immediate(digits_of(value.type)),
                     ir::immediate(1)},
                    result.operand, true, 1U);
            } else {
                builder_->runtime(Service::string_from_number,
                                  {to_long(value, at).operand}, result.operand,
                                  true);
            }
            return result;
        }
        if (!is_numeric(value.type)) {
            fail(name + " needs a numeric argument", at);
        }
        if (name == "clng") {
            return to_long(value, at);
        }
        if (name == "cint") {
            return convert(value, VbType::integer, at);
        }
        if (name == "cdbl") {
            auto result = to_double(value);
            result.type = VbType::double_precision;
            return result;
        }
        if (name == "csng") {
            return convert(value, VbType::single_precision, at);
        }
        if (name == "int" || name == "fix") {
            if (value.type == VbType::boolean) {
                return convert(value, VbType::integer, at);  // -1 or 0
            }
            if (!is_float(value.type)) {
                return value;
            }
            Value result =
                math_value(name == "int" ? ir::MathFunction::floor
                                         : ir::MathFunction::truncate,
                           value);
            result.type = value.type;
            return result;
        }
        if (name == "abs") {
            return lower_abs(value);
        }
        if (name == "sgn") {
            Value result;
            result.type = VbType::integer;
            result.operand = builder_->new_temp();
            builder_->runtime(Service::double_sign, {to_double(value).operand},
                              result.operand, false, 1U);
            return result;
        }
        const ir::MathFunction which =
            name == "sqr"   ? ir::MathFunction::square_root
            : name == "sin" ? ir::MathFunction::sine
            : name == "cos" ? ir::MathFunction::cosine
            : name == "tan" ? ir::MathFunction::tangent
            : name == "atn" ? ir::MathFunction::arctangent
            : name == "log" ? ir::MathFunction::logarithm
                            : ir::MathFunction::exponential;
        return math_value(which, value);
    }

    [[nodiscard]] Value lower_instr(const std::vector<ExprPtr>& arguments,
                                    const Position at) {
        if (arguments.size() < 2U || arguments.size() > 4U) {
            fail("InStr takes 2 to 4 arguments", at);
        }
        std::vector<Operand> passed;
        std::size_t next = 0;
        std::vector<Value> lowered;
        // A comparison argument (the fourth) goes to the library too.
        bool plain = arguments.size() < 4U && !text_compare_at(at);
        for (std::size_t i = 0; i < arguments.size(); ++i) {
            lowered.push_back(lower_expression(*arguments[i]));
            const bool is_start = arguments.size() == 3U && i == 0;
            plain = plain && (is_start ? is_numeric(lowered.back().type)
                                       : lowered.back().type == VbType::string);
        }
        if (!plain) {
            // Numbers, Variants or objects: the library converts them.
            std::vector<Value> boxed;
            bool maybe_null = false;
            for (const auto& value : lowered) {
                maybe_null = maybe_null || value.type == VbType::variant;
                boxed.push_back(to_variant(default_value(value, at), at));
            }
            Value found = emit_library_call("instr", boxed, at);
            // A Null argument gives Null, so a Variant argument keeps the
            // Variant result.
            return maybe_null ? found
                              : from_variant(found, VbType::long_integer, at);
        }
        if (arguments.size() == 3U) {
            passed.push_back(to_long(lowered[0], at).operand);
            next = 1;
        } else {
            passed.push_back(ir::immediate(1));
        }
        for (std::size_t i = next; i < arguments.size(); ++i) {
            passed.push_back(lowered[i].operand);
        }
        Value result;
        result.type = VbType::long_integer;
        result.operand = builder_->new_temp();
        builder_->runtime(Service::string_instr, std::move(passed),
                          result.operand);
        return result;
    }

    // A Double result of one of the math functions.
    [[nodiscard]] Value math_value(const ir::MathFunction which,
                                   const Value& argument) {
        Value result;
        result.type = VbType::double_precision;
        result.operand = builder_->new_temp();
        builder_->runtime(Service::math_function,
                          {ir::immediate(static_cast<std::int64_t>(which)),
                           to_double(argument).operand},
                          result.operand, false, 2U, true);
        return result;
    }

    // Abs keeps the type of its argument.
    [[nodiscard]] Value lower_abs(const Value& value) {
        if (is_float(value.type)) {
            Value result = math_value(ir::MathFunction::absolute, value);
            result.type = value.type;
            return result;
        }
        if (value.type == VbType::integer &&
            value.operand.kind == ir::OperandKind::immediate &&
            value.operand.value == -32768) {
            // Measured: Abs(-32768) is the Long 32768, not an overflow.
            return Value{ir::immediate(32768), VbType::long_integer};
        }
        if (value.type == VbType::byte) {
            return value;
        }
        const VbType type = arithmetic_type(value.type);
        Value result;
        result.type = type;
        result.operand = builder_->new_temp();
        builder_->emit(Opcode::move, result.operand, value.operand);
        const int done = builder_->new_label();
        const auto negative = builder_->new_temp();
        builder_->compare(negative, value.operand, ir::immediate(0),
                          Condition::less);
        builder_->branch(Opcode::branch_zero, negative, done);
        builder_->emit(Opcode::negate, result.operand, value.operand, {},
                       check_for(type));
        builder_->place(done);
        return result;
    }

    // A number or Boolean as a String (CStr); a String stays as it is.
    [[nodiscard]] Value to_string_value(const Value& given, const Position at) {
        const Value value = default_value(given, at);
        if (value.type == VbType::string) {
            return value;
        }
        if (value.type == VbType::variant) {
            return from_variant(value, VbType::string, at);
        }
        if (!is_numeric(value.type)) {
            fail("this value cannot be converted to a String yet", at);
        }
        Value result;
        result.type = VbType::string;
        result.operand = new_owned_string();
        if (is_float(value.type)) {
            builder_->runtime(
                Service::string_from_double,
                {value.operand, ir::immediate(digits_of(value.type)),
                 ir::immediate(0)},
                result.operand, true, 1U);
            return result;
        }
        builder_->runtime(value.type == VbType::boolean
                              ? Service::string_from_boolean
                              : Service::string_from_integer,
                          {value.operand}, result.operand, true);
        return result;
    }

    // ----- Objects ---------------------------------------------------------

    // ----- Late-bound objects (objects of the engine) ----------------------

    // Whether the code being lowered is a form's: a name it does not declare
    // belongs to the form of the engine (a control, a property, a method).
    // Where the code being lowered is, for an error message.
    [[nodiscard]] std::string context() const {
        return current_class_ >= 0
                   ? "class " +
                         classes_[static_cast<std::size_t>(current_class_)]
                             .name +
                         ": "
                   : std::string{};
    }

    [[nodiscard]] bool in_form() const {
        return current_class_ >= 0 &&
               classes_[static_cast<std::size_t>(current_class_)].is_form;
    }

    // Whether a name the code does not declare belongs to the form: one of
    // its controls, or a property or method every form has. Any other name is
    // a variable declared by its first use.
    [[nodiscard]] bool is_host_member(const std::string& name) const {
        return has_host_member(current_class_, name);
    }

    [[nodiscard]] bool has_host_member(const int cls,
                                       const std::string& name) const {
        if (cls < 0 || !classes_[static_cast<std::size_t>(cls)].is_form) {
            return false;
        }
        const auto& info = classes_[static_cast<std::size_t>(cls)];
        if (const auto found = options_.form_controls.find(info.name);
            found != options_.form_controls.end() &&
            found->second.contains(name)) {
            return true;
        }
        if (options_.user_controls.contains(info.name)) {
            return options_.has_user_control_member &&
                   options_.has_user_control_member(name);
        }
        if (options_.mdi_forms.contains(info.name)) {
            return options_.has_mdi_form_member &&
                   options_.has_mdi_form_member(name);
        }
        return options_.has_form_member && options_.has_form_member(name);
    }

    // `Left` alone in a form is its property: the function of that name
    // needs arguments.
    [[nodiscard]] bool is_form_property_name(const Expr& expression) const {
        const auto* builtin = find_builtin(expression.text);
        return builtin != nullptr && builtin->min_arguments > 0 &&
               expression.suffix == 0 && is_host_member(expression.text) &&
               own_member(expression.text) == nullptr &&
               module_procedure(expression.text) == nullptr &&
               !names_external(expression.text);
    }

    // Whether the name is a control of the form: it hides a function of the
    // library of the same name (a Timer control called Timer).
    [[nodiscard]] bool is_control(const std::string& name) const {
        if (!in_form()) {
            return false;
        }
        const auto& info = classes_[static_cast<std::size_t>(current_class_)];
        const auto found = options_.form_controls.find(info.name);
        return found != options_.form_controls.end() &&
               found->second.contains(name);
    }

    // `Dim name As Variant` where the name is first used.
    Variable declare_implicit(const std::string& name) {
        // The type comes from a suffix (`n%`) or from DefInt and the others.
        VbType type = VbType::variant;
        std::string type_name;
        char suffix_char = '\0';
        for (const auto& entry : module_.name_suffixes) {
            if (entry.first == name) {
                suffix_char = entry.second;
            }
        }
        if (suffix_char != '\0') {
            switch (suffix_char) {
                case '%':
                    type = VbType::integer;
                    break;
                case '&':
                    type = VbType::long_integer;
                    break;
                case '!':
                    type = VbType::single_precision;
                    break;
                case '#':
                    type = VbType::double_precision;
                    break;
                case '$':
                    type = VbType::string;
                    break;
                case '@':
                    type_name = "currency";
                    break;
                default:
                    break;
            }
        } else if (!name.empty() && name.front() >= 'a' &&
                   name.front() <= 'z') {
            const auto& def = module_.def_types[name.front() - 'a'];
            if (def.first != VbType::none) {
                type = def.first;
                type_name = def.second;
            }
        }
        const auto slot = builder_->new_temp();
        late_zero_.push_back(slot);
        if (type == VbType::string) {
            owned_slots_.push_back(Owned{slot, Service::string_release});
        } else if (type == VbType::variant) {
            owned_slots_.push_back(Owned{slot, Service::variant_release});
        }
        Variable variable{slot, type};
        if (type == VbType::variant) {
            variable.coerce = coerce_kind(type_name);
            variable.com_class = com_class_of(type_name);
        }
        locals_[name] = variable;
        return variable;
    }

    // The form of the engine that a compiled form stands for.
    [[nodiscard]] Value form_host(const Value& base, const ClassInfo& info,
                                  const Position at) {
        const auto found = info.methods.find("wfcgethost");
        if (found == info.methods.end()) {
            fail("the form has no link to its window", at);
        }
        builder_->runtime(Service::object_check, {base.operand});
        return emit_call(found->second, "wfcgethost", {}, base.operand, nullptr,
                         at);
    }

    [[nodiscard]] Value host_of_me(const Position at) {
        return form_host(Value{me_, VbType::object, current_class_},
                         classes_[static_cast<std::size_t>(current_class_)],
                         at);
    }

    // A value that is reached by name at run time: a Variant, or an object
    // whose class is not known here.
    [[nodiscard]] static bool late_bound(const Value& value) {
        return value.type == VbType::variant ||
               (value.type == VbType::object && value.cls < 0);
    }

    // Whether the expression is a record (so its members are fields).
    [[nodiscard]] bool is_record_place(const Expr& expression) {
        int udt = -1;
        return base_udt_of(expression, udt) && udt >= 0;
    }

    [[nodiscard]] std::vector<Value> box_arguments(
        const std::vector<const Expr*>& arguments, const Position at) {
        std::vector<Value> boxed;
        for (const Expr* argument : arguments) {
            if (argument == nullptr) {
                // The runtime sees the argument as left out.
                Value missing;
                missing.type = VbType::variant;
                missing.operand = new_owned_variant();
                builder_->runtime(Service::variant_missing, {}, missing.operand,
                                  true);
                boxed.push_back(missing);
                continue;
            }
            const auto value = to_variant(lower_expression(*argument), at);
            boxed.push_back(
                are_inert(arguments, boxed.size() + 1U) ? value : held(value));
        }
        return boxed;
    }

    [[nodiscard]] Operand name_literal(const std::string& name) {
        program_.strings.push_back(name);
        return ir::literal(
            static_cast<std::int64_t>(program_.strings.size() - 1U));
    }

    // Each slot owns the value after the call. Assign it back to a variable
    // passed by reference before releasing the slot at statement cleanup.
    void write_back_arguments(const std::vector<Operand>& slots,
                              const std::vector<const Expr*>& arguments,
                              const Position at) {
        for (std::size_t i = 0; i < slots.size(); ++i) {
            const Expr* argument = arguments[i];
            if (argument != nullptr && argument->kind == ExprKind::name &&
                !argument->parenthesized && has_variable(argument->text)) {
                const auto variable = find_variable(argument->text, at);
                const auto after = slots[slots.size() - 1 - i];
                if (variable.type == VbType::record) {
                    if (variable.is_array) {
                        fill_array(address_of(variable.operand), variable,
                                   after, false);
                    } else {
                        builder_->runtime(
                            Service::udt_from_engine,
                            {ir::literal(record_descriptor(variable.udt)),
                             struct_pointer(variable), after});
                    }
                } else if (target_kind(*argument) == 'o') {
                    take_object_back(variable, Value{after, VbType::variant},
                                     at);
                } else if (!variable.is_array) {
                    store_value(
                        variable,
                        Value{slots[slots.size() - 1 - i], VbType::variant},
                        at);
                }
                take_array_back(*argument, slots[slots.size() - 1 - i], at);
            } else if (argument != nullptr &&
                       argument->kind != ExprKind::name &&
                       names_array(*argument)) {
                take_array_back(*argument, slots[slots.size() - 1 - i], at);
            } else if (argument != nullptr &&
                       argument->kind == ExprKind::call &&
                       !argument->parenthesized &&
                       !argument->operands.empty() &&
                       std::all_of(argument->operands.begin(),
                                   argument->operands.end(),
                                   [&](const ExprPtr& index) {
                                       return index && is_inert(index.get());
                                   })) {
                // An element of an array is a variable too.
                const auto array = find_array(argument->text);
                if (array.has_value() && array->type != VbType::record) {
                    const Value after{slots[slots.size() - 1 - i],
                                      VbType::variant};
                    if (target_kind(*argument) == 'o') {
                        take_object_back(lower_place(*argument), after, at);
                    } else {
                        store_value(lower_place(*argument), after, at);
                    }
                }
            } else if (argument != nullptr &&
                       (argument->kind == ExprKind::member ||
                        argument->kind == ExprKind::member_call)) {
                // So is a field of a record.
                const char kind = target_kind(*argument);
                const Value after{slots[slots.size() - 1 - i], VbType::variant};
                if (kind == 'o') {
                    take_object_back(lower_place(*argument), after, at);
                } else if (kind != '\0') {
                    store_value(lower_place(*argument), after, at);
                }
            }
        }
    }

    // How the variable, the element of an array or the field of a record that
    // the argument is, is declared: 'v' Variant, 'o' an object, 't' another
    // type; '\0' for anything else, a record and a whole array too.
    [[nodiscard]] char target_kind(const Expr& argument) {
        if (argument.parenthesized) {
            return '\0';
        }
        Variable variable;
        if (argument.kind == ExprKind::name && has_variable(argument.text)) {
            variable = find_variable(argument.text, argument.at);
            if (variable.is_array) {
                return '\0';
            }
        } else if (argument.kind == ExprKind::call) {
            const auto array = find_array(argument.text);
            if (!array.has_value()) {
                return '\0';
            }
            variable = *array;
        } else if (argument.kind == ExprKind::member ||
                   argument.kind == ExprKind::member_call) {
            int udt = -1;
            if (is_member_of_object(argument) || !is_inert_field(argument) ||
                !base_udt_of(*argument.operands[0], udt) || udt < 0) {
                return '\0';
            }
            const auto& fields = udts_[static_cast<std::size_t>(udt)].fields;
            const auto field = std::find_if(
                fields.begin(), fields.end(),
                [&](const auto& one) { return one.name == argument.text; });
            if (field == fields.end() ||
                (argument.kind == ExprKind::member && field->is_array)) {
                return '\0';
            }
            variable.type = field->type;
            variable.coerce = field->coerce;
        } else {
            return '\0';
        }
        if (variable.type == VbType::record) {
            return '\0';
        }
        if (variable.type == VbType::object) {
            return 'o';
        }
        return variable.type != VbType::variant || variable.coerce != '\0'
                   ? (variable.coerce == 'o' ? 'o' : 't')
                   : 'v';
    }

    // The member of a late-bound call with the names of its arguments and the
    // kinds of the variables among them, as the services read it:
    // "add(&v,qty)" for `x.Add v, Qty:=2`.
    [[nodiscard]] std::string with_argument_names(
        const std::string& name, const std::vector<const Expr*>& arguments) {
        if (std::none_of(arguments.begin(), arguments.end(),
                         [this](const Expr* argument) {
                             return argument != nullptr &&
                                    (!argument->arg_name.empty() ||
                                     target_kind(*argument) != '\0');
                         })) {
            return name;
        }
        std::string text = name;
        char separator = '(';
        for (const Expr* argument : arguments) {
            text += separator;
            separator = ',';
            if (argument == nullptr) {
                continue;
            }
            text += argument->arg_name;
            if (const char kind = target_kind(*argument); kind != '\0') {
                text += '&';
                text += kind;
            }
        }
        return text + ")";
    }

    // `object.name(arguments)` read or called, found by name.
    [[nodiscard]] Value late_get(const Value& base, const std::string& name,
                                 const std::vector<const Expr*>& arguments,
                                 const Position at, const bool by_name = true) {
        const auto object = held_receiver(to_variant(base, at), arguments);
        const auto boxed = box_arguments(arguments, at);
        std::vector<Operand> slots;
        const Operand block = argument_block(boxed, &slots);
        Value result;
        result.type = VbType::variant;
        result.operand = new_owned_variant();
        builder_->runtime(
            Service::variant_member_get,
            {object.operand,
             name_literal(by_name ? with_argument_names(name, arguments)
                                  : name),
             ir::immediate(static_cast<std::int64_t>(boxed.size())), block},
            result.operand, true);
        write_back_arguments(slots, arguments, at);
        return result;
    }

    // `object.name(arguments) = value` (Let) or `Set object.name = value`.
    void late_put(const Value& base, const std::string& name,
                  const std::vector<const Expr*>& arguments, const Value& value,
                  const bool is_set, const Position at,
                  const bool by_name = true) {
        const auto object = held_receiver(to_variant(base, at), arguments);
        const auto boxed = box_arguments(arguments, at);
        const Operand block = argument_block(boxed);
        const auto assigned = to_variant(value, at);
        builder_->runtime(
            Service::variant_member_put,
            {object.operand,
             name_literal(by_name ? with_argument_names(name, arguments)
                                  : name),
             ir::immediate(static_cast<std::int64_t>(boxed.size())), block,
             assigned.operand, ir::immediate(is_set ? 1 : 0)});
    }

    // The target of an enclosing With block.
    struct WithTarget final {
        bool object{};
        Operand operand;  // a slot: the object, or a pointer to the record
        int index{-1};    // the class, or the record type
        bool late{};      // a Variant holding an object of the engine
        bool may_lack{};  // a record that an error may have kept away
        Operand there{};  // and then whether it is there
    };

    [[nodiscard]] const WithTarget& current_with(const Position at) const {
        if (with_targets_.empty()) {
            fail("a leading '.' needs an enclosing With block", at);
        }
        return with_targets_.back();
    }

    // Whether naming the record cannot fail: a variable, a field of one, or
    // those of an enclosing With that has its record.
    [[nodiscard]] bool is_certain_record(const Expr& place) const {
        switch (place.kind) {
            case ExprKind::name:
                return true;
            case ExprKind::with_target:
                return !current_with(place.at).may_lack;
            case ExprKind::member:
                return is_certain_record(*place.operands[0]);
            default:
                return false;
        }
    }

    // The start of the block of a With. An error in the expression of the With
    // enters the block too when the program resumes at the next statement, as
    // in Visual Basic; `lack` then leaves the block without an object, so its
    // members raise error 91.
    template <typename Lack>
    void place_with_body(const int failed, const Lack& lack) {
        if (!uses_errors_) {
            return;
        }
        const int body = builder_->new_label();
        builder_->jump(body);
        builder_->place(failed);
        lack();
        builder_->place(body);
    }

    // A With block over an object. Its slot belongs to the procedure, so an
    // `Exit Sub` or an error that leaves the block releases it too.
    void lower_with_object(const Stmt& statement, const Value& value,
                           WithTarget target, const int failed) {
        target.operand = builder_->new_temp();
        late_zero_.push_back(target.operand);
        const Owned owned{target.operand, release_service(value.type)};
        with_slots_.push_back(owned);
        builder_->runtime(assign_service(value.type),
                          {address_of(target.operand), value.operand});
        flush_temps();
        place_with_body(failed, [&] {
            // What an earlier round left, as after a GoTo out of the block.
            release_hold(owned);
            if (target.late) {
                builder_->runtime(Service::variant_nothing, {}, target.operand,
                                  true);
            }
        });
        with_targets_.push_back(target);
        lower_block(statement.body);
        with_targets_.pop_back();
        release_hold(owned);
    }

    void lower_with(const Stmt& statement) {
        const int failed = builder_->new_label();
        resume_at(failed);
        int cls = -1;
        if (!is_record_place(*statement.expr) &&
            !object_class_of(*statement.expr, cls)) {
            // An object reached by name: it is held as a Variant.
            const auto value =
                to_variant(lower_expression(*statement.expr), statement.at);
            lower_with_object(statement, value, WithTarget{false, {}, -1, true},
                              failed);
            return;
        }
        if (object_class_of(*statement.expr, cls)) {
            const auto value = lower_expression(*statement.expr);
            if (late_bound(value)) {
                lower_with_object(statement, to_variant(value, statement.at),
                                  WithTarget{false, {}, -1, true}, failed);
                return;
            }
            lower_with_object(statement, value, WithTarget{true, {}, value.cls},
                              failed);
            return;
        }
        auto place = lower_place(*statement.expr);
        if (place.type != VbType::record || place.is_array) {
            fail("With needs an object or a record", statement.at);
        }
        const bool made = called_record(*statement.expr) >= 0;
        const bool may_lack =
            uses_errors_ && (made || !is_certain_record(*statement.expr));
        Variable kept;
        if (made) {
            // The result of a call stays for the whole block.
            kept = new_record(place.udt);
            reset_record(kept);
            copy_record(kept, place, statement.at);
            place = kept;
        }
        const auto slot = builder_->new_temp();
        builder_->move_wide(slot, struct_pointer(place));
        WithTarget target{false, slot, place.udt};
        target.may_lack = may_lack;
        if (may_lack) {
            target.there = builder_->new_temp();
            late_zero_.push_back(target.there);
            builder_->emit(Opcode::move, target.there, ir::immediate(1));
        }
        flush_temps();
        place_with_body(failed, [&] {
            if (may_lack) {
                builder_->emit(Opcode::move, target.there, ir::immediate(0));
            }
        });
        with_targets_.push_back(target);
        lower_block(statement.body);
        with_targets_.pop_back();
        if (made) {
            reset_record(kept);
        }
    }

    [[nodiscard]] static const Signature* member_signature(
        const ClassInfo& info, const std::string& name) {
        if (const auto found = info.methods.find(name);
            found != info.methods.end()) {
            return &found->second;
        }
        if (const auto found = info.getters.find(name);
            found != info.getters.end()) {
            return &found->second;
        }
        return nullptr;
    }

    // Whether the name is a Function or Property Get, of the class or of a
    // standard module, whose value is an object of the class `cls`. What
    // `Made(1)` gives when the list indexes that object is not known.
    [[nodiscard]] bool gives_object(const std::string& name,
                                    const std::size_t given, int& cls) const {
        const Signature* signature = own_member(name);
        if (signature == nullptr) {
            signature = module_procedure(name);
        }
        if (signature == nullptr || signature->return_type != VbType::object ||
            indexes_result(*signature, given)) {
            return false;
        }
        cls = signature->return_cls;
        return true;
    }

    // Whether an expression is an object, decided without generating code;
    // `cls` is its class (-1: late bound, or Nothing).
    [[nodiscard]] bool object_class_of(const Expr& expression, int& cls) {
        switch (expression.kind) {
            case ExprKind::name: {
                if (!has_variable(expression.text)) {
                    if (expression.text == "me" && current_class_ >= 0) {
                        cls = current_class_;
                        return true;
                    }
                    if (expression.text == "nothing") {
                        cls = -1;
                        return true;
                    }
                    return gives_object(expression.text, 0U, cls);
                }
                const auto variable =
                    find_variable(expression.text, expression.at);
                if (variable.type == VbType::object && !variable.is_array) {
                    cls = variable.udt;
                    return true;
                }
                return false;
            }
            case ExprKind::call: {
                if (find_array(expression.text).has_value()) {
                    return false;
                }
                return gives_object(expression.text, expression.operands.size(),
                                    cls);
            }
            case ExprKind::new_object:
                cls = find_class(expression.text, expression.at);
                return true;
            case ExprKind::with_target:
                if (with_targets_.empty() || !with_targets_.back().object) {
                    return false;
                }
                cls = with_targets_.back().index;
                return true;
            case ExprKind::member:
            case ExprKind::member_call: {
                int base = -1;
                if (!object_class_of(*expression.operands[0], base) ||
                    base < 0) {
                    return false;
                }
                const auto& info = classes_[static_cast<std::size_t>(base)];
                for (const auto& field : info.layout.fields) {
                    if (field.name == expression.text) {
                        if (field.type == VbType::object && !field.is_array &&
                            expression.kind == ExprKind::member) {
                            cls = field.udt;
                            return true;
                        }
                        return false;
                    }
                }
                const Signature* signature =
                    member_signature(info, expression.text);
                if (signature != nullptr &&
                    signature->return_type == VbType::object &&
                    !indexes_result(*signature,
                                    expression.operands.size() - 1U)) {
                    cls = signature->return_cls;
                    return true;
                }
                return false;
            }
            default:
                return false;
        }
    }

    // Len(record): the size of the record in a file.
    [[nodiscard]] std::int64_t record_byte_size(const int udt) const {
        std::int64_t total = 0;
        for (const auto& field : udts_[static_cast<std::size_t>(udt)].fields) {
            std::int64_t size = 0;
            switch (field.type) {
                case VbType::byte:
                    size = 1;
                    break;
                case VbType::integer:
                case VbType::boolean:
                    size = 2;
                    break;
                case VbType::long_integer:
                case VbType::single_precision:
                    size = 4;
                    break;
                case VbType::double_precision:
                    size = 8;
                    break;
                case VbType::string:
                    size = field.fixed > 0 ? field.fixed : 4;
                    break;
                case VbType::variant:
                    size = field.coerce == 'o'                          ? 4
                           : field.coerce == 'd' || field.coerce == 'c' ? 8
                                                                        : 16;
                    break;
                case VbType::record:
                    size = record_byte_size(field.udt);
                    break;
                default:
                    size = 4;
                    break;
            }
            total += size * field.count;
        }
        return total;
    }

    // The size and the alignment of a record in the memory of Visual Basic:
    // nothing is aligned to more than 4 bytes.
    [[nodiscard]] std::pair<std::int64_t, std::int64_t> record_memory(
        const int udt) const {
        std::int64_t total = 0;
        std::int64_t widest = 1;
        for (const auto& field : udts_[static_cast<std::size_t>(udt)].fields) {
            std::int64_t size = 4;
            std::int64_t align = 4;
            if (!field.dynamic) {
                if (field.type == VbType::byte) {
                    size = align = 1;
                } else if (field.type == VbType::integer ||
                           field.type == VbType::boolean) {
                    size = align = 2;
                } else if (field.type == VbType::double_precision) {
                    size = 8;
                } else if (field.type == VbType::string && field.fixed > 0) {
                    size = 2 * static_cast<std::int64_t>(field.fixed);
                    align = 2;
                } else if (field.type == VbType::variant) {
                    size = field.coerce == 'o'                          ? 4
                           : field.coerce == 'd' || field.coerce == 'c' ? 8
                                                                        : 16;
                } else if (field.type == VbType::record) {
                    const auto inner = record_memory(field.udt);
                    size = inner.first;
                    align = inner.second;
                }
                size *= field.count;
            }
            total = (total + align - 1) / align * align + size;
            widest = std::max(widest, align);
        }
        return {(total + widest - 1) / widest * widest, widest};
    }

    // A Const declared in a class, read from outside (`Rect.Tag`, `obj.Tag`).
    [[nodiscard]] std::optional<Value> class_constant(const int cls,
                                                      const std::string& name) {
        const auto& constants = constants_of(cls);
        const auto found = constants.find(name);
        return found != constants.end() ? std::optional<Value>{found->second}
                                        : std::nullopt;
    }

    // The class whose members are global (`VB_GlobalNameSpace`) and that has
    // the name as a field, method or property; -1 for none.
    [[nodiscard]] int global_namespace_class(const std::string& name) const {
        if (current_ == nullptr || has_variable(name) || is_host_member(name) ||
            module_procedure(name) != nullptr) {
            return -1;
        }
        for (std::size_t i = 0; i < classes_.size(); ++i) {
            const auto& info = classes_[i];
            if (info.module == nullptr || !info.module->global_namespace) {
                continue;
            }
            if (info.methods.contains(name) || info.getters.contains(name) ||
                info.letters.contains(name) || info.setters.contains(name)) {
                return static_cast<int>(i);
            }
            for (const auto& field : info.layout.fields) {
                if (field.name == name && field.is_public) {
                    return static_cast<int>(i);
                }
            }
        }
        return -1;
    }

    // `Twice(21)` where Twice belongs to a class with a global name space:
    // the member of the class (its predeclared instance).
    [[nodiscard]] Value lower_global_member(
        const int cls, const std::string& name,
        const std::vector<ExprPtr>& arguments, const Position at,
        const bool want_value) {
        Expr member;
        member.kind =
            arguments.empty() ? ExprKind::member : ExprKind::member_call;
        member.text = name;
        member.at = at;
        auto holder = std::make_unique<Expr>();
        holder->kind = ExprKind::name;
        holder->text = classes_[static_cast<std::size_t>(cls)].name;
        holder->at = at;
        member.operands.push_back(std::move(holder));
        for (const auto& argument : arguments) {
            member.operands.push_back(clone_expression(argument.get()));
        }
        if (member.kind == ExprKind::member_call) {
            return lower_object_call(member, want_value);
        }
        return lower_expression(member);
    }

    // The class of an object value; a late-bound object is not compiled yet.
    [[nodiscard]] const ClassInfo& class_of_value(const Value& value,
                                                  const Position at) const {
        if (value.type != VbType::object || value.cls < 0) {
            fail("a member of a late-bound object is not compiled yet", at);
        }
        return classes_[static_cast<std::size_t>(value.cls)];
    }

    [[nodiscard]] Variable field_place(const Value& base,
                                       const FieldInfo& field,
                                       const Position at) {
        if (!field.is_public && current_class_ != base.cls) {
            fail("the field '" + field.name + "' is private", at);
        }
        const auto where =
            pointer_plus(base.operand, ir::kObjectHeader + field.offset);
        Variable place{ir::indirect(where.value), field.type, field.is_array,
                       field.udt, field.auto_new};
        place.com_class = field.com_class;
        place.new_class = field.new_class;
        if (field.coerce == 'o') {
            place.coerce = 'o';
        }
        return place;
    }

    // The handle in a place, read through a slot. An `As Object` variable that
    // was never set has none yet: it reads as Nothing.
    [[nodiscard]] Operand read_handle(const Variable& place) {
        const auto copy = builder_->new_temp();
        builder_->move_wide(copy, place.operand);
        if (place.type == VbType::string && place.fixed > 0 &&
            place.operand.kind != OperandKind::slot) {
            // A field of fixed length that was never set.
            const auto empty = builder_->new_temp();
            builder_->runtime(Service::object_is_null, {copy}, empty);
            const int done = builder_->new_label();
            builder_->branch(Opcode::branch_zero, empty, done);
            program_.strings.push_back(
                std::string(static_cast<std::size_t>(place.fixed), '\0'));
            builder_->move_wide(copy, ir::literal(static_cast<std::int64_t>(
                                          program_.strings.size() - 1U)));
            builder_->place(done);
        } else if (place.type == VbType::variant && place.coerce == 'o') {
            const auto empty = builder_->new_temp();
            builder_->runtime(Service::object_is_null, {copy}, empty);
            const int done = builder_->new_label();
            builder_->branch(Opcode::branch_zero, empty, done);
            builder_->runtime(Service::variant_nothing, {}, copy, true);
            builder_->place(done);
        } else if (place.type == VbType::variant &&
                   zero_kind(place.coerce) != 0) {
            // A Date or Currency field that was never set is a zero.
            const auto empty = builder_->new_temp();
            builder_->runtime(Service::object_is_null, {copy}, empty);
            const int done = builder_->new_label();
            builder_->branch(Opcode::branch_zero, empty, done);
            builder_->runtime(Service::variant_zero,
                              {ir::immediate(zero_kind(place.coerce))}, copy,
                              true);
            builder_->place(done);
        }
        return copy;
    }

    // The place of a field of an object.
    [[nodiscard]] Variable lower_object_field(const Expr& expression) {
        const bool hold_owner = std::exchange(hold_field_owner_, false);
        auto base = lower_expression(*expression.operands[0]);
        if (hold_owner) {
            base = held(base);
        }
        const auto& info = class_of_value(base, expression.at);
        builder_->runtime(Service::object_check, {base.operand});
        for (const auto& field : info.layout.fields) {
            if (field.name == expression.text) {
                return field_place(base, field, expression.at);
            }
        }
        fail("the class '" + info.name + "' has no field '" + expression.text +
                 "'",
             expression.at);
    }

    // The element type of an array handed to the runtime as a Variant.
    [[nodiscard]] static int array_type_code(const Variable& array) {
        return array.type == VbType::variant && array.coerce == 'o'
                   ? 4
                   : array_type_code(array.type);
    }

    [[nodiscard]] static int array_type_code(const VbType type) {
        return type == VbType::byte               ? 2
               : type == VbType::integer          ? 1
               : type == VbType::boolean          ? 3
               : type == VbType::single_precision ? 5
               : type == VbType::long_integer     ? 6
               : type == VbType::double_precision ? 7
               : type == VbType::string           ? 8
               : type == VbType::variant          ? 9
                                                  : 0;
    }

    // An index on a value: the runtime indexes the array or the default
    // member of the object the Variant holds.
    [[nodiscard]] Value index_value(const Value& given,
                                    const std::vector<const Expr*>& indexes,
                                    const Position at) {
        const auto base = to_variant(given, at);
        std::string text = "?wfcarg0 = wfcarg1(";
        std::vector<EngineArgument> list;
        list.push_back(EngineArgument{nullptr, 'i'});
        list.push_back(EngineArgument{nullptr, 'i', base});
        for (std::size_t i = 0; i < indexes.size(); ++i) {
            if (indexes[i] == nullptr) {
                fail("an index cannot be omitted", at);
            }
            text += (i > 0 ? ", wfcarg" : "wfcarg") + std::to_string(i + 2);
            list.push_back(EngineArgument{indexes[i], 'i'});
        }
        text += ")";
        const auto outputs = emit_engine_statement(text, list, at);
        Value result;
        result.type = VbType::variant;
        result.operand = outputs[0];
        return result;
    }

    // A member the class does not have is an error of the program when it
    // runs (438), as in the interpreter.
    [[nodiscard]] static bool member_is_missing(const ClassInfo& info,
                                                const std::string& name) {
        if (info.is_form) {
            return false;
        }
        for (const auto& field : info.layout.fields) {
            if (field.name == name) {
                return false;
            }
        }
        return !info.methods.contains(name) && !info.getters.contains(name) &&
               !info.letters.contains(name) && !info.setters.contains(name);
    }

    [[nodiscard]] Value unsupported_member() {
        builder_->runtime(
            Service::error_raise,
            {ir::immediate(438), ir::immediate(0), ir::immediate(0)});
        return Value{ir::immediate(0), VbType::variant};
    }

    // `obj.Member` read as a value: a field, a Property Get or a Function
    // without arguments.
    [[nodiscard]] Value lower_object_member(const Expr& expression) {
        const auto base = lower_expression(*expression.operands[0]);
        if (late_bound(base)) {
            return late_get(base, expression.text, {}, expression.at);
        }
        if (by_interface(base)) {
            return late_get(base, interface_member(base, expression.text), {},
                            expression.at);
        }
        const auto& info = class_of_value(base, expression.at);
        builder_->runtime(Service::object_check, {base.operand});
        for (const auto& field : info.layout.fields) {
            if (field.name != expression.text) {
                continue;
            }
            const auto place = field_place(base, field, expression.at);
            if (place.is_array) {
                return array_value(place);
            }
            if (place.type == VbType::record) {
                return record_value(place);
            }
            const int cls = place.type == VbType::object ? place.udt : -1;
            if (place.auto_new) {
                ensure_object(place);
            }
            if (is_handle(place.type)) {
                return Value{read_handle(place), place.type, cls,
                             place.coerce == 'o'};
            }
            return Value{place.operand, place.type, cls};
        }
        const Signature* signature = member_signature(info, expression.text);
        if (signature == nullptr && info.is_form) {
            return late_get(form_host(base, info, expression.at),
                            expression.text, {}, expression.at);
        }
        if (signature == nullptr && base.cls >= 0) {
            if (const auto found = class_constant(base.cls, expression.text)) {
                return constant_value(*found, expression.at);
            }
        }
        if (signature == nullptr && member_is_missing(info, expression.text)) {
            return unsupported_member();
        }
        if (signature == nullptr || !signature->is_function) {
            fail("the class '" + info.name + "' has no property or function '" +
                     expression.text + "'",
                 expression.at);
        }
        return emit_call(*signature, expression.text, {}, base.operand, nullptr,
                         expression.at);
    }

    // `obj.Member(args)` or `obj.Member`: a method called for its value or as
    // a statement.
    [[nodiscard]] Value lower_object_call(const Expr& expression,
                                          const bool want_value) {
        const auto base = lower_expression(*expression.operands[0]);
        std::vector<const Expr*> arguments;
        for (std::size_t i = 1; i < expression.operands.size(); ++i) {
            arguments.push_back(expression.operands[i].get());
        }
        return call_member(base, expression.text, arguments, expression.at,
                           want_value);
    }

    [[nodiscard]] Value call_member(const Value& base, const std::string& name,
                                    const std::vector<const Expr*>& arguments,
                                    const Position at, const bool want_value) {
        if (late_bound(base)) {
            return late_get(base, name, arguments, at);
        }
        if (by_interface(base)) {
            const auto& face = classes_[static_cast<std::size_t>(base.cls)];
            bool by_name = true;
            const auto ordered = interface_arguments(
                member_signature(face, name), arguments, by_name);
            return late_get(base, interface_member(base, name), ordered, at,
                            by_name);
        }
        const auto& info = class_of_value(base, at);
        builder_->runtime(Service::object_check, {base.operand});
        const Signature* signature = member_signature(info, name);
        if (signature == nullptr && info.is_form) {
            return late_get(form_host(base, info, at), name, arguments, at);
        }
        if (signature == nullptr) {
            // A field that holds an object with a default member:
            // `obj.Items(i)` is `obj.Items.Item(i)`.
            for (const auto& field : info.layout.fields) {
                if (field.name != name) {
                    continue;
                }
                const auto place = field_place(base, field, at);
                if (place.is_array && !arguments.empty()) {
                    // `obj.Fixed(1)`: an element of an array field.
                    std::vector<ExprPtr> indexes;
                    for (const auto* argument : arguments) {
                        indexes.push_back(clone_expression(argument));
                    }
                    return element_value(place, indexes, at);
                }
                if (place.type == VbType::object && place.udt >= 0 &&
                    !classes_[static_cast<std::size_t>(place.udt)]
                         .default_member.empty()) {
                    if (place.auto_new) {
                        ensure_object(place);
                    }
                    const auto copy = builder_->new_temp();
                    builder_->move_wide(copy, place.operand);
                    return call_member(
                        Value{copy, VbType::object, place.udt},
                        classes_[static_cast<std::size_t>(place.udt)]
                            .default_member,
                        arguments, at, want_value);
                }
                if (place.type == VbType::variant) {
                    if (arguments.empty()) {
                        break;
                    }
                    // `obj.Any(1)`: an element of the array it holds, or the
                    // default member of the object.
                    const auto copy = builder_->new_temp();
                    builder_->move_wide(copy, place.operand);
                    return index_value(Value{copy, VbType::variant}, arguments,
                                       at);
                }
            }
            if (member_is_missing(info, name)) {
                return unsupported_member();
            }
            fail("the class '" + info.name + "' has no method '" + name + "'",
                 at);
        }
        if (want_value && !signature->is_function) {
            fail("'" + name + "' is a Sub and has no value", at);
        }
        if (signature->parameters.empty() && !arguments.empty() &&
            signature->is_function) {
            // `p.Kids(1)`: the member without parameters, then the index.
            return index_value(
                emit_call(*signature, name, {}, base.operand, nullptr, at),
                arguments, at);
        }
        return emit_call(*signature, name, arguments, base.operand, nullptr,
                         at);
    }

    // Whether the expression is `Name(...)` inside the function Name: with a
    // list, `Name()` too, the name calls the function again; alone it is the
    // variable of its result (measured in VB6).
    [[nodiscard]] bool calls_itself(const Expr& expression) const {
        return expression.kind == ExprKind::call && result_variable_ &&
               current_ != nullptr && expression.text == current_->name &&
               !locals_.contains(expression.text) &&
               (!expression.operands.empty() || !result_variable_->is_array);
    }

    // `x(args)` where x is an object whose class has a default member.
    [[nodiscard]] std::optional<Value> lower_default_call(
        const Expr& expression) {
        if (!has_variable(expression.text) || calls_itself(expression) ||
            find_array(expression.text).has_value()) {
            return std::nullopt;
        }
        const auto variable = find_variable(expression.text, expression.at);
        if (variable.type != VbType::object || variable.udt < 0 ||
            classes_[static_cast<std::size_t>(variable.udt)]
                .default_member.empty()) {
            return std::nullopt;
        }
        Expr name;
        name.kind = ExprKind::name;
        name.text = expression.text;
        name.at = expression.at;
        const auto base = lower_expression(name);
        std::vector<const Expr*> arguments;
        for (const auto& argument : expression.operands) {
            arguments.push_back(argument.get());
        }
        return call_member(
            base,
            classes_[static_cast<std::size_t>(variable.udt)].default_member,
            arguments, expression.at, true);
    }

    // A call to a method of the class being compiled.
    [[nodiscard]] const Signature* own_member(const std::string& name) const {
        if (current_class_ < 0 || local_constants_.contains(name) ||
            has_variable(name)) {
            return nullptr;
        }
        return member_signature(
            classes_[static_cast<std::size_t>(current_class_)], name);
    }

    [[nodiscard]] Value lower_new(const Expr& expression) {
        const auto known = class_index_.find(expression.text);
        if (known == class_index_.end() ||
            classes_[static_cast<std::size_t>(known->second)].is_form) {
            // An instance of a form, or of a class of the engine, is made by
            // the engine.
            Value host;
            host.type = VbType::variant;
            host.operand = new_owned_variant();
            builder_->runtime(Service::host_new,
                              {name_literal(expression.text)}, host.operand,
                              true);
            return host;
        }
        const int cls = known->second;
        Value result;
        result.type = VbType::object;
        result.cls = cls;
        result.operand = new_owned_object();
        builder_->call(result.operand,
                       classes_[static_cast<std::size_t>(cls)].new_function, {},
                       true);
        return result;
    }

    // The class of the runtime that `As New` names, or nothing.
    [[nodiscard]] static std::string new_class_of(
        const Declaration& declaration) {
        return declaration.is_new && declaration.type == VbType::variant
                   ? declaration.type_name
                   : std::string{};
    }

    // `Dim x As New Class`: the object is made when the variable is used and
    // holds none.
    void ensure_object(const Variable& variable) {
        if (!variable.new_class.empty() || variable.object_cls >= 0) {
            // An object of the runtime, or one of the project that a record
            // holds as a Variant.
            const auto held_now = builder_->new_temp();
            builder_->move_wide(held_now, variable.operand);
            const auto none = builder_->new_temp();
            builder_->runtime(Service::variant_is, {held_now, ir::immediate(0)},
                              none);
            // Released with the statement, also where it was not made.
            const auto made = builder_->new_temp();
            builder_->move_wide(made, ir::immediate(0));
            pending_.push_back(Owned{made, Service::variant_release});
            const auto object = builder_->new_temp();
            if (variable.new_class.empty()) {
                builder_->move_wide(object, ir::immediate(0));
                pending_.push_back(Owned{object, Service::object_release});
            }
            const int ready = builder_->new_label();
            builder_->branch(Opcode::branch_zero, none, ready);
            if (variable.new_class.empty()) {
                builder_->call(
                    object,
                    classes_[static_cast<std::size_t>(variable.object_cls)]
                        .new_function,
                    {}, true);
                builder_->runtime(Service::variant_from_object, {object}, made,
                                  true);
            } else {
                builder_->runtime(Service::host_new,
                                  {name_literal(variable.new_class)}, made,
                                  true);
            }
            builder_->runtime(Service::variant_assign,
                              {address_of(variable.operand), made});
            builder_->place(ready);
            return;
        }
        if (variable.udt < 0) {
            return;
        }
        const auto created = builder_->new_temp();
        builder_->move_wide(created, ir::immediate(0));
        pending_.push_back(Owned{created, Service::object_release});
        const auto empty = builder_->new_temp();
        const auto handle = builder_->new_temp();  // handles go through a slot
        builder_->move_wide(handle, variable.operand);
        builder_->runtime(Service::object_is_null, {handle}, empty);
        const int done = builder_->new_label();
        builder_->branch(Opcode::branch_zero, empty, done);
        builder_->call(
            created,
            classes_[static_cast<std::size_t>(variable.udt)].new_function, {},
            true);
        builder_->runtime(Service::object_assign,
                          {address_of(variable.operand), created});
        builder_->place(done);
    }

    // The field of a class that `obj.Field` names, or none.
    [[nodiscard]] const FieldInfo* object_field_of(const Expr& expression) {
        int cls = -1;
        if (expression.kind != ExprKind::member ||
            !object_class_of(*expression.operands[0], cls) || cls < 0) {
            return nullptr;
        }
        const auto& info = classes_[static_cast<std::size_t>(cls)];
        if (info.letters.contains(expression.text)) {
            return nullptr;
        }
        for (const auto& field : info.layout.fields) {
            if (field.name == expression.text) {
                return &field;
            }
        }
        return nullptr;
    }

    // `obj.Member = value`: a field, or Property Let.
    void lower_object_assignment(const Stmt& statement) {
        const Expr& target = *statement.target;
        if (const auto* field = object_field_of(target);
            field != nullptr && field->type == VbType::object &&
            !field->is_array && field->udt >= 0 &&
            !classes_[static_cast<std::size_t>(field->udt)]
                 .default_member.empty()) {
            // `obj.Field = value`: the default member of what it holds.
            assign_default_member(clone_expression(&target), field->udt,
                                  statement);
            return;
        }
        const auto value =
            held_for_target(lower_expression(*statement.expr), target);
        const auto base = lower_expression(*target.operands[0]);
        std::vector<const Expr*> arguments;
        for (std::size_t i = 1; i < target.operands.size(); ++i) {
            arguments.push_back(target.operands[i].get());
        }
        if (late_bound(base)) {
            late_put(base, target.text, arguments, value, false, statement.at);
            return;
        }
        if (by_interface(base)) {
            const auto& face = classes_[static_cast<std::size_t>(base.cls)];
            const auto found = face.letters.find(target.text);
            bool by_name = true;
            const auto ordered = interface_arguments(
                found != face.letters.end() ? &found->second : nullptr,
                arguments, by_name);
            late_put(base, interface_member(base, target.text), ordered, value,
                     false, statement.at, by_name);
            return;
        }
        const auto& info = class_of_value(base, statement.at);
        builder_->runtime(Service::object_check, {base.operand});
        if (const auto found = info.letters.find(target.text);
            found != info.letters.end()) {
            static_cast<void>(emit_call(found->second, target.text, arguments,
                                        base.operand, &value, statement.at));
            return;
        }
        if (target.kind == ExprKind::member) {
            for (const auto& field : info.layout.fields) {
                if (field.name == target.text) {
                    const auto place = field_place(base, field, statement.at);
                    if (place.type == VbType::record && !place.is_array) {
                        copy_record(
                            place, record_place(value, place.udt, statement.at),
                            statement.at);
                        return;
                    }
                    store_value(place, let_value(place, value, statement.at),
                                statement.at);
                    return;
                }
            }
        }
        if (info.is_form) {
            late_put(form_host(base, info, statement.at), target.text,
                     arguments, value, false, statement.at);
            return;
        }
        if (target.kind == ExprKind::member) {
            // Not a field and no Property Let: an error when it runs (438).
            static_cast<void>(unsupported_member());
            return;
        }
        fail("the class '" + info.name + "' has no field or Property Let '" +
                 target.text + "'",
             statement.at);
    }

    // `Set target = value`.
    void lower_set(const Stmt& statement) {
        const Expr& target = *statement.target;
        const bool has_setter =
            current_class_ >= 0 && class_declares(current_class_, target.text)
                ? classes_[static_cast<std::size_t>(current_class_)]
                      .setters.contains(target.text)
                : module_object_setters_.contains(target.text);
        if (target.kind == ExprKind::index_of ||
            indexes_variant_field(target) ||
            (gives_indexed(target) && !has_setter)) {
            lower_index_assignment(statement);
            return;
        }
        auto value = lower_expression(*statement.expr);
        if (value.type != VbType::object && value.type != VbType::variant) {
            fail("Set needs an object", statement.at);
        }
        if (target.kind == ExprKind::member ||
            target.kind == ExprKind::member_call) {
            value = held_for_target(value, target);
        } else if (!std::all_of(target.operands.begin(), target.operands.end(),
                                [&](const ExprPtr& index) {
                                    return is_inert(index.get());
                                })) {
            value = held(value);
        }
        if (target.kind == ExprKind::name && !has_variable(target.text) &&
            target.text == "printer" &&
            options_.host_globals.contains(target.text)) {
            // `Set Printer = Printers(i)`: the shared runtime's Printer.
            EngineArgument argument;
            argument.value = value;
            static_cast<void>(emit_engine_statement(
                "Set " + target.text + " = wfcarg0", {argument}, statement.at));
            return;
        }
        if (current_class_ >= 0 && !has_variable(target.text) &&
            (target.kind == ExprKind::name || target.kind == ExprKind::call)) {
            const auto& setters =
                classes_[static_cast<std::size_t>(current_class_)].setters;
            if (const auto found = setters.find(target.text);
                found != setters.end()) {
                // A Property Set of the class itself: `Set Place = object`.
                std::vector<const Expr*> arguments;
                for (const auto& index : target.operands) {
                    arguments.push_back(index.get());
                }
                static_cast<void>(emit_call(found->second, target.text,
                                            arguments, me_, &value,
                                            statement.at));
                return;
            }
        }
        if ((target.kind == ExprKind::name || target.kind == ExprKind::call) &&
            is_host_member(target.text) && !has_variable(target.text)) {
            // `Set Font = f`: a property of the form.
            std::vector<const Expr*> indexes;
            for (const auto& index : target.operands) {
                indexes.push_back(index.get());
            }
            late_put(host_of_me(statement.at), target.text, indexes, value,
                     true, statement.at);
            return;
        }
        if ((target.kind == ExprKind::name || target.kind == ExprKind::call) &&
            !has_variable(target.text) && !hides_module_name(target.text)) {
            if (const auto found = module_object_setters_.find(target.text);
                found != module_object_setters_.end()) {
                // A Property Set of a standard module.
                std::vector<const Expr*> arguments;
                for (const auto& index : target.operands) {
                    arguments.push_back(index.get());
                }
                static_cast<void>(emit_call(found->second, target.text,
                                            arguments, std::nullopt, &value,
                                            statement.at));
                return;
            }
        }
        if (target.kind == ExprKind::member ||
            target.kind == ExprKind::member_call) {
            if (!is_record_place(*target.operands[0])) {
                const auto base = lower_expression(*target.operands[0]);
                if (late_bound(base) || by_interface(base)) {
                    std::vector<const Expr*> arguments;
                    for (std::size_t i = 1; i < target.operands.size(); ++i) {
                        arguments.push_back(target.operands[i].get());
                    }
                    bool by_name = true;
                    if (by_interface(base)) {
                        const auto& face =
                            classes_[static_cast<std::size_t>(base.cls)];
                        const auto found = face.setters.find(target.text);
                        arguments = interface_arguments(
                            found != face.setters.end() ? &found->second
                                                        : nullptr,
                            arguments, by_name);
                    }
                    late_put(base,
                             by_interface(base)
                                 ? interface_member(base, target.text)
                                 : target.text,
                             arguments, value, true, statement.at, by_name);
                    return;
                }
                const auto& info = class_of_value(base, statement.at);
                builder_->runtime(Service::object_check, {base.operand});
                if (const auto found = info.setters.find(target.text);
                    found != info.setters.end()) {
                    std::vector<const Expr*> arguments;
                    for (std::size_t i = 1; i < target.operands.size(); ++i) {
                        arguments.push_back(target.operands[i].get());
                    }
                    static_cast<void>(emit_call(found->second, target.text,
                                                arguments, base.operand, &value,
                                                statement.at));
                    return;
                }
                for (const auto& field : info.layout.fields) {
                    if (field.name == target.text &&
                        target.kind == ExprKind::member) {
                        auto place = field_place(base, field, statement.at);
                        if (field.with_events) {
                            // Set from outside: the owner of the field
                            // listens to the new object.
                            place.event_prefix = field.name + "_";
                        }
                        assign_object(place, value, statement.at,
                                      &base.operand);
                        return;
                    }
                }
                if (info.is_form) {
                    std::vector<const Expr*> indexes;
                    for (std::size_t i = 1; i < target.operands.size(); ++i) {
                        indexes.push_back(target.operands[i].get());
                    }
                    late_put(form_host(base, info, statement.at), target.text,
                             indexes, value, true, statement.at);
                    return;
                }
                fail("the class '" + info.name + "' has no object field or " +
                         "Property Set '" + target.text + "'",
                     statement.at);
            }
        }
        if (target.kind == ExprKind::call && has_variable(target.text)) {
            const auto holder = find_variable(target.text, target.at);
            if (!holder.is_array &&
                (holder.type == VbType::variant ||
                 (holder.type == VbType::object && holder.udt < 0))) {
                // `Set d("key") = obj` on an object of the runtime, or on the
                // array a Variant holds, which then gets that array back.
                std::string text = "Set wfcarg1(";
                std::vector<EngineArgument> list;
                Expr self;
                self.kind = ExprKind::name;
                self.text = target.text;
                self.at = target.at;
                list.push_back(EngineArgument{nullptr, 'i'});
                list.push_back(EngineArgument{
                    &self,
                    holder.type == VbType::variant && holder.coerce == '\0'
                        ? 'b'
                        : 'i'});
                for (std::size_t i = 0; i < target.operands.size(); ++i) {
                    if (!target.operands[i]) {
                        fail("an index cannot be omitted", statement.at);
                    }
                    text +=
                        (i > 0 ? ", wfcarg" : "wfcarg") + std::to_string(i + 2);
                    list.push_back(
                        EngineArgument{target.operands[i].get(), 'i'});
                }
                text += ") = wfcarg" + std::to_string(list.size());
                list.push_back(EngineArgument{nullptr, 'i',
                                              to_variant(value, statement.at)});
                static_cast<void>(
                    emit_engine_statement(text, list, statement.at));
                return;
            }
        }
        assign_object(lower_place(target), value, statement.at);
    }

    // `owner`: the object whose field `place` is when that is not Me (a field
    // set from outside the class).
    void assign_object(const Variable& place, const Value& given,
                       const Position at, const Operand* owner = nullptr) {
        Value value = given;
        if (given.type == VbType::variant) {
            // Set takes only objects: error 424, 13 for a Variant.
            const bool object =
                place.type == VbType::object || place.coerce == 'o';
            value.operand = new_owned_variant();
            builder_->runtime(Service::variant_set,
                              {given.operand, ir::immediate(object ? 424 : 13)},
                              value.operand, true);
        }
        const Operand listener = owner != nullptr ? *owner : me_;
        const bool can_listen = owner != nullptr || current_class_ >= 0;
        if (place.type == VbType::variant) {
            if (place.object_cls >= 0) {
                // A field of a record, declared as a class of the project.
                require_class(place.object_cls,
                              value.type == VbType::variant
                                  ? from_variant(value, VbType::object, at)
                                  : value,
                              at);
            }
            const auto boxed =
                with_interface(to_variant(value, at), place.com_class);
            check_lent(place, boxed.operand, -3);
            const bool listening = !place.event_prefix.empty() && can_listen;
            if (listening) {
                // WithEvents on an object of the runtime (COM, controls).
                const auto old = builder_->new_temp();
                builder_->move_wide(old, place.operand);
                builder_->runtime(Service::engine_events_detach, {old});
            }
            builder_->runtime(Service::variant_assign,
                              {address_of(place.operand), boxed.operand});
            if (listening) {
                const auto now = builder_->new_temp();
                builder_->move_wide(now, place.operand);
                builder_->runtime(
                    Service::engine_events_attach,
                    {now, listener, name_literal(place.event_prefix)});
            }
            return;
        }
        if (place.type != VbType::object) {
            fail("Set needs an object variable", at);
        }
        const auto object = value.type == VbType::variant
                                ? from_variant(value, VbType::object, at)
                                : value;
        require_class(place.udt, object, at);
        if (!place.event_prefix.empty() && can_listen) {
            // WithEvents: this object stops listening to the one it held and
            // listens to the new one.
            const auto prefix = name_literal(place.event_prefix);
            const auto old = builder_->new_temp();
            builder_->move_wide(old, place.operand);
            builder_->runtime(Service::events_detach, {old, listener, prefix});
            builder_->runtime(Service::object_assign,
                              {address_of(place.operand), object.operand});
            const auto now = builder_->new_temp();
            builder_->move_wide(now, place.operand);
            builder_->runtime(Service::events_attach, {now, listener, prefix});
            return;
        }
        builder_->runtime(Service::object_assign,
                          {address_of(place.operand), object.operand});
    }

    // ----- Variants (ADR-0009) ---------------------------------------------

    // A typed value boxed as a Variant (a temporary owned by the statement); a
    // Variant stays as it is.
    [[nodiscard]] Value to_variant(const Value& value, const Position at) {
        if (value.type == VbType::variant) {
            return value;
        }
        Value result;
        result.type = VbType::variant;
        result.operand = new_owned_variant();
        switch (value.type) {
            case VbType::long_integer:
                builder_->runtime(Service::variant_from_long, {value.operand},
                                  result.operand, true);
                break;
            case VbType::integer:
                builder_->runtime(Service::variant_from_integer,
                                  {value.operand}, result.operand, true);
                break;
            case VbType::boolean:
                builder_->runtime(Service::variant_from_boolean,
                                  {value.operand}, result.operand, true);
                break;
            case VbType::byte:
                builder_->runtime(Service::variant_from_byte, {value.operand},
                                  result.operand, true);
                break;
            case VbType::single_precision:
                builder_->runtime(Service::variant_from_single, {value.operand},
                                  result.operand, true, 1U);
                break;
            case VbType::double_precision:
                builder_->runtime(Service::variant_from_double, {value.operand},
                                  result.operand, true, 1U);
                break;
            case VbType::string:
                builder_->runtime(Service::variant_from_string, {value.operand},
                                  result.operand, true);
                break;
            case VbType::object:
                builder_->runtime(Service::variant_from_object, {value.operand},
                                  result.operand, true);
                break;
            case VbType::record:
                // A value the runtime builds from the record.
                builder_->runtime(
                    Service::udt_to_engine,
                    {ir::literal(record_descriptor(value.cls)), value.operand},
                    result.operand, true);
                break;
            default:
                fail("this value cannot be stored in a Variant", at);
        }
        return result;
    }

    // A typed value from a Variant, converted as an assignment would.
    [[nodiscard]] Value from_variant(const Value& value, const VbType to,
                                     const Position at) {
        Value result;
        result.type = to;
        switch (to) {
            case VbType::long_integer:
            case VbType::integer:
            case VbType::byte:
            case VbType::boolean: {
                result.operand = builder_->new_temp();
                builder_->runtime(to == VbType::boolean
                                      ? Service::variant_to_boolean
                                      : Service::variant_to_long,
                                  {value.operand}, result.operand);
                if (to == VbType::integer || to == VbType::byte) {
                    const auto narrow = builder_->new_temp();
                    builder_->emit(
                        Opcode::narrow, narrow, result.operand, {},
                        to == VbType::byte ? Check::byte : Check::none);
                    result.operand = narrow;
                }
                return result;
            }
            case VbType::single_precision:
            case VbType::double_precision: {
                result.operand = builder_->new_temp();
                builder_->runtime(Service::variant_to_double, {value.operand},
                                  result.operand, false, 0U, true);
                if (to == VbType::single_precision) {
                    const auto rounded = builder_->new_temp();
                    builder_->emit(Opcode::round_single, rounded,
                                   result.operand);
                    result.operand = rounded;
                }
                return result;
            }
            case VbType::string:
                result.operand = new_owned_string();
                builder_->runtime(Service::variant_to_string, {value.operand},
                                  result.operand, true);
                return result;
            case VbType::object:
                result.operand = new_owned_object();
                result.cls = -1;
                builder_->runtime(Service::variant_to_object, {value.operand},
                                  result.operand, true);
                return result;
            default:
                fail("a Variant cannot be converted to this type yet", at);
        }
    }

    // `left op right` where an operand is a Variant: the engine decides.
    [[nodiscard]] Value variant_operation(const std::string& op,
                                          const Value& left, const Value& right,
                                          const Position at,
                                          const bool select_case = false,
                                          const bool left_typed = false,
                                          const bool right_typed = false) {
        static const std::map<std::string, ir::VariantOp> codes = {
            {"+", ir::VariantOp::add},
            {"-", ir::VariantOp::subtract},
            {"*", ir::VariantOp::multiply},
            {"/", ir::VariantOp::divide},
            {"\\", ir::VariantOp::integer_divide},
            {"mod", ir::VariantOp::modulo},
            {"&", ir::VariantOp::concatenate},
            {"^", ir::VariantOp::power},
            {"=", ir::VariantOp::equal},
            {"<>", ir::VariantOp::not_equal},
            {"<", ir::VariantOp::less},
            {">", ir::VariantOp::greater},
            {"<=", ir::VariantOp::less_equal},
            {">=", ir::VariantOp::greater_equal},
            {"and", ir::VariantOp::logical_and},
            {"or", ir::VariantOp::logical_or},
            {"xor", ir::VariantOp::logical_xor},
            {"eqv", ir::VariantOp::equivalence},
            {"imp", ir::VariantOp::implication},
            {"like", ir::VariantOp::like},
        };
        const auto found = codes.find(op);
        if (found == codes.end()) {
            fail("the operator " + op + " is not compiled for Variants yet",
                 at);
        }
        const auto a = to_variant(left, at);
        const auto b = to_variant(right, at);
        Value result;
        result.type = VbType::variant;
        result.operand = new_owned_variant();
        // A comparison follows the Option Compare of the module (bits 11
        // and 12: given, and Text).
        const bool comparison =
            (found->second >= ir::VariantOp::equal &&
             found->second <= ir::VariantOp::greater_equal) ||
            found->second == ir::VariantOp::like;
        const auto flags =
            static_cast<std::int64_t>(found->second) |
            (left.type == VbType::variant && !left_typed ? 0x100 : 0) |
            (right.type == VbType::variant && !right_typed ? 0x200 : 0) |
            (select_case ? 0x400 : 0) |
            (select_case || comparison ? 0x1000 : 0) |
            ((select_case || comparison) && text_compare_at(at) ? 0x800 : 0);
        builder_->runtime(Service::variant_binary,
                          {ir::immediate(flags), a.operand, b.operand},
                          result.operand, true);
        return result;
    }

    // A function of the VBA library called through the shared runtime: the
    // arguments are Variants and so is the result.
    [[nodiscard]] Value lower_library_call(
        const std::string& name, const std::vector<ExprPtr>& arguments,
        const Position at) {
        bool omitted = false;
        for (const auto& argument : arguments) {
            omitted = omitted || !argument;
        }
        if (omitted) {
            // The runtime gives an omitted argument its default: it runs
            // the call as written.
            std::string text = "wfcarg0 = " + name + "(";
            std::vector<EngineArgument> list;
            list.push_back(EngineArgument{nullptr, 'i', std::nullopt});
            for (std::size_t i = 0; i < arguments.size(); ++i) {
                if (i > 0) {
                    text += ", ";
                }
                if (arguments[i]) {
                    text += "wfcarg" + std::to_string(i + 1);
                    list.push_back(
                        EngineArgument{arguments[i].get(), 'i', std::nullopt});
                } else {
                    list.push_back(EngineArgument{nullptr, 'i', std::nullopt});
                }
            }
            text += ")";
            const auto outputs = emit_engine_statement(text, list, at);
            Value result;
            result.type = VbType::variant;
            result.operand = outputs[0];
            return result;
        }
        std::vector<const Expr*> pointers;
        for (const auto& argument : arguments) {
            pointers.push_back(argument.get());
        }
        return emit_library_call(name, box_arguments(pointers, at), at);
    }

    // The handles of boxed arguments in consecutive slots, as the services
    // read them: upwards in memory, which is downwards in slot numbers. The
    // result is the address of the first (or 0 for none).
    [[nodiscard]] Operand argument_block(
        const std::vector<Value>& boxed,
        std::vector<Operand>* slots_out = nullptr) {
        const std::size_t count = boxed.size();
        std::vector<Operand> slots;
        if (slots_out != nullptr && count > 0) {
            // The runtime releases and replaces the handle in each slot, so
            // each one owns its handle, also when two refer to one value.
            slots = take_hold(Service::variant_release, count);
            *slots_out = slots;
            for (std::size_t i = 0; i < count; ++i) {
                builder_->runtime(
                    Service::variant_assign,
                    {address_of(slots[count - 1 - i]), boxed[i].operand});
            }
        } else {
            for (std::size_t i = 0; i < count; ++i) {
                slots.push_back(builder_->new_temp());
            }
            for (std::size_t i = 0; i < count; ++i) {
                builder_->move_wide(slots[count - 1 - i], boxed[i].operand);
            }
        }
        Operand block = ir::immediate(0);
        if (count > 0) {
            block = builder_->new_temp();
            builder_->emit(Opcode::address, block, slots[count - 1]);
        }
        return block;
    }

    // `at` (when given) is the place of the call: the functions that compare
    // Strings follow the Option Compare of the module that calls them, which
    // the runtime is told in a mark before the name ("\001T" or "\001B").
    [[nodiscard]] Value emit_library_call(const std::string& name,
                                          const std::vector<Value>& boxed,
                                          const Position at = Position{}) {
        const std::size_t count = boxed.size();
        const Operand block = argument_block(boxed);
        static const std::set<std::string> comparing = {
            "instr", "instrrev", "strcomp", "replace", "split", "filter"};
        std::string mark;
        if (at.line > 0 && comparing.contains(name)) {
            mark = text_compare_at(at) ? "\001T" : "\001B";
        }
        program_.strings.push_back(mark + name);
        const auto literal = ir::literal(
            static_cast<std::int64_t>(program_.strings.size() - 1U));
        Value result;
        result.type = VbType::variant;
        result.operand = new_owned_variant();
        builder_->runtime(
            Service::variant_call,
            {literal, ir::immediate(static_cast<std::int64_t>(count)), block},
            result.operand, true);
        return result;
    }

    // `TypeOf x Is Class`.
    [[nodiscard]] Value lower_type_of(const Expr& expression) {
        auto operand = lower_expression(*expression.operands[0]);
        if (expression.text != "object" &&
            !class_index_.contains(expression.text)) {
            // A class of the runtime (`TypeOf c Is TextBox`): it answers.
            std::vector<EngineArgument> list;
            list.push_back(EngineArgument{nullptr, 'i'});
            list.push_back(EngineArgument{nullptr, 'i',
                                          to_variant(operand, expression.at)});
            const auto outputs = emit_engine_statement(
                "wfcarg0 = TypeOf wfcarg1 Is " + expression.text, list,
                expression.at);
            Value answer;
            answer.type = VbType::variant;
            answer.operand = outputs[0];
            return from_variant(answer, VbType::boolean, expression.at);
        }
        if (operand.type == VbType::variant) {
            operand = from_variant(operand, VbType::object, expression.at);
        }
        if (operand.type != VbType::object) {
            fail("TypeOf needs an object", expression.at);
        }
        Value result;
        result.type = VbType::boolean;
        result.operand = builder_->new_temp();
        if (expression.text == "object") {
            const auto empty = builder_->new_temp();
            builder_->runtime(Service::object_is_null, {operand.operand},
                              empty);
            builder_->emit(Opcode::bit_not, result.operand, empty);
            return result;
        }
        const int cls = find_class(expression.text, expression.at);
        if (operand.cls >= 0 && operand.cls == cls) {
            // An object of the class itself, or of a subtype in the interface
            // sense: any object that is set.
            if (classes_[static_cast<std::size_t>(cls)].is_interface) {
                const auto empty = builder_->new_temp();
                builder_->runtime(Service::object_is_null, {operand.operand},
                                  empty);
                builder_->emit(Opcode::bit_not, result.operand, empty);
                return result;
            }
        }
        builder_->runtime(
            Service::object_is_class,
            {operand.operand,
             ir::literal(classes_[static_cast<std::size_t>(cls)].record)},
            result.operand);
        return result;
    }

    // A statement the shared runtime runs with the values of its arguments;
    // the arguments that are read and written come back into their places.
    // An argument of a statement the shared runtime runs: an expression (null
    // for an empty Variant) and how it is passed: 'i' in, 'b' both ways (a
    // variable that gets its value back).
    struct EngineArgument final {
        const Expr* expr{};
        char mode{'i'};
        std::optional<Value> value;  // already lowered (a record's value)
        // An array, taken when all the other arguments have their values.
        std::optional<ArrayArgument> array{};
    };

    // `bytes`, `bytes()` or `record.bytes` naming a whole array whose
    // elements the runtime holds with the same width as on disk (Byte,
    // Integer, Long, Boolean, Double); nothing for anything else.
    [[nodiscard]] std::optional<Variable> whole_array_of(const Expr& expression,
                                                         const Position at) {
        const auto fits = [](const VbType type) {
            return type == VbType::byte || type == VbType::integer ||
                   type == VbType::long_integer || type == VbType::boolean ||
                   type == VbType::double_precision;
        };
        const bool bare =
            expression.kind == ExprKind::name ||
            (expression.kind == ExprKind::call && expression.operands.empty());
        if (!bare && !expression.parenthesized && names_array(expression) &&
            fits(place_type_of(expression))) {
            return lower_place(expression);  // in a record
        }
        if (!bare || expression.parenthesized ||
            !has_variable(expression.text)) {
            return std::nullopt;
        }
        const auto variable = find_variable(expression.text, at);
        if (!variable.is_array || !fits(variable.type)) {
            return std::nullopt;
        }
        return variable;
    }

    // `ws.GetData bytes`: the array takes what the member left.
    void take_array_back(const Expr& argument, const Operand& after,
                         const Position at) {
        if (const auto array = array_taken_back(argument, at)) {
            builder_->runtime(Service::array_from_variant,
                              {address_of(array->operand), after,
                               ir::immediate(array->type == VbType::byte
                                                 ? 7
                                                 : element_kind(array->type))});
        }
    }

    // The array variable that takes back what a late-bound member left.
    [[nodiscard]] std::optional<Variable> array_taken_back(
        const Expr& expression, const Position at) {
        if (!expression.parenthesized && names_array(expression)) {
            const auto type = place_type_of(expression);
            if (type == VbType::string || type == VbType::single_precision ||
                type == VbType::variant) {
                const auto array = lower_place(expression);
                return type != VbType::variant || array.coerce == char{}
                           ? std::optional<Variable>(array)
                           : std::nullopt;
            }
        }
        return whole_array_of(expression, at);
    }

    void lower_engine_statement(const Stmt& statement) {
        std::vector<EngineArgument> list;
        for (std::size_t i = 0; i < statement.items.size(); ++i) {
            list.push_back(EngineArgument{statement.items[i].get(),
                                          statement.separators[i]});
        }
        static_cast<void>(
            emit_engine_statement(statement.text, list, statement.at));
    }

    // Runs the statement `text` in the shared runtime with the arguments as
    // wfcarg0, wfcarg1, ...; returns the slots that hold the values the
    // arguments have afterwards (owned Variants), in order. `before_places`
    // gets them before the arguments that are read and written do: those may
    // lie in what it fills.
    struct NothingBefore final {
        void operator()(const std::vector<Operand>& /*results*/) const {}
    };
    template <typename BeforePlaces = NothingBefore>
    [[nodiscard]] std::vector<Operand> emit_engine_statement(
        const std::string& text, const std::vector<EngineArgument>& list,
        const Position at, const BeforePlaces& before_places = {}) {
        const std::size_t count = list.size();
        std::vector<Operand> inputs;
        std::vector<Operand> outputs;
        // Each block is made of consecutive slots.
        for (std::size_t i = 0; i < count; ++i) {
            inputs.push_back(builder_->new_temp());
        }
        for (std::size_t i = 0; i < count; ++i) {
            outputs.push_back(builder_->new_temp());
        }
        std::vector<std::optional<Variable>> places(count);
        std::int64_t variant_mask = 0;
        struct RecordBack final {
            std::size_t index;
            int descriptor;
            Operand pointer;
        };
        std::vector<RecordBack> record_backs;
        struct ArrayBack final {
            std::size_t index;
            Variable variable;
        };
        std::vector<ArrayBack> array_backs;
        for (std::size_t i = 0; i < count; ++i) {
            Value boxed;
            if (!list[i].value.has_value() && list[i].expr != nullptr) {
                if (const auto array = whole_array_of(*list[i].expr, at)) {
                    // `Get #f, , bytes()`: the runtime gets the array itself
                    // (no Variant, so no type tag is read or written), and an
                    // array that is read gets the elements back.
                    const auto handle = builder_->new_temp();
                    builder_->move_wide(handle, array->operand);
                    boxed.type = VbType::variant;
                    boxed.operand = new_owned_variant();
                    builder_->runtime(
                        Service::array_to_variant,
                        {handle, ir::immediate(array_type_code(array->type))},
                        boxed.operand, true);
                    if (list[i].mode == 'b') {
                        array_backs.push_back(ArrayBack{i, *array});
                    }
                    builder_->move_wide(inputs[count - 1 - i], boxed.operand);
                    builder_->move_wide(outputs[count - 1 - i],
                                        ir::immediate(0));
                    pending_.push_back(Owned{outputs[count - 1 - i],
                                             Service::variant_release});
                    continue;
                }
            }
            if (!list[i].value.has_value() && list[i].expr != nullptr &&
                (list[i].mode == 'b' || list[i].mode == 'i') &&
                place_type_of(*list[i].expr) == VbType::record &&
                !names_array(*list[i].expr)) {
                // A record: the runtime gets a value built from it, and a
                // record that is read gets its fields back.
                const auto place = lower_place(*list[i].expr);
                const auto descriptor = record_descriptor(place.udt);
                const auto pointer = struct_pointer(place);
                boxed.type = VbType::variant;
                boxed.operand = new_owned_variant();
                builder_->runtime(Service::udt_to_engine,
                                  {ir::literal(descriptor), pointer},
                                  boxed.operand, true);
                if (list[i].mode == 'b') {
                    record_backs.push_back(RecordBack{i, descriptor, pointer});
                }
                builder_->move_wide(inputs[count - 1 - i], boxed.operand);
                builder_->move_wide(outputs[count - 1 - i], ir::immediate(0));
                pending_.push_back(
                    Owned{outputs[count - 1 - i], Service::variant_release});
                continue;
            }
            if (list[i].array.has_value()) {
                variant_mask |= std::int64_t{1} << i;
                builder_->move_wide(outputs[count - 1 - i], ir::immediate(0));
                pending_.push_back(
                    Owned{outputs[count - 1 - i], Service::variant_release});
                continue;
            }
            if (list[i].value.has_value()) {
                boxed = *list[i].value;
                variant_mask |= std::int64_t{1} << i;
            } else if (list[i].expr == nullptr) {
                // An empty Variant: the statement fills it.
                variant_mask |= std::int64_t{1} << i;
                boxed.type = VbType::variant;
                boxed.operand = ir::immediate(0);
            } else if (list[i].mode == 'b') {
                const auto place = lower_place(*list[i].expr);
                if (place.type == VbType::record || place.is_array ||
                    place.type == VbType::object) {
                    fail("this variable cannot be read from a file here", at);
                }
                places[i] = place;
                if (place.type == VbType::variant && place.coerce == '\0') {
                    variant_mask |= std::int64_t{1} << i;
                }
                Value current;
                current.type = place.type;
                current.operand = place.operand;
                if (is_handle(place.type)) {
                    const auto copy = builder_->new_temp();
                    builder_->move_wide(copy, place.operand);
                    current.operand = copy;
                }
                boxed = to_variant(current, at);
            } else {
                const auto value = lower_expression(*list[i].expr);
                if (value.type == VbType::variant &&
                    !is_typed_variant(*list[i].expr)) {
                    variant_mask |= std::int64_t{1} << i;
                }
                boxed = to_variant(value, at);
            }
            if (!std::all_of(list.begin() + static_cast<std::ptrdiff_t>(i) + 1,
                             list.end(), [&](const EngineArgument& later) {
                                 return later.value.has_value() ||
                                        is_inert(later.expr);
                             })) {
                boxed = held(boxed);
            }
            builder_->move_wide(inputs[count - 1 - i], boxed.operand);
            builder_->move_wide(outputs[count - 1 - i], ir::immediate(0));
            pending_.push_back(
                Owned{outputs[count - 1 - i], Service::variant_release});
        }
        for (std::size_t i = 0; i < count; ++i) {
            if (list[i].array.has_value()) {
                builder_->move_wide(inputs[count - 1 - i],
                                    array_to_engine(*list[i].array).operand);
            }
        }
        Operand in_block = ir::immediate(0);
        Operand out_block = ir::immediate(0);
        if (count > 0) {
            in_block = builder_->new_temp();
            builder_->emit(Opcode::address, in_block, inputs[count - 1]);
            out_block = builder_->new_temp();
            builder_->emit(Opcode::address, out_block, outputs[count - 1]);
        }
        program_.strings.push_back(text);
        const auto literal = ir::literal(
            static_cast<std::int64_t>(program_.strings.size() - 1U));
        builder_->runtime(
            Service::engine_statement,
            {literal, ir::immediate(static_cast<std::int64_t>(count)), in_block,
             out_block, ir::immediate(variant_mask)});
        std::vector<Operand> results;
        for (std::size_t i = 0; i < count; ++i) {
            results.push_back(outputs[count - 1 - i]);
        }
        before_places(results);
        for (const auto& back : record_backs) {
            builder_->runtime(Service::udt_from_engine,
                              {ir::literal(back.descriptor), back.pointer,
                               outputs[count - 1 - back.index]});
        }
        for (const auto& back : array_backs) {
            builder_->runtime(
                Service::array_from_variant,
                {address_of(back.variable.operand),
                 outputs[count - 1 - back.index],
                 ir::immediate(element_kind(back.variable.type))});
        }
        for (std::size_t i = 0; i < count; ++i) {
            if (!places[i].has_value()) {
                continue;
            }
            Value result;
            result.type = VbType::variant;
            result.operand = outputs[count - 1 - i];
            if (places[i]->type == VbType::variant) {
                builder_->runtime(
                    Service::variant_assign,
                    {address_of(places[i]->operand), result.operand});
            } else {
                store_value(*places[i],
                            from_variant(result, places[i]->type, at), at);
            }
        }
        return results;
    }

    // Mid(variable, start[, length]) = text
    void lower_mid_statement(const Stmt& statement) {
        if (statement.items.size() < 2U || statement.items.size() > 3U ||
            !statement.items[0] || statement.items[0]->kind != ExprKind::name) {
            fail("Mid needs a String variable, a start and a length",
                 statement.at);
        }
        auto target = find_variable(statement.items[0]->text, statement.at);
        std::optional<Variable> variant_target;
        if (target.type == VbType::variant && !target.is_array) {
            // A Variant: its text is changed and put back.
            variant_target = target;
            Value held{target.operand, VbType::variant};
            if (target.operand.kind != OperandKind::slot) {
                const auto copy = builder_->new_temp();
                builder_->move_wide(copy, target.operand);
                held.operand = copy;
            }
            const auto text = from_variant(held, VbType::string, statement.at);
            const auto slot = reserve_owned_slot();
            builder_->runtime(Service::string_assign,
                              {address_of(slot), text.operand});
            target = Variable{slot, VbType::string};
        }
        if (target.type != VbType::string || target.is_array) {
            fail("Mid needs a String variable", statement.at);
        }
        const auto start =
            to_long(lower_expression(*statement.items[1]), statement.at);
        // No length: the lowest Long.
        Operand length = ir::immediate(-2147483647LL - 1);
        if (statement.items.size() == 3U) {
            length =
                to_long(lower_expression(*statement.items[2]), statement.at)
                    .operand;
        }
        const auto text =
            to_string_value(lower_expression(*statement.expr), statement.at);
        builder_->runtime(
            Service::string_mid_assign,
            {address_of(target.operand), start.operand, length, text.operand});
        if (variant_target.has_value()) {
            const auto changed =
                to_variant(Value{target.operand, VbType::string}, statement.at);
            builder_->runtime(
                Service::variant_assign,
                {address_of(variant_target->operand), changed.operand});
        }
    }

    // `LSet target = value` and `RSet`: the runtime aligns the text, or copies
    // the bytes of one record to another.
    void lower_align(const Stmt& statement) {
        const std::vector<EngineArgument> list{
            EngineArgument{statement.target.get(), 'b'},
            EngineArgument{statement.expr.get(), 'i'}};
        static_cast<void>(emit_engine_statement(
            statement.text + " wfcarg0 = wfcarg1", list, statement.at));
    }

    // TypeName, VarType, IsNull, IsEmpty, IsNumeric and CVar.
    [[nodiscard]] Value lower_variant_function(const std::string& name,
                                               const Expr& argument,
                                               const Position at) {
        // TypeName and the others read no elements of an array.
        const auto boxed =
            name != "cvar" && names_array(argument)
                ? array_value(lower_place(argument), /*with_elements=*/false)
                : to_variant(lower_expression(argument), at);
        if (name == "cvar") {
            return boxed;
        }
        Value result;
        if (name == "typename") {
            result.type = VbType::string;
            result.operand = new_owned_string();
            builder_->runtime(Service::variant_type_name, {boxed.operand},
                              result.operand, true);
            return result;
        }
        result.operand = builder_->new_temp();
        if (name == "isnumeric") {
            result.type = VbType::boolean;
            builder_->runtime(Service::variant_is_numeric, {boxed.operand},
                              result.operand);
            return result;
        }
        if (name == "vartype") {
            result.type = VbType::long_integer;
            builder_->runtime(Service::variant_value_type, {boxed.operand},
                              result.operand);
            return result;
        }
        const auto type = builder_->new_temp();
        builder_->runtime(Service::variant_var_type, {boxed.operand}, type);
        result.type = VbType::boolean;
        builder_->compare(result.operand, type,
                          ir::immediate(name == "isnull" ? 1 : 0),
                          Condition::equal);
        return result;
    }

    // ----- Expressions -----------------------------------------------------

    [[nodiscard]] Value lower_expression(const Expr& expression) {
        switch (expression.kind) {
            case ExprKind::integer_literal: {
                const bool is_long = expression.long_literal ||
                                     expression.number > 32767 ||
                                     expression.number < -32768;
                return Value{ir::immediate(expression.number),
                             is_long ? VbType::long_integer : VbType::integer};
            }
            case ExprKind::real_literal:
                if (expression.single_literal) {
                    return Value{double_immediate(static_cast<double>(
                                     static_cast<float>(expression.real))),
                                 VbType::single_precision};
                }
                return Value{double_immediate(expression.real),
                             VbType::double_precision};
            case ExprKind::boolean_literal:
                return Value{ir::immediate(expression.number), VbType::boolean};
            case ExprKind::date_literal:
                return date_value(expression.real, expression.at);
            case ExprKind::string_literal:
                program_.strings.push_back(expression.text);
                return Value{ir::literal(static_cast<std::int64_t>(
                                 program_.strings.size() - 1)),
                             VbType::string};
            case ExprKind::name: {
                if (expression.text.rfind("err.", 0) == 0) {
                    return lower_err_member(expression);
                }
                if (own_member(expression.text) == nullptr) {
                    if (const int global =
                            global_namespace_class(expression.text);
                        global >= 0) {
                        return lower_global_member(global, expression.text, {},
                                                   expression.at, true);
                    }
                }
                if (!has_variable(expression.text) &&
                    !(is_control(expression.text) &&
                      own_member(expression.text) == nullptr &&
                      module_procedure(expression.text) == nullptr) &&
                    !is_form_property_name(expression) &&
                    (own_member(expression.text) != nullptr ||
                     module_procedure(expression.text) != nullptr ||
                     names_external(expression.text) ||
                     find_builtin(expression.text) != nullptr ||
                     is_special_builtin(expression.text) ||
                     is_library_function(expression.text))) {
                    return lower_call(expression.text, {}, expression.at, true,
                                      expression.suffix);
                }
                // A control of the form shadows a constant of a library
                // (`dtpTime` the control, `dtpTime` the DateTimeFormat).
                if (!has_variable(expression.text) &&
                    !(is_control(expression.text) &&
                      own_member(expression.text) == nullptr)) {
                    if (const auto constant = find_constant(expression.text)) {
                        return constant_value(*constant, expression.at);
                    }
                }
                if (!has_variable(expression.text)) {
                    if (expression.text == "me" && current_class_ >= 0) {
                        return Value{me_, VbType::object, current_class_};
                    }
                    if (expression.text == "nothing") {
                        return Value{ir::immediate(0), VbType::object, -1};
                    }
                    if (options_.host_globals.contains(expression.text)) {
                        Value host;
                        host.type = VbType::variant;
                        host.operand = new_owned_variant();
                        builder_->runtime(Service::host_global,
                                          {name_literal(expression.text)},
                                          host.operand, true);
                        return host;
                    }
                    if (expression.text == "err") {
                        // The Err object itself, which the runtime keeps.
                        Value err;
                        err.type = VbType::variant;
                        err.operand = new_owned_variant();
                        builder_->runtime(Service::host_global,
                                          {name_literal("err")}, err.operand,
                                          true);
                        return err;
                    }
                    if (expression.text == "erl") {
                        const auto copy = builder_->new_temp();
                        builder_->emit(Opcode::move, copy,
                                       globals_.at("wfcerl").operand);
                        return Value{copy, VbType::long_integer};
                    }
                    if (expression.text == "empty") {
                        return Value{ir::immediate(0), VbType::variant};
                    }
                    if (expression.text == "null") {
                        Value null;
                        null.type = VbType::variant;
                        null.operand = new_owned_variant();
                        builder_->runtime(Service::variant_null, {},
                                          null.operand, true);
                        return null;
                    }
                }
                if (is_host_member(expression.text) &&
                    !has_variable(expression.text)) {
                    return late_get(host_of_me(expression.at), expression.text,
                                    {}, expression.at);
                }
                const auto variable =
                    find_variable(expression.text, expression.at);
                if (variable.is_array) {
                    return array_value(variable);
                }
                if (variable.type == VbType::record) {
                    return record_value(variable);
                }
                if (variable.auto_new) {
                    ensure_object(variable);
                }
                const int cls =
                    variable.type == VbType::object ? variable.udt : -1;
                if (is_handle(variable.type) &&
                    variable.operand.kind != OperandKind::slot) {
                    // Handles are read through a slot.
                    return Value{read_handle(variable), variable.type, cls,
                                 variable.coerce == 'o'};
                }
                return Value{variable.operand, variable.type, cls,
                             variable.coerce == 'o'};
            }
            case ExprKind::call:
                if (const auto called = lower_default_call(expression)) {
                    return *called;
                }
                if (const auto array = find_array(expression.text)) {
                    for (const auto& index : expression.operands) {
                        if (!index) {
                            fail("an array index cannot be omitted",
                                 expression.at);
                        }
                    }
                    return element_value(*array, expression.operands,
                                         expression.at);
                }
                if (has_variable(expression.text) &&
                    !calls_itself(expression) &&
                    (find_variable(expression.text, expression.at).type ==
                         VbType::variant ||
                     (find_variable(expression.text, expression.at).type ==
                          VbType::object &&
                      find_variable(expression.text, expression.at).udt < 0))) {
                    // `v(i)` on a Variant: an element of the array it holds,
                    // or the default member of the object it holds.
                    Expr name;
                    name.kind = ExprKind::name;
                    name.text = expression.text;
                    name.at = expression.at;
                    std::string text = "?wfcarg0 = wfcarg1(";
                    std::vector<EngineArgument> list;
                    list.push_back(EngineArgument{nullptr, 'i'});
                    list.push_back(EngineArgument{&name, 'i'});
                    for (std::size_t i = 0; i < expression.operands.size();
                         ++i) {
                        if (!expression.operands[i]) {
                            fail("an index cannot be omitted", expression.at);
                        }
                        text += (i > 0 ? ", wfcarg" : "wfcarg") +
                                std::to_string(i + 2);
                        list.push_back(
                            EngineArgument{expression.operands[i].get(), 'i'});
                    }
                    text += ")";
                    const auto outputs =
                        emit_engine_statement(text, list, expression.at);
                    Value result;
                    result.type = VbType::variant;
                    result.operand = outputs[0];
                    return result;
                }
                if (options_.host_globals.contains(expression.text) &&
                    !has_variable(expression.text) &&
                    module_procedure(expression.text) == nullptr) {
                    // `Forms(0)`, `Printers(0)`: an index on a global object
                    // of the runtime.
                    Expr whole;
                    whole.kind = ExprKind::name;
                    whole.text = expression.text;
                    whole.at = expression.at;
                    if (expression.operands.empty()) {
                        return lower_expression(whole);
                    }
                    std::vector<const Expr*> indexes;
                    for (const auto& operand : expression.operands) {
                        indexes.push_back(operand.get());
                    }
                    return index_value(lower_expression(whole), indexes,
                                       expression.at);
                }
                return lower_call(expression.text, expression.operands,
                                  expression.at, true, expression.suffix);
            case ExprKind::index_of: {
                std::vector<const Expr*> indexes;
                for (std::size_t i = 1; i < expression.operands.size(); ++i) {
                    indexes.push_back(expression.operands[i].get());
                }
                return index_value(lower_expression(*expression.operands[0]),
                                   indexes, expression.at);
            }
            case ExprKind::type_of:
                return lower_type_of(expression);
            case ExprKind::member: {
                if (expression.operands[0]->kind == ExprKind::name &&
                    !has_variable(expression.operands[0]->text)) {
                    if (const auto found = enum_member(expression)) {
                        return constant_value(*found, expression.at);
                    }
                    if (const auto cls =
                            class_index_.find(expression.operands[0]->text);
                        cls != class_index_.end()) {
                        // `Cfg.ModeA`, `Rect.Tag`: a constant or enum member
                        // of the class.
                        if (const auto found =
                                class_constant(cls->second, expression.text)) {
                            return constant_value(*found, expression.at);
                        }
                        if (const auto found =
                                find_constant(expression.text, false)) {
                            return constant_value(*found, expression.at);
                        }
                    }
                }
                if (!is_record_place(*expression.operands[0])) {
                    return lower_object_member(expression);
                }
                const auto place = lower_place(expression);
                if (place.is_array) {
                    return array_value(place);
                }
                if (place.type == VbType::record) {
                    return record_value(place);
                }
                if (place.auto_new) {
                    ensure_object(place);  // `As New` in a type
                }
                if (is_handle(place.type)) {
                    return Value{read_handle(place), place.type};
                }
                return Value{place.operand, place.type};
            }
            case ExprKind::member_call: {
                if (!is_record_place(*expression.operands[0])) {
                    return lower_object_call(expression, true);
                }
                if (indexes_variant_field(expression)) {
                    std::vector<const Expr*> indexes;
                    for (std::size_t i = 1; i < expression.operands.size();
                         ++i) {
                        indexes.push_back(expression.operands[i].get());
                    }
                    const auto field = variant_field(expression);
                    return index_value(lower_expression(*field), indexes,
                                       expression.at);
                }
                const auto place = lower_place(expression);
                if (place.is_array) {
                    return array_value(place);
                }
                if (place.type == VbType::record) {
                    return record_value(place);
                }
                if (place.auto_new) {
                    ensure_object(place);  // `As New` in a type
                }
                if (is_handle(place.type)) {
                    return Value{read_handle(place), place.type};
                }
                return Value{place.operand, place.type};
            }
            case ExprKind::new_object:
                return lower_new(expression);
            case ExprKind::with_target: {
                const auto& target = current_with(expression.at);
                if (target.late) {
                    return Value{target.operand, VbType::variant};
                }
                return Value{target.operand,
                             target.object ? VbType::object : VbType::record,
                             target.index};
            }
            case ExprKind::unary:
                return lower_unary(expression);
            case ExprKind::binary:
                return lower_binary(expression);
        }
        fail("unsupported expression", expression.at);
    }

    [[nodiscard]] Value lower_unary(const Expr& expression) {
        // -n for a literal: an Integer when n is one (-32768 is a Long).
        if (expression.text == "-" &&
            expression.operands[0]->kind == ExprKind::integer_literal &&
            (!expression.operands[0]->long_literal ||
             expression.operands[0]->number == 32768) &&
            expression.operands[0]->number <= 32768) {
            const auto number = expression.operands[0]->number;
            return Value{ir::immediate(-number), number == 32768
                                                     ? VbType::long_integer
                                                     : VbType::integer};
        }
        auto operand = default_value(lower_expression(*expression.operands[0]),
                                     expression.at);
        if (operand.type == VbType::string) {
            operand = to_variant(operand, expression.at);
        }
        if (operand.type == VbType::variant) {
            Value result;
            result.type = VbType::variant;
            result.operand = new_owned_variant();
            builder_->runtime(expression.text == "not"
                                  ? Service::variant_not
                                  : Service::variant_negate,
                              {operand.operand}, result.operand, true);
            return result;
        }
        if (!is_numeric(operand.type)) {
            fail("the operator " + expression.text + " needs a numeric value",
                 expression.at);
        }
        const auto result = builder_->new_temp();
        if (expression.text == "not") {
            operand = to_long_if_float(operand, expression.at);
            builder_->emit(Opcode::bit_not, result, operand.operand);
            return Value{result, operand.type};
        }
        if (is_float(operand.type)) {
            builder_->emit(Opcode::fnegate, result, operand.operand);
            return Value{result, operand.type};
        }
        const auto type = arithmetic_type(operand.type);
        builder_->emit(Opcode::negate, result, operand.operand, {},
                       check_for(type));
        return Value{result, type};
    }

    [[nodiscard]] Value concatenate(const Value& left, const Value& right,
                                    const Position at) {
        const auto a = to_string_value(left, at);
        const auto b = to_string_value(right, at);
        Value result;
        result.type = VbType::string;
        result.operand = new_owned_string();
        builder_->runtime(Service::string_concat, {a.operand, b.operand},
                          result.operand, true);
        return result;
    }

    [[nodiscard]] static Condition condition_of(const std::string& op) {
        return op == "="    ? Condition::equal
               : op == "<>" ? Condition::not_equal
               : op == "<"  ? Condition::less
               : op == ">"  ? Condition::greater
               : op == "<=" ? Condition::less_equal
                            : Condition::greater_equal;
    }

    // A floating-point value for arithmetic: an integer is converted.
    [[nodiscard]] Value to_double(const Value& value) {
        if (value.type == VbType::variant) {
            return from_variant(value, VbType::double_precision, Position{});
        }
        if (is_float(value.type)) {
            return value;
        }
        Value result;
        result.type = VbType::double_precision;
        result.operand = builder_->new_temp();
        builder_->emit(Opcode::int_to_double, result.operand, value.operand);
        return result;
    }

    // A 32-bit integer for \, Mod, And, Or, Not and the conversions: a
    // floating-point value is rounded (error 6 when it does not fit).
    [[nodiscard]] Value to_long(const Value& given, const Position at) {
        const Value value = default_value(given, at);
        if (value.type == VbType::variant) {
            return from_variant(value, VbType::long_integer, at);
        }
        if (is_integral(value.type)) {
            return Value{value.operand, VbType::long_integer};
        }
        if (value.type == VbType::string) {
            return from_variant(to_variant(value, at), VbType::long_integer,
                                at);
        }
        if (!is_float(value.type)) {
            fail("this value cannot be converted to a number", at);
        }
        Value result;
        result.type = VbType::long_integer;
        result.operand = builder_->new_temp();
        builder_->runtime(Service::double_to_long, {value.operand},
                          result.operand, false, 1U);
        return result;
    }

    [[nodiscard]] Value to_long_if_float(const Value& value,
                                         const Position at) {
        return is_float(value.type) ? to_long(value, at) : value;
    }

    [[nodiscard]] Value lower_float_arithmetic(const std::string& op,
                                               const Value& left,
                                               const Value& right) {
        const VbType type = float_type(left, right);
        const auto a = to_double(left);
        const auto b = to_double(right);
        const Opcode code = op == "+"   ? Opcode::fadd
                            : op == "-" ? Opcode::fsub
                            : op == "*" ? Opcode::fmul
                                        : Opcode::fdivide;
        if (op == "/" &&
            (b.operand.kind != OperandKind::immediate || double_of(b) == 0.0)) {
            // Zero by zero is an overflow, any other number by zero error 11.
            const int divide = builder_->new_label();
            const auto zero = builder_->new_temp();
            for (const auto& operand : {b.operand, a.operand}) {
                builder_->fcompare(zero, operand, double_immediate(0.0),
                                   Condition::equal);
                builder_->branch(Opcode::branch_zero, zero, divide);
            }
            raise_number(6);
            builder_->place(divide);
        }
        const auto result = builder_->new_temp();
        builder_->emit(code, result, a.operand, b.operand);
        if (type == VbType::single_precision) {
            builder_->emit(Opcode::round_single, result, result);
        }
        return Value{result, type};
    }

    // `left op right` for the six comparison operators.
    [[nodiscard]] Value compare_values(const std::string& op, const Value& left,
                                       const Value& right, const Position at) {
        if (left.type == VbType::string && right.type == VbType::string &&
            text_compare_at(at)) {
            // Option Compare Text: the runtime compares ignoring case.
            return from_variant(variant_operation(op, left, right, at),
                                VbType::boolean, at);
        }
        if (left.type == VbType::string && right.type == VbType::string) {
            const auto order = builder_->new_temp();
            builder_->runtime(Service::string_compare,
                              {left.operand, right.operand}, order);
            const auto result = builder_->new_temp();
            builder_->compare(result, order, ir::immediate(0),
                              condition_of(op));
            return Value{result, VbType::boolean};
        }
        if (left.type == VbType::variant || right.type == VbType::variant ||
            (left.type == VbType::string) != (right.type == VbType::string)) {
            // A Variant, or a number against a String: the runtime compares.
            return from_variant(variant_operation(op, left, right, at),
                                VbType::boolean, at);
        }
        if (!is_numeric(left.type) || !is_numeric(right.type)) {
            fail("the operator " + op + " needs two numbers or two Strings",
                 at);
        }
        // Two numbers of one type, or two whole numbers, compare directly;
        // any other pair (a Single beside a Double, a Boolean beside a
        // Byte) has Visual Basic's rules, which the runtime knows.
        const auto whole = [](const Value& value) {
            return value.type == VbType::byte ||
                   value.type == VbType::integer ||
                   value.type == VbType::long_integer;
        };
        if (left.type != right.type && !(whole(left) && whole(right))) {
            return from_variant(variant_operation(op, left, right, at),
                                VbType::boolean, at);
        }
        const auto result = builder_->new_temp();
        if (is_float(left.type) || is_float(right.type)) {
            builder_->fcompare(result, to_double(left).operand,
                               to_double(right).operand, condition_of(op));
        } else {
            builder_->compare(result, left.operand, right.operand,
                              condition_of(op));
        }
        return Value{result, VbType::boolean};
    }

    // An object used as a value is its default member (`If v > 9`). The
    // runtime gives the error of one that has none, or that is Nothing.
    [[nodiscard]] Value default_value(const Value& value, const Position at) {
        if (value.type != VbType::object) {
            return value.is_reference && !in_thunk_ ? taken_value(value, at)
                                                    : value;
        }
        if (value.cls < 0) {
            return taken_value(value, at);
        }
        const auto& info = classes_[static_cast<std::size_t>(value.cls)];
        const Signature* const own =
            info.default_member.empty()
                ? nullptr
                : member_signature(info, info.default_member);
        if (info.default_member.empty() ||
            (own != nullptr && !own->parameters.empty() &&
             !own->parameters.front().is_optional)) {
            return taken_value(value, at);
        }
        builder_->runtime(Service::object_check, {value.operand});
        for (const auto& field : info.layout.fields) {
            if (field.name == info.default_member) {
                const auto place = field_place(value, field, at);
                if (is_handle(place.type)) {
                    return Value{read_handle(place), place.type};
                }
                return Value{place.operand, place.type};
            }
        }
        if (const Signature* signature =
                member_signature(info, info.default_member);
            signature != nullptr && signature->is_function) {
            return emit_call(*signature, info.default_member, {}, value.operand,
                             nullptr, at);
        }
        return value;
    }

    [[nodiscard]] Value lower_binary(const Expr& expression) {
        const std::string& op = expression.text;
        auto left = lower_expression(*expression.operands[0]);
        if (!is_inert(expression.operands[1].get())) {
            left = held(left);
            if (op == "&" && is_numeric(left.type)) {
                // The text is made before the right operand runs.
                const auto copy = builder_->new_temp();
                if (is_float(left.type)) {
                    builder_->move_wide(copy, left.operand);
                } else {
                    builder_->emit(Opcode::move, copy, left.operand);
                }
                left.operand = copy;
            }
        }
        auto right = lower_expression(*expression.operands[1]);
        if (op != "is") {
            left = default_value(left, expression.at);
            right = default_value(right, expression.at);
        }
        const bool is_comparison = op == "=" || op == "<>" || op == "<" ||
                                   op == ">" || op == "<=" || op == ">=";
        if (op == "like" &&
            (left.type == VbType::variant || right.type == VbType::variant)) {
            // A Null operand gives Null: the runtime matches the Variants.
            return variant_operation(op, left, right, expression.at);
        }
        if (op == "eqv" || op == "imp") {
            // The runtime knows the types of the results.
            return variant_operation(op, left, right, expression.at, false,
                                     is_typed_variant(*expression.operands[0]),
                                     is_typed_variant(*expression.operands[1]));
        }
        if (op == "like" && !options_.text_compare_lines.empty()) {
            // The option of this module, not that of the program.
            return from_variant(
                variant_operation(op, left, right, expression.at),
                VbType::boolean, expression.at);
        }
        if (op == "like") {
            const auto text = to_string_value(left, expression.at);
            const auto pattern = to_string_value(right, expression.at);
            Value result;
            result.type = VbType::boolean;
            result.operand = builder_->new_temp();
            builder_->runtime(Service::string_like,
                              {text.operand, pattern.operand}, result.operand);
            return result;
        }
        if (op == "is") {
            const auto typed = [](const Value& value) {
                return value.type == VbType::object && value.cls >= 0;
            };
            if ((left.type == VbType::variant ||
                 right.type == VbType::variant || late_bound(left) ||
                 late_bound(right)) &&
                (!typed(left) || !typed(right))) {
                // Objects of the engine are compared as Variants.
                const auto first = to_variant(left, expression.at);
                const auto second = to_variant(right, expression.at);
                Value result;
                result.type = VbType::boolean;
                result.operand = builder_->new_temp();
                builder_->runtime(Service::variant_is,
                                  {first.operand, second.operand},
                                  result.operand);
                return result;
            }
            const auto as_object = [&](const Value& value) {
                return value.type == VbType::variant
                           ? from_variant(value, VbType::object, expression.at)
                           : value;
            };
            const auto first = as_object(left);
            const auto second = as_object(right);
            if (first.type != VbType::object || second.type != VbType::object) {
                fail("Is needs two objects", expression.at);
            }
            Value result;
            result.type = VbType::boolean;
            result.operand = builder_->new_temp();
            builder_->runtime(Service::object_is,
                              {first.operand, second.operand}, result.operand);
            return result;
        }
        if (left.type == VbType::object || right.type == VbType::object) {
            fail("an object cannot be used with the operator " + op,
                 expression.at);
        }
        if (left.type == VbType::variant || right.type == VbType::variant) {
            // A Date or Currency is held as a Variant but counts as typed.
            return variant_operation(op, left, right, expression.at, false,
                                     is_typed_variant(*expression.operands[0]),
                                     is_typed_variant(*expression.operands[1]));
        }
        if (op == "&") {
            return concatenate(left, right, expression.at);
        }
        if (is_comparison) {
            return compare_values(op, left, right, expression.at);
        }
        if (left.type == VbType::string || right.type == VbType::string) {
            if (op == "+" && left.type == VbType::string &&
                right.type == VbType::string) {
                return concatenate(left, right, expression.at);
            }
            // A String with an arithmetic or logical operator: the runtime
            // converts the text as VB does.
            return variant_operation(op, left, right, expression.at);
        }
        if (!is_numeric(left.type) || !is_numeric(right.type)) {
            fail("the operator " + op + " needs numeric values", expression.at);
        }
        const bool any_float = is_float(left.type) || is_float(right.type);
        const auto result = builder_->new_temp();
        if (op == "^") {
            builder_->runtime(
                Service::double_power,
                {to_double(left).operand, to_double(right).operand}, result,
                false, 3U, true);
            return Value{result, VbType::double_precision};
        }
        if (op == "and" || op == "or" || op == "xor") {
            const auto a = to_long_if_float(left, expression.at);
            const auto b = to_long_if_float(right, expression.at);
            const Opcode code = op == "and"  ? Opcode::bit_and
                                : op == "or" ? Opcode::bit_or
                                             : Opcode::bit_xor;
            builder_->emit(code, result, a.operand, b.operand);
            const VbType type =
                a.type == VbType::boolean && b.type == VbType::boolean
                    ? VbType::boolean
                : a.type == VbType::byte && b.type == VbType::byte
                    ? VbType::byte
                : (a.type == VbType::long_integer ||
                   b.type == VbType::long_integer)
                    ? VbType::long_integer
                    : VbType::integer;
            return Value{result, type};
        }
        if (op == "/" || (any_float && (op == "+" || op == "-" || op == "*"))) {
            return lower_float_arithmetic(op, left, right);
        }
        // Integer arithmetic; \ and Mod round floating-point operands.
        const auto a = to_long_if_float(left, expression.at);
        const auto b = to_long_if_float(right, expression.at);
        const VbType type = any_float || a.type == VbType::long_integer ||
                                    b.type == VbType::long_integer
                                ? VbType::long_integer
                            : a.type == VbType::byte && b.type == VbType::byte
                                ? VbType::byte
                                : VbType::integer;
        const Opcode code = op == "+"    ? Opcode::add
                            : op == "-"  ? Opcode::sub
                            : op == "*"  ? Opcode::mul
                            : op == "\\" ? Opcode::divide
                                         : Opcode::modulo;
        builder_->emit(code, result, a.operand, b.operand, check_for(type));
        return Value{result, type};
    }

    // Converts a value for an assignment or a parameter.
    [[nodiscard]] Value convert(const Value& given, const VbType to,
                                const Position at) {
        const Value value =
            to == VbType::object ? given : default_value(given, at);
        if (value.type == VbType::object || to == VbType::object) {
            fail("an object cannot be converted", at);
        }
        if (value.type == VbType::variant) {
            return to == VbType::variant ? value : from_variant(value, to, at);
        }
        if (to == VbType::variant) {
            return to_variant(value, at);
        }
        if (value.type == VbType::string && to != VbType::string) {
            return from_variant(to_variant(value, at), to, at);
        }
        if (!is_numeric(value.type)) {
            fail("this value cannot be converted yet", at);
        }
        if (value.type == to) {
            return value;
        }
        if (is_float(to)) {
            auto result = to_double(value);
            if (to == VbType::single_precision &&
                (result.type == VbType::double_precision ||
                 value.type == VbType::long_integer)) {
                const auto rounded = builder_->new_temp();
                builder_->emit(Opcode::round_single, rounded, result.operand);
                return Value{rounded, to};
            }
            return Value{result.operand, to};
        }
        if (is_float(value.type)) {
            if (to == VbType::boolean) {
                const auto result = builder_->new_temp();
                builder_->fcompare(result, value.operand, double_immediate(0.0),
                                   Condition::not_equal);
                return Value{result, VbType::boolean};
            }
            const auto whole = to_long(value, at);
            return convert(whole, to, at);
        }
        if (to == VbType::boolean) {
            const auto result = builder_->new_temp();
            builder_->compare(result, value.operand, ir::immediate(0),
                              Condition::not_equal);
            return Value{result, VbType::boolean};
        }
        if (to == VbType::byte) {
            if (value.operand.kind == OperandKind::immediate &&
                value.operand.value >= 0 && value.operand.value <= 255) {
                return Value{value.operand, VbType::byte};
            }
            // A value outside 0 to 255 is run-time error 6.
            const auto result = builder_->new_temp();
            builder_->emit(Opcode::narrow, result, value.operand, {},
                           Check::byte);
            return Value{result, VbType::byte};
        }
        if (to == VbType::integer && value.type == VbType::long_integer) {
            if (value.operand.kind == OperandKind::immediate &&
                value.operand.value >= -32768 && value.operand.value <= 32767) {
                return Value{value.operand, VbType::integer};
            }
            // A value outside the Integer range is run-time error 6.
            const auto result = builder_->new_temp();
            builder_->emit(Opcode::narrow, result, value.operand);
            return Value{result, VbType::integer};
        }
        // Boolean or Integer to Long, Boolean to Integer: the values agree.
        return Value{value.operand, to};
    }

    const Module& module_;
    std::map<std::string, DeclareDecl> externals_;
    LowerOptions options_;
    std::vector<const Module*> class_modules_;
    std::vector<ClassInfo> classes_;
    std::map<std::string, int> class_index_;
    std::map<std::string, Variable> fields_;  // the fields of Me, per method
    Operand me_;                              // the object of a method
    int current_class_{-1};
    bool in_thunk_{};  // lowering a function made by thunk_source
    ir::Program program_;
    std::map<std::string, Variable> globals_;
    // Names as written, for debuggers (ADR-0013): the procedure's locals and
    // parameters, and the module-level variables.
    std::map<std::string, std::string> spellings_;
    std::map<std::string, std::string> global_spellings_;
    std::map<std::string, Signature> signatures_;
    std::map<std::string, Signature>
        module_setters_;  // Property Let of a module
    std::map<std::string, Signature>
        module_object_setters_;  // Property Set of a module
    std::map<std::string, Variable> locals_;
    std::optional<Variable> result_variable_;
    std::vector<Loop> loops_;
    std::vector<Owned> owned_slots_;  // handles released when a procedure ends
    std::vector<GlobalArray> global_arrays_;
    std::vector<Operand> global_objects_;    // module-level objects
    std::vector<Variable> library_globals_;  // all module-level variables
    std::vector<WithTarget> with_targets_;   // the enclosing With blocks
    std::vector<Owned> with_slots_;          // what those of the procedure hold
    std::vector<UdtInfo> udts_;
    std::map<std::string, int> udt_index_;
    std::vector<OwnedRecord> owned_records_;
    std::map<std::pair<int, std::string>, int> field_descriptors_;
    std::map<std::pair<int, bool>, int> record_descriptors_;  // the literal
    std::map<int, int> descriptors_;  // record type -> string blob index
    std::vector<Owned> pending_;      // handle temporaries of a statement
    std::vector<Variable> pending_records_;  // and its records
    std::vector<TempRange> temp_ranges_;     // those of the whole procedure
    std::size_t range_start_{};       // where the last ones were released
    std::vector<Owned> holds_;        // every slot that can hold a handle
    std::vector<Hold> active_holds_;  // those the statement uses
    // Those no statement uses, by service and number of slots.
    std::map<std::pair<Service, std::size_t>, std::vector<std::vector<Operand>>>
        free_holds_;
    std::map<std::string, Value> constants_;        // module constants
    std::map<std::string, Value> local_constants_;  // a procedure's constants
    std::map<int, std::map<std::string, Value>> class_constants_;
    int constant_class_{-1};  // the class whose constants are seen
    std::map<std::string, int> labels_;
    std::set<std::string> defined_labels_;
    std::vector<int> sub_returns_;      // where each GoSub goes on
    std::optional<Operand> sub_stack_;  // the running GoSubs (a String)
    std::optional<int> sub_table_;      // the branches of `Return`
    std::vector<Operand> late_zero_;    // hidden string slots, zeroed at entry
    std::size_t entry_index_{};
    const Procedure* current_{};
    int error_label_{-1};
    bool uses_errors_{};
    bool hold_field_owner_{};  // the place is lowered to pass it ByRef
    Operand handler_slot_;
    Operand saved_handler_slot_;
    Operand stmt_id_slot_;
    Operand error_stmt_slot_;
    Operand line_slot_{};        // the last line number passed, for Erl
    Operand in_handler_slot_{};  // 1 while a GoTo handler runs
    int dispatch_label_{};
    int resume_next_label_{};
    int resume_retry_label_{};
    int current_id_{-1};
    std::vector<int> start_labels_;
    std::vector<int> end_labels_;
    std::vector<int> handler_labels_;
    FunctionBuilder* builder_{};
    int end_label_{};
    int leave_label_{};  // end_label_, or the way there out of a handler
};

}  // namespace

LowerResult lower_module(const Module& module,
                         const std::vector<const Module*>& classes,
                         const LowerOptions& options) {
    LowerResult result;
    Lowerer lowerer(module, classes, options);
    try {
        result.program = lowerer.run();
        if (options.library) {
            result.constants = lowerer.whole_constants();
        }
    } catch (const LowerFailure& failure) {
        result.error = lowerer.where() + failure.message;
        result.error_at = failure.at;
    }
    return result;
}

}  // namespace wfc::compiler
