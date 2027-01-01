#include "server.hpp"

#include <algorithm>
#include <condition_variable>
#include <csignal>
#include <cstdlib>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <random>
#include <thread>

#include "channel.hpp"
#include "child.hpp"
#include "files.hpp"
#include "protocol.hpp"
#include "socket.hpp"
#include "wfc/version.hpp"

namespace wfc::remote {

namespace fs = std::filesystem;

namespace {

using namespace std::chrono_literals;

constexpr auto kHelloTime = 10s;
constexpr auto kLeaving = 3s;     // for the client before to be gone
constexpr auto kLook = 200ms;     // how often a wait looks at other things
constexpr auto kEndTime = 5s;     // for a program that is asked to end
constexpr auto kClosedTime = 2s;  // for one whose client has gone

constexpr const char* system_name() {
#ifdef _WIN32
#ifdef __WINE__
    return "linux";
#else
    return "windows";
#endif
#elif defined(__APPLE__)
    return "macos";
#else
    return "linux";
#endif
}

constexpr const char* architecture_name() {
#if defined(_M_X64) || defined(__x86_64__)
    return "x64";
#elif defined(_M_ARM64) || defined(__aarch64__)
    return "arm64";
#elif defined(_M_IX86) || defined(__i386__)
    return "x86";
#else
    return "unknown";
#endif
}

// The folder for the files of one session, which goes with it.
class PrivateFolder final {
public:
    PrivateFolder() = default;
    PrivateFolder(const PrivateFolder&) = delete;
    PrivateFolder& operator=(const PrivateFolder&) = delete;
    ~PrivateFolder() {
        // A program that has just ended may still hold a file for a moment.
        std::error_code error;
        for (int i = 0; i < 20 && !path_.empty(); ++i) {
            error.clear();
            fs::remove_all(path_, error);
            if (!error) {
                break;
            }
            std::this_thread::sleep_for(100ms);
        }
    }

    [[nodiscard]] bool make() {
        std::error_code error;
        const auto parent =
            fs::canonical(fs::temp_directory_path(error), error);
        if (error) {
            return false;
        }
#if defined(_WIN32) && !defined(__WINE__)
        // The user's temporary folder is closed to others already.
        std::random_device random;
        for (int i = 0; i < 10; ++i) {
            std::string name = "wfc-remote-";
            for (int k = 0; k < 16; ++k) {
                name += "0123456789abcdef"[random() % 16U];
            }
            if (fs::create_directory(parent / name, error)) {
                path_ = parent / name;
                return true;
            }
        }
        return false;
#else
        std::string name = (parent / "wfc-remote-XXXXXX").string();
        if (::mkdtemp(name.data()) == nullptr) {  // for this user only
            return false;
        }
        path_ = name;
        return true;
#endif
    }
    [[nodiscard]] const fs::path& path() const { return path_; }

private:
    fs::path path_;
};

// What the threads of a running program share. A thread whose read never
// ends (a program the debugged one started holds the pipe) is left behind
// with it.
struct Running final {
    Running(std::shared_ptr<Socket> client, std::unique_ptr<Child> process)
        : socket(std::move(client)),
          child(std::move(process)),
          channel(*socket, kMessageLimit) {}

    std::shared_ptr<Socket> socket;
    std::unique_ptr<Child> child;
    Channel channel;

    std::mutex mutex;
    std::condition_variable changed;
    std::deque<std::string> input;  // for the program's debugger
    bool input_ended{};
    int readers{};                   // threads that read its output
    bool terminated{};               // the client knows the program ended
    std::optional<Json> disconnect;  // a request without an answer yet

