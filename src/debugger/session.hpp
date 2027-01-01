// The debugger core (ADR-0013): breakpoints, stepping and the call stack of an
// interpreted program, independent of the front end that drives it.
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "../interpreter/debug_hook.hpp"
#include "target.hpp"
#include "wfc/evaluator.hpp"
#include "wfc/project.hpp"

namespace wfc::debugger {

// A place in the program's source files: the file as the project names it and
// a 1-based line.
struct Location final {
    std::string file;
    std::size_t line{};
};

struct Breakpoint final {
    int id{};
    std::string file;
    std::size_t line{};
    bool enabled{true};
    bool temporary{false};  // removed when it is hit (`tbreak`)
    std::size_t hits{};
    std::string function;   // `break Proc`: stops on entry (no file/line)
    std::string condition;  // stops only when this is True
    std::size_t ignore{};   // hits still to pass by
    // DAP: stops only on the hits this allows (`5`, `>= 5`, `% 2`).
    std::string hit_condition;
    // DAP logpoint: writes this (`{expr}` replaced by its value) and goes on.
    std::string log_message;
};

// One active call: frame 0 is the outermost.
struct Frame final {
    std::string name;        // `Module1.Main`, `Class1.Add`
    const char* module{};    // the module text running; null for built-ins
    std::size_t offset{};    // the current statement in that text
    bool started{};          // a statement of this frame has run
    int entry_breakpoint{};  // a function breakpoint to stop at first
    // A frame of native code (ADR-0013): its place, its frame pointer and
    // its function in the image.
    Location place;
    std::uintptr_t native_frame{};
    int native_function{-1};
    detail::DebugFrame state;  // where its variables are
    std::size_t serial{};      // tells calls apart (0: the module level)
};

// `watch expr`: stops when the value changes, evaluated in the frame it was
// set in; deleted when that frame returns.
struct Watch final {
    int id{};
    std::string expression;
    std::string value;
    std::size_t frame_serial{};
    std::size_t hits{};
};

enum class StopReason {
    breakpoint,
    step,
    pause,
    watch,
    watch_scope,
    stop_statement,
    assertion,
    error
};

// Which run-time errors break (`catch error`): VB6's default is unhandled.
enum class ErrorBreak { none, unhandled, all };

struct Stop final {
    StopReason reason{StopReason::step};
    Breakpoint breakpoint;  // reason breakpoint
    Watch watch;            // reason watch (`value` is the new value)
    std::string old_value;
    // The run-time error, or why a breakpoint's condition failed.
    std::string message;
};

enum class Resume { run, step_into, step_over, step_out, quit };

class Session : public detail::DebugHook {
public:
    explicit Session(const LoadedProject& project);

    // `file:line` or `line` (in `default_file`); nullopt with `error` set when
    // the file is not part of the program.
    std::optional<int> add_breakpoint(std::string_view spec, bool temporary,
                                      std::string& error);
    [[nodiscard]] Breakpoint* find_breakpoint(int id);
    // The line breakpoints of one file, or the procedure breakpoints, go
    // (DAP replaces them all at once).
    void clear_line_breakpoints(const std::string& file);
    void clear_function_breakpoints();
    // The program's file a name or path stands for; empty when none.
    [[nodiscard]] std::string resolve_file(std::string_view name) const;
    // Stops at the next statement (DAP pause; any thread may ask).
    void request_pause() { pause_requested_ = true; }
    // Stops at the program's first statement.
    void stop_on_entry() { mode_ = Resume::step_into; }
    void set_error_break(const ErrorBreak mode) { error_break_ = mode; }
    [[nodiscard]] ErrorBreak error_break() const { return error_break_; }
    // Breakpoints and watchpoints share one numbering.
    bool delete_breakpoint(int id);
    void delete_all_breakpoints() {
        breakpoints_.clear();
        watches_.clear();
    }
    // While stopped: watches `expression` in `frame`; nullopt with `error`
    // when it cannot be evaluated there.
    std::optional<int> add_watch(Target& target, const std::string& expression,
                                 const Frame& frame, std::string& error);
    [[nodiscard]] const std::vector<Watch>& watches() const { return watches_; }
    [[nodiscard]] const std::vector<Breakpoint>& breakpoints() const {
        return breakpoints_;
    }

    // The frames that have run a statement of the program's own source,
    // innermost first.
    [[nodiscard]] std::vector<const Frame*> visible_frames() const;
    [[nodiscard]] Location location_of(const Frame& frame) const;
    // The text of a source line (without its line break), empty when the file
    // cannot be read.
    [[nodiscard]] std::string source_line(const Location& where) const;
    [[nodiscard]] std::string default_file() const;
    [[nodiscard]] std::size_t line_count(const std::string& file) const {
        return lines_of(file).size();
    }
    // Where a failed run stopped, from its error line and module.
    [[nodiscard]] Location error_location(const Evaluation& result) const;

