// The language of a Unix terminal: the text screen as ANSI sequences, and the
// bytes a terminal sends as keys and mouse events. No system calls, so it is
// built and tested on every system (ADR-0016).
#pragma once

#include <chrono>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "wfc/brun71/keyboard.hpp"
#include "wfc/brun71/mouse.hpp"
#include "wfc/brun71/screen.hpp"

namespace wfc::terminal {

// Keeps what the terminal shows and writes only what differs.
class Painter {
public:
    // The text that makes the terminal show the screen. What does not fit in
    // `columns` x `rows`, the size of the terminal, is left out.
    [[nodiscard]] std::string paint(const brun71::TextScreen& screen,
                                    int columns, int rows);
    // The same picture again, on a terminal that lost it (a new size).
    [[nodiscard]] std::string repaint(int columns, int rows);

private:
    [[nodiscard]] std::string changes(bool everything);

    std::vector<brun71::Cell> wanted_;
    std::vector<brun71::Cell> shown_;
    int screen_columns_ = 0;
    int screen_rows_ = 0;
    int columns_ = 0;
    int rows_ = 0;
    int cursor_row_ = 1;
    int cursor_column_ = 1;
    bool cursor_visible_ = true;
    bool cursor_block_ = false;
};

using Input = std::variant<brun71::KeyPress, brun71::MouseEvent>;

// Reads the bytes of a terminal: UTF-8 characters, and the sequences of
// xterm, the Linux console, VTE and their like.
class Decoder {
public:
    using Clock = std::chrono::steady_clock;

    // Adds what the bytes say to `out`. An unfinished sequence waits for the
    // next bytes.
    void feed(std::string_view bytes, std::vector<Input>& out,
              Clock::time_point now = Clock::now());
    // Nothing followed in time: an Esc that waits is the key itself.
    void timed_out(std::vector<Input>& out);
    [[nodiscard]] bool waiting() const { return !pending_.empty(); }

private:
    // How many bytes of `text` were used; 0 when more are needed.
    [[nodiscard]] std::size_t take(std::string_view text,
                                   std::vector<Input>& out);
    [[nodiscard]] std::size_t take_sequence(std::string_view text,
                                            std::vector<Input>& out);
    void take_mouse(std::string_view numbers, bool released,
                    std::vector<Input>& out);

    std::string pending_;
    int buttons_ = 0;
    Clock::time_point now_{};
    Clock::time_point clicked_{};
    int click_row_ = 0;
    int click_column_ = 0;
};

}  // namespace wfc::terminal
