#include "dap.hpp"

#include <filesystem>
#include <istream>
#include <ostream>

#include "target.hpp"

namespace wfc::debugger {

namespace {

constexpr int kThread = 1;

std::string trimmed(const std::string& text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1U);
}

const char* stop_reason(const StopReason reason, const Stop& stop) {
    switch (reason) {
        case StopReason::breakpoint:
            return stop.breakpoint.function.empty() ? "breakpoint"
                                                    : "function breakpoint";
        case StopReason::pause:
        case StopReason::stop_statement:
            return "pause";
        case StopReason::watch:
        case StopReason::watch_scope:
            return "data breakpoint";
        case StopReason::assertion:
        case StopReason::error:
            return "exception";
        default:
            return "step";
    }
}

}  // namespace

// ---------------------------------------------------------------- connection

DapConnection::DapConnection(std::istream& in, std::ostream& out)
    : in_(in), out_(out) {}

DapConnection::~DapConnection() {
    // The reader may be blocked on input that never ends; it owns nothing
    // the process still needs.
    if (reader_.joinable()) {
        reader_.detach();
    }
}

void DapConnection::start() {
    reader_ = std::thread([this] { read_loop(); });
}

void DapConnection::read_loop() {
    while (true) {
        std::size_t length = 0;
        bool header = false;
        std::string line;
        while (std::getline(in_, line)) {
            line = trimmed(line);
            if (line.empty()) {
                if (header) {
                    break;
                }
                continue;
            }
            header = true;
            constexpr std::string_view kLength = "Content-Length:";
            if (line.rfind(kLength, 0) == 0) {
                length = static_cast<std::size_t>(
                    std::strtoull(line.c_str() + kLength.size(), nullptr, 10));
            }
        }
        std::string body(length, '\0');
        if (!header || length == 0 ||
            !in_.read(body.data(), static_cast<std::streamsize>(length))) {
            break;
        }
        if (auto message = Json::parse(body)) {
            const auto command = (*message)["command"].as_string();
            std::function<void(const std::string&)> callback;
            {
                const std::lock_guard lock(mutex_);
                queue_.push_back(std::move(*message));
                callback = on_arrival_;
                arrived_.notify_all();
            }
            if (callback) {
                callback(command);
            }
        }
    }
    const std::lock_guard lock(mutex_);
    closed_ = true;
    arrived_.notify_all();
}

void DapConnection::set_on_arrival(
    std::function<void(const std::string&)> callback) {
    const std::lock_guard lock(mutex_);
    on_arrival_ = std::move(callback);
}

std::optional<Json> DapConnection::next(const bool wait) {
    std::unique_lock lock(mutex_);
    if (wait) {
        arrived_.wait(lock, [this] { return !queue_.empty() || closed_; });
    }
    if (queue_.empty()) {
        return std::nullopt;
    }
    auto message = std::move(queue_.front());
    queue_.pop_front();
    return message;
}

std::optional<Json> DapConnection::next_for(
    const std::chrono::milliseconds timeout) {
    std::unique_lock lock(mutex_);
    arrived_.wait_for(lock, timeout,
                      [this] { return !queue_.empty() || closed_; });
    if (queue_.empty()) {
        return std::nullopt;
    }
    auto message = std::move(queue_.front());
    queue_.pop_front();
    return message;
}

bool DapConnection::closed() {
    const std::lock_guard lock(mutex_);
    return closed_ && queue_.empty();
}

std::string DapConnection::peek() {
    const std::lock_guard lock(mutex_);
    return queue_.empty() ? std::string{}
                          : queue_.front()["command"].as_string();
}

std::optional<Json> DapConnection::take(const std::string& command) {
    std::unique_lock lock(mutex_);
    while (true) {
        for (auto item = queue_.begin(); item != queue_.end(); ++item) {
            if ((*item)["command"].as_string() == command) {
                auto message = std::move(*item);
                queue_.erase(item);
                return message;
            }
        }
        if (closed_) {
            return std::nullopt;
        }
        arrived_.wait(lock);
    }
}

void DapConnection::send(Json message) {
    const std::lock_guard lock(send_mutex_);
    message.set("seq", Json(seq_++));
    // `seq` first reads better; set() appends, so rebuild in order.
    const auto body = message.dump();
    out_ << "Content-Length: " << body.size() << "\r\n\r\n" << body;
    out_.flush();
}

