// Remote debugging (ADR-0017), without WFC itself: names, framing and the
// server with a stand-in for `wfc debug` (this program). Every socket is on
// the loopback address. With arguments it is a tool of the CTest cases:
//   session <wfc> <client arguments...>   a client and a server for it
//   running <wfc> <endless program> [--native]
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "../../src/remote/channel.hpp"
#include "../../src/remote/child.hpp"
#include "../../src/remote/client.hpp"
#include "../../src/remote/files.hpp"
#include "../../src/remote/protocol.hpp"
#include "../../src/remote/server.hpp"
#include "../../src/remote/socket.hpp"

namespace {

namespace fs = std::filesystem;
using namespace std::chrono_literals;
using namespace wfc::remote;

int g_failures = 0;

void check(const bool good, const std::string& what) {
    if (!good) {
        ++g_failures;
        std::cerr << "FAILED: " << what << '\n';
    }
}

// ---------------------------------------------------------- the stand-in

// `<self> debug --dap`: answers each request with its command and the source
// path it got. `sleep` stops it from reading and from ending.
// `<self> debug <file>`: prints the file, then each line it reads.
int stand_in(const std::vector<std::string>& arguments) {
    if (arguments.back() != "--dap") {
        std::ifstream stream(arguments.back(), std::ios::binary);
        std::cout << stream.rdbuf() << std::flush;
        std::string line;
        while (std::getline(std::cin, line) && line != "quit") {
            if (line == "sleep") {
                std::this_thread::sleep_for(1h);
            }
            std::cout << "read " << line << '\n' << std::flush;
        }
        std::cerr << "done\n";
        return 7;
    }
    StandardStream stream(true);
    Channel channel(stream, kMessageLimit);
    Json request;
    while (channel.read(request) == Channel::Status::message) {
        const auto command = request["command"].as_string();
        if (command == "sleep") {
            std::ofstream(request["arguments"]["mark"].as_string()) << "on";
            std::this_thread::sleep_for(1h);
        }
        if (command == "crash") {
            std::_Exit(3);
        }
        auto body = Json::object();
        body.set("program", request["arguments"]["program"].as_string());
        auto source = Json::object();
        source.set("path", request["arguments"]["source"]["path"].as_string());
        body.set("source", std::move(source));
        channel.respond(request, std::move(body));
        if (command == "disconnect") {
            return 0;
        }
    }
    return 0;
}

// ------------------------------------------------------------ server, client

class Server final {
public:
    Server(const std::string& self, const std::string& token) {
        ServerOptions options;
        options.port = "0";
        options.token = token;
        options.command = {self};
        thread_ = std::thread(
            [this, options] { serve(options, stop_, out_, std::cerr); });
        while (port_.empty()) {
            std::this_thread::sleep_for(10ms);
            port_ = out_.port();
        }
    }
    ~Server() {
        stop_ = true;
        thread_.join();
    }
    [[nodiscard]] const std::string& port() const { return port_; }

private:
    // The server's first line, read while it runs.
    class Output final : public std::ostream {
    public:
        Output() : std::ostream(&buffer_) {}
        std::string port() { return buffer_.port(); }

    private:
        class Buffer final : public std::stringbuf {
        public:
            std::string port() {
                const std::lock_guard lock(mutex_);
                return port_;
            }

        protected:
            int sync() override {
                const std::lock_guard lock(mutex_);
                const auto text = str();
                const auto at = text.find("127.0.0.1:");
                if (at != std::string::npos) {
                    port_ = std::to_string(std::atoi(text.c_str() + at + 10));
                }
                return 0;
            }

        private:
            std::mutex mutex_;
            std::string port_;
        };
        Buffer buffer_;
    };

    std::atomic<bool> stop_{false};
    Output out_;
    std::string port_;
    std::thread thread_;
};

struct Client final {
    explicit Client(const std::string& port) {
        std::string problem;
        socket = connect_to("127.0.0.1", port, problem);
        if (socket == nullptr) {
            std::cerr << problem << '\n';
            std::exit(1);
        }
        channel = std::make_unique<Channel>(*socket, kMessageLimit);
    }

