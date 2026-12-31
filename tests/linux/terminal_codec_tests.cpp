// The text screen as ANSI sequences and the bytes of a terminal as keys
// (ADR-0016). Runs on every system.
#include <chrono>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

#include "check.hpp"
#include "terminal/terminal_codec.hpp"

namespace {

using wfc::brun71::Key;
using wfc::brun71::KeyPress;
using wfc::brun71::MouseEvent;
using wfc::terminal::Decoder;
using wfc::terminal::Input;
using wfc::terminal::Painter;

std::vector<Input> decoded(const std::string_view bytes) {
    Decoder decoder;
    std::vector<Input> out;
    decoder.feed(bytes, out);
    decoder.timed_out(out);
    return out;
}

// The one key BASIC sees for the bytes; {0, 0} when they are not one key.
Key key_of(const std::string_view bytes) {
    const auto events = decoded(bytes);
    if (events.size() != 1U) {
        return Key{};
    }
    const auto* const press = std::get_if<KeyPress>(events.data());
    return press != nullptr ? wfc::brun71::translate(*press).value_or(Key{})
                            : Key{};
}

void keys() {
    CHECK(key_of("a") == (Key{'a', 0}));
    CHECK(key_of("\r") == (Key{13, 0}));
    CHECK(key_of("\t") == (Key{9, 0}));
    CHECK(key_of("\x7f") == (Key{8, 0}));
    CHECK(key_of("\x1b") == (Key{27, 0}));
    CHECK(key_of("\x1a") == (Key{26, 0}));
    CHECK(key_of("\xc3\xa9") == (Key{130, 0}));      // e acute, page 437
    CHECK(key_of("\xe2\x95\x90") == (Key{205, 0}));  // a double line
    CHECK(key_of("\x1b[A") == (Key{0, 72}));
    CHECK(key_of("\x1bOB") == (Key{0, 80}));
    CHECK(key_of("\x1b[1;5D") == (Key{0, 115}));  // Ctrl+Left
    CHECK(key_of("\x1b[H") == (Key{0, 71}));
    CHECK(key_of("\x1b[4~") == (Key{0, 79}));
    CHECK(key_of("\x1b[3~") == (Key{0, 83}));
    CHECK(key_of("\x1b[Z") == (Key{0, 15}));  // Shift+Tab
    CHECK(key_of("\x1bOP") == (Key{0, 59}));
    CHECK(key_of("\x1b[[B") == (Key{0, 60}));  // F2 of the Linux console
    CHECK(key_of("\x1b[15~") == (Key{0, 63}));
    CHECK(key_of("\x1b[21~") == (Key{0, 68}));
    CHECK(key_of("\x1b[24;2~") == (Key{0, 136}));  // Shift+F12
    CHECK(key_of("\x1bh") == (Key{0, 35}));        // Alt+H
    CHECK(key_of("\x1b[200~") == Key{});           // unknown: no key
}

// Bytes that come one by one, and two keys that come together.
void pieces() {
    Decoder decoder;
    std::vector<Input> out;
    decoder.feed("\x1b", out);
    CHECK(out.empty() && decoder.waiting());
    decoder.feed("[", out);
    decoder.feed("C", out);
    CHECK(out.size() == 1U && !decoder.waiting());
    out.clear();
    decoder.feed("\xc3", out);
    CHECK(out.empty());
    decoder.feed("\xa9x", out);
    CHECK(out.size() == 2U);
    out.clear();
    decoder.feed("\x1b\x1b[A", out);
    CHECK(out.size() == 2U);  // Esc, Up
    CHECK(decoded("\xff\x80z").size() == 1U);
    CHECK(decoded("\x1b[" + std::string(100, '1')).size() >= 1U);
}

void mouse() {
    Decoder decoder;
    std::vector<Input> out;
    const auto now = Decoder::Clock::now();
    const auto event = [&out](const std::size_t at) {
        const auto* const found =
            at < out.size() ? std::get_if<MouseEvent>(&out[at]) : nullptr;
        return found != nullptr ? *found : MouseEvent{};
    };
    decoder.feed("\x1b[<0;7;3M\x1b[<0;7;3m", out, now);
    CHECK(out.size() == 2U);
    CHECK(event(0).kind == MouseEvent::Kind::down && event(0).column == 7 &&
          event(0).row == 3 && event(0).buttons == wfc::brun71::kLeftButton);
    CHECK(event(1).kind == MouseEvent::Kind::up);
    out.clear();
    decoder.feed("\x1b[<0;7;3M", out, now + std::chrono::milliseconds(200));
    CHECK(event(0).kind == MouseEvent::Kind::double_click);
    out.clear();
    decoder.feed("\x1b[<36;9;4M", out, now);  // moved with Shift
    CHECK(event(0).kind == MouseEvent::Kind::move && event(0).shift);
    out.clear();
    decoder.feed("\x1b[<64;9;4M", out, now);  // the wheel
    CHECK(out.empty());
}

void painting() {
    wfc::brun71::TextScreen screen;
    Painter painter;
    const std::string first = painter.paint(screen, 80, 25);
    CHECK(first.find("\x1b[2J") != std::string::npos);
    CHECK(painter.paint(screen, 80, 25).size() < 60U);  // nothing changed
    screen.print_item("Hi\xcd");
    const std::string second = painter.paint(screen, 80, 25);
    CHECK(second.find("\x1b[1;1H\x1b[37;40mHi\xe2\x95\x90") !=
          std::string::npos);
    CHECK(second.find("\x1b[?25h") == std::string::npos);  // no cursor yet
    screen.locate(2, 5, 1);
    CHECK(painter.paint(screen, 80, 25).find("\x1b[2;5H") != std::string::npos);
    // A new size paints everything, and only what fits.
    const std::string small = painter.repaint(2, 1);
    CHECK(small.find("Hi") != std::string::npos);
    CHECK(small.find("\xe2\x95\x90") == std::string::npos);
    CHECK(small.find("\x1b[2;") == std::string::npos);
}

}  // namespace

int main() {
    keys();
    pieces();
    mouse();
    painting();
    return finish();
}
