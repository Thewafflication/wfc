#include "terminal_codec.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>

#include "wfc/brun71/cp437.hpp"

namespace wfc::terminal {
namespace {

using brun71::KeyPress;
using brun71::MouseEvent;

// Two clicks at one place within this time are a double click.
constexpr std::chrono::milliseconds kDoubleClick{500};
// No sequence of a terminal is this long: the bytes are something else.
constexpr std::size_t kLongestSequence = 32;

void append_utf8(std::string& text, const char32_t code) {
    const auto byte = [&text](const char32_t value) {
        text.push_back(static_cast<char>(static_cast<unsigned char>(value)));
    };
    if (code < 0x80U) {
        byte(code);
    } else if (code < 0x800U) {
        byte(0xC0U | (code >> 6U));
        byte(0x80U | (code & 0x3FU));
    } else {
        byte(0xE0U | (code >> 12U));
        byte(0x80U | ((code >> 6U) & 0x3FU));
        byte(0x80U | (code & 0x3FU));
    }
}

// The CGA colors count blue 1, green 2, red 4; ANSI ones red 1, green 2,
// blue 4.
[[nodiscard]] int ansi_color(const int cga) {
    return ((cga & 1) << 2) | (cga & 2) | ((cga & 4) >> 2);
}

void append_attribute(std::string& text, const std::uint8_t attribute) {
    const int front = attribute & 0x0F;
    const int back = (attribute >> 4) & 0x07;  // the eighth bit is blinking
    text += "\x1b[";
    text += std::to_string((front >= 8 ? 90 : 30) + ansi_color(front & 7));
    text += ';';
    text += std::to_string(40 + ansi_color(back));
    text += 'm';
}

void append_place(std::string& text, const int row, const int column) {
    text += "\x1b[" + std::to_string(row) + ';' + std::to_string(column) + 'H';
}

// Windows virtual-key codes, which KeyPress takes.
constexpr std::uint16_t kTab = 0x09;
constexpr std::uint16_t kPageUp = 0x21;
constexpr std::uint16_t kPageDown = 0x22;
constexpr std::uint16_t kEnd = 0x23;
constexpr std::uint16_t kHome = 0x24;
constexpr std::uint16_t kLeft = 0x25;
constexpr std::uint16_t kUp = 0x26;
constexpr std::uint16_t kRight = 0x27;
constexpr std::uint16_t kDown = 0x28;
constexpr std::uint16_t kInsert = 0x2D;
constexpr std::uint16_t kDelete = 0x2E;
constexpr std::uint16_t kF1 = 0x70;
constexpr std::uint16_t kOemPlus = 0xBB;
constexpr std::uint16_t kOemMinus = 0xBD;

[[nodiscard]] std::uint16_t function_key(const int number) {
    return static_cast<std::uint16_t>(kF1 + number - 1);
}

// The key of `ESC [ n ~`, or 0.
[[nodiscard]] std::uint16_t numbered_key(const int number) {
    switch (number) {
        case 1:
        case 7:
            return kHome;
        case 2:
            return kInsert;
        case 3:
            return kDelete;
        case 4:
        case 8:
            return kEnd;
        case 5:
            return kPageUp;
        case 6:
            return kPageDown;
        default:
            break;
    }
    if (number >= 11 && number <= 15) {
        return function_key(number - 10);
    }
    if (number >= 17 && number <= 21) {
        return function_key(number - 11);
    }
    return number == 23 || number == 24 ? function_key(number - 12)
                                        : std::uint16_t{0};
}

// The key of `ESC [ X` and `ESC O X`, or 0.
[[nodiscard]] std::uint16_t lettered_key(const char letter) {
    switch (letter) {
        case 'A':
            return kUp;
        case 'B':
            return kDown;
        case 'C':
            return kRight;
        case 'D':
            return kLeft;
        case 'H':
            return kHome;
        case 'F':
            return kEnd;
        case 'P':
        case 'Q':
        case 'R':
        case 'S':
            return function_key(letter - 'P' + 1);
        default:
            return 0;
    }
}

[[nodiscard]] std::vector<int> numbers_of(const std::string_view text) {
    std::vector<int> numbers(1U, 0);
    for (const char c : text) {
        if (c >= '0' && c <= '9') {
            numbers.back() = std::min(numbers.back() * 10 + (c - '0'), 100000);
        } else {
            numbers.push_back(0);
        }
    }
    return numbers;
}

// `modifiers` as xterm counts them: 1, plus 1 Shift, 2 Alt, 4 Ctrl.
[[nodiscard]] KeyPress special_key(const std::uint16_t key,
                                   const int modifiers) {
    const int held = modifiers > 0 ? modifiers - 1 : 0;
    KeyPress press;
    press.virtual_key = key;
    press.shift = (held & 1) != 0;
    press.alt = (held & 2) != 0;
    press.control = (held & 4) != 0;
    return press;
}

[[nodiscard]] KeyPress character_key(const char32_t character, const bool alt) {
    KeyPress press;
    press.alt = alt;
    // The Backspace key sends DEL.
    press.character = character == 0x7FU ? 8U : character;
    if (character >= U'a' && character <= U'z') {
        press.virtual_key = static_cast<std::uint16_t>(character - 32U);
    } else if ((character >= U'A' && character <= U'Z')) {
        press.virtual_key = static_cast<std::uint16_t>(character);
        press.shift = true;
    } else if (character >= U'0' && character <= U'9') {
        press.virtual_key = static_cast<std::uint16_t>(character);
    } else if (character == U'-') {
        press.virtual_key = kOemMinus;
    } else if (character == U'=') {
        press.virtual_key = kOemPlus;
    } else if (character == 9U) {
        press.virtual_key = kTab;
    }
    return press;
}

}  // namespace

std::string Painter::paint(const brun71::TextScreen& screen, const int columns,
                           const int rows) {
    const bool resized = screen.columns() != screen_columns_ ||
                         screen.rows() != screen_rows_ || columns != columns_ ||
                         rows != rows_;
    wanted_ = screen.cells();
    screen_columns_ = screen.columns();
    screen_rows_ = screen.rows();
    columns_ = columns;
    rows_ = rows;
    cursor_row_ = screen.csrlin();
    cursor_column_ = screen.pos();
    cursor_visible_ = screen.cursor_visible();
    // The cursor of a cell 8 lines high: an underline, or a block from half
    // of them on.
    const int lines = screen.cursor_stop() - screen.cursor_start() + 1;
    cursor_block_ = lines <= 0 || lines >= 4;
    return changes(resized);
}

std::string Painter::repaint(const int columns, const int rows) {
    columns_ = columns;
    rows_ = rows;
    return wanted_.empty() ? std::string{} : changes(true);
}

std::string Painter::changes(const bool everything) {
    std::string text = "\x1b[?25l";
    if (everything) {
        text += "\x1b[0m\x1b[2J";
    }
    const int columns = std::min(screen_columns_, columns_);
    const int rows = std::min(screen_rows_, rows_);
    int attribute = -1;
    for (int row = 0; row < rows; ++row) {
        int place = -1;  // the column the terminal writes to next
        for (int column = 0; column < columns; ++column) {
            const auto at = static_cast<std::size_t>(row) *
                                static_cast<std::size_t>(screen_columns_) +
                            static_cast<std::size_t>(column);
            const brun71::Cell& cell = wanted_[at];
            if (!everything && at < shown_.size() &&
                shown_[at].character == cell.character &&
                shown_[at].attribute == cell.attribute) {
                continue;
            }
            if (place != column) {
                append_place(text, row + 1, column + 1);
            }
            if (attribute != cell.attribute) {
                append_attribute(text, cell.attribute);
                attribute = cell.attribute;
            }
            const char32_t shown = brun71::cp437_to_unicode(cell.character);
            append_utf8(text, shown < 0x20U || shown == 0x7FU ? U' ' : shown);
            place = column + 1;
        }
    }
    shown_ = wanted_;
    text += "\x1b[0m";
    if (cursor_visible_ && cursor_row_ <= rows && cursor_column_ <= columns) {
        append_place(text, cursor_row_, cursor_column_);
        text += cursor_block_ ? "\x1b[1 q" : "\x1b[3 q";
        text += "\x1b[?25h";
    }
    return text;
}

void Decoder::feed(const std::string_view bytes, std::vector<Input>& out,
                   const Clock::time_point now) {
    now_ = now;
    pending_ += bytes;
    std::size_t at = 0;
    while (at < pending_.size()) {
        const auto used = take(std::string_view(pending_).substr(at), out);
        if (used == 0U) {
            break;
        }
        at += used;
    }
    pending_.erase(0, at);
}

void Decoder::timed_out(std::vector<Input>& out) {
    if (pending_.empty()) {
        return;
    }
    // The first byte stands for itself; the others are read afresh.
    const std::string rest = pending_.substr(1U);
    const auto first = static_cast<unsigned char>(pending_.front());
    pending_.clear();
    if (first < 0x80U) {
        out.emplace_back(character_key(first, false));
    }
    if (!rest.empty()) {
        feed(rest, out, now_);
    }
}

std::size_t Decoder::take(const std::string_view text,
                          std::vector<Input>& out) {
    const auto first = static_cast<unsigned char>(text.front());
    if (first == 0x1BU) {
        return take_sequence(text, out);
    }
    std::size_t length = 1U;
    char32_t code = first;
    if (first >= 0xF0U && first < 0xF8U) {
        length = 4U;
        code = first & 0x07U;
    } else if (first >= 0xE0U && first < 0xF0U) {
        length = 3U;
        code = first & 0x0FU;
    } else if (first >= 0xC0U && first < 0xE0U) {
        length = 2U;
        code = first & 0x1FU;
    } else if (first >= 0x80U) {
        return 1U;  // no character begins so
    }
    for (std::size_t i = 1; i < length; ++i) {
        if (i >= text.size()) {
            return 0U;
        }
        const auto next = static_cast<unsigned char>(text[i]);
        if ((next & 0xC0U) != 0x80U) {
            return i;
        }
        code = (code << 6U) | (next & 0x3FU);
    }
    out.emplace_back(character_key(code, false));
    return length;
}

std::size_t Decoder::take_sequence(const std::string_view text,
                                   std::vector<Input>& out) {
    if (text.size() < 2U) {
        return 0U;
    }
    if (text[1] == 'O') {
        if (text.size() < 3U) {
            return 0U;
        }
        if (const auto key = lettered_key(text[2]); key != 0U) {
            out.emplace_back(special_key(key, 0));
        }
        return 3U;
    }
    if (text[1] == '[') {
        // F1 to F5 of the Linux console: ESC [ [ A
        if (text.size() >= 3U && text[2] == '[') {
            if (text.size() < 4U) {
                return 0U;
            }
            if (text[3] >= 'A' && text[3] <= 'E') {
                out.emplace_back(
                    special_key(function_key(text[3] - 'A' + 1), 0));
            }
            return 4U;
        }
        std::size_t end = 2U;
        while (end < text.size() && (text[end] < '@' || text[end] > '~')) {
            if (static_cast<unsigned char>(text[end]) < 0x20U ||
                end > kLongestSequence) {
                return end;  // no sequence: what was read is dropped
            }
            ++end;
        }
        if (end >= text.size()) {
            return 0U;
        }
        const char final = text[end];
        const auto body = text.substr(2U, end - 2U);
        if (!body.empty() && body.front() == '<') {
            if (final == 'M' || final == 'm') {
                take_mouse(body.substr(1U), final == 'm', out);
            }
            return end + 1U;
        }
        const auto numbers = numbers_of(body);
        const int modifiers = numbers.size() > 1U ? numbers[1] : 0;
        if (final == 'Z') {
            KeyPress press = character_key(9U, false);
            press.shift = true;
            out.emplace_back(press);
        } else if (const auto key = final == '~' ? numbered_key(numbers[0])
                                                 : lettered_key(final);
                   key != 0U) {
            out.emplace_back(special_key(key, modifiers));
        }
        return end + 1U;
    }
    // Alt with a key: the terminal sends Esc before it.
    if (text[1] == '\x1b') {
        out.emplace_back(character_key(0x1BU, false));
        return 1U;
    }
    if (static_cast<unsigned char>(text[1]) < 0x80U) {
        out.emplace_back(
            character_key(static_cast<unsigned char>(text[1]), true));
        return 2U;
    }
    return 1U;
}

// `ESC [ < code ; column ; row M`, with m when a button goes up.
void Decoder::take_mouse(const std::string_view numbers, const bool released,
                         std::vector<Input>& out) {
    const auto values = numbers_of(numbers);
    if (values.size() < 3U || (values[0] & 64) != 0) {
        return;  // the wheel is not reported, as on Windows
    }
    const int code = values[0];
    static constexpr std::array<int, 4> kButtons = {
        brun71::kLeftButton, brun71::kMiddleButton, brun71::kRightButton, 0};
    const int button = kButtons[static_cast<std::size_t>(code & 3)];
    const bool moved = (code & 32) != 0;
    const int before = buttons_;
    if (!moved) {
        buttons_ = released ? before & ~button : before | button;
    }
    const int row = values[2];
    const int column = values[1];
    bool twice = false;
    if (!moved && !released && button == brun71::kLeftButton) {
        twice = row == click_row_ && column == click_column_ &&
                now_ - clicked_ <= kDoubleClick;
        click_row_ = twice ? 0 : row;  // a third click begins anew
        click_column_ = column;
        clicked_ = now_;
    }
    for (MouseEvent event :
         brun71::mouse_changes(before, buttons_, moved, twice, row, column)) {
        event.shift = (code & 4) != 0;
        event.alt = (code & 8) != 0;
        event.control = (code & 16) != 0;
        out.emplace_back(event);
    }
}

}  // namespace wfc::terminal