    void send(const std::string& command, Json arguments = Json::object()) {
        auto message = Json::object();
        message.set("seq", ++sequence);
        message.set("type", "request");
        message.set("command", command);
        message.set("arguments", std::move(arguments));
        channel->send(message);
    }
    // The next response, or the next event of that name; null at the end.
    Json receive(const std::string& event = {}) {
        Json message;
        while (channel->read(message, Clock::now() + 60s) ==
               Channel::Status::message) {
            if (event.empty() ? message["type"].as_string() == "response"
                              : message["event"].as_string() == event) {
                return message;
            }
        }
        return {};
    }
    Json ask(const std::string& command, Json arguments = Json::object()) {
        send(command, std::move(arguments));
        return receive();
    }
    bool hello(const std::string& token = {}) {
        auto arguments = Json::object();
        arguments.set("protocol", kProtocol);
        arguments.set("token", token);
        return ask("wfc/hello", std::move(arguments))["success"].as_bool();
    }
    bool file(const std::string& name, const std::string& data) {
        auto arguments = Json::object();
        arguments.set("name", name);
        arguments.set("data", encode_base64(data));
        return ask("wfc/file", std::move(arguments))["success"].as_bool();
    }
    bool open(const std::string& program) {
        auto arguments = Json::object();
        arguments.set("programs", Json::array().push(program));
        return ask("wfc/open", std::move(arguments))["success"].as_bool();
    }

