#include "terminal.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <future>
#include <initializer_list>
#include <istream>
#include <ostream>

#include "target.hpp"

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

// Splits a command into its verb and the rest; `?x` is `? x`.
void split_command(const std::string& line, std::string& verb,
                   std::string& rest) {
    const auto space = line.find_first_of(" \t");
    verb = line.substr(0, space);
    rest = space == std::string::npos ? std::string{}
                                      : trimmed(line.substr(space));
    if (verb.size() > 1 && verb.front() == '?') {
        rest = trimmed(verb.substr(1) + " " + rest);
        verb = "?";
    }
}

// Begins the line that answers `evaluate`, so that a front end can tell it
// from what the program prints.
constexpr char kAnswer = '\x1e';

// Text on one line: a value may hold line breaks.
std::string one_line(const std::string& text) {
    std::string shown;
    for (const char c : text) {
        if (c == '\r') {
            shown += "\\r";
        } else if (c == '\n') {
            shown += "\\n";
        } else {
            shown.push_back(c == '\t' || c == kAnswer ? ' ' : c);
        }
    }
    return shown;
}

// A message without the `WFCnnnn: ` before it.
std::string plain_message(const std::string& text) {
    const auto colon = text.find(": ");
    if (colon == 7 && text.starts_with("WFC") &&
        text.find_first_not_of("0123456789", 3) == colon) {
        return text.substr(colon + 2);
    }
    return text;
}

std::string where_of(const Breakpoint& breakpoint) {
    if (!breakpoint.function.empty()) {
        return breakpoint.function;
    }
    return file_name(breakpoint.file) + ":" + std::to_string(breakpoint.line);
}

bool is_any(const std::string& verb, std::initializer_list<const char*> names) {
    for (const char* name : names) {
        if (verb == name) {
            return true;
        }
    }
    return false;
}

constexpr const char* kHelp =
    "Running:  run, continue (c), next (n), step (s), finish, quit (q)\n"
    "Breaking: break [FILE:]LINE | PROC [if EXPR], tbreak, watch EXPR,\n"
    "          delete [N], enable [N], disable [N], condition N [EXPR],\n"
    "          ignore N COUNT, info break, catch error all|unhandled|none\n"
    "Stack:    backtrace (bt), frame N, up [N], down [N]\n"
    "Data:     print EXPR (p, ?), whatis EXPR, set var STATEMENT,\n"
    "          info locals, info globals, display EXPR, undisplay [N],\n"
    "          evaluate NAME EXPR (an answer for front ends)\n";

}  // namespace

Terminal::Terminal(const LoadedProject& project, std::istream& in,
                   std::ostream& out, const bool prompt)
    : Session(project), in_(in), out_(out), prompt_(prompt) {}

bool Terminal::read_command(std::string& line, Target* const target) {
    if (prompt_) {
        out_ << "(wfc) ";
    }
    // What the stop printed reaches a front end that reads the output
    // through a pipe or a file (WFC Editor) before the debugger waits.
    out_ << std::flush;
    bool read = false;
    if (target != nullptr && target->has_windows()) {
        auto pending = std::async(std::launch::async, [&] {
            return static_cast<bool>(std::getline(in_, line));
        });
        while (pending.wait_for(std::chrono::milliseconds(50)) !=
               std::future_status::ready) {
            target->repaint();
        }
        read = pending.get();
    } else {
        read = static_cast<bool>(std::getline(in_, line));
    }
    if (!read) {
        quit_ = true;
        return false;
    }
    line = trimmed(line);
    return true;
}

void Terminal::line_start() {
    if (!at_line_start_) {
        out_ << '\n';
        at_line_start_ = true;
    }
}

