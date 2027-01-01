// The value-level face of the interpreter for native programs (ADR-0009):
// compiled code keeps typed values unboxed, and a Variant is a handle to a box
// holding a `Value`. The operators, comparisons, conversions and formatting of
// those Values are the interpreter's own, reached through this class so that
// there is one implementation of the semantics of Visual Basic.
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "control_site.hpp"
#include "vb_value.hpp"
#include "wfc/evaluator.hpp"

namespace wfc::detail {

class Interpreter;
struct CallArgument;

// A run-time error the engine reports: the Visual Basic number and text.
// The constants (enumeration members, module constants) that the project's type
// libraries give to the identifiers in `text`: name (lower case) and value.
[[nodiscard]] std::vector<std::pair<std::string, std::string>>
type_library_constants(const std::vector<std::string>& libraries,
                       const std::string& text);

// The types of the libraries that `text` names (lower case) whose variables
// hold an interface of a COM object.
[[nodiscard]] std::set<std::string> type_library_classes(
    const std::vector<std::string>& libraries, const std::string& text);

struct NativeError final {
    int number{};
    std::string description;
    std::string source;  // Err.Source, when the error names one
    std::string help_file;
    int help_context{};
};

// What a project gives the engine: the forms it loads and the options of the
// run (the form code is compiled, so the classes carry design data only).
struct EngineSetup final {
    std::vector<wfc::ClassModuleSource> classes;
    wfc::EvaluationOptions options;
    std::string scan_text;  // the compiled program's source
    std::string program;    // what the engine runs itself: the Declares
};

class NativeEngine final {
public:
    NativeEngine();
    ~NativeEngine();
    NativeEngine(const NativeEngine&) = delete;
    NativeEngine& operator=(const NativeEngine&) = delete;

    // The arguments of the next member call that are left out (bit i set)
    // and the names they are given by ("" for none; may be shorter).
    static void omit_arguments(std::uint32_t mask,
                               std::vector<std::string> names = {});

    // `left op right` for + - * / \ mod & ^ = <> < > <= >= and or xor eqv imp.
    // nullopt means an error (filled in).
    // `left_variant` and `right_variant` say an operand is a Variant (a number
    // or a string held in a Variant compares by other rules than a typed one).
    [[nodiscard]] std::optional<Value> binary(
        std::string_view op, const Value& left, const Value& right,
        bool left_variant, bool right_variant, NativeError& error);
    // `selector op value` as a Select Case compares (select_case.cpp): a
    // Boolean Value, nullopt with `error` set when a conversion fails.
    [[nodiscard]] std::optional<Value> select_case_test(
        std::string_view op, const Value& selector, const Value& value,
        bool selector_variant, bool value_variant, bool text_compare,
        NativeError& error);
    [[nodiscard]] std::optional<Value> negate(const Value& value,
                                              NativeError& error);
    [[nodiscard]] std::optional<Value> logical_not(const Value& value,
                                                   NativeError& error);

    // Conversions of a Value to a typed value, as an assignment would.
    [[nodiscard]] std::optional<std::int32_t> to_long(const Value& value,
                                                      NativeError& error);
    [[nodiscard]] std::optional<double> to_double(const Value& value,
                                                  NativeError& error);
    [[nodiscard]] std::optional<std::string> to_text(const Value& value,
                                                     NativeError& error);
    [[nodiscard]] std::optional<bool> to_boolean(const Value& value,
                                                 NativeError& error);

    // Calls a function of the VBA library (Format, IIf, Now, ...) with
    // evaluated arguments; the name is lower case.
    [[nodiscard]] std::optional<Value> call_function(
        std::string_view name, std::vector<Value> arguments,
        NativeError& error);
    // `CallByName(object, name, call type, arguments...)`.
    [[nodiscard]] std::optional<Value> call_by_name(
        std::vector<CallArgument>& arguments, NativeError& error);
    // Runs one statement of the interpreter with values for wfcarg0, wfcarg1,
    // ...; the variables come back in `values`. False means an error.
    [[nodiscard]] bool run_statement(const std::string& text,
                                     std::vector<Value>& values,
                                     std::uint32_t variant_mask,
                                     NativeError& error);
    // Loads the forms of the project into the engine.
    [[nodiscard]] bool start(EngineSetup setup, NativeError& error);
    // A global object of the engine (a form by its predeclared name, Forms).
    [[nodiscard]] std::optional<Value> global(const std::string& name,
                                              NativeError& error);
    // A member found by name, with the rules of member_call.hpp: `flags` is the
    // call type, `assigned` the value of a Let or Set (null for a read).
    [[nodiscard]] std::optional<Value> late_member(
        const Value& object, const std::string& name, int flags,
        std::vector<CallArgument> arguments, const Value* assigned,
        NativeError& error);
    // `object.name(arguments)` read, called, and assigned (`Let` or `Set`).
    // By-reference arguments come back changed in `arguments`.
    [[nodiscard]] std::optional<Value> member_get(const Value& object,
                                                  const std::string& name,
                                                  std::vector<Value>& arguments,
                                                  NativeError& error);
    [[nodiscard]] bool member_put(const Value& object, const std::string& name,
                                  const std::vector<Value>& arguments,
                                  const Value& value, bool is_set,
                                  NativeError& error);
    // A record (`Type`) of the project as a value, with fields set and read.
    [[nodiscard]] std::optional<Value> new_record(const std::string& name,
                                                  NativeError& error);
    static void set_field(Value& record, const std::string& field, Value value);
    // The type (lower case) of a record; empty for any other value.
    [[nodiscard]] std::string record_type(const Value& value) const;
    // Whether a name (lower case) is that of a user-defined type.
    [[nodiscard]] bool is_record_type(const std::string& name) const;
    [[nodiscard]] static Value field(const Value& record,
                                     const std::string& name);
    // A new instance of a form of the project.
    [[nodiscard]] std::optional<Value> new_form(const std::string& name,
                                                NativeError& error);
    // The items `For Each` visits in an object.
    [[nodiscard]] std::optional<std::vector<Value>> items(const Value& object,
                                                          NativeError& error);
    // Shows the startup form and runs the events until the forms are gone.
    [[nodiscard]] bool run_forms(NativeError& error);
    // Whether two Values are the same object (or both Nothing).
    [[nodiscard]] static bool same_object(const Value& a, const Value& b);

