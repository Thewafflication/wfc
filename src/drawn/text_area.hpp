// The text of a text box: its lines, caret, selection and editing, with no
// window and no font of its own. Internal to the WFC runtime; not part of
// the public API.
#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace wfc::ui::drawn {

[[nodiscard]] std::u32string decode_utf8(const std::string& text);
[[nodiscard]] std::string encode_utf8(const std::u32string& text);

class TextArea {
public:
    // The width of a character in pixels.
    using Measure = std::function<int(char32_t)>;
    struct Line {
        std::size_t begin{0};
        std::size_t end{0};  // without the line break
    };

    // New text: the caret goes to its start.
    void set(const std::string& text);
    [[nodiscard]] const std::u32string& text() const { return text_; }
    [[nodiscard]] std::string utf8() const { return encode_utf8(text_); }

    // In UTF-16 units, as VB counts.
    void select(long start, long length);
    [[nodiscard]] std::pair<long, long> selection() const;

    [[nodiscard]] std::size_t caret() const { return caret_; }
    [[nodiscard]] std::size_t first() const;
    [[nodiscard]] std::size_t last() const;
    [[nodiscard]] std::string selected() const;
    void select_all();
    void move_to(std::size_t place, bool extend);

    // Lines of at most `width` pixels, broken at blanks; 0: only at breaks.
    [[nodiscard]] std::vector<Line> lines(const Measure& measure,
                                          int width) const;

    enum class Result { ignored, moved, changed };
    struct Rules {
        bool multi_line{false};
        bool locked{false};
        std::size_t limit{0};  // of UTF-16 units; 0: none
        int width{0};          // where lines are broken
        std::size_t page{10};  // lines Page Up and Page Down move
    };
    // A key that moves or deletes (a virtual-key code).
    Result key(long code, long shift, const Rules& rules,
               const Measure& measure);
    // Puts text in place of the selection.
    Result insert(const std::u32string& text, const Rules& rules);
    Result backspace(const Rules& rules);
    Result undo(const Rules& rules);

private:
    void remember();
    void erase(std::size_t from, std::size_t to);
    [[nodiscard]] std::size_t before(std::size_t place) const;
    [[nodiscard]] std::size_t after(std::size_t place) const;

    std::u32string text_;
    std::size_t caret_{0};
    std::size_t anchor_{0};
    int column_{-1};  // where Up and Down want to be, in pixels
    std::u32string old_text_;
    std::size_t old_caret_{0};
    bool can_undo_{false};
};

}  // namespace wfc::ui::drawn
