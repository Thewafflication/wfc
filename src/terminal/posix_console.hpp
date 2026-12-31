// The terminal host of the text screen on Linux: what brun71::Console is on
// Windows, with the same functions (ADR-0016).
#pragma once

#ifndef _WIN32

#include <deque>
#include <memory>

#include "terminal_codec.hpp"

namespace wfc::terminal {

class PosixConsole {
public:
    // Takes the terminal: its other screen when `activate` is true, and the
    // keys of the standard input when that is a terminal. Everything is put
    // back when the console is destroyed or a signal ends the program.
    [[nodiscard]] static std::unique_ptr<PosixConsole> open(bool activate);
    ~PosixConsole();
    PosixConsole(const PosixConsole&) = delete;
    PosixConsole& operator=(const PosixConsole&) = delete;

    void present(const brun71::TextScreen& screen);
    int poll(brun71::KeyBuffer& buffer,
             std::deque<brun71::MouseEvent>* mouse = nullptr);
    void enable_mouse();
    bool wait(int milliseconds);
    void beep();

private:
    PosixConsole(bool output, bool input);
    void follow_size();

    bool output_;
    bool input_;
    bool mouse_ = false;
    bool ended_ = false;
    int columns_ = 0;
    int rows_ = 0;
    Painter painter_;
    Decoder decoder_;
    Decoder::Clock::time_point last_byte_{};
};

// Whether the standard input or the standard output is a terminal.
[[nodiscard]] bool is_terminal(int descriptor);

}  // namespace wfc::terminal

#endif
