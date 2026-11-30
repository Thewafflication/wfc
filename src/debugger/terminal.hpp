// `wfc debug`: the terminal front end of the debugger, with gdb-style
// commands read from a stream (ADR-0013).
#pragma once

#include <iosfwd>
#include <string>

#include "session.hpp"
#include "wfc/evaluator.hpp"

namespace wfc::debugger {

class Terminal final : public Session {
public:
    Terminal(const LoadedProject& project, std::istream& in, std::ostream& out,
             bool prompt);

    // Reads commands until `run`; false when the user quit first.
    [[nodiscard]] bool wait_for_run();
    // Reports how the run ended; returns the exit code of `wfc debug`.
    int finish(const Evaluation& result);

protected:
    Resume stopped(detail::Interpreter& interpreter, StopReason reason,
                   const Breakpoint* breakpoint) override;
    void program_output(std::string_view text, bool debug) override;

private:
    // Runs one command that does not resume the program; true when the
    // command was understood (or reported as wrong), false at `run` etc.
    bool read_command(std::string& line);
    bool common_command(const std::string& verb, const std::string& rest);
    void show_location(const Frame& frame, bool header);
    void print_value(detail::Interpreter& interpreter, const std::string& expr);

    std::istream& in_;
    std::ostream& out_;
    bool prompt_{};
    bool quit_{};
    bool at_line_start_{true};
    int value_number_{1};
    std::string last_frame_;
    std::size_t last_depth_{};
};

}  // namespace wfc::debugger
