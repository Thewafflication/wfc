#include "session.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>

#include "../interpreter/interpreter.hpp"
#include "target.hpp"

namespace wfc::debugger {

namespace {

std::string lowered(std::string_view text) {
    std::string result(text);
    for (auto& ch : result) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return result;
}

bool is_space(const char ch) {
    return ch == ' ' || ch == '\t';
}

bool is_name_char(const char ch) {
    return std::isalnum(static_cast<unsigned char>(ch)) != 0 || ch == '_';
}

// The interpreter as a debugging target: each frame's variables are where
// its DebugFrame says.
class InterpreterTarget final : public Target {
public:
    explicit InterpreterTarget(detail::Interpreter& interpreter)
        : in_(interpreter) {}

    bool evaluate(const std::string_view expression, std::string& shown,
                  const Frame* frame, std::string* type) override {
        return in_.debug_evaluate(expression, shown,
                                  frame != nullptr ? &frame->state : nullptr,
                                  type);
    }
    bool execute(const std::string_view statement, std::string& message,
                 const Frame* frame) override {
        return in_.debug_execute(statement, message,
                                 frame != nullptr ? &frame->state : nullptr);
    }
    std::vector<detail::DebugVariable> locals(const Frame& frame) override {
        return in_.debug_locals(frame.state);
    }
    std::vector<detail::DebugVariable> globals() override {
        return in_.debug_module_variables();
    }
    std::vector<detail::DebugVariable> children(
        const std::string_view root, const std::vector<std::string>& steps,
        const Frame* frame) override {
        return in_.debug_children(root, steps,
                                  frame != nullptr ? &frame->state : nullptr);
    }
    std::string_view output() override { return in_.program_output(); }
    std::string_view debug_output() override {
        return in_.program_debug_output();
    }
    bool has_windows() override { return in_.debug_has_windows(); }
    void repaint() override { in_.debug_repaint(); }

private:
    detail::Interpreter& in_;
};

std::string file_stem(const std::string& file) {
    return std::filesystem::path(file).stem().string();
}

}  // namespace

Session::Session(const LoadedProject& project) : project_(project) {}

std::string Session::default_file() const {
    if (!project_.module_spans.empty()) {
        return project_.module_spans.front().file;
    }
    if (!project_.class_files.empty()) {
        return project_.class_files.front();
    }
    return {};
}

// A file of the program named by its path or its file name (any case).
std::string Session::resolve_file(const std::string_view name) const {
    const auto wanted = lowered(name);
    const auto normal = [](const std::string& path) {
        std::error_code ignored;
        auto full = std::filesystem::weakly_canonical(
            std::filesystem::absolute(path, ignored), ignored);
        return lowered(full.make_preferred().string());
    };
    const auto wanted_full = normal(std::string(name));
    std::vector<std::string> files;
    for (const auto& span : project_.module_spans) {
        files.push_back(span.file);
    }
    files.insert(files.end(), project_.class_files.begin(),
                 project_.class_files.end());
    for (const auto& file : files) {
        if (lowered(file) == wanted || normal(file) == wanted_full) {
            return file;
        }
    }
    for (const auto& file : files) {
        if (lowered(std::filesystem::path(file).filename().string()) ==
            wanted) {
            return file;
        }
    }
    return {};
}

std::optional<int> Session::add_breakpoint(std::string_view spec,
                                           const bool temporary,
                                           std::string& error) {
    std::string condition;
    const auto lower = lowered(spec);
    if (const auto at = lower.find(" if "); at != std::string::npos) {
        condition = std::string(spec.substr(at + 4U));
        spec = spec.substr(0, at);
    } else if (lower.rfind("if ", 0) == 0) {
        condition = std::string(spec.substr(3));
        spec = {};
    }
    std::string_view file_part;
    std::string_view line_part = spec;
    if (const auto colon = spec.rfind(':'); colon != std::string_view::npos) {
        file_part = spec.substr(0, colon);
        line_part = spec.substr(colon + 1);
    }
    std::size_t line = 0;
    const bool numeric =
        !line_part.empty() &&
        std::all_of(line_part.begin(), line_part.end(), [](const char ch) {
            return std::isdigit(static_cast<unsigned char>(ch)) != 0;
        });
    if (!numeric && file_part.empty() && !spec.empty() &&
        std::all_of(spec.begin(), spec.end(), [](const char ch) {
            return is_name_char(ch) || ch == '.';
        })) {
        // `break Proc` / `break Module.Proc` / `break Class.Member`.
        Breakpoint breakpoint;
        breakpoint.id = next_breakpoint_++;
        breakpoint.function = std::string(spec);
        breakpoint.temporary = temporary;
        breakpoint.condition = condition;
        breakpoints_.push_back(breakpoint);
        return breakpoint.id;
    }
    if (numeric) {
        for (const char ch : line_part) {
            line = line * 10U + static_cast<std::size_t>(ch - '0');
        }
    }
    if (line_part.empty() || line == 0) {
        error = "Bad line number \"" + std::string(line_part) + "\".";
        return std::nullopt;
    }
    const auto file =
        file_part.empty() ? default_file() : resolve_file(file_part);
    if (file.empty()) {
        error = "No source file named " + std::string(file_part) + ".";
        return std::nullopt;
    }
    Breakpoint breakpoint;
    breakpoint.id = next_breakpoint_++;
    breakpoint.file = file;
    breakpoint.line = line;
    breakpoint.temporary = temporary;
    breakpoint.condition = condition;
    breakpoints_.push_back(breakpoint);
    return breakpoint.id;
}

Breakpoint* Session::find_breakpoint(const int id) {
    for (auto& breakpoint : breakpoints_) {
        if (breakpoint.id == id) {
            return &breakpoint;
        }
    }
    return nullptr;
}

bool Session::takes(Target& target, Breakpoint& breakpoint,
                    std::string& message) {
    if (!breakpoint.enabled) {
        return false;
    }
    if (!breakpoint.condition.empty()) {
        std::string shown;
        if (!target.evaluate("CBool(" + breakpoint.condition + ")", shown,
                             &frames_.back())) {
            message = "Error in testing condition for breakpoint " +
                      std::to_string(breakpoint.id) + ": " + shown;
            return true;
        }
        if (shown != "True") {
            return false;
        }
    }
    ++breakpoint.hits;
    if (breakpoint.ignore > 0) {
        --breakpoint.ignore;
        return false;
    }
    if (!breakpoint.hit_condition.empty()) {
        // `N` (= N), `= N`, `== N`, `> N`, `>= N`, `< N`, `<= N`, `% N`.
        std::string op;
        std::size_t at = 0;
        const auto& text = breakpoint.hit_condition;
        while (at < text.size() &&
               (text[at] == ' ' || text[at] == '>' || text[at] == '<' ||
                text[at] == '=' || text[at] == '%')) {
            if (text[at] != ' ') {
                op.push_back(text[at]);
            }
            ++at;
        }
        const auto count = static_cast<std::size_t>(
            std::strtoull(text.c_str() + at, nullptr, 10));
        const auto hits = breakpoint.hits;
        const bool passes = op == ">="   ? hits >= count
                            : op == ">"  ? hits > count
                            : op == "<=" ? hits <= count
                            : op == "<"  ? hits < count
                            : op == "%"  ? count != 0 && hits % count == 0
                                         : hits == count;
        if (!passes) {
            return false;
        }
    }
    return true;
}

void Session::clear_line_breakpoints(const std::string& file) {
    std::erase_if(breakpoints_, [&](const Breakpoint& item) {
        return item.function.empty() && item.file == file;
    });
}

void Session::clear_function_breakpoints() {
    std::erase_if(breakpoints_, [](const Breakpoint& item) {
        return !item.function.empty();
    });
}

std::string Session::log_text(Target& target, const std::string& message) {
    std::string text;
    for (std::size_t i = 0; i < message.size(); ++i) {
        const auto close = message.find('}', i);
        if (message[i] != '{' || close == std::string::npos) {
            text.push_back(message[i]);
            continue;
        }
        std::string shown;
        static_cast<void>(target.evaluate(
            message.substr(i + 1U, close - i - 1U), shown, &frames_.back()));
        if (shown.size() >= 2U && shown.front() == '"' && shown.back() == '"') {
            shown = shown.substr(1, shown.size() - 2U);
        }
        text += shown;
        i = close;
    }
    return text;
}

bool Session::delete_breakpoint(const int id) {
    const auto watch =
        std::find_if(watches_.begin(), watches_.end(),
                     [id](const Watch& item) { return item.id == id; });
    if (watch != watches_.end()) {
        watches_.erase(watch);
        return true;
    }
    const auto found =
        std::find_if(breakpoints_.begin(), breakpoints_.end(),
                     [id](const Breakpoint& item) { return item.id == id; });
    if (found == breakpoints_.end()) {
        return false;
    }
    breakpoints_.erase(found);
    return true;
}

void Session::add_module(const std::string_view name,
                         const std::string_view text,
                         const std::vector<std::size_t>& joined) {
    Module module;
    module.name = std::string(name);
    module.text = text;
    module.line_starts.push_back(0);
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\n') {
            module.line_starts.push_back(i + 1U);
        }
    }
    module.joined = joined;
    std::sort(module.joined.begin(), module.joined.end());
    modules_.push_back(std::move(module));
    if (frames_.empty() && name.empty()) {
        Frame top;
        top.state.source = text;
        top.name = "(module level)";
        frames_.push_back(top);
    }
}