void DapConnection::respond(const Json& request, Json body) {
    auto message = Json::object();
    message.set("type", "response");
    message.set("request_seq", Json(request["seq"].as_integer()));
    message.set("success", true);
    message.set("command", request["command"].as_string());
    message.set("body", std::move(body));
    send(std::move(message));
}

void DapConnection::fail(const Json& request, const std::string& text) {
    auto message = Json::object();
    message.set("type", "response");
    message.set("request_seq", Json(request["seq"].as_integer()));
    message.set("success", false);
    message.set("command", request["command"].as_string());
    message.set("message", text);
    send(std::move(message));
}

void DapConnection::event(const std::string& name, Json body) {
    auto message = Json::object();
    message.set("type", "event");
    message.set("event", name);
    message.set("body", std::move(body));
    send(std::move(message));
}

// -------------------------------------------------------------------- server

DapServer::DapServer(const LoadedProject& project, DapConnection& connection,
                     Json launch)
    : Session(project), connection_(connection), launch_(std::move(launch)) {}

Json DapServer::source_of(const std::string& file) const {
    auto source = Json::object();
    const std::filesystem::path path(file);
    std::error_code ignored;
    source.set("name", path.filename().string());
    source.set("path", std::filesystem::absolute(path, ignored)
                           .lexically_normal()
                           .make_preferred()
                           .string());
    return source;
}

int DapServer::reference(Reference item) {
    references_.push_back(std::move(item));
    return static_cast<int>(references_.size());
}

bool DapServer::breakpoint_request(const Json& request) {
    const auto& command = request["command"].as_string();
    const auto& arguments = request["arguments"];
    if (command == "setBreakpoints") {
        const auto& path = arguments["source"]["path"].as_string();
        const auto file = resolve_file(path);
        auto result = Json::array();
        if (!file.empty()) {
            clear_line_breakpoints(file);
        }
        for (const auto& wanted : arguments["breakpoints"].items()) {
            const auto line = wanted["line"].as_integer();
            auto answer = Json::object();
            std::string error;
            const auto id =
                file.empty() || line < 1 ||
                        static_cast<std::size_t>(line) > line_count(file)
                    ? std::nullopt
                    : add_breakpoint(file + ":" + std::to_string(line), false,
                                     error);
            if (id.has_value()) {
                auto* added = find_breakpoint(*id);
                added->condition = wanted["condition"].as_string();
                added->hit_condition = wanted["hitCondition"].as_string();
                added->log_message = wanted["logMessage"].as_string();
                answer.set("id", *id);
                answer.set("verified", true);
            } else {
                answer.set("verified", false);
                answer.set("message",
                           file.empty() ? "The file is not part of the program."
                           : error.empty() ? "The file has no such line."
                                           : error);
            }
            answer.set("line", Json(line));
            result.push(std::move(answer));
        }
        auto body = Json::object();
        body.set("breakpoints", std::move(result));
        connection_.respond(request, std::move(body));
        return true;
    }
    if (command == "setFunctionBreakpoints") {
        clear_function_breakpoints();
        auto result = Json::array();
        for (const auto& wanted : arguments["breakpoints"].items()) {
            std::string error;
            const auto id =
                add_breakpoint(wanted["name"].as_string(), false, error);
            auto answer = Json::object();
            if (id.has_value() && !find_breakpoint(*id)->function.empty()) {
                auto* added = find_breakpoint(*id);
                added->condition = wanted["condition"].as_string();
                added->hit_condition = wanted["hitCondition"].as_string();
                answer.set("id", *id);
                answer.set("verified", true);
            } else {
                if (id.has_value()) {
                    delete_breakpoint(*id);
                }
                answer.set("verified", false);
                answer.set("message", "Not a procedure name.");
            }
            result.push(std::move(answer));
        }
        auto body = Json::object();
        body.set("breakpoints", std::move(result));
        connection_.respond(request, std::move(body));
        return true;
    }
    if (command == "setExceptionBreakpoints") {
        auto mode = ErrorBreak::none;
        for (const auto& filter : arguments["filters"].items()) {
            if (filter.as_string() == "all") {
                mode = ErrorBreak::all;
            } else if (filter.as_string() == "unhandled" &&
                       mode == ErrorBreak::none) {
                mode = ErrorBreak::unhandled;
            }
        }
        set_error_break(mode);
        connection_.respond(request);
        return true;
    }
    if (command == "threads") {
        auto thread = Json::object();
        thread.set("id", kThread);
        thread.set("name", "main");
        auto body = Json::object();
        body.set("threads", Json::array().push(std::move(thread)));
        connection_.respond(request, std::move(body));
        return true;
    }
    return false;
}