    // The last reference of compiled code to `value` goes: an object of a
    // class of the engine ends (its Class_Terminate runs) when nothing else
    // refers to it.
    void release(Value& value);
    // What the interpreter has printed since the last call (the output of
    // forms and the like); `line_open` says a line is still open.
    [[nodiscard]] std::string take_output(bool& line_open);
    // The line that was open has been ended by the caller.
    void close_output_line();
    // `text Like pattern`.
    [[nodiscard]] static bool like(const std::string& text,
                                   const std::string& pattern,
                                   bool fold = false);
    // Whether a Like pattern is valid (error 93 otherwise).
    [[nodiscard]] static bool like_pattern_valid(const std::string& pattern);
    // The default member of an object (the value itself for other values).
    [[nodiscard]] std::optional<Value> default_value(const Value& value,
                                                     NativeError& error);
    // The value an assignment without Set to a Variant takes.
    [[nodiscard]] std::optional<Value> let_value(const Value& value,
                                                 NativeError& error);
    // The events an object of the runtime raises go to the handler (an
    // empty handler stops them).
    using EventHandler = std::function<void(const std::string& name,
                                            std::vector<Value>& arguments)>;
    void attach_events(const Value& source, EventHandler handler);
    // `RaiseEvent` in the compiled code of a UserControl: the event reaches
    // the form that holds it.
    [[nodiscard]] bool raise_user_control_event(InstanceData& uc,
                                                const std::string& name,
                                                std::vector<Value>& arguments,
                                                NativeError& error);
    // The UserControls of the project in containers of other programs
    // (control_site.hpp). `control` is the UserControl itself.
    [[nodiscard]] std::optional<Value> create_control(const std::string& name,
                                                      ControlEvents& events,
                                                      NativeError& error);
    [[nodiscard]] bool start_control(const InstanceData& control,
                                     PropertyStore* store, NativeError& error);
    [[nodiscard]] bool save_control(const InstanceData& control,
                                    PropertyStore& store, NativeError& error);
    [[nodiscard]] bool size_control(const InstanceData& control, double width,
                                    double height, NativeError& error);
    [[nodiscard]] bool show_control(const InstanceData& control, bool visible,
                                    NativeError& error);
    [[nodiscard]] bool change_ambient(const InstanceData& control,
                                      const AmbientProperties& given,
                                      const std::optional<std::string>& changed,
                                      NativeError& error);
    void focus_control(const InstanceData& control);
    [[nodiscard]] bool tab_in_control(const InstanceData& control,
                                      bool forward);
    [[nodiscard]] bool drain_controls(NativeError& error);
    [[nodiscard]] bool paint_control(const InstanceData& control,
                                     NativeError& error);
    [[nodiscard]] std::intptr_t control_window(const InstanceData& control,
                                               bool inner);
    [[nodiscard]] std::pair<double, double> control_size(
        const InstanceData& control);
    void release_control(const InstanceData& control);
    // Whether `Option Compare Text` is on.
    [[nodiscard]] bool text_compare() const;
    void set_text_compare(bool on);
    // `Randomize [seed]`.
    void randomize(bool has_seed, double seed, bool is_timer);
    // Whether the name is a function of the library.
    [[nodiscard]] static bool is_library_function(std::string_view name);

    // The text `Print` writes for a Value (numbers carry their sign position
    // and trailing space).
    [[nodiscard]] static std::string print_text(const Value& value);
    // `CStr`, `Str`-free rendering of a Value.
    [[nodiscard]] static std::string render(const Value& value);
    [[nodiscard]] std::string type_name(const Value& value);
    [[nodiscard]] static int var_type(const Value& value);

private:
    std::unique_ptr<EngineSetup> setup_;  // the interpreter reads its sources
    std::unique_ptr<Interpreter> interpreter_;
};

}  // namespace wfc::detail