const Session::Module* Session::find_module(const char* const data) const {
    for (const auto& module : modules_) {
        if (module.text.data() == data) {
            return &module;
        }
    }
    return nullptr;
}

Location Session::location(const Module& module,
                           const std::size_t offset) const {
    const auto after = std::upper_bound(module.line_starts.begin(),
                                        module.line_starts.end(), offset);
    std::size_t line =
        static_cast<std::size_t>(after - module.line_starts.begin());
    line += static_cast<std::size_t>(
        std::lower_bound(module.joined.begin(), module.joined.end(), offset) -
        module.joined.begin());
    return place(module.name, line);
}

// The file and line of a line of a module's text (`module_name` empty: the
// standard modules, joined in one text).
Location Session::place(const std::string& module_name,
                        const std::size_t line) const {
    Location where;
    where.line = line;
    if (module_name.empty()) {
        for (const auto& span : project_.module_spans) {
            if (span.first_line <= line) {
                where.file = span.file;
                where.line = line - span.first_line + 1U;
            }
        }
        return where;
    }
    const auto wanted = lowered(module_name);
    for (std::size_t i = 0; i < project_.class_names.size(); ++i) {
        if (lowered(project_.class_names[i]) == wanted &&
            i < project_.class_files.size()) {
            where.file = project_.class_files[i];
        }
    }
    return where;
}

