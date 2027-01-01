// Interpreter: Statement dispatch and control flow (If, loops, Select, With,
// Exit, On Error). Internal to the WFC evaluator; not part of the public API.
// Split out of src/evaluator.cpp; see src/interpreter/README.md.

#include "interpreter.hpp"
#include "member_call.hpp"
#include "pds_screen.hpp"
#include "program_context.hpp"
#include "wfc/brun71/using.hpp"

namespace wfc::detail {

void Interpreter::skip_to_statement_end() noexcept {
    bool in_string = false;
    while (!at_end()) {
        const char c = current();
        if (c == '"') {
            in_string = !in_string;
        } else if (!in_string &&
                   ((c == ':' && peek(1) != '=') || c == '\r' || c == '\n')) {
            return;  // not the colon of `name:=value`
        } else if (!in_string && c == '\'') {
            skip_comment();
            return;
        }
        advance();
    }
}

bool Interpreter::recover_runtime_error(const std::size_t statement_start) {
    const Integer number = runtime_error_number();
    if (number == 0) {
        return false;
    }
    Scope& frame = scopes_.back();
    if (frame.on_error_mode == 0 || frame.in_error_handler) {
        return false;
    }
    // Erl is the last numbered line of the procedure that handles the
    // error, also when a procedure it called raised it (measured).
    err_erl_ = erl_;
    if (std::string_view(error_.diagnostic).substr(0, 7) != "WFC0300") {
        err_number_ = number;
        err_source_ = program_name();
        err_help_file_.clear();
        err_help_context_ = 0;
        err_description_ = vb_error_description(number);
    }
    skip_to_statement_end();
    frame.error_resume_next = offset_;
    frame.error_retry = statement_start;
    error_ = wfc::Evaluation{};
    if (frame.on_error_mode == 1) {
        execute_ = true;
        return true;
    }
    frame.in_error_handler = true;
    const bool in_procedure_context = in_procedure_body() &&
                                      current_procedure_def_ != nullptr &&
                                      frame.handler_depth == 0;
    if (!in_procedure_context) {
        jump_pending_ = true;
        jump_target_ = frame.on_error_label;
        set_error("WFC0999", "internal jump", statement_start);
        return false;
    }
    // Run the handler right here, in the failing statement's context, so
    // `Resume Next` / `Resume` continue inside any enclosing loop.
    const auto resume_point = offset_;
    const auto end_limit = current_procedure_def_->body_end;
    offset_ = frame.on_error_label;
    ++frame.handler_depth;
    frame.resume_signal = 0;
    bool completed = true;
    while (true) {
        skip_program_leading_trivia();
        if (offset_ >= end_limit || at_end()) {
            exit_sub_requested_ = true;
            exit_function_requested_ = true;
            offset_ = resume_point;
            break;
        }
        if (!parse_statement() || !consume_statement_end()) {
            completed = false;
            break;
        }
        if (frame.resume_signal != 0 || exit_sub_requested_ ||
            exit_function_requested_) {
            offset_ = resume_point;
            break;
        }
    }
    --frame.handler_depth;
    if (!completed) {
        return false;
    }
    if (frame.resume_signal == 2) {
        retry_statement_ = true;
    }
    frame.resume_signal = 0;
    execute_ = true;
    return true;
}

bool Interpreter::parse_statement() {
    struct Running final {
        std::size_t& depth;
        explicit Running(std::size_t& count) : depth(count) { ++depth; }
        ~Running() { --depth; }
        Running(const Running&) = delete;
        Running& operator=(const Running&) = delete;
    };
    const Running running(statement_depth_);
    // ON KEY (ADR-0011): a trapped key runs its handler before the next
    // statement of the module level.
    if (execute_ && pds::events_armed() && !in_procedure_body() &&
        !run_key_events()) {
        return false;
    }
    if (debug_hook_ != nullptr && execute_) {
        debug_error_reported_ = false;  // a new statement, no error yet
    }
    if (debug_hook_ != nullptr && execute_ &&
        !debug_hook_->statement(*this, source_, offset_)) {
        // The debugger ended the program, as `End` does.
        end_requested_ = true;
        set_error("WFC0998", "program ended", offset_);
        return false;
    }
    while (true) {
        const auto start = offset_;
        if (parse_statement_once()) {
            if (!retry_statement_) {
                return true;
            }
            retry_statement_ = false;
            offset_ = start;
            continue;
        }
        return false;
    }
}

bool Interpreter::parse_statement_once() {
    const auto start = offset_;
    const bool entry_execute = execute_;
    if (settle_held_objects() && parse_statement_core() &&
        settle_held_objects()) {
        return true;
    }
    if (!entry_execute || jump_pending_) {
        return false;
    }
    if (debug_hook_ != nullptr && !debug_error_reported_ && !end_requested_ &&
        runtime_error_number() != 0) {
        // The innermost failing statement breaks once (ADR-0013); the
        // statements around it fail with the same error.
        debug_error_reported_ = true;
        if (debug_hook_->breaks_on_error(debug_error_handled()) &&
            !debug_hook_->break_here(*this, source_, start, DebugBreak::error,
                                     debug_error_message())) {
            end_requested_ = true;
            set_error("WFC0998", "program ended", start);
            return false;
        }
    }
    // The nested statements of a block (If/For/While/Do/Select/With) recover
    // individually. An error that is still pending is one of the block's own
    // (a condition, a bound): the block is skipped as a whole and the program
    // goes on after it, as a program compiled to machine code does.
    {
        const auto saved = offset_;
        offset_ = start;
        skip_horizontal_whitespace();
        const bool is_block =
            consume_keyword("if") || consume_keyword("for") ||
            consume_keyword("while") || consume_keyword("do") ||
            consume_keyword("select") || consume_keyword("with");
        offset_ = saved;
        if (is_block) {
            const auto pending = error_;
            if (runtime_error_number() == 0 ||
                scopes_.back().on_error_mode == 0 ||
                scopes_.back().in_error_handler) {
                return false;
            }
            offset_ = start;
            execute_ = false;
            const bool skipped = parse_statement_core();
            execute_ = entry_execute;
            error_ = pending;
            if (!skipped) {
                offset_ = saved;
                return false;
            }
            return recover_runtime_error(start);
        }
    }
    execute_ = entry_execute;
    return recover_runtime_error(start);
}

bool Interpreter::run_gosub(const std::size_t target) {
    const auto return_point = offset_;
    const auto end_limit =
        in_procedure_body() && current_procedure_def_ != nullptr
            ? current_procedure_def_->body_end
            : source_.size();
    const auto frame_index = scopes_.size() - 1U;
    scopes_[frame_index].gosub_stack.push_back(return_point);
    const auto depth = scopes_[frame_index].gosub_stack.size();
    offset_ = target;
    while (true) {
        skip_program_leading_trivia();
        if (offset_ >= end_limit || at_end()) {
            // The routine ran into the end of the procedure: it ends.
            exit_sub_requested_ = true;
            exit_function_requested_ = true;
            break;
        }
        if (!parse_statement()) {
            if (take_pending_jump()) {
                continue;
            }
            if (scopes_.size() > frame_index &&
                scopes_[frame_index].gosub_stack.size() >= depth) {
                scopes_[frame_index].gosub_stack.resize(depth - 1U);
            }
            return false;
        }
        if (!consume_statement_end()) {
            return false;
        }
        if (gosub_return_requested_) {
            gosub_return_requested_ = false;
            exit_sub_requested_ = false;
            exit_function_requested_ = false;
            break;
        }
        if (exit_sub_requested_ || exit_function_requested_) {
            break;
        }
    }
    if (scopes_[frame_index].gosub_stack.size() >= depth) {
        scopes_[frame_index].gosub_stack.resize(depth - 1U);
    }
    offset_ = return_point;
    execute_ = true;
    return true;
}

bool Interpreter::take_pending_jump() {
    if (!jump_pending_) {
        return false;
    }
    jump_pending_ = false;
    error_ = wfc::Evaluation{};
    offset_ = jump_target_;
    execute_ = true;
    exit_sub_requested_ = false;
    exit_function_requested_ = false;
    return true;
}

std::size_t Interpreter::find_label(const std::string& label) const {
    std::size_t begin = 0;
    std::size_t end = source_.size();
    if (in_procedure_body() && current_procedure_def_ != nullptr) {
        begin = current_procedure_def_->body_start;
        end = std::min(end, current_procedure_def_->body_end);
    }
    std::size_t position = begin;
    while (position < end) {
        std::size_t line_end = source_.find('\n', position);
        if (line_end == std::string_view::npos || line_end > end) {
            line_end = end;
        }
        std::size_t i = position;
        while (i < line_end && (source_[i] == ' ' || source_[i] == '\t')) {
            ++i;
        }
        if (!label.empty() &&
            std::isdigit(static_cast<unsigned char>(label[0])) != 0) {
            std::size_t k = i;
            while (k < line_end &&
                   std::isdigit(static_cast<unsigned char>(source_[k])) != 0) {
                ++k;
            }
            if (k > i && source_.substr(i, k - i) == label) {
                return i;
            }
            position = line_end + 1;
            continue;
        }
        std::size_t j = 0;
        while (j < label.size() && i + j < line_end &&
               ascii_lower(source_[i + j]) == label[j]) {
            ++j;
        }
        if (j == label.size() && i + j < line_end && source_[i + j] == ':' &&
            (i + j + 1 >= line_end || source_[i + j + 1] != '=')) {
            return i;
        }
        position = line_end + 1;
    }
    return std::string::npos;
}

std::optional<std::string> Interpreter::parse_label_name() {
    skip_horizontal_whitespace();
    if (!at_end() && std::isdigit(static_cast<unsigned char>(current())) != 0) {
        std::string digits;
        while (!at_end() &&
               std::isdigit(static_cast<unsigned char>(current())) != 0) {
            digits.push_back(current());
            advance();
        }
        return digits;
    }
    return parse_identifier();
}

bool Interpreter::in_procedure_body() const noexcept {
    return scopes_.size() > 1U;
}

std::optional<bool> Interpreter::parse_error_handling_statement(
    const std::size_t statement_offset, const bool allow_label) {
    const auto start = offset_;
    const bool is_end = consume_keyword("end");
    const bool is_stop = !is_end && consume_keyword("stop");
    if (is_end || is_stop) {
        skip_horizontal_whitespace();
        if (!at_statement_end()) {
            offset_ = start;
            return std::nullopt;
        }
        // Under a debugger, `Stop` breaks there (ADR-0013).
        if (execute_ && is_stop && debug_hook_ != nullptr &&
            debug_hook_->break_here(*this, source_, statement_offset,
                                    DebugBreak::stop_statement, {})) {
            return true;
        }
        if (execute_) {
            end_requested_ = true;
            set_error("WFC0998", "program ended", statement_offset);
            return false;
        }
        return true;
    }
    if (consume_keyword("error")) {
        skip_horizontal_whitespace();
        if (at_statement_end()) {
            offset_ = start;
            return std::nullopt;
        }
        const auto number_offset = offset_;
        auto number = parse_expression();
        if (!number.has_value()) {
            return false;
        }
        if (!coerce_numeric_value(*number, Value{Integer{}}.index(),
                                  number_offset) ||
            !std::holds_alternative<Integer>(*number)) {
            set_error("WFC0073", "Error requires a Long number", number_offset);
            return false;
        }
        if (!execute_) {
            return true;
        }
        const Integer raised = std::get<Integer>(*number);
        if (raised < 1 || raised > 65535) {
            return raise_runtime(5, "Invalid procedure call or argument",
                                 statement_offset);
        }
        return raise_runtime(raised, vb_error_description(raised),
                             statement_offset);
    }
    if (consume_keyword("lset") || consume_keyword("rset")) {
        const bool right = ascii_lower(source_[start + 0]) == 'r';
        skip_horizontal_whitespace();
        const auto variable_offset = offset_;
        auto name = parse_identifier();
        if (!name.has_value()) {
            set_error("WFC0011", "expected variable name", variable_offset);
            return false;
        }
        const auto variable = find_variable(*name);
        if (variable.value == nullptr) {
            set_error("WFC0015", "undeclared variable", variable_offset);
            return false;
        }
        skip_horizontal_whitespace();
        if (!consume('=')) {
            set_error("WFC0014", "expected assignment operator", offset_);
            return false;
        }
        skip_horizontal_whitespace();
        auto value = parse_expression();
        if (!value.has_value()) {
            return false;
        }
        if (!execute_) {
            return true;
        }
        if (const auto* record = std::get_if<ObjectInstance>(&*value);
            record != nullptr &&
            std::holds_alternative<ObjectInstance>(*variable.value) &&
            is_udt_class(record->data->class_name)) {
            // LSet of one record to another of its type copies the fields; to
            // another type it copies the bytes, as many as both have.
            auto source = ObjectInstance{clone_udt(*record->data)};
            auto& target = std::get<ObjectInstance>(*variable.value);
            if (source.data->class_name == target.data->class_name) {
                *variable.value = Value{std::move(source)};
                return true;
            }
            Value from{std::move(source)};
            std::string bytes(udt_memory_layout(from, false, false).first,
                              '\0');
            if (right ||
                !transfer_udt_memory(from, false, false, bytes, 0U, true) ||
                !transfer_udt_memory(*variable.value, false, false, bytes, 0U,
                                     false)) {
                return raise_runtime(13, "Type mismatch", statement_offset);
            }
            return true;
        }
        // A number, Boolean or Date is written as its text; Null is refused.
        if (std::holds_alternative<Null>(*value)) {
            set_error("WFC0104", "Invalid use of Null", variable_offset);
            return false;
        }
        if (std::holds_alternative<Empty>(*value)) {
            value = Value{std::string{}};
        } else if (is_number(*value) || std::holds_alternative<bool>(*value) ||
                   std::holds_alternative<DateValue>(*value)) {
            value = Value{render(*value)};
        }
        auto* const target = std::get_if<std::string>(variable.value);
        const auto* text = std::get_if<std::string>(&*value);
        if (target == nullptr || text == nullptr) {
            set_error("WFC0016", "LSet/RSet require String operands",
                      variable_offset);
            return false;
        }
        const std::size_t width = utf16_length(*target);
        std::string aligned = *text;
        if (!is_ascii_text(aligned)) {
            auto wide = to_utf16_units(aligned);
            wide.resize(std::min(wide.size(), width));
            aligned = from_utf16_units(wide);
        } else {
            aligned.resize(std::min(aligned.size(), width));
        }
        const std::size_t used = utf16_length(aligned);
        if (used < width) {
            const std::string padding(width - used, ' ');
            aligned = right ? padding + aligned : aligned + padding;
        }
        *target = std::move(aligned);
        return true;
    }
    if (consume_keyword("return")) {
        skip_horizontal_whitespace();
        if (!at_statement_end()) {
            offset_ = start;
            return std::nullopt;
        }
        if (!execute_) {
            return true;
        }
        Scope& frame = scopes_.back();
        if (frame.gosub_stack.empty()) {
            return raise_runtime(3, "Return without GoSub", statement_offset);
        }
        frame.gosub_stack.pop_back();
        gosub_return_requested_ = true;
        exit_sub_requested_ = true;
        exit_function_requested_ = true;
        return true;
    }
    if (consume_keyword("gosub")) {
        skip_horizontal_whitespace();
        const auto label_offset = offset_;
        auto label = parse_label_name();
        if (!label.has_value()) {
            set_error("WFC0011", "expected label after GoSub", label_offset);
            return false;
        }
        if (!execute_) {
            return true;
        }
        const auto target = find_label(*label);
        if (target == std::string::npos) {
            set_error("WFC0301", "label not defined", label_offset);
            return false;
        }
        skip_to_statement_end();
        return run_gosub(target);
    }
    if (consume_keyword("on")) {
        skip_horizontal_whitespace();
        if (const auto on_key = parse_on_key_statement(statement_offset)) {
            return *on_key;
        }
        if (!consume_keyword("error")) {
            // `On expr GoTo|GoSub label1, label2, ...`
            auto selector = parse_expression();
            if (!selector.has_value()) {
                return false;
            }
            skip_horizontal_whitespace();
            const bool is_gosub = consume_keyword("gosub");
            if (!is_gosub && !consume_keyword("goto")) {
                set_error("WFC0010", "expected GoTo or GoSub", offset_);
                return false;
            }
            if (!coerce_numeric_value(*selector, Value{Integer{}}.index(),
                                      statement_offset) ||
                !std::holds_alternative<Integer>(*selector)) {
                set_error("WFC0073", "On ... GoTo selector must be numeric",
                          statement_offset);
                return false;
            }
            const Integer choice = std::get<Integer>(*selector);
            std::vector<std::pair<std::string, std::size_t>> labels;
            while (true) {
                skip_horizontal_whitespace();
                const auto label_offset = offset_;
                auto label = parse_label_name();
                if (!label.has_value()) {
                    set_error("WFC0011", "expected label", label_offset);
                    return false;
                }
                labels.emplace_back(std::move(*label), label_offset);
                skip_horizontal_whitespace();
                if (!consume(',')) {
                    break;
                }
            }
            if (!execute_) {
                return true;
            }
            if (choice < 0 || choice > 255) {
                return raise_runtime(5, "Invalid procedure call or argument",
                                     statement_offset);
            }
            if (choice == 0 ||
                static_cast<std::size_t>(choice) > labels.size()) {
                return true;
            }
            const auto& chosen = labels[static_cast<std::size_t>(choice) - 1U];
            const auto target = find_label(chosen.first);
            if (target == std::string::npos) {
                set_error("WFC0301", "label not defined", chosen.second);
                return false;
            }
            if (is_gosub) {
                skip_to_statement_end();
                return run_gosub(target);
            }
            jump_pending_ = true;
            jump_target_ = target;
            set_error("WFC0999", "internal jump", statement_offset);
            return false;
        }
        skip_horizontal_whitespace();
        Scope& frame = scopes_.back();
        if (consume_keyword("resume")) {
            skip_horizontal_whitespace();
            if (!consume_keyword("next")) {
                set_error("WFC0010", "expected Next after On Error Resume",
                          offset_);
                return false;
            }
            if (execute_) {
                frame.on_error_mode = 1;
                frame.in_error_handler = false;
                reset_err_object();
            }
            return true;
        }
        if (!consume_keyword("goto")) {
            set_error("WFC0010", "expected GoTo or Resume after On Error",
                      offset_);
            return false;
        }
        skip_horizontal_whitespace();
        if (!at_end() && (current() == '0' || current() == '-')) {
            // `On Error GoTo -1` also clears the pending error.
            const bool clears_error = current() == '-';
            skip_to_statement_end();
            if (execute_) {
                frame.on_error_mode = 0;
                frame.in_error_handler = false;
                reset_err_object();
                static_cast<void>(clears_error);
            }
            return true;
        }
        const auto label_offset = offset_;
        auto label = parse_label_name();
        if (!label.has_value()) {
            set_error("WFC0011", "expected label after GoTo", label_offset);
            return false;
        }
        if (execute_) {
            const auto target = find_label(*label);
            if (target == std::string::npos) {
                set_error("WFC0301", "label not defined", label_offset);
                return false;
            }
            if (!frame.in_error_handler) {
                frame.on_error_mode = 2;
                frame.on_error_label = target;
            }
            reset_err_object();
        }
        return true;
    }
    if (consume_keyword("resume")) {
        skip_horizontal_whitespace();
        Scope& frame = scopes_.back();
        std::size_t target{};
        if (consume_keyword("next")) {
            target = frame.error_resume_next;
        } else if (at_end() || current() == '\r' || current() == '\n' ||
                   current() == ':' || current() == '\'') {
            target = frame.error_retry;
        } else {
            const auto label_offset = offset_;
            auto label = parse_label_name();
            if (!label.has_value()) {
                set_error("WFC0011", "expected label after Resume",
                          label_offset);
                return false;
            }
            target = execute_ ? find_label(*label) : 0;
            if (execute_ && target == std::string::npos) {
                set_error("WFC0301", "label not defined", label_offset);
                return false;
            }
        }
        if (execute_) {
            if (!frame.in_error_handler) {
                return raise_runtime(20, "Resume without error",
                                     statement_offset);
            }
            frame.in_error_handler = false;
            reset_err_object();
            if (frame.handler_depth > 0 && (target == frame.error_resume_next ||
                                            target == frame.error_retry)) {
                frame.resume_signal = target == frame.error_retry &&
                                              target != frame.error_resume_next
                                          ? 2
                                          : 1;
                skip_to_statement_end();
                return true;
            }
            jump_pending_ = true;
            jump_target_ = target;
            set_error("WFC0999", "internal jump", statement_offset);
            return false;
        }
        return true;
    }
    if (consume_keyword("goto")) {
        skip_horizontal_whitespace();
        const auto label_offset = offset_;
        auto label = parse_label_name();
        if (!label.has_value()) {
            set_error("WFC0011", "expected label after GoTo", label_offset);
            return false;
        }
        if (execute_) {
            const auto target = find_label(*label);
            if (target == std::string::npos) {
                set_error("WFC0301", "label not defined", label_offset);
                return false;
            }
            jump_pending_ = true;
            jump_target_ = target;
            set_error("WFC0999", "internal jump", statement_offset);
            return false;
        }
        return true;
    }
    // Inside `With Err`, a leading `.Member` is `Err.Member`.
    const bool with_err_member =
        at_with_member() && with_names_.back() == "err";
    if (with_err_member || consume_keyword("err")) {
        skip_horizontal_whitespace();
        if (!consume('.')) {
            offset_ = start;
            return std::nullopt;
        }
        const auto member_offset = offset_;
        auto member = parse_identifier();
        if (member == "clear") {
            if (execute_) {
                err_number_ = 0;
                err_description_.clear();
                err_source_.clear();
                err_help_file_.clear();
                err_help_context_ = 0;
            }
            return true;
        }
        if (member == "raise") {
            skip_horizontal_whitespace();
            const bool parenthesized = consume('(');
            skip_horizontal_whitespace();
            auto number = parse_expression();
            if (!number.has_value()) {
                return false;
            }
            if (!coerce_numeric_value(*number, Value{Integer{}}.index(),
                                      member_offset) ||
                !std::holds_alternative<Integer>(*number)) {
                set_error("WFC0073", "Err.Raise requires a Long number",
                          member_offset);
                return false;
            }
            std::string description;
            std::string source_text;
            std::string raised_help_file;
            Integer raised_help_context = 0;
            bool has_description = false;
            for (int argument = 0; argument < 4; ++argument) {
                skip_horizontal_whitespace();
                if (!consume(',')) {
                    break;
                }
                skip_horizontal_whitespace();
                if (!at_end() && (current() == ',' || current() == ')')) {
                    continue;  // omitted argument
                }
                auto value = parse_expression();
                if (!value.has_value()) {
                    return false;
                }
                if (argument == 0) {
                    if (const auto* text = std::get_if<std::string>(&*value)) {
                        source_text = *text;
                    }
                }
                if (argument == 1) {
                    if (const auto* text = std::get_if<std::string>(&*value)) {
                        description = *text;
                        has_description = true;
                    }
                }
                if (argument == 2) {
                    if (const auto* text = std::get_if<std::string>(&*value)) {
                        raised_help_file = *text;
                    }
                }
                if (argument == 3) {
                    raised_help_context = whole_value(*value).value_or(0);
                }
            }
            if (parenthesized) {
                skip_horizontal_whitespace();
                if (!consume(')')) {
                    set_error("WFC0005", "expected closing parenthesis",
                              offset_);
                    return false;
                }
            }
            if (execute_) {
                // A class of WFC that raises an HRESULT as it is, like a
                // server, gives the help context -1.
                const Integer given = std::get<Integer>(*number);
                const bool as_given = given < 0 && raised_help_context == -1;
                const Integer raised = given == 0 ? Integer{5}
                                       : as_given ? given
                                                  : raised_error_number(given);
                if (as_given) {
                    raised_help_context = 0;
                }
                if (raised == 0) {
                    return true;  // 800A0000: no error
                }
                if (given == 0 || given > 65535) {
                    // Error 5 with what Err holds, not what was given.
                    source_text.clear();
                    has_description = false;
                    raised_help_file = err_help_file_;
                    raised_help_context = err_help_context_;
                }
                const std::string kept_description = err_description_;
                const std::string kept_source = err_source_;
                err_number_ = raised;
                err_erl_ = erl_;
                err_help_file_ = raised_help_file;
                err_help_context_ = raised_help_context;
                err_source_ = !source_text.empty()   ? source_text
                              : !kept_source.empty() ? kept_source
                                                     : program_name();
                if (has_description) {
                    err_description_ = description;
                } else if (!kept_description.empty()) {
                    err_description_ = kept_description;
                } else if (raised < 0) {
                    // The text Windows has for the code follows on a line of
                    // its own (measured: vbObjectError + 1).
                    err_description_ = "Automation error";
                    const std::string system_text =
                        system_error_text(static_cast<std::uint32_t>(raised));
                    if (!system_text.empty()) {
                        err_description_ += "\n" + system_text;
                    }
                } else {
                    err_description_ = runtime_error_message(raised);
                }
                set_error("WFC0300", err_description_, statement_offset);
                return false;
            }
            return true;
        }
        // `Err.Number = n`, `Err.Description = text` and the other settable
        // members.
        if (member == "number" || member == "description" ||
            member == "source" || member == "helpfile" ||
            member == "helpcontext") {
            skip_horizontal_whitespace();
            if (!at_end() && current() == '=' &&
                !(offset_ + 1U < source_.size() &&
                  source_[offset_ + 1U] == '=')) {
                advance();
                skip_horizontal_whitespace();
                auto value = parse_expression();
                if (!value.has_value()) {
                    return false;
                }
                if (execute_) {
                    if (member == "description") {
                        err_description_ = render(*value);
                    } else if (member == "source") {
                        err_source_ = render(*value);
                    } else if (member == "helpfile") {
                        err_help_file_ = render(*value);
                    } else {
                        const auto whole = whole_value(*value);
                        if (!whole.has_value()) {
                            return raise_runtime(13, "Type mismatch",
                                                 member_offset);
                        }
                        if (member == "number") {
                            if (*whole > 65535) {
                                return raise_runtime(
                                    5, "Invalid procedure call or argument",
                                    member_offset);
                            }
                            // The description stays (measured).
                            err_number_ = raised_error_number(*whole);
                        } else {
                            err_help_context_ = *whole;
                        }
                    }
                }
                return true;
            }
        }
        offset_ = start;
        return std::nullopt;
    }
    // `label:` (an identifier immediately followed by ':' that is not `:=`).
    {
        auto label = parse_identifier();
        // A label starts in the first column; an indented `Name: ...` whose
        // name is a procedure is a call followed by another statement.
        const bool first_column = start == 0U || source_[start - 1U] == '\n';
        bool names_procedure = false;
        if (label.has_value() && !first_column) {
            names_procedure = names_callable(*label);
        }
        if (allow_label && label.has_value() && !at_end() && current() == ':' &&
            !(offset_ + 1 < source_.size() && source_[offset_ + 1] == '=') &&
            !is_reserved_identifier(*label) && *label != "else" &&
            !names_procedure) {
            return true;  // the ':' is left for the statement separator
        }
        offset_ = start;
    }
    return std::nullopt;
}

bool Interpreter::parse_statement_core() {
    variant_operand_seen_ = false;
    variant_string_seen_ = false;
    variant_number_seen_ = false;
    skip_horizontal_whitespace();
    if (!at_end() && current() == ':') {
        return true;  // an empty statement (`a = 1 : : b = 2`)
    }
    // A leading line number (`10  x = 1`) is a label that also feeds Erl.
    if (!at_end() && std::isdigit(static_cast<unsigned char>(current())) != 0) {
        std::size_t line_start = offset_;
        while (line_start > 0 && (source_[line_start - 1] == ' ' ||
                                  source_[line_start - 1] == '\t')) {
            --line_start;
        }
        if (line_start == 0 || source_[line_start - 1] == '\n') {
            Integer number{};
            while (!at_end() &&
                   std::isdigit(static_cast<unsigned char>(current())) != 0) {
                number = static_cast<Integer>(std::min<long long>(
                    number * 10LL + (current() - '0'), 2147483647LL));
                advance();
            }
            if (execute_) {
                erl_ = number;
            }
            if (!at_end() && current() == ':' &&
                !(offset_ + 1 < source_.size() &&
                  source_[offset_ + 1] == '=')) {
                advance();
            }
            skip_horizontal_whitespace();
            if (at_statement_end()) {
                return true;
            }
        }
    }
    const auto statement_offset = offset_;
    // A statement that once fell through every keyword test is an
    // assignment or call; skip straight to that tail next time (the loop
    // bodies re-parse the same text over and over).
    if (identifier_statements_.contains(source_.data() + statement_offset)) {
        return parse_identifier_statement(statement_offset);
    }
    if (const auto handled = parse_error_handling_statement(statement_offset)) {
        return *handled;
    }
    if (const auto handled = parse_file_statement(statement_offset)) {
        return *handled;
    }
    if (const auto handled = parse_mid_statement(statement_offset)) {
        return *handled;
    }
    if (const auto handled = parse_binary_statement(statement_offset)) {
        return *handled;
    }
    if (consume_keyword("doevents")) {
        return pump_forms();
    }
    {
        const auto before_save = offset_;
        if (consume_keyword("sendkeys")) {
            skip_horizontal_whitespace();
            if (!at_end() && current() != '=') {
                return parse_sendkeys_statement(statement_offset);
            }
            offset_ = before_save;
        }
        if (consume_keyword("savepicture")) {
            skip_horizontal_whitespace();
            if (!at_end() && current() != '=' && current() != '(') {
                return parse_savepicture_statement(statement_offset);
            }
        }
        offset_ = before_save;
    }
    if (InstanceData* const form_surface = implicit_form_surface()) {
        // Graphics statements of the form the code belongs to.
        const auto saved = offset_;
        for (const char* keyword : {"pset", "circle", "cls", "scale", "line"}) {
            if (!consume_keyword(keyword)) {
                continue;
            }
            const std::string name = keyword;
            if (name == "cls" && !names_built_in_member(name)) {
                offset_ = saved;  // an MDIForm has no Cls
                break;
            }
            if (name == "line") {
                skip_horizontal_whitespace();
                const auto after_line = offset_;
                if (consume_keyword("input")) {
                    offset_ = saved;  // `Line Input #n, v`: a file statement
                    break;
                }
                offset_ = after_line;
            }
            return parse_surface_statement(*form_surface, name,
                                           statement_offset);
        }
        offset_ = saved;
    }
    {
        // `Load Form1` / `Unload Me` (a form name follows the keyword).
        const auto saved = offset_;
        const bool unload = consume_keyword("unload");
        if (unload || consume_keyword("load")) {
            skip_horizontal_whitespace();
            if (!at_end() && is_identifier_start(current())) {
                return parse_load_unload_statement(unload);
            }
        }
        offset_ = saved;
    }
    {
        // DefXxx statements were applied by scan_deftypes.
        const auto line_end = source_.find_first_of("\r\n", offset_);
        const auto length =
            (line_end == std::string_view::npos ? source_.size() : line_end) -
            statement_offset;
        if (apply_deftype_line(source_.substr(statement_offset, length))) {
            offset_ = statement_offset + length;
            return true;
        }
    }
    if (consume_keyword("beep")) {
        // A PDS program hears it (ADR-0011); a VB6 Beep stays silent.
        if (execute_) {
            pds::beep();
        }
        return true;
    }
    if (const auto pds_statement = parse_pds_statement(statement_offset)) {
        return *pds_statement;
    }
    {
        const auto before_call = offset_;
        if (consume_keyword("callbyname")) {
            skip_horizontal_whitespace();
            bare_call_arguments_ = at_end() || current() != '(';
            auto call = parse_call_argument_list();
            bare_call_arguments_ = false;
            if (!call.has_value()) {
                return false;
            }
            skip_horizontal_whitespace();
            if (!at_statement_end()) {
                offset_ = before_call;  // `CallByName(...).Member` etc. is not
                                        // a statement
                set_error("WFC0010", "expected statement", statement_offset);
                return false;
            }
            return call_by_name(*call, statement_offset).has_value();
        }
    }
    if (consume_keyword("msgbox") || consume_keyword("appactivate") ||
        consume_keyword("sendkeys")) {
        // The statement form evaluates its arguments. A message box is shown
        // like the function form and its answer is dropped; the other two
        // ignore theirs.
        const bool is_message_box =
            ascii_lower(source_[statement_offset]) == 'm';
        std::vector<Value> values;
        skip_horizontal_whitespace();
        while (!at_statement_end()) {
            const auto value = parse_expression();
            if (!value.has_value()) {
                return false;
            }
            values.push_back(*value);
            skip_horizontal_whitespace();
            if (!consume(',')) {
                break;
            }
            skip_horizontal_whitespace();
        }
        if (is_message_box && execute_ && !values.empty()) {
            return evaluate_misc_function("msgbox", values, statement_offset)
                .has_value();
        }
        return true;
    }
    if (const auto shell_start = offset_; consume_keyword("shell")) {
        skip_horizontal_whitespace();
        if (at_end() || current() == '=' || current() == '.' ||
            at_statement_end()) {
            offset_ = shell_start;
        } else {
            std::vector<Value> values;
            while (!at_statement_end()) {
                auto value = parse_expression();
                if (!value.has_value()) {
                    return false;
                }
                values.push_back(std::move(*value));
                skip_horizontal_whitespace();
                if (!consume(',')) {
                    break;
                }
                skip_horizontal_whitespace();
            }
            if (!execute_) {
                return true;
            }
            return evaluate_misc_function("shell", values, statement_offset)
                .has_value();
        }
    }
    if (consume_keyword("savesetting") || consume_keyword("deletesetting") ||
        consume_keyword("setattr") || consume_keyword("chdrive")) {
        const std::string_view word = source_.substr(statement_offset, 4);
        const bool is_save =
            ascii_lower(word[0]) == 's' && ascii_lower(word[1]) == 'a';
        std::vector<Value> values;
        skip_horizontal_whitespace();
        while (!at_statement_end()) {
            auto value = parse_expression();
            if (!value.has_value()) {
                return false;
            }
            values.push_back(std::move(*value));
            skip_horizontal_whitespace();
            if (!consume(',')) {
                break;
            }
            skip_horizontal_whitespace();
        }
        if (execute_ && ascii_lower(word[0]) == 's' &&
            ascii_lower(word[1]) == 'e') {
            // SetAttr path, attributes: read-only, hidden, system, archive.
            const auto* path =
                values.empty() ? nullptr : std::get_if<std::string>(&values[0]);
            const auto attributes =
                values.size() < 2U ? std::nullopt : whole_value(values[1]);
            if (path == nullptr || !attributes.has_value()) {
                set_error("WFC0073", "SetAttr requires a path and attributes",
                          statement_offset);
                return false;
            }
            if (!set_file_attributes(*path, static_cast<int>(*attributes))) {
                return raise_runtime(53, "File not found", statement_offset);
            }
            return true;
        }
        if (execute_ && values.size() >= 3U) {
            std::string key;
            bool strings = true;
            for (std::size_t i = 0; i < 3U; ++i) {
                const auto* part = std::get_if<std::string>(&values[i]);
                strings = strings && part != nullptr;
                if (part != nullptr) {
                    key += *part + "\x01";
                }
            }
            if (strings && is_save && values.size() == 4U) {
                if (const auto* text = std::get_if<std::string>(&values[3])) {
                    settings_[key] = *text;
                }
            } else if (strings && ascii_lower(word[0]) == 'd') {
                settings_.erase(key);
            }
        }
        return true;
    }
    {
        // File width / record locking: accepted, no effect.
        const auto before_lock = offset_;
        if (consume_keyword("width")) {
            skip_horizontal_whitespace();
            if (!at_end() && current() == '#') {
                Integer number{};
                if (!parse_hash_file_number(number)) {
                    return false;
                }
                skip_horizontal_whitespace();
                if (!consume(',')) {
                    set_error("WFC0014", "expected comma after file number",
                              offset_);
                    return false;
                }
                skip_horizontal_whitespace();
                auto columns = parse_expression();
                if (!columns.has_value()) {
                    return false;
                }
                if (execute_) {
                    auto* const file = find_open_file(number, before_lock);
                    if (file == nullptr) {
                        return false;
                    }
                    file->width = whole_value(*columns).value_or(0);
                    if (file->width == 255) {
                        file->width = 0;  // 255 means no wrapping
                    }
                }
                return true;
            }
            offset_ = before_lock;
        }
        if (consume_keyword("lock") || consume_keyword("unlock")) {
            skip_horizontal_whitespace();
            if (!at_end() && current() != '=' && current() != '(' &&
                current() != '.') {
                skip_to_statement_end();
                return true;
            }
            offset_ = before_lock;
        }
    }
    if (consume_keyword("reset")) {
        if (execute_) {
            for (auto& [number, file] : files_) {
                std::fclose(file.handle);
            }
            files_.clear();
        }
        return true;
    }
    {
        const auto before_declare = offset_;
        static_cast<void>(consume_keyword("public") ||
                          consume_keyword("private"));
        skip_horizontal_whitespace();
        if (consume_keyword("declare")) {
            skip_comment();  // handled by scan_procedures
            return true;
        }
        offset_ = before_declare;
    }
    if (consume_keyword("attribute")) {
        skip_comment();  // `Attribute X.VB_... = ...` lines inside bodies
        return true;
    }
    {
        const auto before_debug = offset_;
        if (consume_keyword("debug")) {
            skip_horizontal_whitespace();
            if (consume('.')) {
                skip_horizontal_whitespace();
                if (consume_keyword("print")) {
                    // Immediate-window output: collected in
                    // `Evaluation::debug_output`, not in `output`.
                    const bool saved_discard = discard_print_;
                    discard_print_ = true;
                    const bool ok = parse_print_statement();
                    discard_print_ = saved_discard;
                    return ok;
                }
                if (consume_keyword("assert")) {
                    if (debug_hook_ != nullptr && execute_) {
                        // Under a debugger a False assertion breaks
                        // (ADR-0013).
                        return parse_debug_assert(statement_offset);
                    }
                    // Stripped from compiled programs: the condition is not
                    // evaluated.
                    skip_comment_free_statement_text();
                    return true;
                }
            }
            offset_ = before_debug;
        }
    }
    if (consume_keyword("option")) {
        return parse_option_statement(statement_offset);
    }
    if (consume_keyword("rem")) {
        skip_comment();
        return true;
    }
    if (allow_declarations_) {
        module_body_started_ = true;
    }
    if (consume_keyword("if")) {
        return parse_if_statement();
    }
    if (consume_keyword("while")) {
        return parse_while_statement();
    }
    if (consume_keyword("do")) {
        return parse_do_statement();
    }
    if (consume_keyword("for")) {
        skip_horizontal_whitespace();
        if (consume_keyword("each")) {
            return parse_for_each_statement();
        }
        return parse_for_statement();
    }
    if (consume_keyword("select")) {
        return parse_select_statement();
    }
    if (consume_keyword("with")) {
        return parse_with_statement(statement_offset);
    }
    {
        const auto pre_enum_offset = offset_;
        static_cast<void>(consume_keyword("public") ||
                          consume_keyword("private"));
        skip_horizontal_whitespace();
        if (consume_keyword("enum")) {
            return parse_enum_statement(statement_offset);
        }
        if (consume_keyword("type")) {
            return parse_type_statement_skip(statement_offset);
        }
        offset_ = pre_enum_offset;
    }
    if (consume_keyword("case")) {
        set_error("WFC0058", "unexpected Case", statement_offset);
        return false;
    }
    if (consume_keyword("next")) {
        set_error("WFC0048", "unexpected Next", statement_offset);
        return false;
    }
    if (consume_keyword("exit")) {
        return parse_exit_statement(statement_offset);
    }
    if (consume_keyword("loop")) {
        set_error("WFC0038", "unexpected Loop", statement_offset);
        return false;
    }
    if (consume_keyword("wend")) {
        set_error("WFC0033", "unexpected Wend", statement_offset);
        return false;
    }
    if (consume_keyword("sub") || consume_keyword("function")) {
        return parse_procedure_declaration_skip(statement_offset);
    }
    if (consume_keyword("property")) {
        return parse_property_declaration_skip(statement_offset);
    }
    {
        // REQ-0248: module-level `Public|Private|Global [Const] name ...`
        // declares a module variable/constant (visibility is not
        // enforced: this evaluator has a single standard module).
        const auto pre_visibility_offset = offset_;
        if (consume_keyword("public") || consume_keyword("private") ||
            consume_keyword("global")) {
            skip_horizontal_whitespace();
            if (consume_keyword("const")) {
                return parse_constant_declaration();
            }
            if (!at_end() && is_identifier_start(current())) {
                const auto probe = offset_;
                char probe_type_character{};
                const auto word = parse_identifier(&probe_type_character);
                offset_ = probe;
                if (word.has_value() && *word != "sub" && *word != "function" &&
                    *word != "property" && *word != "declare" &&
                    *word != "static" && *word != "enum" && *word != "type" &&
                    *word != "event" && *word != "sub" &&
                    procedures_.find(*word) == procedures_.end()) {
                    if (!allow_declarations_) {
                        set_error("WFC0027",
                                  "declarations are not supported in "
                                  "conditional blocks",
                                  statement_offset);
                        return false;
                    }
                    return parse_declaration();
                }
            }
            offset_ = pre_visibility_offset;
        }
    }
    {
        // `Public`/`Private Sub|Function Name(...)` -- the modifier is
        // parsed (matching real VB6 source) but not enforced at module
        // level (see scan_procedures); restore position if what
        // follows isn't actually a procedure declaration; consumed
        // here so `Public`/`Private` (both are reserved keywords) never
        // exists as a fully-unrecognized standalone statement.
        const auto pre_modifier_offset = offset_;
        const bool had_modifier = consume_keyword("public") ||
                                  consume_keyword("private") ||
                                  consume_keyword("friend");
        skip_horizontal_whitespace();
        const bool had_static = consume_keyword("static");
        if (had_modifier || had_static) {
            skip_horizontal_whitespace();
            if (consume_keyword("sub") || consume_keyword("function")) {
                return parse_procedure_declaration_skip(statement_offset);
            }
            if (consume_keyword("property")) {
                return parse_property_declaration_skip(statement_offset);
            }
            offset_ = pre_modifier_offset;
        }
    }
    if (consume_keyword("call")) {
        return parse_call_statement();
    }
    if (consume_keyword("raiseevent")) {
        return parse_raise_event_statement(statement_offset);
    }
    if (consume_keyword("print")) {
        print_surface_ = implicit_form_surface();
        return parse_print_statement();
    }
    if (consume_keyword("randomize")) {
        return parse_randomize_statement(statement_offset);
    }
    if (const auto rnd_start = offset_ - 0U; consume_keyword("rnd")) {
        // `Rnd -1` as a statement: the call's result is discarded.
        skip_horizontal_whitespace();
        if (at_end() || current() == '(' || current() == '=') {
            offset_ = rnd_start;
        } else {
            double argument = 1.0;
            const bool has_argument = current() != ':' && current() != '\r' &&
                                      current() != '\n' && current() != '\'';
            if (has_argument) {
                auto value = parse_expression();
                if (!value.has_value()) {
                    return false;
                }
                if (!is_number(*value) &&
                    !std::holds_alternative<bool>(*value)) {
                    if (!execute_) {
                        return true;
                    }
                    set_error("WFC0073", "Rnd requires a numeric argument",
                              statement_offset);
                    return false;
                }
                argument = std::holds_alternative<bool>(*value)
                               ? (std::get<bool>(*value) ? -1.0 : 0.0)
                               : as_double(*value);
            }
            if (execute_ && !(has_argument && argument == 0.0)) {
                rnd_state_ = (has_argument && argument < 0.0)
                                 ? rnd_step(seed_from_number(argument))
                                 : rnd_step(rnd_state_);
                rnd_last_value_ = static_cast<float>(rnd_value(rnd_state_));
            }
            return true;
        }
    }
    // REQ-0271: Dim/Static/Const are legal inside blocks; a declaration
    // executed again (loop iteration) is a no-op.
    if (consume_keyword("dim")) {
        if (current_procedure_def_ != nullptr &&
            current_procedure_def_->static_locals) {
            return parse_static_declaration(statement_offset);
        }
        return parse_declaration();
    }
    if (consume_keyword("static")) {
        return parse_static_declaration(statement_offset);
    }
    if (consume_keyword("const")) {
        return parse_constant_declaration();
    }
    if (consume_keyword("redim")) {
        // Unlike Dim/Static/Const, ReDim is an executable statement (it
        // resizes an already-declared dynamic array), not a
        // declaration, so it is not gated by allow_declarations_ --
        // real VB6 permits it inside a conditional block.
        return parse_redim_statement();
    }
    if (consume_keyword("erase")) {
        return parse_erase_statement();
    }
    if (consume_keyword("set")) {
        return parse_set_statement();
    }

    offset_ = statement_offset;
    identifier_statements_.insert(source_.data() + statement_offset);
    return parse_identifier_statement(statement_offset);
}

bool Interpreter::parse_identifier_statement(
    const std::size_t statement_offset) {
    offset_ = statement_offset;
    const bool has_let = consume_keyword("let");
    if (has_let) {
        skip_horizontal_whitespace();
    }
    const auto identifier_offset = offset_;
    char type_character{};
    auto identifier = parse_identifier(&type_character);
    if (!identifier.has_value()) {
        set_error("WFC0010", "expected statement", statement_offset);
        return false;
    }
    // A bare `Name` statement (no `Call`, zero arguments; REQ-0217)
    // invokes a module-level or class-sibling Sub/Function, discarding
    // any Function result -- checked only when `Name` is not a
    // variable and nothing else follows it on this statement (no `=`,
    // no `(`, no argument list), so this never competes with an
    // ordinary assignment or array-element write. A bare `Name arg1,
    // arg2` (with arguments) remains unsupported, avoiding the classic
    // ambiguity that form has with other statement shapes; see
    // REQ-0217's Scope.
    if (const auto handled = parse_function_member_statement(
            *identifier, identifier_offset, type_character)) {
        return *handled;
    }
    if (const auto handled = parse_bare_call(*identifier, identifier_offset,
                                             type_character, has_let)) {
        return *handled;
    }
    return parse_assignment_or_array_element(std::move(*identifier),
                                             type_character);
}

bool Interpreter::at_statement_end() const noexcept {
    if (at_end() || current() == '\r' || current() == '\n' ||
        current() == ':' || current() == '\'') {
        return true;
    }
    // `If c Then Proc1 Else Proc2`: Else ends the call before it.
    constexpr std::string_view word = "else";
    if (offset_ + word.size() > source_.size()) {
        return false;
    }
    for (std::size_t i = 0; i < word.size(); ++i) {
        if (ascii_lower(source_[offset_ + i]) != word[i]) {
            return false;
        }
    }
    return offset_ + word.size() == source_.size() ||
           !is_identifier_part(source_[offset_ + word.size()]);
}

bool Interpreter::parse_print_statement() {
    InstanceData* const surface = std::exchange(print_surface_, nullptr);
    if (!allow_identifiers_) {
        // The expression-only `Print <expression>` entry point keeps its
        // original single-expression grammar.
        skip_horizontal_whitespace();
        auto value = parse_expression();
        if (!value.has_value()) {
            return false;
        }
        if (execute_) {
            if (has_output_line_) {
                output_.push_back('\n');
            }
            output_ += show_byte_halves(render(*value));
            has_output_line_ = true;
        }
        return true;
    }
    Integer file_number{};
    bool to_file{};
    if (!parse_file_number_prefix(file_number, to_file)) {
        return false;
    }
    std::string text;
    std::vector<std::size_t> item_starts;
    bool newline = true;
    // A PDS program that uses the text screen prints on it, item by item
    // (ADR-0011).
    const bool to_screen = execute_ && !to_file && surface == nullptr &&
                           !discard_print_ && pds::active();
    // The print column (0-based) the next item lands in: after any text an
    // earlier `Print ...;` left on the current console line, then `text`.
    const auto print_column = [&]() -> std::size_t {
        if (to_file) {
            // In a file the text is written as it is, and the column goes on
            // from where the last Print # left it (see advance_print_column).
            long column = 0;
            if (const auto open = files_.find(file_number);
                open != files_.end()) {
                column = open->second.column;
            }
            for (const char c : text) {
                if ((static_cast<unsigned char>(c) & 0xC0U) != 0x80U) {
                    advance_print_column(column, c);
                }
            }
            return static_cast<std::size_t>(column);
        }
        const auto last_break = text.rfind('\n');
        if (last_break != std::string::npos) {
            return utf16_length(text.substr(last_break + 1U));
        }
        std::size_t base = 0U;
        if (!to_file && !discard_print_ && output_line_open_) {
            const auto line_start = output_.rfind('\n');
            base = utf16_length(line_start == std::string::npos
                                    ? output_
                                    : output_.substr(line_start + 1U));
        }
        return base + utf16_length(text);
    };
    bool using_format = false;
    {
        // `PRINT [#n,] USING format; values [;]` (PDS, ADR-0011): the values
        // formatted by the fields of the format (wfc-brun71 using.hpp).
        skip_horizontal_whitespace();
        const auto before_using = offset_;
        if (consume_keyword("using")) {
            skip_horizontal_whitespace();
            if (!at_end() && (current() == '=' || current() == '.')) {
                offset_ = before_using;
            } else {
                using_format = true;
            }
        }
    }
    if (using_format) {
        const auto format_offset = offset_;
        auto format = parse_expression();
        if (!format.has_value() ||
            !resolve_default_value(*format, format_offset)) {
            return false;
        }
        skip_horizontal_whitespace();
        if (!consume(';') && !consume(',')) {
            set_error("WFC0014", "expected ; after the USING format", offset_);
            return false;
        }
        std::vector<brun71::UsingValue> values;
        while (true) {
            skip_horizontal_whitespace();
            if (at_pds_statement_end()) {
                newline = values.empty();
                break;
            }
            const auto value_offset = offset_;
            auto value = parse_expression();
            if (!value.has_value() ||
                !resolve_default_value(*value, value_offset)) {
                return false;
            }
            if (execute_) {
                if (const auto* held = std::get_if<std::string>(&*value)) {
                    values.emplace_back(text_to_ansi_bytes(*held));
                } else if (const auto* flag = std::get_if<bool>(&*value)) {
                    values.emplace_back(*flag ? -1.0 : 0.0);
                } else if (std::holds_alternative<Empty>(*value)) {
                    values.emplace_back(0.0);
                } else if (is_number(*value)) {
                    values.emplace_back(as_double(*value));
                } else {
                    return raise_runtime(13, "Type mismatch", value_offset);
                }
            }
            skip_horizontal_whitespace();
            newline = true;
            if (!consume(';') && !consume(',')) {
                break;
            }
            newline = false;
        }
        if (!execute_) {
            return true;
        }
        const auto* format_text = std::get_if<std::string>(&*format);
        if (format_text == nullptr) {
            return raise_runtime(13, "Type mismatch", format_offset);
        }
        try {
            text = ansi_bytes_to_text(
                brun71::format_using(text_to_ansi_bytes(*format_text), values));
        } catch (const brun71::BasicError& error) {
            return pds_error(error.number(), format_offset);
        }
        if (to_screen) {
            pds::print_text(text);
            if (newline) {
                pds::new_line();
            }
            return true;
        }
    }
    while (!using_format) {
        skip_horizontal_whitespace();
        if (at_statement_end()) {
            break;
        }
        {
            const auto before_else = offset_;
            if (consume_keyword("else")) {
                offset_ = before_else;
                break;
            }
        }
        if (current() == ';') {
            advance();
            newline = false;
            continue;
        }
        if (current() == ',') {
            advance();
            if (to_screen) {
                pds::comma();
            } else {
                text.append(14U - print_column() % 14U, ' ');
            }
            newline = false;
            continue;
        }
        const auto save = offset_;
        const bool is_spc = consume_keyword("spc");
        const bool is_tab = !is_spc && consume_keyword("tab");
        if (is_spc || is_tab) {
            skip_horizontal_whitespace();
            if (consume('(')) {
                skip_horizontal_whitespace();
                auto amount = parse_expression();
                if (!amount.has_value()) {
                    return false;
                }
                skip_horizontal_whitespace();
                if (!consume(')')) {
                    set_error("WFC0005", "expected closing parenthesis",
                              offset_);
                    return false;
                }
                const auto count_value = whole_value(*amount);
                const Integer* const count =
                    count_value ? &*count_value : nullptr;
                if (count == nullptr) {
                    set_error("WFC0073", "Spc/Tab requires a Long argument",
                              offset_);
                    return false;
                }
                if (to_screen) {
                    if (is_spc) {
                        pds::spc(static_cast<int>(*count));
                    } else {
                        pds::tab(static_cast<int>(*count));
                    }
                } else if (execute_ && *count > 0) {
                    if (is_spc) {
                        text.append(static_cast<std::size_t>(*count), ' ');
                    } else {
                        // Tab(n) moves to column n; from a column past n it
                        // starts a new line first.
                        const auto target =
                            static_cast<std::size_t>(*count - 1);
                        auto column = print_column();
                        if (column > target) {
                            text += to_file ? "\r\n" : "\n";
                            column = 0U;
                        }
                        text.append(target - column, ' ');
                    }
                }
                newline = true;
                continue;
            }
            if (is_tab) {
                // A bare `Tab` advances to the next print zone.
                if (to_screen) {
                    pds::comma();
                } else {
                    text.append(14U - print_column() % 14U, ' ');
                }
                newline = false;
                continue;
            }
            offset_ = save;
        }
        auto value = parse_expression();
        if (!value.has_value() || !operand_value(*value, offset_)) {
            return false;
        }
        if (execute_) {
            if (to_file) {
                item_starts.push_back(text.size());
            }
            // On the screen each item is placed on its own (an item that
            // does not fit on the line starts the next one).
            const auto item_start = text.size();
            if (std::holds_alternative<Null>(*value)) {
                text += "Null";
            } else if (vb_number_spacing_ && is_number(*value) &&
                       !std::holds_alternative<DateValue>(*value)) {
                // VB6 reserves a sign position before a number and adds a
                // trailing space.
                const std::string digits = render(*value);
                if (digits.empty() || digits.front() != '-') {
                    text.push_back(' ');
                }
                text += digits;
                text.push_back(' ');
            } else if (vb_number_spacing_ &&
                       std::holds_alternative<DateValue>(*value)) {
                text += show_byte_halves(render(*value));
                text.push_back(' ');  // VB6 follows a Date with a blank
            } else {
                text += show_byte_halves(render(*value));
            }
            if (to_screen) {
                pds::print_item(std::string_view(text).substr(item_start));
                text.resize(item_start);
            }
        }
        newline = true;
    }
    if (!execute_) {
        return true;
    }
    if (to_screen) {
        if (newline) {
            pds::new_line();
        }
        return true;
    }
    if (discard_print_) {
        // `Debug.Print`: the Immediate window; kept apart from the output.
        debug_output_ += text;
        if (newline) {
            debug_output_.push_back('\n');
        }
        return true;
    }
    if (to_file) {
        return write_print_items(file_number, text, item_starts, newline,
                                 offset_);
    }
    if (surface != nullptr) {
        return form_print(*surface, text, newline);
    }
    if (has_output_line_ && !output_line_open_) {
        output_.push_back('\n');
    }
    output_ += text;
    has_output_line_ = true;
    output_line_open_ = !newline;
    return true;
}

bool Interpreter::parse_randomize_statement(
    const std::size_t statement_offset) {
    skip_horizontal_whitespace();
    if (at_end() || current() == ':' || current() == '\r' ||
        current() == '\n' || current() == '\'') {
        if (execute_) {
            rnd_state_ = reseed_from_high_word(
                rnd_state_, std::bit_cast<std::uint32_t>(
                                static_cast<float>(entropy_seed())));
        }
        return true;
    }
    const auto seed_start = offset_;
    auto value = parse_expression();
    if (!value.has_value()) {
        return false;
    }
    if (!is_number(*value) && !std::holds_alternative<bool>(*value)) {
        if (!execute_) {
            return true;
        }
        set_error("WFC0073", "Randomize requires a numeric seed",
                  statement_offset);
        return false;
    }
    if (execute_) {
        double seed = std::holds_alternative<bool>(*value)
                          ? (std::get<bool>(*value) ? -1.0 : 0.0)
                          : as_double(*value);
        std::string written;
        for (std::size_t i = seed_start; i < offset_; ++i) {
            if (source_[i] != ' ' && source_[i] != '\t') {
                written.push_back(ascii_lower(source_[i]));
            }
        }
        if (written == "timer") {
            if (const auto fixed = fixed_random_seed()) {
                seed = *fixed;  // `Randomize Timer` replays under a test
            }
        }
        rnd_state_ = reseed_from_number(rnd_state_, seed);
    }
    return true;
}

bool Interpreter::parse_exit_statement(const std::size_t statement_offset) {
    skip_horizontal_whitespace();
    if (consume_keyword("do")) {
        if (do_depth_ == 0U) {
            set_error("WFC0042", "Exit Do is not inside a Do loop",
                      statement_offset);
            return false;
        }
        if (execute_) {
            exit_do_requested_ = true;
        }
        return true;
    }
    if (consume_keyword("for")) {
        if (for_depth_ == 0U) {
            set_error("WFC0052", "Exit For is not inside a For loop",
                      statement_offset);
            return false;
        }
        if (execute_) {
            exit_for_requested_ = true;
        }
        return true;
    }
    if (consume_keyword("sub")) {
        if (!in_procedure() || current_scope().is_function_frame) {
            set_error("WFC0124", "Exit Sub is not inside a Sub",
                      statement_offset);
            return false;
        }
        if (execute_) {
            exit_sub_requested_ = true;
        }
        return true;
    }
    if (consume_keyword("function")) {
        if (!in_procedure() || !current_scope().is_function_frame) {
            set_error("WFC0125", "Exit Function is not inside a Function",
                      statement_offset);
            return false;
        }
        if (execute_) {
            exit_function_requested_ = true;
        }
        return true;
    }
    if (consume_keyword("property")) {
        if (!in_procedure()) {
            set_error("WFC0124", "Exit Property is not inside a Property",
                      statement_offset);
            return false;
        }
        if (execute_) {
            if (current_scope().is_function_frame) {
                exit_function_requested_ = true;
            } else {
                exit_sub_requested_ = true;
            }
        }
        return true;
    }
    set_error("WFC0041",
              "expected Do, For, Sub, Function, or Property after Exit",
              offset_);
    return false;
}

bool Interpreter::control_exit_requested() const noexcept {
    return exit_do_requested_ || exit_for_requested_ || exit_sub_requested_ ||
           exit_function_requested_;
}

bool Interpreter::parse_if_statement() {
    skip_horizontal_whitespace();
    const auto condition_offset = offset_;
    auto condition = parse_expression();
    std::optional<bool> failed_condition;
    if (!condition.has_value()) {
        // An error in the condition under On Error Resume Next goes on in
        // the Then part, as Visual Basic does.
        std::size_t then_at = std::string::npos;
        if (execute_) {
            std::size_t at = condition_offset;
            while (at < source_.size() && source_[at] != '\n') {
                const bool boundary_before =
                    at == 0U ||
                    !std::isalnum(static_cast<unsigned char>(source_[at - 1U]));
                if (boundary_before && at + 4U <= source_.size() &&
                    ascii_lower(source_[at]) == 't' &&
                    ascii_lower(source_[at + 1U]) == 'h' &&
                    ascii_lower(source_[at + 2U]) == 'e' &&
                    ascii_lower(source_[at + 3U]) == 'n' &&
                    (at + 4U == source_.size() ||
                     !std::isalnum(
                         static_cast<unsigned char>(source_[at + 4U])))) {
                    then_at = at + 4U;
                    break;
                }
                ++at;
            }
        }
        if (then_at == std::string::npos ||
            !recover_runtime_error(condition_offset)) {
            return false;
        }
        if (retry_statement_) {
            return true;  // `Resume`: the whole statement runs again
        }
        offset_ = then_at;
        failed_condition = true;
        execute_ = !control_exit_requested();
    }
    const auto boolean =
        failed_condition.has_value()
            ? failed_condition
            : coerce_condition_boolean(*condition, condition_offset, "WFC0021",
                                       "If condition must be Boolean");
    if (!boolean.has_value()) {
        return false;
    }

    skip_horizontal_whitespace();
    if (!failed_condition.has_value() && !consume_keyword("then")) {
        set_error("WFC0022", "expected Then", offset_);
        return false;
    }

    const bool enclosing_execution = execute_;
    skip_horizontal_whitespace();
    if (!at_end() &&
        (current() == '\r' || current() == '\n' || current() == '\'')) {
        return parse_block_if_statement(enclosing_execution, *boolean);
    }
    execute_ = enclosing_execution && *boolean;
    if (!parse_inline_statement_list()) {
        execute_ = enclosing_execution;
        return false;
    }

    skip_horizontal_whitespace();
    if (consume_keyword("else")) {
        execute_ =
            enclosing_execution && !*boolean && !control_exit_requested();
        if (!parse_inline_statement_list()) {
            execute_ = enclosing_execution;
            return false;
        }
    }
    execute_ = control_exit_requested() ? false : enclosing_execution;
    return true;
}

bool Interpreter::parse_inline_statement_list() {
    const bool branch_execution = execute_;
    while (true) {
        if (!parse_inline_statement()) {
            return false;
        }
        if (control_exit_requested()) {
            execute_ = false;
        }
        skip_horizontal_whitespace();
        if (at_end() || current() != ':') {
            execute_ = branch_execution && !control_exit_requested();
            return true;
        }
        const auto colon_offset = offset_;
        advance();
        skip_horizontal_whitespace();
        const auto probe = offset_;
        if (at_end() || current() == '\r' || current() == '\n' ||
            current() == '\'' || consume_keyword("else")) {
            offset_ = at_end() || current() == '\r' || current() == '\n' ||
                              current() == '\''
                          ? colon_offset
                          : probe;
            execute_ = branch_execution && !control_exit_requested();
            return true;
        }
        offset_ = probe;
    }
}

bool Interpreter::parse_block_if_statement(const bool enclosing_execution,
                                           const bool condition) {
    if (!consume_block_line_end()) {
        return false;
    }

    bool has_else{};
    bool branch_selected = condition;
    execute_ = enclosing_execution && condition;
    while (true) {
        skip_program_leading_trivia();
        if (at_end()) {
            execute_ = enclosing_execution;
            set_error("WFC0024", "expected End If", offset_);
            return false;
        }
        if (consume_keyword("elseif")) {
            const auto elseif_offset = offset_ - 6U;
            if (has_else) {
                execute_ = enclosing_execution;
                set_error("WFC0030", "ElseIf is not permitted after Else",
                          elseif_offset);
                return false;
            }

            const bool evaluate_condition =
                enclosing_execution && !branch_selected;
            execute_ = evaluate_condition;
            skip_horizontal_whitespace();
            const auto condition_offset = offset_;
            auto elseif_condition = parse_expression();
            bool elseif_failed = false;
            if (!elseif_condition.has_value()) {
                // an error here under Resume Next goes on in this branch
                std::size_t then_at = std::string::npos;
                for (std::size_t at = condition_offset;
                     evaluate_condition && at + 4U <= source_.size() &&
                     source_[at] != '\n';
                     ++at) {
                    if ((at == 0U || !std::isalnum(static_cast<unsigned char>(
                                         source_[at - 1U]))) &&
                        ascii_lower(source_[at]) == 't' &&
                        ascii_lower(source_[at + 1U]) == 'h' &&
                        ascii_lower(source_[at + 2U]) == 'e' &&
                        ascii_lower(source_[at + 3U]) == 'n') {
                        then_at = at + 4U;
                        break;
                    }
                }
                if (then_at == std::string::npos ||
                    !recover_runtime_error(condition_offset)) {
                    execute_ = enclosing_execution;
                    return false;
                }
                if (retry_statement_) {
                    // `Resume` tests this ElseIf again, not the If.
                    retry_statement_ = false;
                    offset_ = elseif_offset;
                    execute_ = enclosing_execution;
                    continue;
                }
                offset_ = then_at;
                elseif_failed = true;
            }
            const auto elseif_boolean =
                elseif_failed
                    ? std::optional<bool>{true}
                    : coerce_condition_boolean(
                          *elseif_condition, condition_offset, "WFC0028",
                          "ElseIf condition must be Boolean");
            if (!elseif_boolean.has_value()) {
                execute_ = enclosing_execution;
                return false;
            }

            skip_horizontal_whitespace();
            if (!elseif_failed && !consume_keyword("then")) {
                execute_ = enclosing_execution;
                set_error("WFC0029", "expected Then after ElseIf", offset_);
                return false;
            }
            if (!consume_block_line_end()) {
                execute_ = enclosing_execution;
                return false;
            }

            const bool select_branch = !branch_selected && *elseif_boolean;
            branch_selected = branch_selected || *elseif_boolean;
            execute_ = enclosing_execution && select_branch &&
                       !control_exit_requested();
            continue;
        }
        if (consume_keyword("else")) {
            if (has_else) {
                execute_ = enclosing_execution;
                set_error("WFC0026", "duplicate Else", offset_ - 4U);
                return false;
            }
            has_else = true;
            skip_horizontal_whitespace();
            // `Else If cond Then` starts a nested block If (with its own
            // End If) in the Else branch.
            const auto after_else = offset_;
            const bool nested_if = consume_keyword("if");
            offset_ = after_else;
            if (!nested_if && !consume_block_line_end()) {
                execute_ = enclosing_execution;
                return false;
            }
            execute_ = enclosing_execution && !branch_selected;
            continue;
        }
        const auto before_end = offset_;
        if (consume_keyword("end")) {
            skip_horizontal_whitespace();
            if (consume_keyword("if")) {
                execute_ =
                    control_exit_requested() ? false : enclosing_execution;
                return true;
            }
            if (!at_statement_end()) {
                execute_ = enclosing_execution;
                set_error("WFC0025", "expected If after End", offset_);
                return false;
            }
            // A bare `End` is the statement that ends the program.
            offset_ = before_end;
        }
        const bool enclosing_declaration_permission = allow_declarations_;
        allow_declarations_ = false;
        const bool parsed_statement = parse_statement();
        const bool consumed_statement_end =
            parsed_statement && consume_statement_end();
        allow_declarations_ = enclosing_declaration_permission;
        if (!parsed_statement || !consumed_statement_end) {
            execute_ = enclosing_execution;
            return false;
        }
        if (control_exit_requested()) {
            execute_ = false;
        }
    }
}

bool Interpreter::parse_while_statement() {
    const bool enclosing_execution = execute_;
    skip_horizontal_whitespace();
    const auto condition_offset = offset_;
    auto condition = parse_expression();
    bool condition_failed = false;
    if (!condition.has_value()) {
        // an error in the condition under Resume Next enters the loop
        if (!execute_ || !recover_runtime_error(condition_offset)) {
            return false;
        }
        if (retry_statement_) {
            return true;
        }
        condition_failed = true;
    }
    const auto boolean =
        condition_failed
            ? std::optional<bool>{!control_exit_requested()}
            : coerce_condition_boolean(*condition, condition_offset, "WFC0031",
                                       "While condition must be Boolean");
    if (!boolean.has_value()) {
        return false;
    }
    if (!consume_loop_header_end()) {
        return false;
    }

    const auto body_offset = offset_;
    std::size_t continuation_offset{};
    if (!enclosing_execution || !*boolean) {
        execute_ = false;
        const bool parsed_body = parse_while_body(continuation_offset);
        execute_ = enclosing_execution && !control_exit_requested();
        return parsed_body;
    }

    bool continue_loop = true;
    while (continue_loop) {
        offset_ = body_offset;
        execute_ = enclosing_execution;
        if (!parse_while_body(continuation_offset)) {
            execute_ = enclosing_execution;
            return false;
        }
        if (control_exit_requested()) {
            offset_ = continuation_offset;
            execute_ = false;
            return true;
        }

        offset_ = condition_offset;
        execute_ = enclosing_execution;
        auto next_condition = parse_expression();
        bool next_failed = false;
        if (!next_condition.has_value()) {
            if (!recover_runtime_error(condition_offset)) {
                execute_ = enclosing_execution;
                return false;
            }
            if (retry_statement_) {
                return true;  // the loop goes on with the test, as `Resume`
            }
            next_failed = true;
        }
        const auto next_boolean =
            next_failed ? std::optional<bool>{!control_exit_requested()}
                        : coerce_condition_boolean(
                              *next_condition, condition_offset, "WFC0031",
                              "While condition must be Boolean");
        if (!next_boolean.has_value()) {
            execute_ = enclosing_execution;
            return false;
        }
        if (!consume_loop_header_end()) {
            execute_ = enclosing_execution;
            return false;
        }
        continue_loop = *next_boolean;
    }

    offset_ = continuation_offset;
    execute_ = enclosing_execution && !control_exit_requested();
    return true;
}

bool Interpreter::parse_with_statement(const std::size_t statement_offset) {
    const bool enclosing_execution = execute_;
    skip_horizontal_whitespace();
    const auto expression_offset = offset_;
    // `With Err`: the intrinsic Err object has no value of its own, so the
    // `.Member` shorthand simply reads as `Err.Member`.
    bool with_err = false;
    if (consume_keyword("err")) {
        skip_horizontal_whitespace();
        with_err = at_statement_end();
        if (!with_err) {
            offset_ = expression_offset;
        }
    }
    std::optional<Value> value;
    bool is_object = true;
    if (!with_err) {
        value = parse_expression();
        if (!value.has_value()) {
            // An error here under Resume Next enters the block without an
            // object, so its members raise error 91 (measured).
            if (!execute_ || !recover_runtime_error(expression_offset)) {
                return false;
            }
            if (retry_statement_) {
                return true;
            }
            execute_ = !control_exit_requested();
            value = Value{Nothing{}};
        }
        is_object = std::holds_alternative<ObjectInstance>(*value) ||
                    std::holds_alternative<Nothing>(*value);
    }
    if (!consume_loop_header_end()) {
        return false;
    }
    const std::string name = with_err
                                 ? std::string("err")
                                 : "with." + std::to_string(++with_counter_);
    if (!with_err) {
        // Any value can stand there: its members then raise error 424.
        if (is_object) {
            with_scope_.object_variables.insert(name);
        }
        with_slots_[name] = std::move(*value);
    }
    with_names_.push_back(name);
    const auto cleanup = [&] {
        with_names_.pop_back();
        if (!with_err) {
            hold_object(with_slots_[name]);
            with_slots_.erase(name);
        }
    };
    while (true) {
        skip_program_leading_trivia();
        if (at_end()) {
            cleanup();
            set_error("WFC0025", "expected End With", statement_offset);
            return false;
        }
        if (consume_keyword("end")) {
            skip_horizontal_whitespace();
            if (!consume_keyword("with")) {
                cleanup();
                set_error("WFC0025", "expected With after End", offset_);
                return false;
            }
            cleanup();
            execute_ = control_exit_requested() ? false : enclosing_execution;
            return true;
        }
        const bool enclosing_declaration_permission = allow_declarations_;
        allow_declarations_ = false;
        const bool parsed_statement = parse_statement();
        const bool consumed_statement_end =
            parsed_statement && consume_statement_end();
        allow_declarations_ = enclosing_declaration_permission;
        if (!parsed_statement || !consumed_statement_end) {
            cleanup();
            execute_ = enclosing_execution;
            return false;
        }
        if (control_exit_requested()) {
            execute_ = false;
        }
    }
}

std::size_t Interpreter::find_loop_end(const std::size_t from) const {
    std::size_t position = source_.find('\n', from);
    if (position == std::string_view::npos) {
        return std::string_view::npos;
    }
    ++position;
    int depth = 0;
    while (position < source_.size()) {
        std::size_t line_end = source_.find('\n', position);
        if (line_end == std::string_view::npos) {
            line_end = source_.size();
        }
        std::size_t i = position;
        while (i < line_end && (source_[i] == ' ' || source_[i] == '\t')) {
            ++i;
        }
        // A label ahead of the statement (`skip: Next i`) does not hide it.
        std::size_t label_end = i;
        while (label_end < line_end && is_identifier_part(source_[label_end])) {
            ++label_end;
        }
        if (label_end > i && label_end < line_end &&
            source_[label_end] == ':' &&
            (label_end + 1U >= line_end || source_[label_end + 1U] != '=')) {
            std::string word(source_.substr(i, label_end - i));
            for (auto& ch : word) {
                ch = ascii_lower(ch);
            }
            const bool keyword = word == "do" || word == "while" ||
                                 word == "for" || word == "loop" ||
                                 word == "wend" || word == "next" ||
                                 word == "else";
            if (!keyword) {
                i = label_end + 1U;
                while (i < line_end &&
                       (source_[i] == ' ' || source_[i] == '\t')) {
                    ++i;
                }
            }
        }
        const auto word_is = [&](const std::string_view w) {
            if (line_end - i < w.size()) {
                return false;
            }
            for (std::size_t k = 0; k < w.size(); ++k) {
                if (ascii_lower(source_[i + k]) != w[k]) {
                    return false;
                }
            }
            return line_end - i == w.size() ||
                   !is_identifier_part(source_[i + w.size()]);
        };
        if (word_is("do") || word_is("while") || word_is("for")) {
            ++depth;
        } else if (word_is("loop") || word_is("wend") || word_is("next")) {
            if (depth == 0) {
                return position;
            }
            --depth;
            if (word_is("next")) {
                // `Next j, i` closes several loops at once.
                for (std::size_t k = i; k < line_end && source_[k] != '\'';
                     ++k) {
                    if (source_[k] == ',' && depth > 0) {
                        --depth;
                    }
                }
            }
        }
        position = line_end + 1;
    }
    return std::string_view::npos;
}

bool Interpreter::take_local_jump(const std::size_t body_start,
                                  const std::size_t statement_start) {
    if (!jump_pending_) {
        return false;
    }
    const auto target = jump_target_;
    bool local = false;
    if (target >= body_start && target <= statement_start) {
        local = true;
    } else if (target > statement_start) {
        const auto end = find_loop_end(statement_start);
        // The label may sit on the closing line (`skip: Next i`).
        auto closing_line_end = std::string_view::npos;
        if (end != std::string_view::npos) {
            closing_line_end = source_.find('\n', end);
            if (closing_line_end == std::string_view::npos) {
                closing_line_end = source_.size();
            }
        }
        local = end != std::string_view::npos && target < closing_line_end;
    }
    if (!local) {
        return false;
    }
    jump_pending_ = false;
    error_ = wfc::Evaluation{};
    offset_ = target;
    execute_ = true;
    return true;
}

bool Interpreter::parse_while_body(std::size_t& continuation_offset) {
    const auto body_start = offset_;
    while (true) {
        skip_program_leading_trivia();
        if (at_end()) {
            set_error("WFC0032", "expected Wend", offset_);
            return false;
        }
        if (!debug_loop_end("wend")) {
            return false;
        }
        if (consume_keyword("wend")) {
            continuation_offset = offset_;
            return true;
        }

        const auto statement_offset = offset_;
        const bool enclosing_declaration_permission = allow_declarations_;
        allow_declarations_ = false;
        const bool parsed_statement = parse_statement();
        const bool consumed_statement_end =
            parsed_statement && consume_statement_end();
        allow_declarations_ = enclosing_declaration_permission;
        if (!parsed_statement &&
            take_local_jump(body_start, statement_offset)) {
            continue;
        }
        if (!parsed_statement || !consumed_statement_end) {
            return false;
        }
        if (control_exit_requested()) {
            execute_ = false;
        }
    }
}

bool Interpreter::parse_do_statement() {
    const bool enclosing_execution = execute_;
    skip_horizontal_whitespace();
    if (!at_end() && (current() == '\r' || current() == '\n' ||
                      current() == ':' || current() == '\'')) {
        return parse_posttest_do_statement(enclosing_execution);
    }
    bool until{};
    if (consume_keyword("while")) {
        until = false;
    } else if (consume_keyword("until")) {
        until = true;
    } else {
        set_error("WFC0036", "expected While or Until after Do", offset_);
        return false;
    }

    skip_horizontal_whitespace();
    const auto condition_offset = offset_;
    auto condition = parse_expression();
    bool condition_failed = false;
    if (!condition.has_value()) {
        // an error in the condition under Resume Next enters the loop
        if (!execute_ || !recover_runtime_error(condition_offset)) {
            return false;
        }
        if (retry_statement_) {
            return true;
        }
        condition_failed = true;
    }
    const auto boolean =
        condition_failed
            ? std::optional<bool>{until == control_exit_requested()}
            : coerce_condition_boolean(*condition, condition_offset, "WFC0035",
                                       "Do condition must be Boolean");
    if (!boolean.has_value()) {
        return false;
    }
    if (!consume_loop_header_end()) {
        return false;
    }

    const auto body_offset = offset_;
    std::size_t continuation_offset{};
    bool continue_loop = until ? !*boolean : *boolean;
    if (!enclosing_execution || !continue_loop) {
        execute_ = false;
        ++do_depth_;
        const bool parsed_body = parse_do_body(continuation_offset);
        --do_depth_;
        execute_ = enclosing_execution && !control_exit_requested();
        return parsed_body;
    }

    while (continue_loop) {
        offset_ = body_offset;
        execute_ = enclosing_execution;
        ++do_depth_;
        const bool parsed_body = parse_do_body(continuation_offset);
        --do_depth_;
        if (!parsed_body) {
            execute_ = enclosing_execution;
            return false;
        }
        if (exit_do_requested_) {
            exit_do_requested_ = false;
            offset_ = continuation_offset;
            execute_ = enclosing_execution;
            return true;
        }
        if (exit_for_requested_ || exit_sub_requested_ ||
            exit_function_requested_) {
            offset_ = continuation_offset;
            execute_ = false;
            return true;
        }

        offset_ = condition_offset;
        execute_ = enclosing_execution;
        auto next_condition = parse_expression();
        bool next_failed = false;
        if (!next_condition.has_value()) {
            if (!recover_runtime_error(condition_offset)) {
                execute_ = enclosing_execution;
                return false;
            }
            if (retry_statement_) {
                return true;  // the loop goes on with the test, as `Resume`
            }
            next_failed = true;
        }
        const auto next_boolean =
            next_failed ? std::optional<bool>{until == control_exit_requested()}
                        : coerce_condition_boolean(
                              *next_condition, condition_offset, "WFC0035",
                              "Do condition must be Boolean");
        if (!next_boolean.has_value()) {
            execute_ = enclosing_execution;
            return false;
        }
        if (!consume_loop_header_end()) {
            execute_ = enclosing_execution;
            return false;
        }
        continue_loop = until ? !*next_boolean : *next_boolean;
    }

    offset_ = continuation_offset;
    execute_ = enclosing_execution && !control_exit_requested();
    return true;
}

bool Interpreter::parse_posttest_do_statement(const bool enclosing_execution) {
    if (!consume_loop_header_end()) {
        return false;
    }

    const auto body_offset = offset_;
    std::size_t continuation_offset{};
    bool continue_loop{};
    do {
        offset_ = body_offset;
        execute_ = enclosing_execution;
        ++do_depth_;
        const bool parsed_body = parse_do_body(continuation_offset);
        --do_depth_;
        if (!parsed_body) {
            execute_ = enclosing_execution;
            return false;
        }
        const bool exit_do_requested = exit_do_requested_;
        const bool exit_for_requested = exit_for_requested_ ||
                                        exit_sub_requested_ ||
                                        exit_function_requested_;

        skip_horizontal_whitespace();
        bool until{};
        bool has_condition = true;
        if (consume_keyword("while")) {
            until = false;
        } else if (consume_keyword("until")) {
            until = true;
        } else if (at_end() || current() == '\r' || current() == '\n' ||
                   current() == ':' || current() == '\'') {
            // REQ-0225: an unconditional `Do ... Loop` (no `While`/
            // `Until` on either the `Do` or the `Loop` line) repeats
            // forever, relying entirely on `Exit Do`/`Exit For` to end
            // it -- the same convention `Do While True` already lets a
            // caller express, just without writing a condition at all.
            has_condition = false;
        } else {
            execute_ = enclosing_execution;
            set_error("WFC0040", "expected While or Until after Loop", offset_);
            return false;
        }

        if (has_condition) {
            skip_horizontal_whitespace();
            const auto condition_offset = offset_;
            auto condition = parse_expression();
            if (!condition.has_value()) {
                execute_ = enclosing_execution;
                return false;
            }
            const auto boolean = coerce_condition_boolean(
                *condition, condition_offset, "WFC0035",
                "Do condition must be Boolean");
            if (!boolean.has_value()) {
                execute_ = enclosing_execution;
                return false;
            }
            continuation_offset = offset_;
            if (exit_do_requested) {
                exit_do_requested_ = false;
                continue_loop = false;
            } else if (exit_for_requested) {
                continue_loop = false;
            } else {
                continue_loop =
                    enclosing_execution && (until ? !*boolean : *boolean);
            }
        } else {
            continuation_offset = offset_;
            if (exit_do_requested) {
                exit_do_requested_ = false;
                continue_loop = false;
            } else if (exit_for_requested) {
                continue_loop = false;
            } else {
                // No condition ever ends this loop on its own; only
                // `enclosing_execution` (a dead branch parses the body
                // once, no repeat -- matching every other loop kind's
                // own dry-run behavior) or `Exit Do`/`Exit For` above
                // can stop it.
                continue_loop = enclosing_execution;
            }
        }
    } while (continue_loop);

    offset_ = continuation_offset;
    execute_ = enclosing_execution;
    return true;
}

bool Interpreter::parse_do_body(std::size_t& continuation_offset) {
    const auto body_start = offset_;
    while (true) {
        skip_program_leading_trivia();
        if (at_end()) {
            set_error("WFC0037", "expected Loop", offset_);
            return false;
        }
        if (!debug_loop_end("loop")) {
            return false;
        }
        if (consume_keyword("loop")) {
            continuation_offset = offset_;
            return true;
        }

        const auto statement_offset = offset_;
        const bool enclosing_declaration_permission = allow_declarations_;
        allow_declarations_ = false;
        const bool parsed_statement = parse_statement();
        const bool consumed_statement_end =
            parsed_statement && consume_statement_end();
        allow_declarations_ = enclosing_declaration_permission;
        if (!parsed_statement &&
            take_local_jump(body_start, statement_offset)) {
            continue;
        }
        if (!parsed_statement || !consumed_statement_end) {
            return false;
        }
        if (control_exit_requested()) {
            execute_ = false;
        }
    }
}

bool Interpreter::parse_for_statement() {
    const bool enclosing_execution = execute_;
    skip_horizontal_whitespace();
    const auto variable_offset = offset_;
    char type_character{};
    auto identifier = parse_identifier(&type_character);
    if (!identifier.has_value()) {
        set_error("WFC0043", "expected For control variable", variable_offset);
        return false;
    }
    if (find_variable(*identifier).value == nullptr) {
        static_cast<void>(declare_implicit(*identifier, type_character));
    }
    const auto variable = find_variable(*identifier);
    if (variable.value == nullptr) {
        set_error("WFC0015", "undeclared variable", variable_offset);
        return false;
    }
    if (!type_character_matches(*variable.value, type_character,
                                variable_offset)) {
        return false;
    }
    const bool is_variant_variable =
        variable.scope->variant_variables.contains(*identifier);
    // A Date or a Currency counts too (a Date by days, a Currency in its
    // four decimals).
    enum class Slot {
        integer,
        int16,
        byte,
        floating_double,
        floating_single,
        date,
        currency
    };
    Slot slot{};
    if (std::holds_alternative<Integer>(*variable.value)) {
        slot = Slot::integer;
    } else if (std::holds_alternative<Int16>(*variable.value)) {
        slot = Slot::int16;
    } else if (std::holds_alternative<Byte>(*variable.value)) {
        slot = Slot::byte;
    } else if (std::holds_alternative<double>(*variable.value)) {
        slot = Slot::floating_double;
    } else if (std::holds_alternative<float>(*variable.value)) {
        slot = Slot::floating_single;
    } else if (std::holds_alternative<DateValue>(*variable.value) &&
               !is_variant_variable) {
        slot = Slot::date;
    } else if (std::holds_alternative<Currency>(*variable.value) &&
               !is_variant_variable) {
        slot = Slot::currency;
    } else if (!is_variant_variable) {
        set_error("WFC0045", "For control variable must be numeric",
                  variable_offset);
        return false;
    }
    // Otherwise a Variant holding a non-numeric value keeps slot's default,
    // Slot::integer, and is refined from the bounds below.

    skip_horizontal_whitespace();
    if (!consume('=')) {
        set_error("WFC0014", "expected assignment operator", offset_);
        return false;
    }
    skip_horizontal_whitespace();
    const auto numeric = [this](const Value& value) -> std::optional<double> {
        if (const auto* v = std::get_if<Integer>(&value)) {
            return static_cast<double>(*v);
        }
        if (const auto* v = std::get_if<Int16>(&value)) {
            return static_cast<double>(*v);
        }
        if (const auto* v = std::get_if<Byte>(&value)) {
            return static_cast<double>(*v);
        }
        if (const auto* v = std::get_if<double>(&value)) {
            return *v;
        }
        if (const auto* v = std::get_if<float>(&value)) {
            return static_cast<double>(*v);
        }
        if (std::holds_alternative<Currency>(value) ||
            std::holds_alternative<Decimal>(value)) {
            return as_double(value);
        }
        if (const auto* v = std::get_if<DateValue>(&value)) {
            return v->serial;
        }
        if (std::holds_alternative<Empty>(value)) {
            return 0.0;
        }
        if (const auto* v = std::get_if<bool>(&value)) {
            return *v ? -1.0 : 0.0;
        }
        if (const auto* v = std::get_if<std::string>(&value)) {
            // A String that is a number counts as that number.
            const auto parsed = parse_numeric_string(*v);
            if (parsed.status == NumericStringStatus::valid) {
                return parsed.value;
            }
        }
        if (!execute_) {
            return 0.0;  // a placeholder operand of a not-taken branch
        }
        return std::nullopt;
    };
    std::optional<Value> start_value;
    std::optional<Value> end_value;
    Value step_value{Integer{1}};
    bool explicit_step = false;
    bool header_ok = false;
    do {
        start_value = parse_expression();
        if (!start_value.has_value()) {
            break;
        }
        skip_horizontal_whitespace();
        if (!consume_keyword("to")) {
            set_error("WFC0044", "expected To", offset_);
            break;
        }
        skip_horizontal_whitespace();
        end_value = parse_expression();
        if (!end_value.has_value()) {
            break;
        }
        skip_horizontal_whitespace();
        if (consume_keyword("step")) {
            explicit_step = true;
            skip_horizontal_whitespace();
            auto parsed_step = parse_expression();
            if (!parsed_step.has_value()) {
                break;
            }
            step_value = std::move(*parsed_step);
        }
        const auto is_number = [&](Value& value) {
            if (!operand_value(value, variable_offset)) {
                return false;
            }
            if (numeric(value).has_value()) {
                return true;
            }
            const Integer number =
                std::holds_alternative<Null>(value) ? 94 : 13;
            return raise_runtime(number, vb_error_description(number),
                                 variable_offset);
        };
        header_ok = is_number(*start_value) && is_number(*end_value) &&
                    is_number(step_value);
    } while (false);
    if (!header_ok) {
        // An error in a bound under On Error Resume Next runs the body once
        // and leaves the counter as it was, as Visual Basic does.
        if (!execute_ || !recover_runtime_error(variable_offset)) {
            return false;
        }
        if (retry_statement_) {
            return true;  // `Resume`: the bounds are read again
        }
        if (!consume_loop_header_end()) {
            return false;
        }
        std::size_t continuation_offset{};
        // A handler of `On Error GoTo` runs first.
        execute_ = !control_exit_requested();
        ++for_depth_;
        const bool parsed_body =
            parse_for_body(*identifier, continuation_offset);
        --for_depth_;
        if (!parsed_body) {
            execute_ = true;
            return false;
        }
        execute_ = true;
        if (exit_for_requested_) {
            exit_for_requested_ = false;
        } else if (control_exit_requested()) {
            execute_ = false;
        }
        offset_ = continuation_offset;
        return true;
    }
    const auto start_number = numeric(*start_value);
    const auto end_number = numeric(*end_value);
    const auto step_number = numeric(step_value);
    if (!start_number || !end_number || !step_number) {
        set_error("WFC0045", "For bounds and Step must be numeric",
                  variable_offset);
        return false;
    }
    if (is_variant_variable) {
        // The type that Visual Basic gives to the counter: the widest of the
        // three values (Empty is an Integer, a String a Double).
        const auto kind_of = [](const Value& value) -> int {
            if (std::holds_alternative<Empty>(value)) {
                return 0;
            }
            if (std::holds_alternative<Int16>(value)) {
                return 2;
            }
            if (std::holds_alternative<Integer>(value)) {
                return 3;
            }
            if (std::holds_alternative<float>(value)) {
                return 4;
            }
            if (std::holds_alternative<double>(value)) {
                return 5;
            }
            if (std::holds_alternative<Currency>(value)) {
                return 6;
            }
            if (std::holds_alternative<DateValue>(value)) {
                return 7;
            }
            if (std::holds_alternative<std::string>(value)) {
                return 8;
            }
            if (std::holds_alternative<bool>(value)) {
                return 11;
            }
            if (std::holds_alternative<Decimal>(value)) {
                return 14;
            }
            if (std::holds_alternative<Byte>(value)) {
                return 17;
            }
            return 10;
        };
        static const unsigned char widest[18][18] = {
            {2, 1, 2, 3, 4, 5, 6, 7, 5, 10, 10, 2, 10, 10, 14, 10, 10, 17},
            {1, 1, 1, 1, 1, 1, 1, 1, 1, 10, 10, 1, 10, 10, 1, 10, 10, 1},
            {2, 1, 2, 3, 4, 5, 6, 7, 5, 10, 10, 2, 10, 10, 14, 10, 10, 2},
            {3, 1, 3, 3, 5, 5, 6, 7, 5, 10, 10, 3, 10, 10, 14, 10, 10, 3},
            {4, 1, 4, 5, 4, 5, 6, 7, 5, 10, 10, 4, 10, 10, 14, 10, 10, 4},
            {5, 1, 5, 5, 5, 5, 6, 7, 5, 10, 10, 5, 10, 10, 14, 10, 10, 5},
            {6, 1, 6, 6, 6, 6, 6, 7, 6, 10, 10, 6, 10, 10, 14, 10, 10, 6},
            {7, 1, 7, 7, 7, 7, 7, 7, 7, 10, 10, 7, 10, 10, 14, 10, 10, 7},
            {5, 1, 5, 5, 5, 5, 6, 7, 5, 10, 10, 5, 10, 10, 14, 10, 10, 5},
            {10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
             10},
            {10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
             10},
            {2, 1, 2, 3, 4, 5, 6, 7, 5, 10, 10, 2, 10, 10, 14, 10, 10, 2},
            {10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
             10},
            {10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
             10},
            {14, 1, 14, 14, 14, 14, 14, 14, 14, 10, 10, 14, 10, 10, 14, 10, 10,
             7},
            {10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
             10},
            {10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,
             10},
            {17, 1, 2, 3, 4, 5, 6, 7, 5, 10, 10, 2, 10, 10, 14, 10, 10, 17},
        };
        const int first = kind_of(*start_value);
        const int second = explicit_step ? kind_of(step_value) : 2;
        const int third = kind_of(*end_value);
        const int promoted = widest[widest[first][second]][third];
        switch (promoted) {
            case 2:
                slot = Slot::int16;
                break;
            case 4:
                slot = Slot::floating_single;
                break;
            case 17:
                slot = Slot::byte;
                break;
            case 6:
                slot = Slot::currency;
                break;
            case 7:
                slot = Slot::date;
                break;
            case 5:
            case 8:
            case 14:
                slot = Slot::floating_double;
                break;
            default:
                slot = Slot::integer;
                break;
        }
    }
    if (!consume_loop_header_end()) {
        return false;
    }

    const bool floating = slot == Slot::floating_double ||
                          slot == Slot::floating_single || slot == Slot::date ||
                          slot == Slot::currency;
    std::int64_t whole_min = std::numeric_limits<Integer>::min();
    std::int64_t whole_max = std::numeric_limits<Integer>::max();
    if (slot == Slot::int16) {
        whole_min = std::numeric_limits<Int16>::min();
        whole_max = std::numeric_limits<Int16>::max();
    } else if (slot == Slot::byte) {
        whole_min = 0;
        whole_max = 255;
    }
    const auto round_whole = [](const double number) {
        return static_cast<std::int64_t>(std::nearbyint(number));
    };
    const auto store = [&](const double number) {
        switch (slot) {
            case Slot::integer:
                *variable.value = static_cast<Integer>(round_whole(number));
                break;
            case Slot::int16:
                *variable.value = static_cast<Int16>(round_whole(number));
                break;
            case Slot::byte:
                *variable.value = static_cast<Byte>(round_whole(number));
                break;
            case Slot::floating_double:
                *variable.value = number;
                break;
            case Slot::floating_single:
                *variable.value = static_cast<float>(number);
                break;
            case Slot::date:
                *variable.value = DateValue{number};
                break;
            case Slot::currency:
                *variable.value =
                    Currency{currency_from_double(number).value_or(0)};
                break;
        }
    };
    const auto read = [&]() -> double {
        const auto current = numeric(*variable.value);
        return current.has_value() ? *current : 0.0;
    };
    double limit = *end_number;
    double step = *step_number;
    double current_value = *start_number;
    if (!floating) {
        limit = static_cast<double>(round_whole(limit));
        step = static_cast<double>(round_whole(step));
        current_value = static_cast<double>(round_whole(current_value));
        if (enclosing_execution &&
            (current_value < static_cast<double>(whole_min) ||
             current_value > static_cast<double>(whole_max))) {
            set_error("WFC0009", "numeric overflow", variable_offset);
            return false;
        }
    } else if (slot == Slot::floating_single) {
        limit = static_cast<float>(limit);
        step = static_cast<float>(step);
        current_value = static_cast<float>(current_value);
    } else if (slot == Slot::currency) {
        // The bounds and the step are Currency values themselves (a step of
        // 0.00005 is 0.0001).
        const auto as_currency = [](const double number) {
            return static_cast<double>(
                       currency_from_double(number).value_or(0)) /
                   10000.0;
        };
        limit = as_currency(limit);
        step = as_currency(step);
        current_value = as_currency(current_value);
    }
    const auto should_continue = [&](const double current) {
        // Step 0 counts as positive: it loops until the body leaves.
        return step >= 0.0 ? current <= limit : current >= limit;
    };

    const auto body_offset = offset_;
    std::size_t continuation_offset{};
    if (enclosing_execution) {
        store(current_value);
    }
    bool continue_loop = enclosing_execution && should_continue(current_value);
    if (!continue_loop) {
        execute_ = false;
        ++for_depth_;
        const bool parsed_body =
            parse_for_body(*identifier, continuation_offset);
        --for_depth_;
        execute_ = enclosing_execution;
        return parsed_body;
    }

    while (continue_loop) {
        store(current_value);
        offset_ = body_offset;
        execute_ = enclosing_execution;
        ++for_depth_;
        const bool parsed_body =
            parse_for_body(*identifier, continuation_offset);
        --for_depth_;
        if (!parsed_body) {
            execute_ = enclosing_execution;
            return false;
        }
        if (exit_for_requested_) {
            exit_for_requested_ = false;
            offset_ = continuation_offset;
            execute_ = enclosing_execution;
            return true;
        }
        if (exit_do_requested_ || exit_sub_requested_ ||
            exit_function_requested_) {
            offset_ = continuation_offset;
            execute_ = false;
            return true;
        }

        // The body may have assigned the control variable.
        double next = read() + step;
        if (slot == Slot::currency) {
            // Currency adds exactly: 0.1 three times is 0.3.
            next = std::nearbyint(next * 10000.0) / 10000.0;
        }
        if (slot == Slot::floating_single) {
            next = static_cast<float>(next);
        }
        if (!floating && (next < static_cast<double>(whole_min) ||
                          next > static_cast<double>(whole_max))) {
            set_error("WFC0047", "For control variable overflow",
                      variable_offset);
            execute_ = enclosing_execution;
            return false;
        }
        current_value = next;
        continue_loop = should_continue(current_value);
    }

    store(current_value);
    offset_ = continuation_offset;
    execute_ = enclosing_execution;
    return true;
}

bool Interpreter::parse_for_body(const std::string_view identifier,
                                 std::size_t& continuation_offset) {
    pending_next_comma_ = false;
    const auto body_start = offset_;
    while (true) {
        if (pending_next_comma_) {
            // REQ-0248: the nested loop's `Next j, i` left `, i` for us.
            skip_horizontal_whitespace();
            if (consume(',')) {
                pending_next_comma_ = false;
                skip_horizontal_whitespace();
                const auto name_offset = offset_;
                char name_type_character{};
                auto name = parse_identifier(&name_type_character);
                if (!name.has_value() || *name != identifier) {
                    set_error("WFC0049", "Next variable does not match For",
                              name_offset);
                    return false;
                }
                skip_horizontal_whitespace();
                if (!at_end() && current() == ',') {
                    pending_next_comma_ = true;
                }
                continuation_offset = offset_;
                return true;
            }
        }
        skip_program_leading_trivia();
        if (at_end()) {
            set_error("WFC0046", "expected Next", offset_);
            return false;
        }
        if (!debug_loop_end("next")) {
            return false;
        }
        if (consume_keyword("next")) {
            skip_horizontal_whitespace();
            const auto next_identifier_offset = offset_;
            char next_type_character{};
            auto next_identifier = parse_identifier(&next_type_character);
            if (next_identifier.has_value() && *next_identifier != identifier) {
                set_error("WFC0049", "Next variable does not match For",
                          next_identifier_offset);
                return false;
            }
            if (next_identifier.has_value()) {
                const auto variable = find_variable(*next_identifier);
                if (variable.value == nullptr ||
                    !type_character_matches(*variable.value,
                                            next_type_character,
                                            next_identifier_offset)) {
                    return false;
                }
            }
            skip_horizontal_whitespace();
            if (!at_end() && current() == ',') {
                pending_next_comma_ = true;
            }
            continuation_offset = offset_;
            return true;
        }

        const auto statement_offset = offset_;
        const bool enclosing_declaration_permission = allow_declarations_;
        allow_declarations_ = false;
        const bool parsed_statement = parse_statement();
        const bool consumed_statement_end =
            parsed_statement && consume_statement_end();
        allow_declarations_ = enclosing_declaration_permission;
        if (!parsed_statement &&
            take_local_jump(body_start, statement_offset)) {
            continue;
        }
        if (!parsed_statement || !consumed_statement_end) {
            return false;
        }
        if (control_exit_requested()) {
            execute_ = false;
        }
    }
}

bool Interpreter::parse_for_each_statement() {
    const bool enclosing_execution = execute_;
    skip_horizontal_whitespace();
    const auto variable_offset = offset_;
    char type_character{};
    auto identifier = parse_identifier(&type_character);
    if (!identifier.has_value()) {
        set_error("WFC0043", "expected For Each control variable",
                  variable_offset);
        return false;
    }
    if (find_variable(*identifier).value == nullptr) {
        static_cast<void>(declare_implicit(*identifier, type_character));
    }
    const auto variable = find_variable(*identifier);
    if (variable.value == nullptr) {
        set_error("WFC0015", "undeclared variable", variable_offset);
        return false;
    }
    if (!type_character_matches(*variable.value, type_character,
                                variable_offset)) {
        return false;
    }
    skip_horizontal_whitespace();
    if (!consume_keyword("in")) {
        set_error("WFC0147", "expected In after For Each control variable",
                  offset_);
        return false;
    }
    skip_horizontal_whitespace();
    const auto collection_offset = offset_;
    auto collection_value = parse_expression();
    if (!collection_value.has_value()) {
        return false;
    }
    // For Each over an array variable reads the variable's elements as it
    // goes: a change the body makes to an element not yet reached is seen
    // (measured: statement probe, "flow for each array changed inside").
    Value* live_array = nullptr;
    if (execute_ && std::holds_alternative<ArrayValue>(*collection_value)) {
        const auto collection_end = offset_;
        offset_ = collection_offset;
        const auto name = parse_identifier();
        skip_horizontal_whitespace();
        if (name.has_value() && offset_ == collection_end) {
            const auto found = find_variable(*name);
            if (found.value != nullptr &&
                std::holds_alternative<ArrayValue>(*found.value)) {
                live_array = found.value;
            }
        }
        offset_ = collection_end;
    }
    // REQ-0243: For Each over a Collection (or any class exposing a
    // `WfcItems` method) iterates the array that method returns. A Collection
    // is enumerated live: an item added by the body is visited too.
    std::shared_ptr<InstanceData> live_holder;
    const ClassDef* live_class = nullptr;
    if (execute_) {
        if (const auto* com_holder =
                std::get_if<ObjectInstance>(&*collection_value);
            com_holder != nullptr && com_holder->data->com != nullptr) {
            auto elements = com_enumerate(*com_holder->data, collection_offset);
            if (!elements.has_value()) {
                return false;
            }
            collection_value = Value{std::move(*elements)};
        } else if (const auto* native_holder =
                       std::get_if<ObjectInstance>(&*collection_value);
                   native_holder != nullptr &&
                   native_holder->data->native != nullptr && [&] {
                       std::vector<Value> items;
                       if (!native_holder->data->native->enumerate(*this,
                                                                   items)) {
                           return false;
                       }
                       ArrayValue listed{};
                       listed.is_variant_element = true;
                       listed.element_type_index = Value{Empty{}}.index();
                       listed.elements = std::move(items);
                       collection_value = Value{std::move(listed)};
                       return true;
                   }()) {
            // A native collection (Forms): its elements are now an array.
        } else if (const auto* holder =
                       std::get_if<ObjectInstance>(&*collection_value)) {
            auto class_iterator =
                class_definitions_.find(holder->data->class_name);
            // A class exposing a `NewEnum` method (VB_UserMemId -4): iterate
            // what it returns.
            if (class_iterator != class_definitions_.end() &&
                !class_iterator->second.methods.contains("wfcitems") &&
                class_iterator->second.methods.contains("newenum")) {
                auto enumerator =
                    call_class_method(*holder->data, class_iterator->second,
                                      "newenum", collection_offset,
                                      /*require_function=*/true);
                if (!enumerator.has_value()) {
                    return false;
                }
                collection_value = std::move(enumerator);
                holder = std::get_if<ObjectInstance>(&*collection_value);
                class_iterator =
                    holder != nullptr
                        ? class_definitions_.find(holder->data->class_name)
                        : class_definitions_.end();
            }
            if (holder != nullptr &&
                class_iterator != class_definitions_.end() &&
                class_iterator->second.methods.contains("wfcitems")) {
                auto items =
                    call_class_method(*holder->data, class_iterator->second,
                                      "wfcitems", collection_offset,
                                      /*require_function=*/true);
                if (!items.has_value()) {
                    return false;
                }
                live_holder = holder->data;
                live_class = &class_iterator->second;
                collection_value = std::move(items);
            }
        }
    }
    const ArrayValue* array = std::get_if<ArrayValue>(&*collection_value);
    if (array == nullptr && !execute_) {
        static const ArrayValue
            empty_array{};  // a placeholder in a not-taken branch
        array = &empty_array;
    }
    // Measured: For Each over Nothing is error 424, over a value that is
    // not an array or an object 13, over an array without elements yet 92.
    // When the error is resumed, the body runs once (the variable keeps its
    // value) and then Next fails with 92.
    Integer header_error = 0;
    if (execute_ && array == nullptr) {
        if (std::holds_alternative<Nothing>(*collection_value)) {
            header_error = 424;
        } else if (!is_object_reference(*collection_value)) {
            header_error = 13;
        }
    } else if (execute_ && array->is_dynamic && !array->is_allocated) {
        header_error = 92;
    }
    if (header_error != 0) {
        static_cast<void>(raise_runtime(header_error,
                                        runtime_error_message(header_error),
                                        collection_offset));
        if (!recover_runtime_error(collection_offset)) {
            return false;
        }
        if (retry_statement_) {
            return true;
        }
        if (!consume_loop_header_end()) {
            return false;
        }
        std::size_t continuation_offset{};
        execute_ = enclosing_execution && !control_exit_requested();
        ++for_depth_;
        const bool parsed_body =
            parse_for_body(*identifier, continuation_offset);
        --for_depth_;
        if (!parsed_body) {
            execute_ = enclosing_execution;
            return false;
        }
        offset_ = continuation_offset;
        if (exit_for_requested_) {
            exit_for_requested_ = false;
            execute_ = enclosing_execution;
            return true;
        }
        if (control_exit_requested()) {
            execute_ = false;
            return true;
        }
        execute_ = enclosing_execution;
        static_cast<void>(
            raise_runtime(92, runtime_error_message(92), continuation_offset));
        return recover_runtime_error(continuation_offset);
    }
    if (array == nullptr) {
        set_error("WFC0147", "For Each requires an array", collection_offset);
        return false;
    }
    if (!consume_loop_header_end()) {
        return false;
    }

    const bool target_is_variant =
        variable.scope->variant_variables.contains(*identifier);
    auto count = array->elements.size();
    ArrayValue refreshed_items;
    const auto assign_element = [&](const std::size_t index) -> bool {
        const ArrayValue* source = array;
        if (live_array != nullptr) {
            if (const auto* now = std::get_if<ArrayValue>(live_array);
                now != nullptr && index < now->elements.size()) {
                source = now;
            }
        }
        Value element_value = source->elements[index];
        if (variable.scope->object_variables.contains(*identifier) &&
            is_object_reference(element_value)) {
            const auto declared =
                variable.scope->object_class_names.find(*identifier);
            if (declared != variable.scope->object_class_names.end() &&
                !object_to_class(element_value, declared->second,
                                 variable_offset)) {
                return false;
            }
            *variable.value = std::move(element_value);
            return true;
        }
        if (target_is_variant) {
            *variable.value = std::move(element_value);
            return true;
        }
        if (!coerce_numeric_value(element_value, variable.value->index(),
                                  variable_offset)) {
            return false;
        }
        if (element_value.index() != variable.value->index()) {
            set_error("WFC0016", "assignment type mismatch", variable_offset);
            return false;
        }
        *variable.value = std::move(element_value);
        return true;
    };

    const auto body_offset = offset_;
    std::size_t continuation_offset{};
    std::size_t index = 0;
    bool continue_loop = enclosing_execution && index < count;
    if (continue_loop && !assign_element(index)) {
        execute_ = enclosing_execution;
        return false;
    }
    if (!continue_loop) {
        execute_ = false;
        ++for_depth_;
        const bool parsed_body =
            parse_for_body(*identifier, continuation_offset);
        --for_depth_;
        execute_ = enclosing_execution;
        return parsed_body;
    }

    while (continue_loop) {
        if (index + 1U >= count && live_holder != nullptr) {
            // Which item comes next is settled before the body runs
            // (measured): one that the body adds is visited unless the item
            // that was the last is running.
            const auto loop_offset = offset_;
            auto fresh = call_class_method(*live_holder, *live_class,
                                           "wfcitems", collection_offset,
                                           /*require_function=*/true);
            offset_ = loop_offset;
            if (!fresh.has_value()) {
                return false;
            }
            if (const auto* more = std::get_if<ArrayValue>(&*fresh);
                more != nullptr && more->elements.size() > count) {
                refreshed_items = *more;
                array = &refreshed_items;
                count = refreshed_items.elements.size();
            }
        }
        offset_ = body_offset;
        execute_ = enclosing_execution;
        ++for_depth_;
        const bool parsed_body =
            parse_for_body(*identifier, continuation_offset);
        --for_depth_;
        if (!parsed_body) {
            execute_ = enclosing_execution;
            return false;
        }
        if (exit_for_requested_) {
            exit_for_requested_ = false;
            offset_ = continuation_offset;
            execute_ = enclosing_execution;
            return true;
        }
        if (exit_do_requested_ || exit_sub_requested_ ||
            exit_function_requested_) {
            offset_ = continuation_offset;
            execute_ = false;
            return true;
        }
        ++index;
        continue_loop = index < count;
        if (continue_loop && !assign_element(index)) {
            execute_ = enclosing_execution;
            return false;
        }
    }

    // A Variant that ran through the items is Empty when the loop is done.
    if (enclosing_execution && target_is_variant) {
        *variable.value = Value{Empty{}};
    }
    offset_ = continuation_offset;
    execute_ = enclosing_execution;
    return true;
}

bool Interpreter::parse_select_statement() {
    bool enclosing_execution = execute_;
    skip_horizontal_whitespace();
    if (!consume_keyword("case")) {
        set_error("WFC0054", "expected Case after Select", offset_);
        return false;
    }
    skip_horizontal_whitespace();
    const auto selector_offset = offset_;
    // Whether an operand is a Variant matters to how it is compared (see
    // select_case.cpp): a Variant variable was read, or the value is Null or
    // Empty (which only a Variant holds).
    const auto is_variant_value = [&](const Value& value) {
        const bool variant = variant_operand_seen_ ||
                             std::holds_alternative<Null>(value) ||
                             std::holds_alternative<Empty>(value);
        variant_operand_seen_ = false;
        return variant;
    };
    variant_operand_seen_ = false;
    auto selector = parse_expression();
    if (selector.has_value() && !operand_value(*selector, selector_offset)) {
        selector.reset();
    }
    if (!selector.has_value()) {
        // Measured: when the error is resumed, no Case matches the test
        // and Case Else runs.
        if (!execute_ || !recover_runtime_error(selector_offset)) {
            return false;
        }
        if (retry_statement_) {
            return true;
        }
        enclosing_execution = !control_exit_requested();
        selector = Value{Null{}};
    }
    const bool selector_variant = is_variant_value(*selector);
    if (!consume_loop_header_end()) {
        return false;
    }

    bool has_case{};
    bool has_else{};
    bool branch_selected{};
    execute_ = false;
    while (true) {
        skip_program_leading_trivia();
        if (at_end()) {
            execute_ = enclosing_execution;
            set_error("WFC0054", "expected End Select", offset_);
            return false;
        }
        if (consume_keyword("case")) {
            const auto case_offset = offset_ - 4U;
            skip_horizontal_whitespace();
            if (consume_keyword("else")) {
                if (has_else) {
                    execute_ = enclosing_execution;
                    set_error("WFC0056", "duplicate Case Else", case_offset);
                    return false;
                }
                has_else = true;
                has_case = true;
                if (!consume_case_line_end()) {
                    execute_ = enclosing_execution;
                    return false;
                }
                execute_ = enclosing_execution && !branch_selected;
                branch_selected = true;
                continue;
            }
            if (has_else) {
                execute_ = enclosing_execution;
                set_error("WFC0057", "Case is not permitted after Case Else",
                          case_offset);
                return false;
            }

            const auto clause_offset = offset_;
            bool case_matches{};
            // An error in the clause: with `On Error Resume Next` or `Resume
            // Next` Visual Basic goes on in the body of the Case, and `Resume`
            // tests the clause again from its first value.
            const auto recover_clause = [&](const std::size_t at) {
                if (!recover_runtime_error(at)) {
                    return false;
                }
                case_matches = !retry_statement_;
                if (retry_statement_) {
                    offset_ = clause_offset;
                }
                return true;
            };
            while (true) {
                const bool evaluate_case =
                    enclosing_execution && !branch_selected && !case_matches;
                execute_ = evaluate_case;
                const auto value_offset = offset_;
                std::string relational_operator;
                if (consume_keyword("is")) {
                    skip_horizontal_whitespace();
                    const auto operator_offset = offset_;
                    if (consume('<')) {
                        relational_operator = "<";
                        if (consume('=')) {
                            relational_operator = "<=";
                        } else if (consume('>')) {
                            relational_operator = "<>";
                        }
                    } else if (consume('>')) {
                        relational_operator = consume('=') ? ">=" : ">";
                    } else if (consume('=')) {
                        relational_operator = "=";
                    } else {
                        execute_ = enclosing_execution;
                        set_error("WFC0061",
                                  "expected relational operator after Case Is",
                                  operator_offset);
                        return false;
                    }
                    skip_horizontal_whitespace();
                }
                if (at_end() || current() == ',' || current() == '\r' ||
                    current() == '\n') {
                    execute_ = enclosing_execution;
                    set_error("WFC0059", "expected Case value", value_offset);
                    return false;
                }
                variant_operand_seen_ = false;
                auto case_value = parse_expression();
                if (!case_value.has_value()) {
                    if (evaluate_case && recover_clause(value_offset)) {
                        if (std::exchange(retry_statement_, false)) {
                            continue;
                        }
                        break;
                    }
                    execute_ = enclosing_execution;
                    return false;
                }
                const bool value_variant = is_variant_value(*case_value);
                skip_horizontal_whitespace();
                // One test of the selector against a value; false when an
                // error was raised.
                const auto test = [&](const Value& value, const bool variant,
                                      const std::string_view operation,
                                      const std::size_t at, bool& matched) {
                    matched = false;
                    if (!evaluate_case) {
                        return true;  // skipped code raises nothing
                    }
                    int error = 0;
                    const auto order = select_case_order(
                        *selector, selector_variant, value, variant, error);
                    if (error != 0) {
                        execute_ = enclosing_execution;
                        static_cast<void>(raise_runtime(
                            error,
                            vb_error_description(static_cast<Integer>(error)),
                            at));
                        return false;
                    }
                    if (!order.has_value()) {
                        return true;  // Null: no Case matches
                    }
                    matched = operation == "="    ? *order == 0
                              : operation == "<>" ? *order != 0
                              : operation == "<"  ? *order < 0
                              : operation == "<=" ? *order <= 0
                              : operation == ">"  ? *order > 0
                                                  : *order >= 0;
                    return true;
                };
                bool item_matches{};
                bool tested = true;
                if (!relational_operator.empty()) {
                    tested =
                        test(*case_value, value_variant, relational_operator,
                             value_offset, item_matches);
                } else if (consume_keyword("to")) {
                    skip_horizontal_whitespace();
                    const auto upper_offset = offset_;
                    variant_operand_seen_ = false;
                    auto upper_value = parse_expression();
                    if (!upper_value.has_value()) {
                        if (evaluate_case && recover_clause(upper_offset)) {
                            if (std::exchange(retry_statement_, false)) {
                                continue;
                            }
                            break;
                        }
                        execute_ = enclosing_execution;
                        return false;
                    }
                    const bool upper_variant = is_variant_value(*upper_value);
                    bool above_lower{};
                    tested = test(*case_value, value_variant,
                                  ">=", value_offset, above_lower) &&
                             (!above_lower ||
                              test(*upper_value, upper_variant,
                                   "<=", upper_offset, item_matches));
                    skip_horizontal_whitespace();
                } else {
                    tested = test(*case_value, value_variant, "=", value_offset,
                                  item_matches);
                }
                if (!tested) {
                    if (!recover_clause(value_offset)) {
                        return false;
                    }
                    if (std::exchange(retry_statement_, false)) {
                        continue;
                    }
                    break;
                }
                case_matches = case_matches || item_matches;
                if (!consume(',')) {
                    break;
                }
                skip_horizontal_whitespace();
            }
            if (!consume_case_line_end()) {
                execute_ = enclosing_execution;
                return false;
            }
            const bool select_branch = !branch_selected && case_matches;
            branch_selected = branch_selected || case_matches;
            has_case = true;
            execute_ = enclosing_execution && select_branch &&
                       !control_exit_requested();
            continue;
        }
        if (consume_keyword("end")) {
            skip_horizontal_whitespace();
            if (!consume_keyword("select")) {
                execute_ = enclosing_execution;
                set_error("WFC0055", "expected Select after End", offset_);
                return false;
            }
            execute_ = control_exit_requested() ? false : enclosing_execution;
            return true;
        }
        if (!has_case) {
            execute_ = enclosing_execution;
            set_error("WFC0054", "expected Case or End Select",
                      selector_offset);
            return false;
        }

        const bool enclosing_declaration_permission = allow_declarations_;
        allow_declarations_ = false;
        const bool parsed_statement = parse_statement();
        const bool consumed_statement_end =
            parsed_statement && consume_statement_end();
        allow_declarations_ = enclosing_declaration_permission;
        if (!parsed_statement || !consumed_statement_end) {
            execute_ = enclosing_execution;
            return false;
        }
        if (control_exit_requested()) {
            execute_ = false;
        }
    }
}

std::optional<bool> Interpreter::parse_bare_call(
    const std::string& identifier, const std::size_t identifier_offset,
    const char type_character, const bool has_let) {
    if (!has_let && type_character == '\0' &&
        find_variable(identifier).value == nullptr) {
        const auto saved_offset = offset_;
        skip_horizontal_whitespace();
        const bool bare_statement_end = at_statement_end();
        // `Name .Member` after a space, inside a With block, passes the member
        // of the With object to the procedure `Name`.
        const bool with_member_argument =
            !bare_statement_end && current() == '.' &&
            offset_ != saved_offset && !with_names_.empty() &&
            (names_callable(identifier) ||
             native_implicit_member(identifier).has_value());
        bool arguments_follow = !bare_statement_end && current() != '=' &&
                                current() != '(' &&
                                (current() != '.' || with_member_argument);
        const bool opens_group = !bare_statement_end && current() == '(';
        // `Name (arg)` / `Name(a, b)` as a statement: a parenthesized
        // list ending the statement. One argument is passed by value
        // (VB evaluates `(x)` as an expression); several are an
        // ordinary argument list.
        bool parenthesized_call = false;
        bool parenthesized_list = false;
        if (!bare_statement_end && !at_end() && current() == '(' &&
            names_callable(identifier)) {
            const auto group = scan_statement_paren_group(offset_);
            parenthesized_call = group.ends_statement;
            parenthesized_list = group.is_list;
        }
        const bool paren_assigns =
            opens_group && paren_followed_by(offset_, '=');
        offset_ = saved_offset;
        // `Name (a) + 1`: the group is the start of the argument, not the whole
        // of it.
        // `Name(a) = x` assigns: to a Property, or to an element of what a
        // function gives.
        if (opens_group && !parenthesized_call && !paren_assigns &&
            names_callable(identifier)) {
            arguments_follow = true;
        }
        if (parenthesized_call) {
            bare_call_arguments_ = !parenthesized_list;
            const auto result =
                call_unqualified(identifier, identifier_offset, false);
            bare_call_arguments_ = false;
            return result.has_value();
        }
        if (bare_statement_end || arguments_follow) {
            bare_call_arguments_ = arguments_follow;
            if (names_callable(identifier)) {
                const auto result =
                    call_unqualified(identifier, identifier_offset, false);
                bare_call_arguments_ = false;
                return result.has_value();
            }
            if (const auto implicit = native_implicit_member(identifier)) {
                // A method of the form the code belongs to (implicit Me).
                offset_ = identifier_offset;
                const auto result = parse_member_access_after_dot(
                    *implicit, identifier_offset, /*require_function=*/false);
                bare_call_arguments_ = false;
                return result.has_value();
            }
            if (const auto global = global_namespace_instance(identifier)) {
                // A public method of a VB_GlobalNameSpace class (REQ-0283).
                offset_ = identifier_offset;
                const auto result = parse_member_access_after_dot(
                    *global, identifier_offset, /*require_function=*/false);
                bare_call_arguments_ = false;
                return result.has_value();
            }
            bare_call_arguments_ = false;
        }
    }
    return std::nullopt;
}

bool Interpreter::parse_inline_statement() {
    while (true) {
        const auto start = offset_;
        const bool entry_execute = execute_;
        if (parse_inline_statement_core()) {
            if (!retry_statement_) {
                return true;
            }
            retry_statement_ = false;
            offset_ = start;
            continue;
        }
        if (!entry_execute || jump_pending_) {
            return false;
        }
        execute_ = entry_execute;
        if (!recover_runtime_error(start)) {
            return false;
        }
        if (!retry_statement_) {
            return true;
        }
        retry_statement_ = false;
        offset_ = start;
    }
}

bool Interpreter::parse_inline_statement_core() {
    skip_horizontal_whitespace();
    const auto statement_offset = offset_;
    if (at_end() || current() == '\r' || current() == '\n' ||
        current() == ':' || consume_keyword("else")) {
        offset_ = statement_offset;
        set_error("WFC0023", "expected Print or assignment branch",
                  statement_offset);
        return false;
    }
    if (consume_keyword("print")) {
        print_surface_ = implicit_form_surface();
        return parse_print_statement();
    }
    if (consume_keyword("set")) {
        return parse_set_statement();
    }
    if (consume_keyword("call")) {
        return parse_call_statement();
    }
    if (consume_keyword("exit")) {
        return parse_exit_statement(statement_offset);
    }
    if (const auto handled =
            parse_error_handling_statement(statement_offset, false)) {
        return *handled;
    }

    {
        // Other simple statements run through the ordinary dispatcher
        // (`If a Then If b Then ...`, `If a Then Close #1`, `GoTo`...).
        const auto probe = offset_;
        char probe_type_character{};
        const auto word = parse_identifier(&probe_type_character);
        offset_ = probe;
        static const std::set<std::string, std::less<>> delegated = {
            "if",          "goto",          "gosub",       "return",
            "resume",      "redim",         "erase",       "open",
            "close",       "write",         "input",       "line",
            "get",         "put",           "seek",        "kill",
            "name",        "mkdir",         "rmdir",       "chdir",
            "randomize",   "lset",          "rset",        "end",
            "stop",        "raiseevent",    "mid",         "midb",
            "savesetting", "deletesetting", "chdrive",     "unlock",
            "lock",        "reset",         "load",        "unload",
            "beep",        "doevents",      "date",        "time",
            "dim",         "static",        "const",       "error",
            "debug",       "for",           "do",          "while",
            "call",        "msgbox",        "appactivate", "sendkeys",
            "shell",       "setattr",       "filecopy",    "savepicture"};
        if (word.has_value() &&
            (probe_type_character == '\0' ||
             (probe_type_character == '$' &&
              (*word == "mid" || *word == "midb"))) &&
            delegated.contains(*word) && *word != "date" && *word != "time") {
            return parse_statement_core();
        }
    }
    const bool has_let = consume_keyword("let");
    if (has_let) {
        skip_horizontal_whitespace();
    }
    const auto inline_identifier_offset = offset_;
    char type_character{};
    auto identifier = parse_identifier(&type_character);
    // (`If a Then Me.Caption = b`: Me starts a statement too.)
    if (!identifier.has_value() ||
        (is_reserved_identifier(*identifier) && *identifier != "me")) {
        set_error("WFC0023", "expected Print or assignment branch",
                  statement_offset);
        return false;
    }
    if (const auto handled = parse_function_member_statement(
            *identifier, inline_identifier_offset, type_character)) {
        return *handled;
    }
    if (const auto handled = parse_bare_call(
            *identifier, inline_identifier_offset, type_character, has_let)) {
        return *handled;
    }
    return parse_assignment_or_array_element(std::move(*identifier),
                                             type_character);
}

bool Interpreter::parse_call_statement() {
    skip_horizontal_whitespace();
    const auto identifier_offset = offset_;
    char type_character{};
    auto identifier = parse_identifier(&type_character);
    if (!identifier.has_value() || type_character != '\0') {
        set_error("WFC0011", "expected procedure name after Call",
                  identifier_offset);
        return false;
    }
    // `Call Me.Method(args)`.
    if (*identifier == "me") {
        skip_horizontal_whitespace();
        if (!at_end() && current() == '.') {
            auto base = me_value(identifier_offset);
            if (!base.has_value()) {
                return false;
            }
            advance();
            auto result = parse_member_access_after_dot(
                *base, identifier_offset, /*require_function=*/false);
            while (result.has_value() && !at_end() && current() == '.') {
                advance();  // `Call Me.Items.Add(x)`: a chain of members
                result = parse_member_access_after_dot(
                    *result, identifier_offset, /*require_function=*/false);
            }
            return result.has_value();
        }
        set_error("WFC0015", "undeclared procedure", identifier_offset);
        return false;
    }
    // `Call obj.Method(args)` -- a method call on an object reference,
    // dispatched the same way an expression's `obj.Method(args)` would
    // be, but allowing a Sub (its result is simply discarded, like any
    // other Call target).
    const auto after_identifier_offset = offset_;
    skip_horizontal_whitespace();
    if (!at_end() && current() == '.') {
        const auto variable = find_variable(*identifier);
        if (variable.value != nullptr &&
            (std::holds_alternative<Nothing>(*variable.value) ||
             std::holds_alternative<ObjectInstance>(*variable.value))) {
            const auto base = *variable.value;
            // REQ-0233: `Call obj.Method(args)` dispatches through
            // `obj`'s own declared class the same way an expression's
            // `obj.Method(args)` does (`parse_primary`'s own
            // lookahead) -- `obj` is already a resolved variable here,
            // so its declared class (if any) is read directly instead
            // of needing a speculative lookahead.
            std::string declared_interface_class;
            const auto declared_class =
                variable.scope->object_class_names.find(*identifier);
            if (declared_class != variable.scope->object_class_names.end()) {
                declared_interface_class = declared_class->second;
            }
            advance();
            auto result = parse_member_access_after_dot(
                base, identifier_offset, /*require_function=*/false,
                declared_interface_class);
            while (result.has_value() && !at_end() && current() == '.') {
                advance();  // `Call obj.Items.Add(x)`: a chain of members
                result = parse_member_access_after_dot(
                    *result, identifier_offset, /*require_function=*/false);
            }
            return result.has_value();
        }
    }
    offset_ = after_identifier_offset;
    if (starts_function_member_chain(*identifier)) {
        // `Call Made.Add(x)` / `Call Made(1).Run(x)`: a method of the object
        // a function returns.
        auto base = function_member_base(identifier_offset);
        if (!base.has_value()) {
            return false;
        }
        std::optional<Value> result = std::move(base);
        while (result.has_value() && !at_end() && current() == '.') {
            advance();
            result = parse_member_access_after_dot(*result, identifier_offset,
                                                   /*require_function=*/false);
        }
        return result.has_value();
    }
    // `Call Method(args)`: a sibling method of the class currently executing
    // comes before a procedure of a standard module.
    if (!names_callable(*identifier)) {
        if (const auto implicit = native_implicit_member(*identifier)) {
            // `Call Move(600)`: a method of the form the code belongs to.
            offset_ = identifier_offset;
            return parse_member_access_after_dot(*implicit, identifier_offset,
                                                 /*require_function=*/false)
                .has_value();
        }
        set_error("WFC0015", "undeclared procedure", identifier_offset);
        return false;
    }
    return call_unqualified(*identifier, identifier_offset, false).has_value();
}

}  // namespace wfc::detail
