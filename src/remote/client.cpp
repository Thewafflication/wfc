#include "client.hpp"

#include <algorithm>
#include <atomic>
#include <csignal>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <thread>

#include "channel.hpp"
#include "files.hpp"
#include "protocol.hpp"
#include "socket.hpp"

#if defined(_WIN32) && !defined(__WINE__)
#include <io.h>
#else
#include <unistd.h>
#endif

namespace wfc::remote {

namespace fs = std::filesystem;

namespace {

using namespace std::chrono_literals;

constexpr auto kEditorGone = 30s;

struct ClientOptions final {
    std::string host;
    std::string port;
    std::string token;
    bool dap{};
    std::vector<fs::path> programs;
    std::string remote_program;         // a path on the server's machine
    std::vector<std::string> more;      // files and folders to send too
    std::vector<std::string> run_with;  // options of the debugger there
};

bool interactive() {
#if defined(_WIN32) && !defined(__WINE__)
    return _isatty(_fileno(stdin)) != 0;
#else
    return ::isatty(STDIN_FILENO) != 0;
#endif
}

bool parse(const std::vector<std::string>& arguments, ClientOptions& options,
           std::string& problem) {
    std::string token_file;
    std::string endpoint;
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        const auto& argument = arguments[i];
        const bool value = i + 1U < arguments.size();
        if (argument == "--connect" && value) {
            endpoint = arguments[++i];
        } else if (argument == "--token-file" && value) {
            token_file = arguments[++i];
        } else if (argument == "--remote-program" && value) {
            options.remote_program = arguments[++i];
        } else if (argument == "--send" && value) {
            options.more.push_back(arguments[++i]);
        } else if (argument == "--dap") {
            options.dap = true;
        } else if (argument == "--native" || argument == "--interpret" ||
                   argument == "--gui" || argument == "--text-ui" ||
                   argument == "--fullscreen") {
            options.run_with.push_back(argument);
        } else if (argument.rfind("--", 0) == 0) {
            problem = "'" + argument + "' is no option here";
            return false;
        } else {
            options.programs.emplace_back(argument);
        }
    }
    if (endpoint.empty()) {
        problem = "--connect HOST:PORT names the server";
        return false;
    }
    if (options.programs.empty() && options.remote_program.empty()) {
        problem = "name the project to debug";
        return false;
    }
    if (options.dap && !options.run_with.empty()) {
        problem = "with --dap the launch request says how the program runs";
        return false;
    }
    return parse_endpoint(endpoint, "", options.host, options.port, problem) &&
           read_token(token_file, options.token, problem);
}

// The connection, and the requests that come before the debugging.
class Connection final {
public:
    explicit Connection(std::unique_ptr<Socket> socket)
        : socket_(std::move(socket)),
          channel_(*socket_, 256U * 1024U * 1024U) {}

    Socket& socket() { return *socket_; }
    Channel& channel() { return channel_; }