Location Session::error_location(const Evaluation& result) const {
    if (result.error_line == 0) {
        return {};
    }
    return place(result.error_module, result.error_line);
}

// Only the first statement of a line stops, as in Visual Basic: one whose line
// holds nothing before it but blanks or a line label.
bool Session::begins_line(const Module& module,
                          const std::size_t offset) const {
    const auto after = std::upper_bound(module.line_starts.begin(),
                                        module.line_starts.end(), offset);
    std::size_t position = *(after - 1);
    const auto text = module.text;
    while (position < offset && is_space(text[position])) {
        ++position;
    }
    if (position == offset) {
        return true;
    }
    // `label:` or a line number.
    const auto label_start = position;
    while (position < offset && is_name_char(text[position])) {
        ++position;
    }
    if (position == label_start) {
        return false;
    }
    if (position < offset && text[position] == ':') {
        ++position;
    } else if (std::isdigit(static_cast<unsigned char>(text[label_start])) ==
               0) {
        return false;
    }
    while (position < offset && is_space(text[position])) {
        ++position;
    }
    return position == offset;
}

// Declarations are not executable: Visual Basic does not stop on them.
bool Session::declares(const Module& module, const std::size_t offset) const {
    std::size_t end = offset;
    while (end < module.text.size() && is_name_char(module.text[end])) {
        ++end;
    }
    const auto word = lowered(module.text.substr(offset, end - offset));
    const bool followed =
        end < module.text.size() && is_space(module.text[end]);
    if (!followed) {
        return false;
    }
    if (word == "dim" || word == "const" || word == "static") {
        return true;
    }
    // Module-level declarations and procedure headers.
    static const char* const kDeclarations[] = {
        "option",   "attribute", "type",       "enum",   "declare",
        "public",   "private",   "global",     "friend", "sub",
        "function", "property",  "implements", "event"};
    for (const char* declaration : kDeclarations) {
        if (word == declaration) {
            return true;
        }
    }
    // DefInt A-Z and the like.
    return word.size() == 6 && word.rfind("def", 0) == 0;
}

