// A text program on a terminal of its own (a pseudo-terminal): what it shows,
// the keys it takes, and that the terminal is given back, also when a signal
// ends the program (ADR-0016).
// Usage: pty_tests <wfc or a built program> [its arguments...]
// The program is the corpus case 320-text-form. The Q of its button Quit is an
// access key, painted apart from the rest.
#include <poll.h>
#include <pty.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>

#include <array>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include "check.hpp"

namespace {

using Clock = std::chrono::steady_clock;

class Program {
public:
    explicit Program(char* const arguments[]) {
        winsize size{};
        size.ws_row = 25;
        size.ws_col = 80;
        child_ = ::forkpty(&terminal_, nullptr, nullptr, &size);
        if (child_ == 0) {
            ::setenv("TERM", "xterm-256color", 1);
            ::execv(arguments[0], arguments);
            ::_exit(127);
        }
        static_cast<void>(::tcgetattr(terminal_, &before_));
    }
    ~Program() {
        if (child_ > 0 && !ended_) {
            static_cast<void>(::kill(child_, SIGKILL));
            static_cast<void>(::waitpid(child_, nullptr, 0));
        }
        static_cast<void>(::close(terminal_));
    }
    Program(const Program&) = delete;
    Program& operator=(const Program&) = delete;

    void type(const std::string_view keys) {
        CHECK(::write(terminal_, keys.data(), keys.size()) ==
              static_cast<ssize_t>(keys.size()));
    }

    // Reads what the program writes until `text` is in it.
    bool shows(const std::string_view text) {
        const auto end = Clock::now() + std::chrono::seconds(20);
        const auto from = seen_;
        while (Clock::now() < end) {
            const auto found = written_.find(text, from);
            if (found != std::string::npos) {
                seen_ = found + text.size();
                return true;
            }
            if (!read_some()) {
                break;
            }
        }
        std::printf("not shown: %.*s\n", static_cast<int>(text.size()),
                    text.data());
        return written_.find(text, from) != std::string::npos;
    }

    // The status waitpid gives; everything written is read before.
    int end() {
        const auto limit = Clock::now() + std::chrono::seconds(20);
        int status = -1;
        while (Clock::now() < limit) {
            const bool more = read_some();
            if (::waitpid(child_, &status, WNOHANG) == child_) {
                ended_ = true;
                while (read_some()) {
                }
                return status;
            }
            if (!more) {
                static_cast<void>(::usleep(10000));
            }
        }
        return -1;
    }

    void signal(const int number) { static_cast<void>(::kill(child_, number)); }

    // The line discipline is again what it was before the program took it.
    [[nodiscard]] bool given_back() const {
        termios now{};
        return ::tcgetattr(terminal_, &now) == 0 &&
               now.c_lflag == before_.c_lflag && now.c_iflag == before_.c_iflag;
    }
    [[nodiscard]] bool raw() const {
        termios now{};
        return ::tcgetattr(terminal_, &now) == 0 && (now.c_lflag & ECHO) == 0;
    }
    [[nodiscard]] bool left_screen() const {
        return written_.rfind("\x1b[?1049l") != std::string::npos &&
               written_.rfind("\x1b[?1049l") > written_.rfind("\x1b[?1049h");
    }

private:
    // False when nothing came for a while or the program closed its side.
    bool read_some() {
        pollfd in{terminal_, POLLIN, 0};
        if (::poll(&in, 1, 200) <= 0) {
            return !ended_ && in.revents == 0;
        }
        std::array<char, 4096> bytes{};
        const auto count = ::read(terminal_, bytes.data(), bytes.size());
        if (count <= 0) {
            return false;
        }
        written_.append(bytes.data(), static_cast<std::size_t>(count));
        return true;
    }

    int terminal_ = -1;
    pid_t child_ = -1;
    bool ended_ = false;
    termios before_{};
    std::string written_;
    std::size_t seen_ = 0;
};

void a_session(char* const arguments[]) {
    Program program(arguments);
    CHECK(program.shows("\x1b[?1049h"));
    CHECK(program.shows("Greeting"));
    CHECK(program.shows("uit"));
    CHECK(program.raw());
    program.type("\r");  // the default button
    CHECK(program.shows("Hello. (1)"));
    program.type("\x1bl");  // Alt+L: the check box
    CHECK(program.shows("loud"));
    // (only what differs is written: the H stays)
    // A click on < Hello >, which is at row 15 of the 25.
    program.type("\x1b[<0;27;15M\x1b[<0;27;15m");
    CHECK(program.shows("ELLO!"));
    program.type("\x1b");  // Esc alone: the button with Cancel
    const int status = program.end();
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    CHECK(program.left_screen());
    CHECK(program.given_back());
}

void a_signal(char* const arguments[], const int number) {
    Program program(arguments);
    CHECK(program.shows("uit"));
    if (number == SIGINT) {
        program.type("\x03");  // Ctrl+C ends it, as on a Windows console
    } else {
        program.signal(number);
    }
    const int status = program.end();
    CHECK(WIFSIGNALED(status) && WTERMSIG(status) == number);
    CHECK(program.left_screen());
    CHECK(program.given_back());
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::printf("usage: pty_tests <program> [arguments]\n");
        return 2;
    }
    a_session(argv + 1);
    a_signal(argv + 1, SIGTERM);
    a_signal(argv + 1, SIGINT);
    return finish();
}