    // Sends a request and waits for its answer.
    bool request(const char* const command, Json arguments,
                 std::string& problem, Json* const answer = nullptr) {
        auto message = Json::object();
        message.set("seq", ++sequence_);
        message.set("type", "request");
        message.set("command", command);
        message.set("arguments", std::move(arguments));
        static_cast<void>(channel_.send(message));
        Json reply;
        while (true) {
            const auto status = channel_.read(reply, Clock::now() + 60s);
            if (status != Channel::Status::message) {
                problem = status == Channel::Status::closed
                              ? "the server closed the connection"
                          : status == Channel::Status::timeout
                              ? "the server does not answer"
                              : "the server does not speak the debug protocol";
                return false;
            }
            if (reply["event"].as_string() == "wfc/refused") {
                problem = reply["body"]["message"].as_string();
                return false;
            }
            if (reply["type"].as_string() == "response") {
                break;
            }
        }
        if (!reply["success"].as_bool()) {
            problem = reply["message"].as_string();
            return false;
        }
        if (answer != nullptr) {
            *answer = reply["body"];
        }
        return true;
    }

private:
    std::unique_ptr<Socket> socket_;
    Channel channel_;
    int sequence_{};
};

bool send_file(Connection& connection, const ProjectFile& file,
               std::string& problem) {
    std::ifstream stream(file.path, std::ios::binary);
    if (!stream) {
        problem = "cannot read '" + file.path.string() + "'";
        return false;
    }
    std::string piece(kFilePiece, '\0');
    for (bool append = false;; append = true) {
        stream.read(piece.data(), static_cast<std::streamsize>(piece.size()));
        const auto count = static_cast<std::size_t>(stream.gcount());
        if (append && count == 0U) {
            return true;
        }
        auto arguments = Json::object();
        arguments.set("name", file.name);
        arguments.set("append", append);
        arguments.set("data",
                      encode_base64(std::string_view(piece).substr(0, count)));
        if (!connection.request("wfc/file", std::move(arguments), problem)) {
            return false;
        }
        if (count < piece.size()) {
            return true;
        }
    }
}

// Connects, sends the project and opens it there. Null with `problem` set.
std::unique_ptr<Connection> open_project(const ClientOptions& options,
                                         SourceMap& sources,
                                         std::string& problem) {
    ProjectFiles project;
    if (!options.programs.empty() &&
        !project_files(options.programs, options.more, project, problem)) {
        return nullptr;
    }
    auto socket = connect_to(options.host, options.port, problem);
    if (socket == nullptr) {
        return nullptr;
    }
    auto connection = std::make_unique<Connection>(std::move(socket));
    auto hello = Json::object();
    hello.set("protocol", kProtocol);
    if (!options.token.empty()) {
        hello.set("token", options.token);
    }
    Json server;
    if (!connection->request("wfc/hello", std::move(hello), problem, &server)) {
        return nullptr;
    }
    std::cerr << "wfc: connected to wfc " << server["version"].as_string()
              << " (" << server["system"].as_string() << " "
              << server["architecture"].as_string() << ")\n";

    auto programs = Json::array();
    if (options.remote_program.empty()) {
        for (const auto& name : project.missing) {
            std::cerr << "wfc: not sent, there is no such file: " << name
                      << '\n';
        }
        if (!connection->request("wfc/begin", Json::object(), problem)) {
            return nullptr;
        }
        for (const auto& file : project.files) {
            if (!send_file(*connection, file, problem)) {
                return nullptr;
            }
        }
        for (const auto& name : project.programs) {
            programs.push(name);
        }
        sources = SourceMap(project.root, project.files);
    } else {
        programs.push(options.remote_program);
        if (!project.programs.empty()) {
            // The names of the server are relative to the project's folder.
            const auto folder =
                (project.root / wire_path(project.programs.front()))
                    .parent_path();
            for (auto& file : project.files) {
                file.name = wire_text((project.root / wire_path(file.name))
                                          .lexically_relative(folder));
            }
            sources = SourceMap(folder, project.files);
        }
    }
    auto open = Json::object();
    open.set("programs", std::move(programs));
    if (!connection->request("wfc/open", std::move(open), problem)) {
        return nullptr;
    }
    return connection;
}

// Text of a program on Windows or Linux with the line ends of neither.
class LineEnds final {
public:
    std::string operator()(const std::string& text) {
        std::string result;
        for (const char ch : text) {
            if (held_ && ch != '\n') {
                result += '\r';
            }
            held_ = ch == '\r';
            if (!held_) {
                result += ch;
            }
        }
        return result;
    }

private:
    bool held_{};  // a carriage return whose line feed may come next
};

int run_terminal(const ClientOptions& options) {
    std::string problem;
    SourceMap sources;
    // The thread that reads the terminal may outlive this function.
    const std::shared_ptr<Connection> connection =
        open_project(options, sources, problem);
    auto run = Json::object();
    auto arguments = Json::array();
    for (const auto& option : options.run_with) {
        arguments.push(option);
    }
    if (interactive()) {
        arguments.push("--prompt");
    }
    run.set("arguments", std::move(arguments));
    if (connection == nullptr ||
        !connection->request("wfc/run", std::move(run), problem)) {
        std::cerr << "wfc: " << problem << '\n';
        return 2;
    }
    std::thread([connection] {
        const auto send = [&](const char* const command, std::string text) {
            auto body = Json::object();
            body.set("text", std::move(text));
            auto message = Json::object();
            message.set("type", "request");
            message.set("command", command);
            message.set("arguments", std::move(body));
            return connection->channel().send(message);
        };
        StandardStream terminal(false);
        std::string text;
        while (terminal.read(text, Clock::time_point::max()) ==
               ReadStatus::data) {
            if (!send("wfc/input", std::move(text))) {
                return;
            }
            text.clear();
        }
        static_cast<void>(send("wfc/eof", {}));
    }).detach();

    LineEnds out;
    LineEnds err;
    Json message;
    while (connection->channel().read(message) == Channel::Status::message) {
        const auto& event = message["event"].as_string();
        const auto& body = message["body"];
        if (event == "output") {
            const bool error = body["category"].as_string() == "stderr";
            const auto text = (error ? err : out)(body["output"].as_string());
            std::fwrite(text.data(), 1, text.size(), error ? stderr : stdout);
            std::fflush(error ? stderr : stdout);
        } else if (event == "exited") {
            return static_cast<int>(body["exitCode"].as_integer());
        }
    }
    std::cerr << "wfc: the connection to the server is lost\n";
    return 2;
}

int run_adapter(const ClientOptions& options) {
    struct Adapter final {
        StandardStream stream{true};
        Channel editor{stream, 64U * 1024U * 1024U};
        SourceMap sources;
        std::unique_ptr<Connection> connection;
    };
    const auto adapter = std::make_shared<Adapter>();
    std::string problem;
    adapter->connection = open_project(options, adapter->sources, problem);
    if (adapter->connection == nullptr) {
        // The editor shows the reason as the answer to its first request.
        Json request;
        if (adapter->editor.read(request) == Channel::Status::message) {
            adapter->editor.fail(request, problem);
        }
        std::cerr << "wfc: " << problem << '\n';
        return 2;
    }
    std::thread([adapter] {
        Json request;
        auto status = Channel::Status::message;
        while ((status = adapter->editor.read(request)) ==
               Channel::Status::message) {
            map_sources(request, [&](const std::string& path) {
                return adapter->sources.to_wire(path);
            });
            if (!adapter->connection->channel().send(request)) {
                return;
            }
        }
        if (status != Channel::Status::closed) {
            std::cerr << "wfc: the input is not of the debug protocol\n";
        }
        // The editor has gone, or its requests came from a file: a program
        // that waits for the debugger ends now, one that runs gets a while.
        auto eof = Json::object();
        eof.set("type", "request");
        eof.set("command", "wfc/eof");
        static_cast<void>(adapter->connection->channel().send(eof));
        std::this_thread::sleep_for(kEditorGone);
        adapter->connection->socket().shut();
    }).detach();

    bool terminated = false;
    Json message;
    while (adapter->connection->channel().read(message) ==
           Channel::Status::message) {
        terminated = terminated || message["event"].as_string() == "terminated";
        map_sources(message, [&](const std::string& name) {
            return adapter->sources.to_local(name);
        });
        if (!adapter->editor.send(message)) {
            return 0;
        }
    }
    if (!terminated) {
        auto body = Json::object();
        body.set("category", "stderr");
        body.set("output", "The connection to the server is lost.\n");
        adapter->editor.event("output", std::move(body));
        adapter->editor.event("terminated");
        return 2;
    }
    return 0;
}

}  // namespace

const char* client_help() {
    return "--connect HOST:PORT [options] <project.vbp | file.bas ...>\n\n"
           "Debugs a program on another machine, where 'wfc debug --listen' "
           "runs. The\nproject's files go into a private folder there, which "
           "is removed at the end;\nbreakpoints and places are those of the "
           "files here.\n\n"
           "  --token-file <file>      the server's token (or "
           "WFC_DEBUG_TOKEN)\n"
           "  --send <file|folder>     send this too (data the program "
           "reads); may repeat\n"
           "  --remote-program <path>  run this file of the server instead of "
           "sending the\n                           project\n"
           "  --native                 debug the program compiled to machine "
           "code\n"
           "  --gui                    show its forms in windows, on the "
           "server's screen\n"
           "  --dap                    serve the Debug Adapter Protocol on "
           "stdin and stdout\n";
}

int client_command(const std::vector<std::string>& arguments) {
#ifdef SIGPIPE
    std::signal(SIGPIPE, SIG_IGN);
#endif
    ClientOptions options;
    std::string problem;
    if (!parse(arguments, options, problem)) {
        std::cerr << "wfc: " << problem << '\n';
        return 2;
    }
    return options.dap ? run_adapter(options) : run_terminal(options);
}

}  // namespace wfc::remote
