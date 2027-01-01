// What the interpreter tells a debugger (ADR-0013). The interpreter holds a
// null pointer when no debugger is attached, so the normal path costs one test
// per statement.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace wfc::detail {

class Interpreter;
struct ProcedureDef;

// Where a call's variables live, so the debugger can look at a frame other
// than the innermost one: its scope, the class instances active in it and
// its procedure. The module level is the default value.
struct DebugFrame final {
    std::size_t scope_index{};
    std::size_t instance_depth{};
    const ProcedureDef* procedure{};
    std::string_view source;
};

// A variable as the Locals window shows it.
struct DebugVariable final {
    std::string name;
    std::string type;
    std::string value;
    bool expandable{};   // has fields or elements to show
    std::string step;    // a member: the field (lower case) or `#index`
    std::string suffix;  // a member: `.Field` or `(1, 2)` after the parent
};

// Why the program itself asks to break.
enum class DebugBreak { stop_statement, assertion, error };

class DebugHook {
public:
    DebugHook() = default;
    DebugHook(const DebugHook&) = delete;
    DebugHook& operator=(const DebugHook&) = delete;
    virtual ~DebugHook() = default;

    // A module's text as the interpreter runs it, before the run starts.
    // `text.data()` names the module at every statement. `name` is empty for
    // the standard modules (one text) and the class or form name otherwise;
    // `joined` lists the offsets where joining ` _` continuations removed a
    // line break.
    virtual void add_module(std::string_view name, std::string_view text,
                            const std::vector<std::size_t>& joined) = 0;

    // Before a statement runs: `offset` is its position in `text`. False ends
    // the program, as `End` does.
    virtual bool statement(Interpreter& interpreter, std::string_view text,
                           std::size_t offset) = 0;

    // A procedure's body starts (`body_start` in `text`) and ends. `name` is
    // the lower-case name the procedure was called by; `frame` says where its
    // variables are.
    virtual void enter(std::string_view text, std::size_t body_start,
                       const std::string& name, const DebugFrame& frame) = 0;
    virtual void leave(Interpreter& interpreter) = 0;

    // `Stop`, a failed `Debug.Assert` or a run-time error at the statement
    // at `offset` (`message` says which error). False ends the program.
    virtual bool break_here(Interpreter& interpreter, std::string_view text,
                            std::size_t offset, DebugBreak kind,
                            const std::string& message) = 0;
    // Whether a run-time error breaks; `handled` when an `On Error` of some
    // active procedure will take it.
    [[nodiscard]] virtual bool breaks_on_error(bool handled) const = 0;
};

}  // namespace wfc::detail