bool Terminal::common_command(const std::string& verb,
                              const std::string& rest) {
    if (is_any(verb, {"break", "b", "tbreak"})) {
        std::string error;
        const auto id = add_breakpoint(rest, verb == "tbreak", error);
        if (!id.has_value()) {
            out_ << error << '\n';
            return true;
        }
        const auto& added = breakpoints().back();
        out_ << (added.temporary ? "Temporary breakpoint " : "Breakpoint ")
             << *id << " at " << where_of(added) << '\n';
        return true;
    }
    if (is_any(verb, {"delete", "d"})) {
        if (rest.empty()) {
            delete_all_breakpoints();
        } else if (!delete_breakpoint(std::atoi(rest.c_str()))) {
            out_ << "No breakpoint number " << rest << ".\n";
        }
        return true;
    }
    if (is_any(verb, {"enable", "disable"})) {
        const bool enabled = verb == "enable";
        if (rest.empty()) {
            for (const auto& item : breakpoints()) {
                find_breakpoint(item.id)->enabled = enabled;
            }
        } else if (auto* found = find_breakpoint(std::atoi(rest.c_str()))) {
            found->enabled = enabled;
        } else {
            out_ << "No breakpoint number " << rest << ".\n";
        }
        return true;
    }
    if (verb == "condition" || verb == "ignore") {
        const auto space = rest.find(' ');
        const auto number = rest.substr(0, space);
        const auto value = space == std::string::npos
                               ? std::string{}
                               : trimmed(rest.substr(space));
        auto* found = find_breakpoint(std::atoi(number.c_str()));
        if (found == nullptr) {
            out_ << "No breakpoint number " << number << ".\n";
            return true;
        }
        if (verb == "condition") {
            found->condition = value;
            if (value.empty()) {
                out_ << "Breakpoint " << found->id << " now unconditional.\n";
            }
        } else {
            found->ignore = static_cast<std::size_t>(std::atoi(value.c_str()));
            out_ << "Will ignore next " << found->ignore
                 << " crossings of breakpoint " << found->id << ".\n";
        }
        return true;
    }
    if (verb == "catch") {
        const auto mode = rest.rfind("error", 0) == 0 ? trimmed(rest.substr(5))
                                                      : std::string{"?"};
        if (mode == "all") {
            set_error_break(ErrorBreak::all);
        } else if (mode == "unhandled" || mode.empty()) {
            set_error_break(ErrorBreak::unhandled);
        } else if (mode == "none") {
            set_error_break(ErrorBreak::none);
        } else {
            out_ << "Usage: catch error [all|unhandled|none]\n";
            return true;
        }
        out_ << "Break on " << (mode.empty() ? "unhandled" : mode)
             << " run-time errors.\n";
        return true;
    }
    if (is_any(verb, {"info", "i"}) &&
        is_any(rest, {"break", "breakpoints", "b", "watchpoints"})) {
        if (breakpoints().empty() && watches().empty()) {
            out_ << "No breakpoints or watchpoints.\n";
            return true;
        }
        out_ << "Num  Type        Enb  Hits  What\n";
        for (const auto& item : breakpoints()) {
            out_ << item.id << "    breakpoint  " << (item.enabled ? 'y' : 'n')
                 << "    " << item.hits << "     " << where_of(item)
                 << (item.temporary ? " (temporary)" : "") << '\n';
            if (!item.condition.empty()) {
                out_ << "        stop only if " << item.condition << '\n';
            }
            if (item.ignore > 0) {
                out_ << "        will ignore next " << item.ignore << " hits\n";
            }
        }
        for (const auto& item : watches()) {
            out_ << item.id << "    watchpoint  y    " << item.hits << "     "
                 << item.expression << '\n';
        }
        return true;
    }
    if (is_any(verb, {"help", "h"})) {
        out_ << kHelp;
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
        std::string verb;
        std::string rest;
        split_command(line, verb, rest);
        if (is_any(verb, {"run", "r"})) {
            return true;
        }
        if (is_any(verb, {"quit", "q"})) {
            return false;
        }
        if (common_command(verb, rest)) {
            continue;
        }
        if (is_any(verb,
                   {"continue", "c",       "next",   "n",         "step",
                    "s",        "finish",  "bt",     "backtrace", "print",
                    "p",        "?",       "watch",  "frame",     "f",
                    "up",       "down",    "whatis", "set",       "display",
                    "info",     "evaluate"})) {
            out_ << "The program is not being run.\n";
        } else {
            out_ << "Undefined command: \"" << verb << "\".  Try \"help\".\n";
        }
    }
    return false;
}

void Terminal::program_output(const std::string_view text, bool /*debug*/) {
    // Seen while the program runs, also through a pipe.
    out_ << text << std::flush;
    at_line_start_ = !text.empty() ? text.back() == '\n' : at_line_start_;
}

void Terminal::show_location(const Frame& frame, const bool header) {
    line_start();
    const auto where = location_of(frame);
    if (header) {
        out_ << frame.name << " () at " << file_name(where.file) << ':'
             << where.line << '\n';
    }
    out_ << where.line << '\t' << source_line(where) << '\n';
}

void Terminal::show_frame(const std::vector<const Frame*>& frames,
                          const std::size_t index) {
    const auto& frame = *frames[index];
    const auto where = location_of(frame);
    out_ << '#' << index << "  " << frame.name << " () at "
         << file_name(where.file) << ':' << where.line << '\n';
    out_ << where.line << '\t' << source_line(where) << '\n';
}

