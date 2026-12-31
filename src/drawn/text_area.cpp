#include "text_area.hpp"

#include <algorithm>

namespace wfc::ui::drawn {
namespace {

[[nodiscard]] std::size_t units(const std::u32string& text,
                                const std::size_t count) {
    std::size_t total = 0;
    for (std::size_t i = 0; i < std::min(count, text.size()); ++i) {
        total += text[i] > 0xFFFFU ? 2U : 1U;
    }
    return total;
}
[[nodiscard]] std::size_t from_units(const std::u32string& text,
                                     const long count) {
    long left = count;
    std::size_t place = 0;
    while (left > 0 && place < text.size()) {
        left -= text[place] > 0xFFFFU ? 2 : 1;
        ++place;
    }
    return place;
}
[[nodiscard]] bool is_word(const char32_t c) {
    return c > 32U && c != U'\u00A0';
}

}  // namespace

std::u32string decode_utf8(const std::string& text) {
    std::u32string out;
    out.reserve(text.size());
    std::size_t at = 0;
    while (at < text.size()) {
        const auto lead = static_cast<unsigned char>(text[at]);
        const std::size_t extra = lead >= 0xF0U   ? 3U
                                  : lead >= 0xE0U ? 2U
                                  : lead >= 0xC0U ? 1U
                                                  : 0U;
        if (at + extra >= text.size() && extra != 0U) {
            out.push_back(U'\uFFFD');
            break;
        }
        char32_t value = extra == 0U ? lead : lead & (0x3FU >> extra);
        for (std::size_t k = 1; k <= extra; ++k) {
            value = value << 6U |
                    (static_cast<unsigned char>(text[at + k]) & 0x3FU);
        }
        out.push_back(value);
        at += extra + 1U;
    }
    return out;
}

std::string encode_utf8(const std::u32string& text) {
    std::string out;
    out.reserve(text.size());
    const auto tail = [&](const char32_t c, const unsigned shift) {
        out.push_back(static_cast<char>(0x80U | (c >> shift & 0x3FU)));
    };
    for (const char32_t c : text) {
        if (c < 0x80U) {
            out.push_back(static_cast<char>(c));
        } else if (c < 0x800U) {
            out.push_back(static_cast<char>(0xC0U | c >> 6U));
            tail(c, 0);
        } else if (c < 0x10000U) {
            out.push_back(static_cast<char>(0xE0U | c >> 12U));
            tail(c, 6);
            tail(c, 0);
        } else {
            out.push_back(static_cast<char>(0xF0U | c >> 18U));
            tail(c, 12);
            tail(c, 6);
            tail(c, 0);
        }
    }
    return out;
}

void TextArea::set(const std::string& text) {
    text_ = decode_utf8(text);
    caret_ = 0;
    anchor_ = 0;
    column_ = -1;
    can_undo_ = false;
}

void TextArea::select(const long start, const long length) {
    anchor_ = from_units(text_, start);
    caret_ = from_units(text_, start + length);
    column_ = -1;
}

std::pair<long, long> TextArea::selection() const {
    const auto start = static_cast<long>(units(text_, first()));
    return {start, static_cast<long>(units(text_, last())) - start};
}

std::size_t TextArea::first() const {
    return std::min(caret_, anchor_);
}
std::size_t TextArea::last() const {
    return std::max(caret_, anchor_);
}
std::string TextArea::selected() const {
    return encode_utf8(text_.substr(first(), last() - first()));
}
void TextArea::select_all() {
    anchor_ = 0;
    caret_ = text_.size();
}
void TextArea::move_to(const std::size_t place, const bool extend) {
    caret_ = std::min(place, text_.size());
    // Never between the two characters of a line break.
    if (caret_ > 0U && caret_ < text_.size() && text_[caret_] == U'\n' &&
        text_[caret_ - 1U] == U'\r') {
        --caret_;
    }
    if (!extend) {
        anchor_ = caret_;
    }
    column_ = -1;
}

std::vector<TextArea::Line> TextArea::lines(const Measure& measure,
                                            const int width) const {
    std::vector<Line> out;
    std::size_t begin = 0;
    std::size_t blank = 0;  // the last place a line can end, 0 for none
    int used = 0;
    for (std::size_t at = 0; at < text_.size(); ++at) {
        const char32_t c = text_[at];
        if (c == U'\n') {
            const bool pair = at > begin && text_[at - 1U] == U'\r';
            out.push_back({begin, pair ? at - 1U : at});
            begin = at + 1U;
            blank = 0;
            used = 0;
            continue;
        }
        if (c == U'\r') {
            continue;
        }
        used += measure(c);
        if (width > 0 && used > width && at > begin && c != U' ') {
            const std::size_t cut = blank > begin ? blank : at;
            out.push_back({begin, cut});
            begin = cut;
            blank = 0;
            used = 0;
            for (std::size_t i = begin; i <= at; ++i) {
                used += measure(text_[i]);
            }
        }
        if (c == U' ') {
            blank = at + 1U;
        }
    }
    out.push_back({begin, text_.size()});
    return out;
}

void TextArea::remember() {
    old_text_ = text_;
    old_caret_ = caret_;
    can_undo_ = true;
}

void TextArea::erase(const std::size_t from, const std::size_t to) {
    text_.erase(from, to - from);
    caret_ = from;
    anchor_ = from;
    column_ = -1;
}

std::size_t TextArea::before(const std::size_t place) const {
    if (place == 0U) {
        return 0;
    }
    return place > 1U && text_[place - 1U] == U'\n' &&
                   text_[place - 2U] == U'\r'
               ? place - 2U
               : place - 1U;
}
std::size_t TextArea::after(const std::size_t place) const {
    if (place >= text_.size()) {
        return text_.size();
    }
    return place + 1U < text_.size() && text_[place] == U'\r' &&
                   text_[place + 1U] == U'\n'
               ? place + 2U
               : place + 1U;
}

TextArea::Result TextArea::key(const long code, const long shift,
                               const Rules& rules, const Measure& measure) {
    const bool extend = (shift & 1) != 0;
    const bool word = (shift & 2) != 0;
    const auto line_at = [&](const std::vector<Line>& all) {
        std::size_t index = 0;
        while (index + 1U < all.size() && all[index + 1U].begin <= caret_) {
            ++index;
        }
        return index;
    };
    const auto vertical = [&](const long step) {
        const auto all = lines(measure, rules.width);
        const std::size_t now = line_at(all);
        int column = column_;
        if (column < 0) {
            column = 0;
            for (std::size_t i = all[now].begin; i < caret_; ++i) {
                column += measure(text_[i]);
            }
        }
        const auto wanted = static_cast<std::size_t>(
            std::clamp(static_cast<long>(now) + step, 0L,
                       static_cast<long>(all.size()) - 1L));
        std::size_t place = all[wanted].begin;
        int used = 0;
        while (place < all[wanted].end) {
            const int next = measure(text_[place]);
            if (used + next / 2 >= column) {
                break;
            }
            used += next;
            ++place;
        }
        move_to(place, extend);
        column_ = column;
        return Result::moved;
    };
    switch (code) {
        case 37: {  // Left
            if (!extend && first() != last() && !word) {
                move_to(first(), false);
                return Result::moved;
            }
            std::size_t place = before(caret_);
            while (word && place > 0U &&
                   !(is_word(text_[place]) && !is_word(text_[place - 1U]))) {
                --place;
            }
            move_to(place, extend);
            return Result::moved;
        }
        case 39: {  // Right
            if (!extend && first() != last() && !word) {
                move_to(last(), false);
                return Result::moved;
            }
            std::size_t place = after(caret_);
            while (word && place < text_.size() &&
                   !(is_word(text_[place]) && !is_word(text_[place - 1U]))) {
                ++place;
            }
            move_to(place, extend);
            return Result::moved;
        }
        case 38:
            return rules.multi_line ? vertical(-1)
                                    : key(37, shift & 1, rules, measure);
        case 40:
            return rules.multi_line ? vertical(1)
                                    : key(39, shift & 1, rules, measure);
        case 33:
        case 34:
            if (!rules.multi_line) {
                return Result::ignored;
            }
            return vertical(code == 33 ? -static_cast<long>(rules.page)
                                       : static_cast<long>(rules.page));
        case 35:
        case 36: {
            std::size_t place = code == 36 ? 0U : text_.size();
            if (rules.multi_line && !word) {
                const auto all = lines(measure, rules.width);
                const Line& line = all[line_at(all)];
                place = code == 36 ? line.begin : line.end;
            }
            move_to(place, extend);
            return Result::moved;
        }
        case 46:  // Delete
            if (rules.locked) {
                return Result::moved;
            }
            if (first() == last() && caret_ == text_.size()) {
                return Result::moved;
            }
            remember();
            if (first() != last()) {
                erase(first(), last());
            } else {
                erase(caret_, after(caret_));
            }
            return Result::changed;
        default:
            return Result::ignored;
    }
}

TextArea::Result TextArea::insert(const std::u32string& text,
                                  const Rules& rules) {
    if (rules.locked) {
        return Result::moved;
    }
    std::u32string wanted;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char32_t c = text[i];
        if (c == U'\r' || c == U'\n') {
            if (!rules.multi_line) {
                break;  // a text box of one line takes the first
            }
            wanted += U"\r\n";
            if (c == U'\r' && i + 1U < text.size() && text[i + 1U] == U'\n') {
                ++i;
            }
        } else if (c != 0U) {
            wanted.push_back(c);
        }
    }
    if (rules.limit != 0U) {
        const std::size_t kept = units(text_, text_.size()) -
                                 static_cast<std::size_t>(selection().second);
        std::size_t room = rules.limit > kept ? rules.limit - kept : 0U;
        std::size_t take = 0;
        while (take < wanted.size() &&
               room >= (wanted[take] > 0xFFFFU ? 2U : 1U)) {
            room -= wanted[take] > 0xFFFFU ? 2U : 1U;
            ++take;
        }
        wanted.resize(take);
    }
    if (wanted.empty() && first() == last()) {
        return Result::moved;
    }
    remember();
    erase(first(), last());
    text_.insert(caret_, wanted);
    caret_ += wanted.size();
    anchor_ = caret_;
    return Result::changed;
}

TextArea::Result TextArea::backspace(const Rules& rules) {
    if (rules.locked || (first() == last() && caret_ == 0U)) {
        return Result::moved;
    }
    remember();
    if (first() != last()) {
        erase(first(), last());
    } else {
        erase(before(caret_), caret_);
    }
    return Result::changed;
}

TextArea::Result TextArea::undo(const Rules& rules) {
    if (rules.locked || !can_undo_) {
        return Result::moved;
    }
    std::swap(text_, old_text_);
    std::swap(caret_, old_caret_);
    caret_ = std::min(caret_, text_.size());
    anchor_ = caret_;
    return Result::changed;
}

}  // namespace wfc::ui::drawn