    void write(std::string text) {
        const std::lock_guard lock(mutex);
        input.push_back(std::move(text));
        changed.notify_all();
    }
    void end_input() {
        const std::lock_guard lock(mutex);
        input_ended = true;
        changed.notify_all();
    }
    void reader_ended() {
        const std::lock_guard lock(mutex);
        --readers;
        changed.notify_all();
    }
    bool output_ended() {
        const std::lock_guard lock(mutex);
        return readers == 0;
    }
};

void output_event(Channel& channel, const char* const category,
                  std::string text) {
    auto body = Json::object();
    body.set("category", category);
    body.set("output", std::move(text));
    static_cast<void>(channel.event("output", std::move(body)));
}

// Hands the queued input to the process, which may not read it for long.
void write_input(const std::shared_ptr<Running>& run) {
    while (true) {
        std::string next;
        {
            std::unique_lock lock(run->mutex);
            run->changed.wait(
                lock, [&] { return !run->input.empty() || run->input_ended; });
            if (run->input.empty()) {
                break;
            }
            next = std::move(run->input.front());
            run->input.pop_front();
        }
        if (!run->child->stream().write(next)) {
            break;
        }
    }
    run->child->close_input();
}

void read_text(const std::shared_ptr<Running>& run, Stream& from,
               const char* const category) {
    std::string text;
    while (from.read(text, Clock::time_point::max()) == ReadStatus::data) {
        output_event(run->channel, category, std::move(text));
        text.clear();
    }
    run->reader_ended();
}

// Source paths between the debugger's process, which has them in its code
// page, and the client.
struct Paths final {
    fs::path root;  // empty: they stay as they are

    [[nodiscard]] std::string to_client(const std::string& path) const {
        try {
            const auto relative = fs::path(path).lexically_relative(root);
            return relative.empty() ? path : wire_text(relative);
        } catch (const std::system_error&) {
            return path;
        }
    }
    [[nodiscard]] std::string to_program(const std::string& name) const {
        try {
            const auto path = wire_path(name);
            return path.is_absolute() ? name
                                      : (root / path)
                                            .lexically_normal()
                                            .make_preferred()
                                            .string();
        } catch (const std::system_error&) {
            return name;
        }
    }
};

// Passes the program's messages on, with the paths the client knows.
void read_messages(const std::shared_ptr<Running>& run, const Paths& paths) {
    Channel messages(run->child->stream(), 256U * 1024U * 1024U);
    Json message;
    while (messages.read(message) == Channel::Status::message) {
        if (!paths.root.empty()) {
            map_sources(message, [&](const std::string& path) {
                return paths.to_client(path);
            });
        }
        {
            const std::lock_guard lock(run->mutex);
            if (message["event"].as_string() == "terminated") {
                run->terminated = true;
            }
            if (run->disconnect.has_value() &&
                message["type"].as_string() == "response" &&
                message["request_seq"].as_integer() ==
                    (*run->disconnect)["seq"].as_integer()) {
                run->disconnect.reset();
            }
        }
        static_cast<void>(run->channel.send(message));
    }
    run->reader_ended();
}

class Session final {
public:
    Session(std::shared_ptr<Socket> socket, const ServerOptions& options)
        : socket_(std::move(socket)),
          options_(options),
          channel_(*socket_, kHelloLimit) {}

    // Whether the client was let in.
    bool run() {
        Json request;
        if (!hello(request)) {
            socket_->finish();
            return false;
        }
        channel_.set_limit(kMessageLimit);
        while (true) {
            if (!request.is_null() && !prepare(request)) {
                break;
            }
            if (const auto status = channel_.read(request);
                status != Channel::Status::message) {
                refuse(status);
                break;
            }
        }
        socket_->finish();
        return true;
    }

private:
    void refuse(const Channel::Status status) {
        if (status == Channel::Status::too_large ||
            status == Channel::Status::malformed) {
            output_event(channel_, "stderr",
                         status == Channel::Status::too_large
                             ? "The message is too large.\n"
                             : "The message is not of the debug protocol.\n");
        }
    }

    // The first message: `request` is it when there is no wfc/hello (a
    // client of the plain protocol), which a server with a token refuses.
    bool hello(Json& request) {
        const auto status = channel_.read(request, Clock::now() + kHelloTime);
        if (status != Channel::Status::message) {
            return false;
        }
        const bool greeting = request["command"].as_string() == "wfc/hello";
        const auto& arguments = request["arguments"];
        if (!options_.token.empty() &&
            !(greeting &&
              same_token(arguments["token"].as_string(), options_.token))) {
            std::this_thread::sleep_for(1s);  // slows guessing down
            channel_.fail(request, arguments["token"].as_string().empty()
                                       ? "the server asks for a token"
                                       : "the token is wrong");
            return false;
        }
        if (!greeting) {
            return true;
        }
        if (arguments["protocol"].as_integer() != kProtocol) {
            channel_.fail(request, "the server is wfc " +
                                       std::string(wfc::version) +
                                       ", which speaks another version of the "
                                       "remote protocol");
            return false;
        }
        auto body = Json::object();
        body.set("protocol", kProtocol);
        body.set("version", std::string(wfc::version));
        body.set("system", system_name());
        body.set("architecture", architecture_name());
        channel_.respond(request, std::move(body));
        request = {};
        return true;
    }