void Terminal::show_displays(Target& target, const Frame& frame) {
    for (const auto& display : displays_) {
        std::string shown;
        if (target.evaluate(display.expression, shown, &frame)) {
            out_ << display.id << ": " << display.expression << " = " << shown
                 << '\n';
        }
    }
}

void Terminal::print_value(Target& target, const Frame& frame,
                           const std::string& expression) {
    if (expression.empty()) {
        out_ << "Argument required (expression to compute).\n";
        return;
    }
    std::string shown;
    if (target.evaluate(expression, shown, &frame)) {
        out_ << '$' << value_number_++ << " = " << shown << '\n';
    } else {
        out_ << shown << '\n';
    }
}

bool Terminal::inspect_command(Target& target,
                               const std::vector<const Frame*>& frames,
                               const std::string& verb,
                               const std::string& rest) {
    const auto& frame = *frames[selected_];
    if (is_any(verb, {"backtrace", "bt", "where"})) {
        for (std::size_t i = 0; i < frames.size(); ++i) {
            const auto where = location_of(*frames[i]);
            out_ << '#' << i << "  " << frames[i]->name << " () at "
                 << file_name(where.file) << ':' << where.line << '\n';
        }
        return true;
    }
    if (is_any(verb, {"frame", "f", "up", "down"})) {
        std::size_t chosen = selected_;
        const auto count =
            rest.empty() ? 1U
                         : static_cast<std::size_t>(std::atoi(rest.c_str()));
        if (verb == "up") {
            chosen = std::min(selected_ + count, frames.size() - 1U);
            if (selected_ + 1U >= frames.size()) {
                out_ << "Initial frame selected; you cannot go up.\n";
                return true;
            }
        } else if (verb == "down") {
            if (selected_ == 0) {
                out_ << "Bottom (innermost) frame selected; you cannot go "
                        "down.\n";
                return true;
            }
            chosen = selected_ >= count ? selected_ - count : 0;
        } else if (!rest.empty()) {
            chosen = static_cast<std::size_t>(std::atoi(rest.c_str()));
            if (chosen >= frames.size()) {
                out_ << "No frame at level " << rest << ".\n";
                return true;
            }
        }
        selected_ = chosen;
        show_frame(frames, selected_);
        return true;
    }
    if (is_any(verb, {"print", "p", "?", "inspect"})) {
        print_value(target, frame, rest);
        return true;
    }
    if (verb == "evaluate") {
        // For a front end's watch list: `evaluate NAME EXPR` answers with
        // NAME, "=", the type and the value, or NAME, "!" and the reason
        // there is no value, separated by tabs.
        std::string name;
        std::string expression;
        split_command(rest, name, expression);
        std::string shown;
        std::string type;
        const bool known = !expression.empty() &&
                           target.evaluate(expression, shown, &frame, &type);
        if (expression.empty()) {
            shown = "Argument required (expression to compute).";
        }
        line_start();
        out_ << kAnswer << name
             << (known ? "\t=\t" + one_line(type) + '\t' : "\t!\t")
             << one_line(known ? shown : plain_message(shown)) << '\n';
        return true;
    }
    if (verb == "whatis" || verb == "ptype") {
        std::string shown;
        std::string type;
        if (target.evaluate(rest, shown, &frame, &type)) {
            out_ << "type = " << type << '\n';
        } else {
            out_ << shown << '\n';
        }
        return true;
    }
    if (verb == "set") {
        auto statement = rest;
        if (statement.rfind("var ", 0) == 0 ||
            statement.rfind("variable ", 0) == 0) {
            statement = trimmed(statement.substr(statement.find(' ')));
        }
        std::string message;
        if (!target.execute(statement, message, &frame)) {
            out_ << message << '\n';
        }
        return true;
    }
    if (is_any(verb, {"info", "i"}) && is_any(rest, {"locals", "args"})) {
        const auto locals = target.locals(frame);
        if (locals.empty()) {
            out_ << "No locals.\n";
        }
        for (const auto& variable : locals) {
            out_ << variable.name << " = " << variable.value << '\n';
        }
        return true;
    }
    if (is_any(verb, {"info", "i"}) && is_any(rest, {"globals", "variables"})) {
        const auto globals = target.globals();
        if (globals.empty()) {
            out_ << "No module variables.\n";
        }
        for (const auto& variable : globals) {
            out_ << variable.name << " As " << variable.type << " = "
                 << variable.value << '\n';
        }
        return true;
    }
    if (verb == "watch") {
        std::string error;
        const auto id = add_watch(target, rest, frame, error);
        if (!id.has_value()) {
            out_ << error << '\n';
        } else {
            out_ << "Watchpoint " << *id << ": " << rest << '\n';
        }
        return true;
    }
    if (verb == "display") {
        if (rest.empty()) {
            show_displays(target, frame);
            return true;
        }
        displays_.push_back({next_display_++, rest});
        std::string shown;
        if (target.evaluate(rest, shown, &frame)) {
            out_ << displays_.back().id << ": " << rest << " = " << shown
                 << '\n';
        } else {
            out_ << shown << '\n';
        }
        return true;
    }
    if (verb == "undisplay") {
        if (rest.empty()) {
            displays_.clear();
            return true;
        }
        const int id = std::atoi(rest.c_str());
        std::erase_if(displays_,
                      [id](const Display& item) { return item.id == id; });
        return true;
    }
    return false;
}

