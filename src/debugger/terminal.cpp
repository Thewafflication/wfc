#include "terminal.hpp"

#include <cstdlib>
#include <filesystem>
#include <istream>
#include <ostream>

#include "../interpreter/interpreter.hpp"

namespace wfc::debugger {

namespace {

std::string trimmed(const std::string& text) {
    const auto first = text.find_first_not_of(" \t\r");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t\r");
    return text.substr(first, last - first + 1U);
}

std::string file_name(const std::string& file) {
    return std::filesystem::path(file).filename().string();
}

}  // namespace

Terminal::Terminal(const LoadedProject& project, std::istream& in,
                   std::ostream& out, const bool prompt)
    : Session(project), in_(in), out_(out), prompt_(prompt) {}

bool Terminal::read_command(std::string& line) {
    if (prompt_) {
        out_ << "(wfc) " << std::flush;
    }
    if (!std::getline(in_, line)) {
        quit_ = true;
        return false;
    }
    line = trimmed(line);
    return true;
}

// Commands that mean the same before the run and at a stop. False when the
// verb is not one of them.
bool Terminal::common_command(const std::string& verb,
                              const std::string& rest) {
    if (verb == "break" || verb == "b" || verb == "tbreak") {
        std::string error;
        const auto id = add_breakpoint(rest.empty() ? std::string{} : rest,
                                       verb == "tbreak", error);
        if (!id.has_value()) {
            out_ << error << '\n';
            return true;
        }
        const auto& added = breakpoints().back();
        out_ << (added.temporary ? "Temporary breakpoint " : "Breakpoint ")
             << *id << " at " << file_name(added.file) << ':' << added.line
             << '\n';
        return true;
    }
    if (verb == "delete" || verb == "d") {
        if (rest.empty()) {
            delete_all_breakpoints();
        } else if (!delete_breakpoint(std::atoi(rest.c_str()))) {
            out_ << "No breakpoint number " << rest << ".\n";
        }
        return true;
    }
    if ((verb == "info" || verb == "i") &&
        (rest == "break" || rest == "breakpoints" || rest == "b")) {
        if (breakpoints().empty()) {
            out_ << "No breakpoints.\n";
            return true;
        }
        out_ << "Num  Hits  Where\n";
        for (const auto& item : breakpoints()) {
            out_ << item.id << "    " << item.hits << "     "
                 << file_name(item.file) << ':' << item.line
                 << (item.temporary ? " (temporary)" : "") << '\n';
        }
        return true;
    }
    if (verb == "help" || verb == "h") {
        out_ << "break FILE:LINE | LINE, tbreak, delete [N], info break, run, "
                "continue, next, step, finish, backtrace, print EXPR, quit\n";
        return true;
    }
    return false;
}

bool Terminal::wait_for_run() {
    std::string line;
    while (read_command(line)) {
        if (line.empty()) {
            continue;
        }
        const auto space = line.find_first_of(" \t");
        const auto verb = line.substr(0, space);
        const auto rest = space == std::string::npos
                              ? std::string{}
                              : trimmed(line.substr(space));
        if (verb == "run" || verb == "r") {
            return true;
        }
        if (verb == "quit" || verb == "q") {
            return false;
        }
        if (!common_command(verb, rest)) {
            if (verb == "continue" || verb == "c" || verb == "next" ||
                verb == "n" || verb == "step" || verb == "s" ||
                verb == "finish" || verb == "bt" || verb == "backtrace" ||
                verb == "print" || verb == "p") {
                out_ << "The program is not being run.\n";
            } else {
                out_ << "Undefined command: \"" << verb
                     << "\".  Try \"help\".\n";
            }
        }
    }
    return false;
}

void Terminal::program_output(const std::string_view text, bool /*debug*/) {
    out_ << text;
    at_line_start_ = !text.empty() ? text.back() == '\n' : at_line_start_;
}

void Terminal::show_location(const Frame& frame, const bool header) {
    if (!at_line_start_) {
        out_ << '\n';
        at_line_start_ = true;
    }
    const auto where = location_of(frame);
    if (header) {
        out_ << frame.name << " () at " << file_name(where.file) << ':'
             << where.line << '\n';
    }
    out_ << where.line << '\t' << source_line(where) << '\n';
}

void Terminal::print_value(detail::Interpreter& interpreter,
                           const std::string& expression) {
    if (expression.empty()) {
        out_ << "Argument required (expression to compute).\n";
        return;
    }
    std::string shown;
    if (interpreter.debug_evaluate(expression, shown)) {
        out_ << '$' << value_number_++ << " = " << shown << '\n';
    } else {
        out_ << shown << '\n';
    }
}

Resume Terminal::stopped(detail::Interpreter& interpreter,
                         const StopReason reason,
                         const Breakpoint* const breakpoint) {
    const auto frames = visible_frames();
    if (frames.empty()) {
        return Resume::run;
    }
    const auto& frame = *frames.front();
    const bool changed =
        frame.name != last_frame_ || frames.size() != last_depth_;
    last_frame_ = frame.name;
    last_depth_ = frames.size();
    if (reason == StopReason::breakpoint && breakpoint != nullptr) {
        if (!at_line_start_) {
            out_ << '\n';
            at_line_start_ = true;
        }
        out_ << '\n'
             << (breakpoint->temporary ? "Temporary breakpoint "
                                       : "Breakpoint ")
             << breakpoint->id << ", ";
        show_location(frame, true);
    } else {
        show_location(frame, changed);
    }
    std::string line;
    while (read_command(line)) {
        if (line.empty()) {
            continue;
        }
        const auto space = line.find_first_of(" \t");
        auto verb = line.substr(0, space);
        auto rest = space == std::string::npos ? std::string{}
                                               : trimmed(line.substr(space));
        if (verb.size() > 1 && verb.front() == '?') {
            rest = trimmed(verb.substr(1) + " " + rest);
            verb = "?";
        }
        if (verb == "continue" || verb == "c") {
            return Resume::run;
        }
        if (verb == "next" || verb == "n") {
            return Resume::step_over;
        }
        if (verb == "step" || verb == "s") {
            return Resume::step_into;
        }
        if (verb == "finish" || verb == "fin") {
            if (frames.size() < 2U) {
                out_ << "\"finish\" not meaningful in the outermost frame.\n";
                continue;
            }
            const auto where = location_of(frame);
            out_ << "Run till exit from #0  " << frame.name << " () at "
                 << file_name(where.file) << ':' << where.line << '\n';
            return Resume::step_out;
        }
        if (verb == "quit" || verb == "q" || verb == "kill" || verb == "k") {
            quit_ = true;
            return Resume::quit;
        }
        if (verb == "run" || verb == "r") {
            out_ << "The program is already running.\n";
            continue;
        }
        if (verb == "backtrace" || verb == "bt" || verb == "where") {
            for (std::size_t i = 0; i < frames.size(); ++i) {
                const auto where = location_of(*frames[i]);
                out_ << '#' << i << "  " << frames[i]->name << " () at "
                     << file_name(where.file) << ':' << where.line << '\n';
            }
            continue;
        }
        if (verb == "print" || verb == "p" || verb == "?") {
            print_value(interpreter, rest);
            continue;
        }
        if (!common_command(verb, rest)) {
            out_ << "Undefined command: \"" << verb << "\".  Try \"help\".\n";
        }
    }
    return Resume::quit;  // end of input
}

int Terminal::finish(const Evaluation& result) {
    flush_output(result.success ? std::string_view(result.output)
                                : std::string_view(result.partial_output),
                 result.debug_output);
    if (!at_line_start_) {
        out_ << '\n';
        at_line_start_ = true;
    }
    if (quit_) {
        return 0;
    }
    if (result.success) {
        out_ << "[Program exited normally]\n";
        return 0;
    }
    const auto where = error_location(result);
    if (!where.file.empty()) {
        out_ << file_name(where.file) << ':' << where.line << ':'
             << result.error_column << ": ";
    }
    out_ << result.diagnostic << '\n';
    if (result.vb_error_number != 0) {
        out_ << "Run-time error '" << result.vb_error_number
             << "': " << result.vb_error_description << '\n';
    }
    out_ << "[Program exited with an error]\n";
    return 1;
}

}  // namespace wfc::debugger