// A standard module's name: its `Attribute VB_Name`, else its file name.
std::string Session::module_name(const std::string& file) const {
    for (const auto& line : lines_of(file)) {
        const auto lower = lowered(line);
        if (lower.rfind("attribute vb_name", 0) != 0) {
            continue;
        }
        const auto open = line.find('"');
        const auto close = line.find('"', open + 1U);
        if (open != std::string::npos && close != std::string::npos) {
            return line.substr(open + 1U, close - open - 1U);
        }
    }
    return file_stem(file);
}

bool Session::names_procedure(const std::string& spec,
                              const std::string& name) const {
    const auto full = lowered(name);
    const auto wanted = lowered(spec);
    return full == wanted ||
           (full.size() > wanted.size() && full.ends_with("." + wanted));
}

std::string Session::procedure_name(const std::string& module,
                                    const std::string& spelling,
                                    const std::string& file) const {
    const auto owner = module.empty() ? module_name(file) : module;
    return owner + "." + spelling;
}

Location Session::location_of(const Frame& frame) const {
    if (frame.module == nullptr && frame.place.line != 0) {
        return frame.place;  // a frame of native code
    }
    if (const auto* module = find_module(frame.module)) {
        return location(*module, frame.offset);
    }
    return {};
}

std::vector<const Frame*> Session::visible_frames() const {
    std::vector<const Frame*> visible;
    for (auto frame = frames_.rbegin(); frame != frames_.rend(); ++frame) {
        const bool native = frame->module == nullptr && frame->place.line != 0;
        if (!frame->started ||
            (!native && find_module(frame->module) == nullptr)) {
            continue;
        }
        // Not the `Call Main` a project adds after its modules' text.
        const auto where = location_of(*frame);
        if (where.line > lines_of(where.file).size()) {
            continue;
        }
        visible.push_back(&*frame);
    }
    return visible;
}