Resume Terminal::stopped(Target& target, const Stop& stop) {
    const auto frames = visible_frames();
    if (frames.empty()) {
        return Resume::run;
    }
    selected_ = 0;
    const auto& frame = *frames.front();
    const bool changed =
        frame.name != last_frame_ || frames.size() != last_depth_;
    last_frame_ = frame.name;
    last_depth_ = frames.size();
    switch (stop.reason) {
        case StopReason::breakpoint:
            line_start();
            if (!stop.message.empty()) {
                out_ << stop.message << '\n';
            }
            out_ << '\n'
                 << (stop.breakpoint.temporary ? "Temporary breakpoint "
                                               : "Breakpoint ")
                 << stop.breakpoint.id << ", ";
            show_location(frame, true);
            break;
        case StopReason::watch:
            line_start();
            out_ << "\nWatchpoint " << stop.watch.id << ": "
                 << stop.watch.expression
                 << "\n\nOld value = " << stop.old_value
                 << "\nNew value = " << stop.watch.value << '\n';
            show_location(frame, true);
            break;
        case StopReason::stop_statement:
            line_start();
            out_ << "\nProgram stopped at a Stop statement.\n";
            show_location(frame, true);
            break;
        case StopReason::assertion:
            line_start();
            out_ << "\nDebug.Assert failed.\n";
            show_location(frame, true);
            break;
        case StopReason::error:
            line_start();
            out_ << '\n' << stop.message << '\n';
            show_location(frame, true);
            break;
        case StopReason::watch_scope:
            line_start();
            out_ << "\nWatchpoint " << stop.watch.id
                 << " deleted because the program has left the procedure "
                    "in\nwhich its expression is valid.\n";
            show_location(frame, true);
            break;
        default:
            show_location(frame, changed);
            break;
    }
    show_displays(target, frame);
    std::string line;
    while (read_command(line, &target)) {
        if (line.empty()) {
            continue;
        }
        std::string verb;
        std::string rest;
        split_command(line, verb, rest);
        if (is_any(verb, {"continue", "c"})) {
            return Resume::run;
        }
        if (is_any(verb, {"next", "n"})) {
            return Resume::step_over;
        }
        if (is_any(verb, {"step", "s"})) {
            return Resume::step_into;
        }
        if (is_any(verb, {"finish", "fin"})) {
            if (frames.size() < 2U) {
                out_ << "\"finish\" not meaningful in the outermost frame.\n";
                continue;
            }
            const auto where = location_of(frame);
            out_ << "Run till exit from #0  " << frame.name << " () at "
                 << file_name(where.file) << ':' << where.line << '\n';
            return Resume::step_out;
        }
        if (is_any(verb, {"quit", "q", "kill", "k"})) {
            quit_ = true;
            return Resume::quit;
        }
        if (is_any(verb, {"run", "r"})) {
            out_ << "The program is already running.\n";
            continue;
        }
        if (inspect_command(target, frames, verb, rest) ||
            common_command(verb, rest)) {
            continue;
        }
        out_ << "Undefined command: \"" << verb << "\".  Try \"help\".\n";
    }
    return Resume::quit;  // end of input
}

int Terminal::finish_native(const int code) {
    line_start();
    if (code == 0) {
        out_ << "[Program exited normally]\n";
    } else {
        out_ << "[Program exited with code " << code << "]\n";
    }
    return code;
}

int Terminal::finish(const Evaluation& result) {
    flush_output(result.success ? std::string_view(result.output)
                                : std::string_view(result.partial_output),
                 result.debug_output);
    line_start();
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
