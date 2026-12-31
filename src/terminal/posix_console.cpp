#include "posix_console.hpp"

#ifndef _WIN32

#include <poll.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <string_view>
#include <thread>

namespace wfc::terminal {
namespace {

// Bytes of one key come together; an Esc nothing follows is the Esc key.
constexpr std::chrono::milliseconds kSequenceTime{40};

constexpr std::string_view kEnter = "\x1b[?1049h\x1b[?7l\x1b[2J";
constexpr std::string_view kMouseOn = "\x1b[?1003h\x1b[?1006h";
constexpr std::string_view kLeave =
    "\x1b[?1003l\x1b[?1006l\x1b[0m\x1b[0 q\x1b[?25h\x1b[?7h\x1b[?1049l";

// What a signal handler needs to put the terminal back.
termios g_saved{};
volatile std::sig_atomic_t g_input_taken = 0;
volatile std::sig_atomic_t g_output_taken = 0;
constexpr std::array<int, 4> kSignals = {SIGINT, SIGTERM, SIGHUP, SIGQUIT};
std::array<struct sigaction, kSignals.size()> g_before{};

void write_all(std::string_view text) {
    while (!text.empty()) {
        const auto written = ::write(STDOUT_FILENO, text.data(), text.size());
        if (written > 0) {
            text.remove_prefix(static_cast<std::size_t>(written));
        } else if (written < 0 && errno == EAGAIN) {
            pollfd out{STDOUT_FILENO, POLLOUT, 0};
            static_cast<void>(::poll(&out, 1, 100));
        } else if (written == 0 || errno != EINTR) {
            return;
        }
    }
}

// Only functions a signal handler may call.
void give_back() {
    if (g_output_taken != 0) {
        g_output_taken = 0;
        write_all(kLeave);
    }
    if (g_input_taken != 0) {
        g_input_taken = 0;
        static_cast<void>(::tcsetattr(STDIN_FILENO, TCSANOW, &g_saved));
    }
}

void end_by_signal(const int number) {
    const int kept = errno;
    give_back();
    errno = kept;
    // The signal does what it would have done without WFC.
    for (std::size_t i = 0; i < kSignals.size(); ++i) {
        if (kSignals[i] == number) {
            static_cast<void>(::sigaction(number, &g_before[i], nullptr));
        }
    }
    static_cast<void>(::raise(number));
}

}  // namespace

bool is_terminal(const int descriptor) {
    return ::isatty(descriptor) == 1;
}

std::unique_ptr<PosixConsole> PosixConsole::open(const bool activate) {
    const bool output = activate && is_terminal(STDOUT_FILENO);
    const bool input =
        is_terminal(STDIN_FILENO) && ::tcgetattr(STDIN_FILENO, &g_saved) == 0;
    if (!output && !input) {
        return nullptr;
    }
    return std::unique_ptr<PosixConsole>(new PosixConsole(output, input));
}

PosixConsole::PosixConsole(const bool output, const bool input)
    : output_(output), input_(input) {
    struct sigaction action{};
    action.sa_handler = &end_by_signal;
    sigemptyset(&action.sa_mask);
    for (std::size_t i = 0; i < kSignals.size(); ++i) {
        static_cast<void>(::sigaction(kSignals[i], nullptr, &g_before[i]));
        // A signal the program was started to ignore (nohup) stays ignored.
        if (g_before[i].sa_handler != SIG_IGN) {
            static_cast<void>(::sigaction(kSignals[i], &action, nullptr));
        }
    }
    if (input_) {
        // Every key comes at once and unseen. Ctrl+C still ends the program,
        // as on a Windows console; Ctrl+Z, Ctrl+S and the others are keys.
        termios raw = g_saved;
        raw.c_iflag &= ~static_cast<tcflag_t>(ICRNL | INLCR | IGNCR | IXON |
                                              ISTRIP | BRKINT);
        raw.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO | IEXTEN);
        raw.c_cc[VSUSP] = _POSIX_VDISABLE;
        raw.c_cc[VQUIT] = _POSIX_VDISABLE;
        raw.c_cc[VMIN] = 0;
        raw.c_cc[VTIME] = 0;
        g_input_taken = 1;
        static_cast<void>(::tcsetattr(STDIN_FILENO, TCSANOW, &raw));
    }
    if (output_) {
        std::fflush(stdout);
        g_output_taken = 1;
        write_all(kEnter);
        follow_size();
    }
}