bool DapServer::configure() {
    if (launch_["arguments"]["stopOnEntry"].as_bool()) {
        stop_on_entry();
        entry_ = true;
    }
    connection_.respond(launch_);
    while (auto request = connection_.next(true)) {
        const auto& command = (*request)["command"].as_string();
        if (breakpoint_request(*request)) {
            continue;
        }
        if (command == "configurationDone") {
            connection_.respond(*request);
            return true;
        }
        if (command == "disconnect" || command == "terminate") {
            connection_.respond(*request);
            return false;
        }
        connection_.fail(*request, "The program is not running yet.");
    }
    return false;
}

bool DapServer::running(Target& /*target*/) {
    while (true) {
        const auto command = connection_.peek();
        if (command == "pause") {
            const auto request = connection_.next(false);
            connection_.respond(*request);
            request_pause();
        } else if (command == "disconnect" || command == "terminate") {
            const auto request = connection_.next(false);
            if (command == "terminate") {
                connection_.respond(*request);
            } else {
                // Answered when the run has ended (finish).
                launch_.set("disconnect", *request);
            }
            quit_ = true;
            return false;
        } else if (command == "setBreakpoints" ||
                   command == "setFunctionBreakpoints" ||
                   command == "setExceptionBreakpoints" ||
                   command == "threads") {
            breakpoint_request(*connection_.next(false));
        } else {
            return true;
        }
    }
}

void DapServer::program_output(const std::string_view text, const bool debug) {
    auto body = Json::object();
    body.set("category", debug ? "console" : "stdout");
    body.set("output", text);
    connection_.event("output", std::move(body));
}

void DapServer::stack_trace(const Json& request,
                            const std::vector<const Frame*>& frames) {
    auto list = Json::array();
    for (std::size_t i = 0; i < frames.size(); ++i) {
        const auto where = location_of(*frames[i]);
        auto frame = Json::object();
        frame.set("id", Json(i + 1U));
        frame.set("name", frames[i]->name);
        frame.set("source", source_of(where.file));
        frame.set("line", Json(where.line));
        frame.set("column", 1);
        list.push(std::move(frame));
    }
    auto body = Json::object();
    body.set("stackFrames", std::move(list));
    body.set("totalFrames", Json(frames.size()));
    connection_.respond(request, std::move(body));
}

void DapServer::scopes(const Json& request,
                       const std::vector<const Frame*>& frames) {
    const auto id = request["arguments"]["frameId"].as_integer();
    if (id < 1 || static_cast<std::size_t>(id) > frames.size()) {
        connection_.fail(request, "No such frame.");
        return;
    }
    const auto& state = *frames[static_cast<std::size_t>(id) - 1U];
    auto locals = Json::object();
    locals.set("name", "Locals");
    locals.set("presentationHint", "locals");
    locals.set("variablesReference",
               reference({Reference::Kind::locals, state, {}, {}, {}}));
    locals.set("expensive", false);
    auto module = Json::object();
    module.set("name", "Module");
    module.set("variablesReference",
               reference({Reference::Kind::globals, state, {}, {}, {}}));
    module.set("expensive", false);
    auto body = Json::object();
    body.set("scopes",
             Json::array().push(std::move(locals)).push(std::move(module)));
    connection_.respond(request, std::move(body));
}

void DapServer::variables(Target& target, const Json& request) {
    const auto id = request["arguments"]["variablesReference"].as_integer();
    if (id < 1 || static_cast<std::size_t>(id) > references_.size()) {
        connection_.fail(request, "No such variables reference.");
        return;
    }
    const auto parent = references_[static_cast<std::size_t>(id) - 1U];
    std::vector<detail::DebugVariable> found;
    switch (parent.kind) {
        case Reference::Kind::locals:
            found = target.locals(parent.frame);
            break;
        case Reference::Kind::globals:
            found = target.globals();
            break;
        case Reference::Kind::members:
            found = target.children(parent.root, parent.steps, &parent.frame);
            break;
    }
    auto list = Json::array();
    for (const auto& variable : found) {
        Reference child{Reference::Kind::members, parent.frame, parent.root,
                        parent.steps, parent.expression};
        if (parent.kind == Reference::Kind::members) {
            child.steps.push_back(variable.step);
            child.expression += variable.suffix;
        } else {
            child.root = variable.name;
            child.expression = variable.name;
        }
        auto item = Json::object();
        item.set("name", variable.name);
        item.set("value", variable.value);
        item.set("type", variable.type);
        item.set("evaluateName", child.expression);
        item.set("variablesReference",
                 variable.expandable ? reference(std::move(child)) : 0);
        list.push(std::move(item));
    }
    auto body = Json::object();
    body.set("variables", std::move(list));
    connection_.respond(request, std::move(body));
}

