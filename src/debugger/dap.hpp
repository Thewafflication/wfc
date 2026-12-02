// `wfc debug --dap`: the Debug Adapter Protocol front end of the debugger
// (ADR-0013), so VS Code and other DAP clients can debug a program.
#pragma once

#include <chrono>
#include <condition_variable>
#include <deque>
#include <iosfwd>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "json.hpp"
#include "session.hpp"
#include "wfc/evaluator.hpp"

namespace wfc::debugger {

// DAP messages over a pair of streams (`Content-Length` framing). A thread
// reads the requests into a queue; anything may send.
class DapConnection final {
public:
    DapConnection(std::istream& in, std::ostream& out);
    ~DapConnection();
    DapConnection(const DapConnection&) = delete;
    DapConnection& operator=(const DapConnection&) = delete;

    void start();
    // The next request; with `wait`, blocks for it. nullopt when there is
    // none (or the input ended).
    std::optional<Json> next(bool wait);
    // The next request, waiting at most `timeout`; nullopt when none came
    // (`closed()` says whether the input ended).
    std::optional<Json> next_for(std::chrono::milliseconds timeout);
    [[nodiscard]] bool closed();
    // The command of the next request without taking it; empty when none.
    [[nodiscard]] std::string peek();
    // Waits for the first request with this command, leaving the others in
    // their order. nullopt when the input ends first.
    std::optional<Json> take(const std::string& command);

    void respond(const Json& request, Json body = Json::object());
    void fail(const Json& request, const std::string& message);
    void event(const std::string& name, Json body = Json::object());

private:
    void read_loop();
    void send(Json message);

    std::istream& in_;
    std::ostream& out_;
    std::thread reader_;
    std::mutex mutex_;
    std::condition_variable arrived_;
    std::deque<Json> queue_;
    bool closed_{false};
    std::mutex send_mutex_;
    long long seq_{1};
};

class DapServer final : public Session {
public:
    // `launch` is the launch request (answered by configure).
    DapServer(const LoadedProject& project, DapConnection& connection,
              Json launch);

    // Answers the requests up to `configurationDone`; false when the client
    // went away instead.
    [[nodiscard]] bool configure();
    // Reports the end of the run and serves the client until it disconnects.
    int finish(const Evaluation& result);

protected:
    Resume stopped(detail::Interpreter& interpreter, const Stop& stop) override;
    void program_output(std::string_view text, bool debug) override;
    bool running(detail::Interpreter& interpreter) override;

private:
    // A variables reference: a frame's locals or the module's variables, or
    // the members of a value (an expression and the steps into it).
    struct Reference final {
        enum class Kind { locals, globals, members } kind{};
        detail::DebugFrame frame;
        std::string root;
        std::vector<std::string> steps;
        std::string expression;  // what `setVariable` assigns to
    };

    // Requests answered the same way stopped, running or configuring; false
    // when `request` is not one of them.
    bool breakpoint_request(const Json& request);
    void stack_trace(const Json& request,
                     const std::vector<const Frame*>& frames);
    void scopes(const Json& request, const std::vector<const Frame*>& frames);
    void variables(detail::Interpreter& interpreter, const Json& request);
    void evaluate(detail::Interpreter& interpreter, const Json& request,
                  const std::vector<const Frame*>& frames);
    void set_variable(detail::Interpreter& interpreter, const Json& request);
    [[nodiscard]] Json source_of(const std::string& file) const;
    int reference(Reference reference);

    DapConnection& connection_;
    Json launch_;
    std::vector<Reference> references_;
    bool quit_{};
    bool entry_{};  // the next stop is the launch's stopOnEntry
};

// The start of a session: answers `initialize` and returns the `launch`
// request (nullopt when the client goes away first).
std::optional<Json> dap_handshake(DapConnection& connection);

}  // namespace wfc::debugger