    // Handles a request; false when the session is over.
    bool prepare(const Json& request) {
        const auto& command = request["command"].as_string();
        std::string problem;
        bool done = false;
        if (command == "wfc/begin") {
            done = !folder_.path().empty() || folder_.make();
            problem = "cannot make a folder for the files";
        } else if (command == "wfc/file") {
            done = write_file(request["arguments"], problem);
        } else if (command == "wfc/open") {
            done = open(request["arguments"], problem);
        } else if (command == "wfc/run") {
            run_terminal(request);
            return false;
        } else {
            run_protocol(request);
            return false;
        }
        return done ? channel_.respond(request)
                    : channel_.fail(request, problem);
    }

    bool write_file(const Json& arguments, std::string& problem) {
        const auto& name = arguments["name"].as_string();
        if (folder_.path().empty()) {
            problem = "wfc/begin comes first";
            return false;
        }
        if (!safe_name(name)) {
            problem = "the server does not write a file named '" + name + "'";
            return false;
        }
        const auto data = decode_base64(arguments["data"].as_string());
        const bool append = arguments["append"].as_bool();
        files_ += append ? 0U : 1U;
        if (!data.has_value() || files_ > kFileCountLimit ||
            data->size() > kFilesLimit - bytes_) {
            problem = data.has_value() ? "the files are too large"
                                       : "the data is not base64";
            return false;
        }
        bytes_ += data->size();
        const auto path = folder_.path() / wire_path(name);
        std::error_code error;
        fs::create_directories(path.parent_path(), error);
        std::ofstream stream(
            path,
            std::ios::binary | (append ? std::ios::app : std::ios::trunc));
        stream.write(data->data(), static_cast<std::streamsize>(data->size()));
        stream.close();
        if (!stream) {
            problem = "cannot write '" + name + "'";
            return false;
        }
        return true;
    }

    bool open(const Json& arguments, std::string& problem) {
        programs_.clear();
        for (const auto& item : arguments["programs"].items()) {
            const auto& name = item.as_string();
            auto path = wire_path(name);
            if (!folder_.path().empty()) {
                if (!safe_name(name)) {
                    problem = "no file '" + name + "' was sent";
                    return false;
                }
                path = folder_.path() / path;
            } else if (!path.is_absolute()) {
                problem = "'" + name + "' is no full path on the server";
                return false;
            }
            std::error_code error;
            if (!fs::is_regular_file(path, error)) {
                problem = "the server has no file '" + name + "'";
                return false;
            }
            path = path.lexically_normal().make_preferred();
            if (programs_.empty()) {
                paths_.root = folder_.path().empty() ? path.parent_path()
                                                     : folder_.path();
            }
            programs_.push_back(path.string());
        }
        if (programs_.empty()) {
            problem = "wfc/open names no program";
            return false;
        }
        return true;
    }

    // Starts `wfc debug` with these arguments; null after an answer.
    std::shared_ptr<Running> start(const Json& request,
                                   const std::vector<std::string>& arguments) {
        auto command = options_.command;
        command.emplace_back("debug");
        command.insert(command.end(), arguments.begin(), arguments.end());
        std::string problem;
        auto child = start_child(command, problem);
        if (child == nullptr) {
            channel_.fail(request, problem);
            return nullptr;
        }
        auto run = std::make_shared<Running>(socket_, std::move(child));
        std::thread([run] { write_input(run); }).detach();
        return run;
    }

    // Waits until the program's output has ended, for `time` at most.
    static bool wait_output(Running& run,
                            const std::chrono::milliseconds time) {
        std::unique_lock lock(run.mutex);
        return run.changed.wait_for(lock, time,
                                    [&] { return run.readers == 0; });
    }

    // Whether the program has ended and all it wrote has been read (but for
    // what a program that it started and that still runs may write).
    static bool over(Running& run) {
        if (!run.output_ended() && !run.child->wait(0ms).has_value()) {
            return false;
        }
        static_cast<void>(wait_output(run, 1s));
        return true;
    }