void DapServer::evaluate(Target& target, const Json& request,
                         const std::vector<const Frame*>& frames) {
    const auto& arguments = request["arguments"];
    auto expression = trimmed(arguments["expression"].as_string());
    const auto id = arguments["frameId"].as_integer(1);
    if (id < 1 || static_cast<std::size_t>(id) > frames.size()) {
        connection_.fail(request, "No such frame.");
        return;
    }
    const auto& state = *frames[static_cast<std::size_t>(id) - 1U];
    const bool repl = arguments["context"].as_string() == "repl";
    if (repl && !expression.empty() && expression.front() == '?') {
        expression = trimmed(expression.substr(1));
    } else if (repl && expression.find('=') != std::string::npos) {
        // As in the Immediate window: `x = 5` assigns.
        std::string message;
        if (!target.execute(expression, message, &state)) {
            connection_.fail(request, message);
            return;
        }
        auto body = Json::object();
        body.set("result", "");
        body.set("variablesReference", 0);
        connection_.respond(request, std::move(body));
        return;
    }
    std::string shown;
    std::string type;
    if (!target.evaluate(expression, shown, &state, &type)) {
        connection_.fail(request, shown);
        return;
    }
    const bool expandable = !target.children(expression, {}, &state).empty();
    auto body = Json::object();
    body.set("result", shown);
    body.set("type", type);
    body.set(
        "variablesReference",
        expandable
            ? reference(
                  {Reference::Kind::members, state, expression, {}, expression})
            : 0);
    connection_.respond(request, std::move(body));
}

void DapServer::set_variable(Target& target, const Json& request) {
    const auto& arguments = request["arguments"];
    const auto id = arguments["variablesReference"].as_integer();
    if (id < 1 || static_cast<std::size_t>(id) > references_.size()) {
        connection_.fail(request, "No such variables reference.");
        return;
    }
    const auto parent = references_[static_cast<std::size_t>(id) - 1U];
    const auto& name = arguments["name"].as_string();
    std::string assigned = name;
    if (parent.kind == Reference::Kind::members) {
        assigned.clear();
        for (const auto& child :
             target.children(parent.root, parent.steps, &parent.frame)) {
            if (child.name == name) {
                assigned = parent.expression + child.suffix;
            }
        }
        if (assigned.empty()) {
            connection_.fail(request, "No such member.");
            return;
        }
    }
    std::string message;
    if (!target.execute(assigned + " = " + arguments["value"].as_string(),
                        message, &parent.frame)) {
        connection_.fail(request, message);
        return;
    }
    std::string shown;
    std::string type;
    static_cast<void>(target.evaluate(assigned, shown, &parent.frame, &type));
    auto body = Json::object();
    body.set("value", shown);
    body.set("type", type);
    connection_.respond(request, std::move(body));
}

