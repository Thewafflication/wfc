// `wfc debug`: the terminal front end of the debugger, with gdb-style
// commands read from a stream (ADR-0013).
#pragma once

#include <iosfwd>
#include <string>
#include <vector>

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
    // The same for a native run that returned `code`.
    int finish_native(int code);

protected:
    Resume stopped(Target& target, const Stop& stop) override;
    void program_output(std::string_view text, bool debug) override;

private:
    // A command read; false at the end of the input. With `target`,
    // the program's windows keep painting while the command is typed.
    bool read_command(std::string& line, Target* target = nullptr);
    // Commands that mean the same before the run and at a stop; false when
    // the verb is not one of them.
    bool common_command(const std::string& verb, const std::string& rest);
    // Commands that look at the stopped program; false when the verb is not
    // one of them.
    bool inspect_command(Target& target,
                         const std::vector<const Frame*>& frames,
                         const std::string& verb, const std::string& rest);
    void line_start();
    void show_location(const Frame& frame, bool header);
    void show_frame(const std::vector<const Frame*>& frames, std::size_t index);
    void show_displays(Target& target, const Frame& frame);
    void print_value(Target& target, const Frame& frame,
                     const std::string& expression);

    std::istream& in_;
    std::ostream& out_;
    bool prompt_{};
    bool quit_{};
    bool at_line_start_{true};
    int value_number_{1};
    std::string last_frame_;
    std::size_t last_depth_{};
    std::size_t selected_{};  // frame shown by print etc. (0: innermost)
    struct Display final {
        int id{};
        std::string expression;
    };
    std::vector<Display> displays_;
    int next_display_{1};
};

}  // namespace wfc::debugger