    // The client has gone, or the program does not end by itself: whatever
    // the program does, it is over after this.
    static void end(Running& run, const std::chrono::milliseconds time) {
        run.end_input();
        if (!run.child->wait(time).has_value()) {
            run.child->kill();
        }
        static_cast<void>(wait_output(run, 2s));
    }

    void run_terminal(const Json& request) {
        // The programs come first: `wfc debug --gui <program>` is not taken.
        auto arguments = programs_;
        for (const auto& item : request["arguments"]["arguments"].items()) {
            const auto& option = item.as_string();
            if (option == "--native" || option == "--interpret" ||
                option == "--gui" || option == "--text-ui" ||
                option == "--fullscreen" || option == "--prompt") {
                arguments.push_back(option);
            } else {
                channel_.fail(request, "the server does not take the option '" +
                                           option + "'");
                return;
            }
        }
        if (programs_.empty()) {
            channel_.fail(request, "wfc/open comes first");
            return;
        }
        const auto run = start(request, arguments);
        if (run == nullptr) {
            return;
        }
        channel_.respond(request);
        run->readers = 2;
        std::thread([run] {
            read_text(run, run->child->stream(), "stdout");
        }).detach();
        std::thread([run] {
            read_text(run, run->child->errors(), "stderr");
        }).detach();
        while (!over(*run)) {
            Json message;
            const auto status = channel_.read(message, Clock::now() + kLook);
            if (status == Channel::Status::timeout) {
                continue;
            }
            if (status != Channel::Status::message) {
                refuse(status);
                end(*run, kClosedTime);
                return;
            }
            const auto& command = message["command"].as_string();
            if (command == "wfc/input") {
                run->write(message["arguments"]["text"].as_string());
            } else if (command == "wfc/eof") {
                run->end_input();
            }
        }
        const auto code = run->child->wait(kEndTime);
        auto body = Json::object();
        body.set("exitCode", code.value_or(-1));
        channel_.event("exited", std::move(body));
        channel_.event("terminated");
        end(*run, 0ms);
    }

    void run_protocol(Json request) {
        const auto run = start(request, {"--dap"});
        if (run == nullptr) {
            return;
        }
        run->readers = 2;
        std::thread([run, paths = paths_] {
            read_messages(run, paths);
        }).detach();
        std::thread([run] {
            read_text(run, run->child->errors(), "stderr");
        }).detach();
        auto deadline = Clock::time_point::max();
        bool by_itself = false;
        while (true) {
            if (!request.is_null()) {
                const auto command = request["command"].as_string();
                if (command == "disconnect" || command == "terminate") {
                    deadline = Clock::now() + kEndTime;
                    if (command == "disconnect") {
                        const std::lock_guard lock(run->mutex);
                        run->disconnect = request;
                    }
                }
                if (command == "wfc/eof") {
                    run->end_input();
                } else {
                    forward(*run, std::move(request));
                }
                request = {};
            }
            if (over(*run)) {
                by_itself = true;
                break;
            }
            const auto status = channel_.read(request, Clock::now() + kLook);
            if (status == Channel::Status::timeout) {
                if (Clock::now() < deadline) {
                    continue;
                }
                const std::lock_guard lock(run->mutex);
                if (run->terminated && !run->disconnect.has_value()) {
                    // It ended as asked and waits for the client.
                    deadline = Clock::time_point::max();
                    continue;
                }
                break;  // it waits in a dialog, computes a long line, ...
            }
            if (status != Channel::Status::message) {
                refuse(status);
                end(*run, kClosedTime);
                return;
            }
        }
        if (!by_itself) {
            run->child->kill();
        }
        end(*run, kEndTime);
        finish_protocol(*run, by_itself);
    }

    void forward(Running& run, Json request) const {
        if (!programs_.empty() && request["command"].as_string() == "launch") {
            auto arguments = request["arguments"];
            arguments.set("program", programs_.front());
            request.set("arguments", std::move(arguments));
        }
        if (!paths_.root.empty()) {
            map_sources(request, [this](const std::string& name) {
                return paths_.to_program(name);
            });
        }
        const auto body = request.dump();
        run.write("Content-Length: " + std::to_string(body.size()) +
                  "\r\n\r\n" + body);
    }