Resume DapServer::stopped(Target& target, const Stop& stop) {
    references_.clear();
    const auto frames = visible_frames();
    if (frames.empty()) {
        return Resume::run;
    }
    auto body = Json::object();
    body.set("reason", entry_ ? "entry" : stop_reason(stop.reason, stop));
    entry_ = false;
    body.set("threadId", kThread);
    body.set("allThreadsStopped", true);
    switch (stop.reason) {
        case StopReason::stop_statement:
            body.set("description", "Stop statement");
            break;
        case StopReason::assertion:
            body.set("description", "Debug.Assert failed");
            break;
        case StopReason::error:
            body.set("description", "Run-time error");
            body.set("text", stop.message);
            break;
        case StopReason::watch:
            body.set("description", stop.watch.expression + " changed");
            break;
        default:
            if (!stop.message.empty()) {
                body.set("text", stop.message);
            }
            break;
    }
    if (stop.reason == StopReason::breakpoint) {
        body.set("hitBreakpointIds", Json::array().push(stop.breakpoint.id));
    }
    connection_.event("stopped", std::move(body));
    // The requests of the stop; the program's windows keep painting while
    // none comes.
    const auto next = [&]() -> std::optional<Json> {
        while (true) {
            if (auto request =
                    connection_.next_for(std::chrono::milliseconds(50))) {
                return request;
            }
            if (connection_.closed()) {
                return std::nullopt;
            }
            target.repaint();
        }
    };
    while (auto request = next()) {
        const auto& command = (*request)["command"].as_string();
        const auto resume = [&](const Resume mode) {
            auto answer = Json::object();
            if (command == "continue") {
                answer.set("allThreadsContinued", true);
            }
            connection_.respond(*request, std::move(answer));
            return mode;
        };
        if (command == "continue") {
            return resume(Resume::run);
        }
        if (command == "next") {
            return resume(Resume::step_over);
        }
        if (command == "stepIn") {
            return resume(Resume::step_into);
        }
        if (command == "stepOut") {
            return resume(frames.size() > 1U ? Resume::step_out
                                             : Resume::step_over);
        }
        if (command == "disconnect" || command == "terminate") {
            if (command == "terminate") {
                connection_.respond(*request);
            } else {
                launch_.set("disconnect", *request);
            }
            quit_ = true;
            return Resume::quit;
        }
        if (breakpoint_request(*request)) {
            continue;
        }
        if (command == "stackTrace") {
            stack_trace(*request, frames);
        } else if (command == "scopes") {
            scopes(*request, frames);
        } else if (command == "variables") {
            variables(target, *request);
        } else if (command == "evaluate") {
            evaluate(target, *request, frames);
        } else if (command == "setVariable") {
            set_variable(target, *request);
        } else if (command == "pause") {
            connection_.respond(*request);
        } else {
            connection_.fail(*request, "Not supported: " + command);
        }
    }
    quit_ = true;
    return Resume::quit;  // the client went away
}

int DapServer::finish(const Evaluation& result) {
    flush_output(result.success ? std::string_view(result.output)
                                : std::string_view(result.partial_output),
                 result.debug_output);
    int code = 0;
    if (!result.success && !quit_) {
        code = 1;
        std::string text;
        const auto where = error_location(result);
        if (!where.file.empty()) {
            text = std::filesystem::path(where.file).filename().string() + ":" +
                   std::to_string(where.line) + ": ";
        }
        text += result.diagnostic + "\n";
        if (result.vb_error_number != 0) {
            text += "Run-time error '" +
                    std::to_string(result.vb_error_number) +
                    "': " + result.vb_error_description + "\n";
        }
        auto body = Json::object();
        body.set("category", "stderr");
        body.set("output", text);
        connection_.event("output", std::move(body));
    }
    return finish_native(code);
}

void DapServer::native_output(const std::string_view text) {
    auto body = Json::object();
    body.set("category", "stdout");
    body.set("output", text);
    connection_.event("output", std::move(body));
}

int DapServer::finish_native(const int code) {
    auto exited = Json::object();
    exited.set("exitCode", code);
    connection_.event("exited", std::move(exited));
    connection_.event("terminated");
    if (!launch_["disconnect"].is_null()) {
        connection_.respond(launch_["disconnect"]);
        return code;
    }
    while (auto request = connection_.next(true)) {
        const auto& command = (*request)["command"].as_string();
        if (command == "disconnect" || command == "terminate") {
            connection_.respond(*request);
            break;
        }
        if (!breakpoint_request(*request)) {
            connection_.fail(*request, "The program has ended.");
        }
    }
    return code;
}

// The start of a session: answers `initialize` and returns the `launch`
// request (nullopt when the client goes away first).
std::optional<Json> dap_handshake(DapConnection& connection) {
    const auto initialize = connection.take("initialize");
    if (!initialize.has_value()) {
        return std::nullopt;
    }
    auto capabilities = Json::object();
    capabilities.set("supportsConfigurationDoneRequest", true);
    capabilities.set("supportsFunctionBreakpoints", true);
    capabilities.set("supportsConditionalBreakpoints", true);
    capabilities.set("supportsHitConditionalBreakpoints", true);
    capabilities.set("supportsLogPoints", true);
    capabilities.set("supportsEvaluateForHovers", true);
    capabilities.set("supportsSetVariable", true);
    capabilities.set("supportsTerminateRequest", true);
    auto all = Json::object();
    all.set("filter", "all");
    all.set("label", "All errors");
    all.set("default", false);
    auto unhandled = Json::object();
    unhandled.set("filter", "unhandled");
    unhandled.set("label", "Unhandled errors");
    unhandled.set("default", true);
    capabilities.set(
        "exceptionBreakpointFilters",
        Json::array().push(std::move(all)).push(std::move(unhandled)));
    connection.respond(*initialize, std::move(capabilities));
    connection.event("initialized");
    return connection.take("launch");
}

}  // namespace wfc::debugger