const std::vector<std::string>& Session::lines_of(
    const std::string& file) const {
    auto found = file_lines_.find(file);
    if (found == file_lines_.end()) {
        std::vector<std::string> lines;
        std::ifstream stream(std::filesystem::path(file), std::ios::binary);
        std::string line;
        while (std::getline(stream, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            lines.push_back(line);
        }
        found = file_lines_.emplace(file, std::move(lines)).first;
    }
    return found->second;
}

std::string Session::source_line(const Location& where) const {
    if (where.file.empty() || where.line == 0) {
        return {};
    }
    const auto& lines = lines_of(where.file);
    if (where.line > lines.size()) {
        return {};
    }
    return lines[where.line - 1U];
}

void Session::flush_output(const std::string_view output,
                           const std::string_view debug_output) {
    printed_output_ = std::min(printed_output_, output.size());
    printed_debug_ = std::min(printed_debug_, debug_output.size());
    if (output.size() > printed_output_) {
        program_output(output.substr(printed_output_), false);
        printed_output_ = output.size();
    }
    if (debug_output.size() > printed_debug_) {
        program_output(debug_output.substr(printed_debug_), true);
        printed_debug_ = debug_output.size();
    }
}

bool Session::statement(detail::Interpreter& interpreter,
                        const std::string_view text, const std::size_t offset) {
    InterpreterTarget target(interpreter);
    flush_output(target.output(), target.debug_output());
    return on_statement(target, text, offset);
}

bool Session::on_statement(Target& target, const std::string_view text,
                           const std::size_t offset) {
    const auto* const module = find_module(text.data());
    if (module == nullptr || frames_.empty()) {
        return true;  // a built-in class written in VB
    }
    auto& frame = frames_.back();
    frame.module = text.data();
    frame.offset = offset;
    frame.started = true;
    if (!begins_line(*module, offset) || declares(*module, offset)) {
        return true;
    }
    return consider(target, location(*module, offset));
}

bool Session::on_native_line(Target& target, std::vector<Frame> frames,
                             const bool entry) {
    frames_ = std::move(frames);
    if (frames_.empty()) {
        return true;
    }
    auto& frame = frames_.back();
    if (entry) {
        for (const auto& breakpoint : breakpoints_) {
            if (!breakpoint.function.empty() &&
                names_procedure(breakpoint.function, frame.name)) {
                frame.entry_breakpoint = breakpoint.id;
                break;
            }
        }
    }
    return consider(target, frame.place);
}

bool Session::consider(Target& target, const Location& where) {
    auto& frame = frames_.back();
    if (!running(target)) {
        mode_ = Resume::quit;
        return false;
    }
    const auto depth = frames_.size();
    bool stop = false;
    Stop details;
    if (pause_requested_.exchange(false)) {
        stop = true;
        details.reason = StopReason::pause;
    }
    switch (mode_) {
        case Resume::step_into:
            stop = true;
            break;
        case Resume::step_over:
            stop = depth <= step_depth_;
            break;
        case Resume::step_out:
            stop = depth < step_depth_;
            break;
        default:
            break;
    }
    Breakpoint* hit = nullptr;
    if (frame.entry_breakpoint != 0) {
        auto* const entry = find_breakpoint(frame.entry_breakpoint);
        frame.entry_breakpoint = 0;
        if (entry != nullptr && takes(target, *entry, details.message)) {
            hit = entry;
        }
    }
    if (hit == nullptr && !breakpoints_.empty()) {
        for (auto& breakpoint : breakpoints_) {
            if (breakpoint.function.empty() && breakpoint.line == where.line &&
                breakpoint.file == where.file &&
                takes(target, breakpoint, details.message)) {
                hit = &breakpoint;
                break;
            }
        }
    }
    if (hit != nullptr && !hit->log_message.empty()) {
        const auto logged = log_text(target, hit->log_message) + "\n";
        flush_output(target.output(), target.debug_output());
        program_output(logged, true);
        hit = nullptr;
    }
    if (hit != nullptr) {
        stop = true;
        details.reason = StopReason::breakpoint;
        details.breakpoint = *hit;
        if (hit->temporary) {
            delete_breakpoint(hit->id);
        }
    }
    if (!watches_.empty() && check_watches(target, details)) {
        stop = true;
    }
    if (!stop) {
        return true;
    }
    // Not the `Call Main` a project adds after its modules' text: no line of
    // a file to show.
    if (where.file.empty() || where.line > line_count(where.file)) {
        return true;
    }
    flush_output(target.output(), target.debug_output());
    mode_ = stopped(target, details);
    step_depth_ = frames_.size();
    return mode_ != Resume::quit;
}

bool Session::check_watches(Target& target, Stop& stop) {
    for (auto watch = watches_.begin(); watch != watches_.end(); ++watch) {
        const auto frame = std::find_if(
            frames_.begin(), frames_.end(), [&](const Frame& item) {
                return item.serial == watch->frame_serial;
            });
        if (frame == frames_.end()) {
            stop.reason = StopReason::watch_scope;
            stop.watch = *watch;
            watches_.erase(watch);
            return true;
        }
        std::string value;
        if (!target.evaluate(watch->expression, value, &*frame)) {
            continue;
        }
        if (value != watch->value) {
            stop.reason = StopReason::watch;
            stop.old_value = watch->value;
            watch->value = value;
            ++watch->hits;
            stop.watch = *watch;
            return true;
        }
    }
    return false;
}

std::optional<int> Session::add_watch(Target& target,
                                      const std::string& expression,
                                      const Frame& frame, std::string& error) {
    Watch watch;
    if (!target.evaluate(expression, watch.value, &frame)) {
        error = watch.value;
        return std::nullopt;
    }
    watch.id = next_breakpoint_++;
    watch.expression = expression;
    watch.frame_serial = frame.serial;
    watches_.push_back(watch);
    return watch.id;
}

void Session::enter(const std::string_view text, const std::size_t body_start,
                    const std::string& name, const detail::DebugFrame& state) {
    Frame frame;
    frame.state = state;
    frame.serial = next_serial_++;
    frame.module = text.data();
    frame.offset = body_start;
    std::string shown = name;
    const auto* const module = find_module(text.data());
    if (module != nullptr && body_start > 0) {
        // The procedure's own spelling, from its header line.
        const auto header_end = body_start - 1U;
        const auto header_start =
            header_end == 0 ? 0 : text.rfind('\n', header_end - 1U);
        const auto first =
            header_start == std::string_view::npos ? 0 : header_start + 1U;
        const auto header = lowered(text.substr(first, header_end - first));
        for (auto at = header.find(name); at != std::string::npos;
             at = header.find(name, at + 1U)) {
            const auto end = at + name.size();
            if ((at == 0 || !is_name_char(header[at - 1U])) &&
                (end == header.size() || !is_name_char(header[end]))) {
                shown = std::string(text.substr(first + at, name.size()));
                break;
            }
        }
        const auto owner = module->name.empty()
                               ? module_name(location(*module, first).file)
                               : module->name;
        shown = owner + "." + shown;
    }
    frame.name = shown;
    const auto full = lowered(shown);
    for (const auto& breakpoint : breakpoints_) {
        if (breakpoint.function.empty()) {
            continue;
        }
        const auto wanted = lowered(breakpoint.function);
        if (full == wanted ||
            (full.size() > wanted.size() && full.ends_with("." + wanted))) {
            frame.entry_breakpoint = breakpoint.id;
            break;
        }
    }
    frames_.push_back(std::move(frame));
}

bool Session::breaks_on_error(const bool handled) const {
    switch (error_break_) {
        case ErrorBreak::all:
            return true;
        case ErrorBreak::unhandled:
            return !handled;
        default:
            return false;
    }
}

bool Session::break_here(detail::Interpreter& interpreter,
                         const std::string_view text, const std::size_t offset,
                         const detail::DebugBreak kind,
                         const std::string& message) {
    InterpreterTarget target(interpreter);
    return on_break(target, text, offset, kind, message);
}

bool Session::on_break(Target& target, const std::string_view text,
                       const std::size_t offset, const detail::DebugBreak kind,
                       const std::string& message) {
    if (!frames_.empty() && find_module(text.data()) != nullptr) {
        auto& frame = frames_.back();
        frame.module = text.data();
        frame.offset = offset;
        frame.started = true;
    }
    return report(target, kind, message);
}

bool Session::on_native_break(Target& target, std::vector<Frame> frames,
                              const detail::DebugBreak kind,
                              const std::string& message) {
    if (frames.empty()) {
        return true;
    }
    frames_ = std::move(frames);
    return report(target, kind, message);
}

bool Session::report(Target& target, const detail::DebugBreak kind,
                     const std::string& message) {
    Stop details;
    details.message = message;
    details.reason =
        kind == detail::DebugBreak::stop_statement ? StopReason::stop_statement
        : kind == detail::DebugBreak::assertion    ? StopReason::assertion
                                                   : StopReason::error;
    flush_output(target.output(), target.debug_output());
    mode_ = stopped(target, details);
    step_depth_ = frames_.size();
    return mode_ != Resume::quit;
}

void Session::leave(detail::Interpreter& interpreter) {
    // An event procedure may be the last to run for a while.
    flush_output(interpreter.program_output(),
                 interpreter.program_debug_output());
    if (frames_.size() > 1U) {
        frames_.pop_back();
    }
}

}  // namespace wfc::debugger