PosixConsole::~PosixConsole() {
    give_back();
    for (std::size_t i = 0; i < kSignals.size(); ++i) {
        static_cast<void>(::sigaction(kSignals[i], &g_before[i], nullptr));
    }
}

// Paints anew when the window of the terminal has another size than before.
void PosixConsole::follow_size() {
    winsize size{};
    int columns = 80;
    int rows = 25;
    if (::ioctl(STDOUT_FILENO, TIOCGWINSZ, &size) == 0 && size.ws_col > 0 &&
        size.ws_row > 0) {
        columns = size.ws_col;
        rows = size.ws_row;
    }
    if (columns != columns_ || rows != rows_) {
        columns_ = columns;
        rows_ = rows;
        write_all(painter_.repaint(columns_, rows_));
    }
}

void PosixConsole::present(const brun71::TextScreen& screen) {
    if (output_) {
        follow_size();
        write_all(painter_.paint(screen, columns_, rows_));
    }
}

void PosixConsole::enable_mouse() {
    if (output_ && input_ && !mouse_) {
        mouse_ = true;
        write_all(kMouseOn);
    }
}

void PosixConsole::beep() {
    if (output_) {
        write_all("\a");
    }
}

int PosixConsole::poll(brun71::KeyBuffer& buffer,
                       std::deque<brun71::MouseEvent>* const mouse) {
    if (output_) {
        follow_size();
    }
    if (!input_ || ended_) {
        return 0;
    }
    std::vector<Input> events;
    std::array<char, 512> bytes{};
    const auto now = Decoder::Clock::now();
    for (;;) {
        pollfd in{STDIN_FILENO, POLLIN, 0};
        if (::poll(&in, 1, 0) <= 0) {
            break;
        }
        const auto count = ::read(STDIN_FILENO, bytes.data(), bytes.size());
        if (count <= 0) {
            ended_ = count == 0 || (errno != EINTR && errno != EAGAIN);
            break;
        }
        decoder_.feed(
            std::string_view(bytes.data(), static_cast<std::size_t>(count)),
            events, now);
        last_byte_ = now;
    }
    if (decoder_.waiting() && now - last_byte_ >= kSequenceTime) {
        decoder_.timed_out(events);
    }
    int added = 0;
    for (const auto& event : events) {
        if (const auto* const press = std::get_if<brun71::KeyPress>(&event)) {
            const auto key = brun71::translate(*press);
            if (!key) {
                continue;
            }
            if (buffer.push(*key)) {
                ++added;
            } else {
                beep();
            }
            continue;
        }
        if (mouse == nullptr) {
            continue;
        }
        const auto& change = std::get<brun71::MouseEvent>(event);
        // Moves in a row are one move: the last place counts.
        if (change.kind == brun71::MouseEvent::Kind::move && !mouse->empty() &&
            mouse->back().kind == brun71::MouseEvent::Kind::move) {
            mouse->back() = change;
            continue;
        }
        if (buffer.push(brun71::Key{0, brun71::kMouseKey})) {
            mouse->push_back(change);
        }
    }
    return added;
}

bool PosixConsole::wait(const int milliseconds) {
    const int time = std::max(milliseconds, 0);
    if (!input_ || ended_) {
        std::this_thread::sleep_for(std::chrono::milliseconds(time));
        return false;
    }
    const bool unfinished = decoder_.waiting();
    const int limit =
        unfinished ? std::min(time, static_cast<int>(kSequenceTime.count()))
                   : time;
    pollfd in{STDIN_FILENO, POLLIN, 0};
    return ::poll(&in, 1, limit) > 0 || unfinished;
}

}  // namespace wfc::terminal

#endif