    std::unique_ptr<Socket> socket;
    std::unique_ptr<Channel> channel;
    int sequence{};
};

Json source_argument(const std::string& path) {
    auto source = Json::object();
    source.set("path", path);
    auto arguments = Json::object();
    arguments.set("source", std::move(source));
    return arguments;
}

// ----------------------------------------------------------------- the tests

void test_names() {
    for (const char* const good :
         {"a.bas", "sub/a b.frm", ".wfc", "\xC3\x84.bas", "com.bas", "x/y/z"}) {
        check(safe_name(good), std::string("safe: ") + good);
    }
    for (const char* const bad :
         {"",         "..",    "../a",     "a/../b",
          "a/..",     ".",     "./a",      "/a",
          "a//b",     "a/",    "C:/a",     "C:a",
          "\\a",      "..\\a", "a\\..\\b", "\\\\host\\share\\a",
          "a:stream", "nul",   "NUL.txt",  "sub/com1.bas",
          "aux .x",   "a.",    "a ",       ".. /a",
          ".../a",    "a\nb",  "a*",       "\xFF",
          "CONIN$"}) {
        check(!safe_name(bad), std::string("unsafe: ") + bad);
    }
    check(!safe_name(std::string_view("a\0b", 3)), "unsafe: NUL");
    check(!safe_name(std::string(201, 'a')), "unsafe: long");
}

void test_base64() {
    std::string data;
    for (int i = 0; i < 300; ++i) {
        check(decode_base64(encode_base64(data)) == data, "base64");
        data += static_cast<char>(i * 7);
    }
    check(encode_base64("ab") == "YWI=", "base64 text");
    for (const char* const bad : {"a", "ab!=", "=abc", "ab=c"}) {
        check(!decode_base64(bad).has_value(), "no base64");
    }
}

void test_endpoints() {
    std::string host;
    std::string port;
    std::string problem;
    const auto parses = [&](const char* const text) {
        return parse_endpoint(text, "127.0.0.1", host, port, problem);
    };
    check(parses("4711") && host == "127.0.0.1" && port == "4711", "port");
    check(parses("pc:80") && host == "pc" && port == "80", "host:port");
    check(parses("[::1]:80") && host == "::1" && port == "80", "[v6]:port");
    for (const char* const bad :
         {"", "x", ":80", "pc:", "pc:x", "::1:80", "pc:65536", "[::1]80"}) {
        check(!parses(bad), std::string("no endpoint: ") + bad);
    }
    check(same_token("abc", "abc") && !same_token("abc", "abd") &&
              !same_token("abc", "abcd") && !same_token("", "a"),
          "tokens");
}

class TextStream final : public Stream {
public:
    explicit TextStream(std::string text) : text_(std::move(text)) {}
    // One byte at a time, the worst a network can do.
    ReadStatus read(std::string& data, Clock::time_point) override {
        if (at_ == text_.size()) {
            return ReadStatus::closed;
        }
        data += text_[at_++];
        return ReadStatus::data;
    }
    bool write(std::string_view) override { return true; }

private:
    std::string text_;
    std::size_t at_{};
};

void test_framing() {
    using Status = Channel::Status;
    const auto status = [](const std::string& text) {
        TextStream stream(text);
        Channel channel(stream, 10);
        Json message;
        return channel.read(message);
    };
    check(status("Content-Length: 2\r\n\r\n{}") == Status::message, "message");
    check(status("Content-Type: x\r\ncontent-length:2\r\n\r\n{}") ==
              Status::message,
          "message with a type");
    check(status("Content-Length: 2\r\n\r\n{") == Status::closed, "cut off");
    check(status("Content-Length: 11\r\n\r\n") == Status::too_large, "large");
    for (const char* const bad :
         {"Content-Length: 2\r\n\r\n[]", "Content-Length: 2\r\n\r\n{,", "\r\n",
          "Content-Length: -2\r\n\r\n", "Content-Length:\r\n\r\n",
          "Content-Length: 99999999999\r\n\r\n",
          "Content-Length: 2\r\nContent-Length: 2\r\n\r\n{}",
          "POST / HTTP/1.1\r\nContent-Length: 2\r\n\r\n{}",
          "Host: x\r\nContent-Length: 2\r\n\r\n{}"}) {
        check(status(bad) == Status::malformed, std::string("header ") + bad);
    }
    check(status(std::string(2000, 'x')) == Status::malformed, "endless line");
}

void write_file(const fs::path& path, const std::string& text) {
    fs::create_directories(path.parent_path());
    std::ofstream(path, std::ios::binary) << text;
}

void test_projects(const fs::path& folder) {
    write_file(folder / "app/P.vbp",
               "Type=Exe\r\nModule=M; ..\\Common\\Shared.bas\r\n"
               "Form=Form1.frm\r\nClass=C; Gone.cls\r\n"
               "ResFile32=\"res\\P.res\"\r\nObject={0}#1.0#0; X.OCX\r\n");
    write_file(folder / "app/Form1.frm",
               "Picture = \"Form1.frx\":0000\r\nIcon = \"Form1.frx\":0010\r\n");
    write_file(folder / "app/Form1.frx", "x");
    write_file(folder / "app/res/P.res", "x");
    write_file(folder / "app/data/a/b.txt", "x");
    write_file(folder / "app/data/.git/c", "x");
    write_file(folder / "app/secret.txt", "x");
    write_file(folder / "Common/Shared.bas", "x");
    ProjectFiles project;
    std::string problem;
    check(project_files({folder / "app/P.vbp"}, {"data"}, project, problem),
          "project files: " + problem);
    std::string names;
    for (const auto& file : project.files) {
        names += file.name + "|";
    }
    check(names ==
              "app/P.vbp|Common/Shared.bas|app/Form1.frm|app/Form1.frx|"
              "app/res/P.res|app/data/a/b.txt|",
          "names: " + names);
    check(project.programs == std::vector<std::string>{"app/P.vbp"},
          "program name");
    check(project.missing.size() == 1U, "missing members");

    const SourceMap sources(project.root, project.files);
    const auto local = (folder / "Common/Shared.bas").make_preferred().string();
    check(sources.to_wire(local) == "Common/Shared.bas", "to the server");
    check(sources.to_local("common/SHARED.bas") == local,
          "from the server: " + sources.to_local("common/SHARED.bas"));
    check(sources.to_local("D:/x.bas") == "D:/x.bas" &&
              sources.to_local("/x.bas") == "/x.bas",
          "absolute paths stay");
    check(!project_files({folder / "none.vbp"}, {}, project, problem),
          "no project");

    // Spelled as Windows does not mind.
    write_file(folder / "case/P.vbp", "Module=M; SUB\\MAIN.BAS\r\n");
    write_file(folder / "case/Sub/Main.bas", "x");
    ProjectFiles other;
    check(project_files({folder / "case/P.vbp"}, {}, other, problem) &&
              other.missing.empty() && other.files.size() == 2U &&
              other.files[1].name == "SUB/MAIN.BAS",
          "spelling");
}

void test_token(const std::string& self) {
    const std::string token = "a token of some length";
    const Server server(self, token);
    check(!Client(server.port()).ask("initialize")["success"].as_bool(),
          "no token");
    check(!Client(server.port()).hello("a token of some lengtH"),
          "wrong token");
    Client client(server.port());
    check(client.hello(token), "right token");
    // One client at a time.
    Client second(server.port());
    second.send("wfc/hello");
    check(!second.receive("wfc/refused").is_null(), "a second client");
    check(client.ask("wfc/begin")["success"].as_bool(), "the first goes on");
}

// Who comes as the one before goes is no second client.
void test_reconnect(const std::string& self) {
    const Server server(self, {});
    for (int i = 0; i < 100; ++i) {
        if (!Client(server.port()).hello({})) {
            check(false, "connection " + std::to_string(i));
            return;
        }
    }
}

void test_exposure() {
    // Never bound: the refusal comes before the socket.
    ServerOptions options;
    options.host = "0.0.0.0";
    options.port = "0";
    const std::atomic<bool> stop{true};
    std::ostringstream out;
    std::ostringstream err;
    check(serve(options, stop, out, err) == 2 && out.str().empty() &&
              err.str().find("token") != std::string::npos,
          "every address without a token");
}

void test_web_page(const std::string& self) {
    const Server server(self, {});
    std::string problem;
    const auto socket = connect_to("127.0.0.1", server.port(), problem);
    const std::string body =
        "Content-Length: 40\r\n\r\n"
        "{\"seq\":1,\"command\":\"initialize\"}         ";
    check(socket->write("POST / HTTP/1.1\r\nHost: 127.0.0.1\r\n"
                        "Content-Length: " +
                        std::to_string(body.size()) + "\r\n\r\n" + body),
          "request sent");
    std::string answer;
    while (socket->read(answer, Clock::now() + 30s) == ReadStatus::data) {
    }
    check(answer.empty(), "an HTTP request gets no answer: " + answer);
}

fs::path private_folder(const Json& answer, const std::string& name) {
    fs::path path(answer["body"]["program"].as_string());
    for (const auto& part : fs::path(name)) {
        static_cast<void>(part);
        path = path.parent_path();
    }
    return path;
}

void test_files(const std::string& self, const fs::path& folder) {
    const Server server(self, {});
    fs::path there;
    {
        Client client(server.port());
        check(!client.file("a.bas", "x"), "a file before the folder");
        check(!client.open("a.bas"), "a relative program without files");
        check(client.ask("wfc/begin")["success"].as_bool(), "begin");
        check(!client.file("../a.bas", "x"), "a file outside");
        check(client.file("sub/P.bas", "text"), "a file");
        check(!client.open("../P.bas") && !client.open("other.bas") &&
                  !client.open((folder / "app/P.vbp").string()),
              "programs that were not sent");
        check(client.open("sub/P.bas"), "open");
        auto launch = Json::object();
        launch.set("program", "ignored");
        const auto launched = client.ask("launch", std::move(launch));
        there = private_folder(launched, "sub/P.bas");
        check(fs::exists(there / "sub/P.bas"), "the file is there");
        const auto answer = client.ask("x", source_argument("sub/P.bas"));
        check(answer["body"]["source"]["path"].as_string() == "sub/P.bas",
              "the path of a source");
        check(client.ask("disconnect")["success"].as_bool(), "disconnect");
        check(client.receive().is_null(), "the end");
    }
    // The next client is let in when the folder is gone.
    Client next(server.port());
    for (int i = 0; i < 100 && fs::exists(there); ++i) {
        std::this_thread::sleep_for(100ms);
    }
    check(!there.empty() && !fs::exists(there), "the folder is removed");
}

// Connects when the client before has been cleaned up after.
bool lets_in(const std::string& port, const std::chrono::seconds time) {
    const auto deadline = Clock::now() + time;
    while (Clock::now() < deadline) {
        Client client(port);
        auto arguments = Json::object();
        arguments.set("protocol", kProtocol);
        client.send("wfc/hello", std::move(arguments));
        Json message;
        if (client.channel->read(message, Clock::now() + 10s) ==
                Channel::Status::message &&
            message["success"].as_bool()) {
            return true;
        }
        std::this_thread::sleep_for(100ms);
    }
    return false;
}

void test_ends(const std::string& self, const fs::path& folder) {
    const Server server(self, {});
    const auto mark = folder / "asleep";
    const auto sleep = [&](Client& client) {
        fs::remove(mark);
        auto arguments = Json::object();
        arguments.set("mark", mark.string());
        client.send("sleep", std::move(arguments));
        for (int i = 0; i < 300 && !fs::exists(mark); ++i) {
            std::this_thread::sleep_for(100ms);
        }
        check(fs::exists(mark), "the program runs");
    };
    {
        Client client(server.port());
        sleep(client);
    }  // the connection drops
    check(lets_in(server.port(), 20s), "after a dropped connection");
    std::this_thread::sleep_for(1s);
    {
        Client client(server.port());
        sleep(client);
        client.send("disconnect");
        check(client.receive()["success"].as_bool(),
              "disconnect from a program that does not answer");
    }
    check(lets_in(server.port(), 20s), "after a disconnect");
    std::this_thread::sleep_for(1s);
    {
        Client client(server.port());
        client.send("crash");
        check(!client.receive("terminated").is_null(), "a crash is told");
    }
    check(lets_in(server.port(), 20s), "after a crash");
}

void test_terminal(const std::string& self) {
    const Server server(self, {});
    Client client(server.port());
    check(client.ask("wfc/begin")["success"].as_bool() &&
              client.file("P.bas", "the file\n") && client.open("P.bas"),
          "a program for the terminal");
    check(client.ask("wfc/run")["success"].as_bool(), "run");
    auto input = Json::object();
    input.set("text", "one\ntwo\nquit\n");
    client.send("wfc/input", std::move(input));
    std::string out;
    std::string err;
    Json message;
    long long code = -1;
    while (client.channel->read(message, Clock::now() + 60s) ==
           Channel::Status::message) {
        const auto& body = message["body"];
        if (message["event"].as_string() == "output") {
            (body["category"].as_string() == "stderr" ? err : out) +=
                body["output"].as_string();
        } else if (message["event"].as_string() == "exited") {
            code = body["exitCode"].as_integer();
        }
    }
    std::erase(out, '\r');
    std::erase(err, '\r');
    check(out == "the file\nread one\nread two\n" && err == "done\n",
          "terminal output: " + out + err);
    check(code == 7, "exit code");

    std::this_thread::sleep_for(1s);
    Client other(server.port());
    auto run = Json::object();
    run.set("arguments", Json::array().push("--build"));
    check(!other.ask("wfc/run", std::move(run))["success"].as_bool(),
          "an option the server does not take");
}

// ----------------------------------------------------------- with a real wfc

// Starts `wfc debug --listen 0 --once`; null when it does not listen.
std::unique_ptr<Child> start_server(const std::string& wfc, std::string& port) {
    std::string problem;
    auto server =
        start_child({wfc, "debug", "--listen", "0", "--once"}, problem);
    std::string text;
    while (server != nullptr && text.find('\n') == std::string::npos) {
        if (server->stream().read(text, Clock::time_point::max()) !=
            ReadStatus::data) {
            break;
        }
    }
    const auto at = text.find("127.0.0.1:");
    if (at == std::string::npos) {
        std::cerr << "the server does not listen: " << problem << text << '\n';
        return nullptr;
    }
    port = std::to_string(std::atoi(text.c_str() + at + 10));
    return server;
}

int session(const std::vector<std::string>& arguments) {
    std::string port;
    const auto server = start_server(arguments[0], port);
    if (server == nullptr) {
        return 1;
    }
    std::vector<std::string> rest{"--connect", "127.0.0.1:" + port};
    rest.insert(rest.end(), arguments.begin() + 1, arguments.end());
    const int code = client_command(rest);
    if (!server->wait(30s).has_value()) {
        std::cerr << "the server does not end\n";
        return 1;
    }
    return code;
}

// The terminal debugger shows what such a program prints while it runs.
void running_terminal(const std::vector<std::string>& arguments,
                      const bool native) {
    std::string port;
    const auto server = start_server(arguments[0], port);
    if (server == nullptr) {
        check(false, "a server for the terminal");
        return;
    }
    {
        Client client(port);
        std::ifstream stream(arguments[1], std::ios::binary);
        std::stringstream text;
        text << stream.rdbuf();
        auto run = Json::object();
        run.set("arguments",
                Json::array().push(native ? "--native" : "--interpret"));
        check(client.hello() && client.ask("wfc/begin")["success"].as_bool() &&
                  client.file("Loop.bas", text.str()) &&
                  client.open("Loop.bas") &&
                  client.ask("wfc/run", std::move(run))["success"].as_bool(),
              "the terminal debugger runs");
        auto input = Json::object();
        input.set("text", "run\n");
        client.send("wfc/input", std::move(input));
        std::string shown;
        while (shown.find("running") == std::string::npos) {
            const auto message = client.receive("output");
            if (message.is_null()) {
                break;
            }
            shown += message["body"]["output"].as_string();
        }
        check(shown.find("running") != std::string::npos,
              "the terminal shows output while it runs: " + shown);
    }
    check(server->wait(20s).has_value(), "the server of the terminal ends");
}

// A program that never ends by itself: a pause and a new breakpoint reach it
// while it runs, and it is gone soon after its client.
int running(const std::vector<std::string>& arguments) {
    const bool native = arguments.size() == 3U && arguments[2] == "--native";
    if (arguments.size() > 2U && !native) {
        std::cerr << "unknown argument: '" << arguments[2] << "'\n";
        return 2;
    }
    for (const bool polite : {true, false}) {
        std::string port;
        const auto server = start_server(arguments[0], port);
        if (server == nullptr) {
            return 1;
        }
        {
            Client client(port);
            std::ifstream stream(arguments[1], std::ios::binary);
            std::stringstream text;
            text << stream.rdbuf();
            check(client.hello() &&
                      client.ask("wfc/begin")["success"].as_bool() &&
                      client.file("Loop.bas", text.str()) &&
                      client.open("Loop.bas"),
                  "the program is there");
            check(client.ask("initialize")["success"].as_bool(), "initialize");
            auto launch = Json::object();
            launch.set("native", native);
            check(client.ask("launch", std::move(launch))["success"].as_bool(),
                  "launch");
            check(client.ask("configurationDone")["success"].as_bool(), "run");
            check(!client.receive("output").is_null(), "it runs");
            client.send("pause");
            check(client.receive("stopped")["body"]["reason"].as_string() ==
                      "pause",
                  "pause while it runs");
            client.send("continue");
            check(client.receive()["success"].as_bool(), "continue");
            auto breakpoint = Json::object();
            breakpoint.set("line", 7);
            auto where = source_argument("Loop.bas");
            where.set("breakpoints", Json::array().push(std::move(breakpoint)));
            client.send("setBreakpoints", std::move(where));
            check(client.receive("stopped")["body"]["reason"].as_string() ==
                      "breakpoint",
                  "a breakpoint set while it runs");
            const auto stack = client.ask("stackTrace");
            const auto& frames = stack["body"]["stackFrames"].items();
            check(!frames.empty() && frames[0]["line"].as_integer() == 7 &&
                      frames[0]["source"]["path"].as_string() == "Loop.bas",
                  "the stack: " + stack.dump());
            auto none = source_argument("Loop.bas");
            none.set("breakpoints", Json::array());
            client.send("setBreakpoints", std::move(none));
            check(client.receive()["success"].as_bool(), "no breakpoints");
            client.send("continue");
            check(client.receive()["success"].as_bool(), "continue again");
            if (polite) {
                check(client.ask("disconnect")["success"].as_bool(),
                      "disconnect while it runs");
            }
        }
        check(server->wait(20s).has_value(),
              polite ? "the server ends after disconnect"
                     : "the server ends after a dropped connection");
    }
    running_terminal(arguments, native);
    return g_failures == 0 ? 0 : 1;
}

}  // namespace

int main(const int argument_count, const char* const arguments[]) {
    const std::vector<std::string> given(arguments + 1,
                                         arguments + argument_count);
    if (!given.empty() && given[0] == "debug") {
        return stand_in(given);
    }
    if (given.size() > 2U && given[0] == "session") {
        return session({given.begin() + 1, given.end()});
    }
    if (given.size() > 2U && given[0] == "running") {
        return running({given.begin() + 1, given.end()});
    }
    const auto self = fs::absolute(arguments[0]).string();
    auto folder = fs::temp_directory_path() /
                  ("wfc-remote-tests-" +
                   std::to_string(Clock::now().time_since_epoch().count()));
    fs::create_directories(folder);
    folder = fs::canonical(folder);
    test_names();
    test_base64();
    test_endpoints();
    test_framing();
    test_projects(folder);
    test_token(self);
    test_reconnect(self);
    test_exposure();
    test_web_page(self);
    test_files(self, folder);
    test_ends(self, folder);
    test_terminal(self);
    fs::remove_all(folder);
    std::cout << (g_failures == 0 ? "passed\n" : "failed\n");
    return g_failures == 0 ? 0 : 1;
}