    // Tells the client what the program did not get to say.
    void finish_protocol(Running& run, const bool by_itself) {
        std::optional<Json> disconnect;
        bool terminated = false;
        {
            const std::lock_guard lock(run.mutex);
            disconnect = run.disconnect;
            terminated = run.terminated;
        }
        if (!terminated) {
            const auto code = run.child->wait(0ms).value_or(-1);
            if (by_itself) {
                output_event(channel_, "stderr",
                             "The program ended unexpectedly (exit code " +
                                 std::to_string(code) + ").\n");
            }
            auto body = Json::object();
            body.set("exitCode", code);
            channel_.event("exited", std::move(body));
            channel_.event("terminated");
        }
        if (disconnect.has_value()) {
            channel_.respond(*disconnect);
        }
    }

    std::shared_ptr<Socket> socket_;
    const ServerOptions& options_;
    Channel channel_;
    PrivateFolder folder_;
    std::size_t files_{};
    std::size_t bytes_{};
    Paths paths_;
    std::vector<std::string> programs_;
};

std::atomic<bool> g_stop{false};

}  // namespace

int serve(const ServerOptions& options, const std::atomic<bool>& stop,
          std::ostream& out, std::ostream& err) {
    std::string problem;
    Listener listener;
    if (!listener.resolve(options.host, options.port, problem)) {
        err << "wfc: " << problem << '\n';
        return 2;
    }
    if (!listener.loopback() && options.token.empty()) {
        err << "wfc: other machines can reach " << options.host
            << ", and whoever connects can run programs here: give a token "
               "with --token-file or WFC_DEBUG_TOKEN\n";
        return 2;
    }
    if (!listener.listen(problem)) {
        err << "wfc: cannot listen on " << options.host << ":" << options.port
            << ": " << problem << '\n';
        return 2;
    }
    out << "wfc: remote debugging on " << listener.address()
        << (listener.loopback() ? " (from this machine only)"
                                : " (from other machines too; the connection "
                                  "is not encrypted)")
        << std::endl;

    std::shared_ptr<Socket> active;
    std::thread worker;
    std::atomic<bool> ended{false};
    std::atomic<bool> served{false};
    while (!stop) {
        std::shared_ptr<Socket> client = listener.accept(kLook);
        if (client != nullptr && active != nullptr) {
            // Its session may be ending: whoever comes next, often the same
            // person again, is not refused for that.
            const auto limit = Clock::now() + kLeaving;
            while (!ended && !stop && Clock::now() < limit) {
                std::this_thread::sleep_for(5ms);
            }
        }
        if (ended.exchange(false)) {
            worker.join();
            active.reset();
            if (options.once && served) {
                break;
            }
        }
        if (client == nullptr) {
            continue;
        }
        if (active != nullptr) {
            Channel channel(*client, kHelloLimit);
            auto body = Json::object();
            body.set("message", "the server is busy with another client");
            channel.event("wfc/refused", std::move(body));
            client->finish();
            continue;
        }
        active = client;
        worker = std::thread([&, client] {
            const bool welcome = Session(client, options).run();
            served = served || welcome;
            ended = true;
        });
    }
    if (worker.joinable()) {
        active->shut();
        worker.join();
    }
    return 0;
}

int server_command(const std::vector<std::string>& arguments,
                   const std::vector<std::string>& command) {
    ServerOptions options;
    options.command = command;
    std::string token_file;
    std::string endpoint;
    std::string problem;
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        const auto& argument = arguments[i];
        const bool value = i + 1U < arguments.size();
        if (argument == "--listen" && value) {
            endpoint = arguments[++i];
        } else if (argument == "--token-file" && value) {
            token_file = arguments[++i];
        } else if (argument == "--once") {
            options.once = true;
        } else {
            std::cerr << "wfc: '" << argument
                      << "' does not go with 'wfc debug --listen'; see 'wfc "
                         "help debug'\n";
            return 2;
        }
    }
    if (!parse_endpoint(endpoint, options.host, options.host, options.port,
                        problem) ||
        !read_token(token_file, options.token, problem)) {
        std::cerr << "wfc: " << problem << '\n';
        return 2;
    }
    std::signal(SIGINT, [](int) { g_stop = true; });
    std::signal(SIGTERM, [](int) { g_stop = true; });
    return serve(options, g_stop, std::cout, std::cerr);
}

}  // namespace wfc::remote