    // DebugHook
    void add_module(std::string_view name, std::string_view text,
                    const std::vector<std::size_t>& joined) override;
    bool statement(detail::Interpreter& interpreter, std::string_view text,
                   std::size_t offset) override;
    void enter(std::string_view text, std::size_t body_start,
               const std::string& name,
               const detail::DebugFrame& frame) override;
    void leave(detail::Interpreter& interpreter) override;
    bool break_here(detail::Interpreter& interpreter, std::string_view text,
                    std::size_t offset, detail::DebugBreak kind,
                    const std::string& message) override;

    // The same for any target: a statement at `offset` of a module's text
    // is about to run; the program asks to break there.
    bool on_statement(Target& target, std::string_view text,
                      std::size_t offset);
    // A line of native code is about to run: `frames` are the calls,
    // outermost first, each with its place; `entry` when the line is its
    // procedure's first. False ends the program.
    bool on_native_line(Target& target, std::vector<Frame> frames, bool entry);
    // Native code asks to break (a run-time error) with these calls.
    bool on_native_break(Target& target, std::vector<Frame> frames,
                         detail::DebugBreak kind, const std::string& message);
    // Whether every line must report (stepping, pausing or watching).
    [[nodiscard]] bool wants_every_line() const {
        return mode_ == Resume::step_into || mode_ == Resume::step_over ||
               mode_ == Resume::step_out || pause_requested_ ||
               !watches_.empty();
    }
    // `Module.Proc` for a procedure of a standard module (named after its
    // file) or `Class.Member`.
    [[nodiscard]] std::string procedure_name(const std::string& module,
                                             const std::string& spelling,
                                             const std::string& file) const;
    // Whether a procedure breakpoint `spec` names the procedure `name`.
    [[nodiscard]] bool names_procedure(const std::string& spec,
                                       const std::string& name) const;
    bool on_break(Target& target, std::string_view text, std::size_t offset,
                  detail::DebugBreak kind, const std::string& message);
    [[nodiscard]] bool breaks_on_error(bool handled) const override;

protected:
    // The program stopped. Returns how to go on.
    virtual Resume stopped(Target& target, const Stop& stop) = 0;
    // Program output written since the last call (`debug`: `Debug.Print`
    // and logpoints). An interpreted program's comes before its next
    // statement and when a procedure ends, as it may then run or wait for
    // long without a stop.
    virtual void program_output(std::string_view text, bool debug) = 0;
    // At each line while the program runs: a front end handles what may
    // come in meanwhile. False ends the program.
    virtual bool running(Target& /*target*/) { return true; }

    // Output not yet passed to program_output.
    void flush_output(std::string_view output, std::string_view debug_output);

private:
    struct Module final {
        std::string name;  // empty for the standard modules
        std::string_view text;
        std::vector<std::size_t> line_starts;
        std::vector<std::size_t> joined;
    };

    [[nodiscard]] const Module* find_module(const char* data) const;
    [[nodiscard]] Location location(const Module& module,
                                    std::size_t offset) const;
    [[nodiscard]] Location place(const std::string& module_name,
                                 std::size_t line) const;
    [[nodiscard]] bool begins_line(const Module& module,
                                   std::size_t offset) const;
    [[nodiscard]] bool declares(const Module& module, std::size_t offset) const;

    const LoadedProject& project_;
    std::vector<Module> modules_;
    // A changed watch (or one whose frame returned): true with `stop` set.
    bool check_watches(Target& target, Stop& stop);
    // Stops for `Stop`, an assertion or an error.
    bool report(Target& target, detail::DebugBreak kind,
                const std::string& message);
    // Whether to stop at a statement at `where` of the innermost frame.
    bool consider(Target& target, const Location& where);
    // A breakpoint reached: whether it stops (enabled, its condition True,
    // no hits left to ignore); a failed condition stops with `message`.
    bool takes(Target& target, Breakpoint& breakpoint, std::string& message);
    ErrorBreak error_break_{ErrorBreak::unhandled};
    std::atomic<bool> pause_requested_{false};
    // A logpoint's message with each `{expr}` replaced by its value.
    std::string log_text(Target& target, const std::string& message);

    std::vector<Breakpoint> breakpoints_;
    std::vector<Watch> watches_;
    std::size_t next_serial_{1};
    int next_breakpoint_{1};
    std::vector<Frame> frames_;
    Resume mode_{Resume::run};
    std::size_t step_depth_{};
    std::size_t printed_output_{};
    std::size_t printed_debug_{};
    [[nodiscard]] const std::vector<std::string>& lines_of(
        const std::string& file) const;
    [[nodiscard]] std::string module_name(const std::string& file) const;

    mutable std::map<std::string, std::vector<std::string>> file_lines_;
};

}  // namespace wfc::debugger
