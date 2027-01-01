// The keyboard, the mouse and the timers of the drawn host.

#include <algorithm>
#include <array>

#include "../interpreter/vb_text.hpp"
#include "drawn_host.hpp"
#include "drawn_look.hpp"

namespace wfc::ui {

using namespace drawn;

namespace {

constexpr auto kDoubleClick = std::chrono::milliseconds(500);

// What a control does not get while a control key is meant for the form.
[[nodiscard]] bool takes_focus(const std::string& kind) {
    return kind != "Label" && kind != "Image" && kind != "Frame" &&
           kind != "Form" && kind != "MDIForm";
}

}  // namespace

// ----- Keys -----------------------------------------------------------------

UiHost::KeyResult DrawnHost::control_key(const WindowId window, const long code,
                                         const long shift, const long ascii) {
    Window* entry = find(window);
    if (entry == nullptr || !entry->enabled) {
        return KeyResult::ignored;
    }
    const std::string& kind = entry->kind;
    if (kind == "OptionButton") {
        if (ascii == 0 && code >= 37 && code <= 40) {
            next_option(window, code == 39 || code == 40);
            return KeyResult::handled;
        }
        return KeyResult::ignored;
    }
    if (kind == "HScrollBar" || kind == "VScrollBar") {
        return ascii == 0 ? scroll_key(window, *entry, code)
                          : KeyResult::ignored;
    }
    if (entry->common != nullptr && kind != "ComboBox") {
        for (const Hit& hit : layout(form_of(window))) {
            if (hit.window == window) {
                return common_key(window, *entry, hit.whole, code, shift,
                                  ascii);
            }
        }
        return KeyResult::ignored;
    }
    const bool combo = kind == "ComboBox" || kind == "DriveListBox";
    if (kind == "ListBox" || kind == "DirListBox" || kind == "FileListBox" ||
        (combo && (entry->drop_list || kind == "DriveListBox" ||
                   (ascii == 0 && (code == 38 || code == 40 || code == 115 ||
                                   code == 33 || code == 34))))) {
        return list_key(window, *entry, code, shift, ascii);
    }
    if (kind != "TextBox" && kind != "ComboBox") {
        return KeyResult::ignored;
    }
    Box whole;
    for (const Hit& hit : layout(form_of(window))) {
        if (hit.window == window) {
            whole = hit.whole;
        }
    }
    const KeyResult result = text_key(*entry, whole, code, shift, ascii);
    if (result != KeyResult::ignored) {
        entry->follow = true;
        changed(window);
    }
    return result;
}

UiHost::KeyResult DrawnHost::text_key(Window& entry, const Box& whole,
                                      const long code, const long shift,
                                      const long ascii) {
    using Result = TextArea::Result;
    const TextFlow flow = flow_of(entry, whole);
    TextArea::Rules rules;
    rules.multi_line = entry.multi_line;
    rules.locked = entry.edit.locked;
    rules.limit = static_cast<std::size_t>(std::max(entry.edit.max_length, 0L));
    rules.width = entry.multi_line && (entry.bars & 1) == 0
                      ? std::max(flow.inside.width(), 1)
                      : 0;
    rules.page = static_cast<std::size_t>(flow.rows);
    const bool secret = !entry.edit.password_char.empty();
    const auto copy = [&] {
        if (!secret && display_ != nullptr &&
            entry.area.first() != entry.area.last()) {
            display_->set_clipboard(entry.area.selected());
        }
    };
    const auto paste = [&] {
        return display_ == nullptr
                   ? Result::moved
                   : entry.area.insert(decode_utf8(display_->clipboard()),
                                       rules);
    };
    Result result = Result::ignored;
    if (ascii == 0) {
        const bool control = (shift & 2) != 0;
        if (control && (code == 'C' || code == 45)) {
            copy();
            result = Result::moved;
        } else if ((control && code == 'X') || (shift == 1 && code == 46)) {
            copy();
            result = secret || rules.locked ? Result::moved
                     : entry.area.first() != entry.area.last()
                         ? entry.area.backspace(rules)
                         : Result::moved;
        } else if ((control && code == 'V') || (shift == 1 && code == 45)) {
            result = paste();
        } else if (control && code == 'Z') {
            result = entry.area.undo(rules);
        } else if (control && code == 'A') {
            entry.area.select_all();
            result = Result::moved;
        } else if (code == 13 && entry.multi_line) {
            return KeyResult::handled;  // the KeyPress breaks the line
        } else if ((shift & 4) == 0) {
            result = entry.area.key(code, shift, rules,
                                    measure_of(entry, flow.font));
        }
    } else if (ascii == 8) {
        result = entry.area.backspace(rules);
    } else if (ascii == 13 || ascii == 10) {
        if (!entry.multi_line) {
            return KeyResult::ignored;
        }
        result = entry.area.insert(U"\r\n", rules);
    } else if (ascii == 9 || ascii >= 32) {
        // The program may have changed the character in KeyPress; if not, it
        // is the one typed, which the ANSI code may not be able to say.
        char32_t character = static_cast<char32_t>(
            wfc::detail::ansi_to_unicode(static_cast<unsigned char>(ascii)));
        if (typed_ != 0U && ascii == typed_ansi_) {
            character = typed_;
        }
        result = entry.area.insert(std::u32string(1, character), rules);
    }
    if (result == Result::changed) {
        entry.text = entry.area.utf8();
        return KeyResult::text_changed;
    }
    return result == Result::moved ? KeyResult::handled : KeyResult::ignored;
}

UiHost::KeyResult DrawnHost::list_key(const WindowId window, Window& list,
                                      const long code, const long shift,
                                      const long ascii) {
    const bool combo = list.kind == "ComboBox" || list.kind == "DriveListBox";
    const long count = static_cast<long>(list.items.size());
    if (combo && ascii == 0 && (code == 115 || (code == 40 && shift == 4))) {
        open_list(window);
        return KeyResult::handled;
    }
    if (count == 0) {
        return KeyResult::ignored;
    }
    const long current = list.selection;
    long next = current;
    const long page = std::max(
        (px(list.bounds.height) - 4) / std::max(font_of(list.font).height(), 1),
        1);
    if (ascii > 32) {
        const auto lower = [](const char32_t c) {
            return c >= U'A' && c <= U'Z' ? c + 32U : c;
        };
        const char32_t wanted = lower(static_cast<char32_t>(
            wfc::detail::ansi_to_unicode(static_cast<unsigned char>(ascii))));
        for (long step = 1; step <= count; ++step) {
            const long at = (std::max(current, -1L) + step) % count;
            const auto item =
                decode_utf8(list.items[static_cast<std::size_t>(at)]);
            if (!item.empty() && lower(item.front()) == wanted) {
                next = at;
                break;
            }
        }
    } else if (ascii != 0 || shift != 0) {
        return KeyResult::ignored;
    } else if (code == 38 || (code == 37 && !combo)) {
        next = std::max(current - 1, 0L);
    } else if (code == 40 || (code == 39 && !combo)) {
        next = std::min(current + 1, count - 1);
    } else if (code == 33) {
        next = std::max(current - page, 0L);
    } else if (code == 34) {
        next = std::min(std::max(current, 0L) + page, count - 1);
    } else if (code == 36) {
        next = 0;
    } else if (code == 35) {
        next = count - 1;
    } else {
        return KeyResult::ignored;
    }
    if (next != current) {
        queue_.push_back(UiEvent{window, "UserSelect", {next}});
    }
    return KeyResult::handled;
}

// Max may be below Min; a change moves toward Max.
UiHost::KeyResult DrawnHost::scroll_key(const WindowId window,
                                        const Window& bar, const long code) {
    const long way = bar.maximum >= bar.minimum ? 1 : -1;
    const auto by = [&](const long amount) {
        queue_.push_back(
            UiEvent{window, "UserScrollBy", {static_cast<double>(amount)}});
        return KeyResult::handled;
    };
    const auto to = [&](const long value) {
        queue_.push_back(
            UiEvent{window, "UserScroll", {static_cast<double>(value)}});
        return KeyResult::handled;
    };
    switch (code) {
        case 37:
        case 38:
            return by(-way * bar.small_change);
        case 39:
        case 40:
            return by(way * bar.small_change);
        case 33:
            return by(-way * bar.large_change);
        case 34:
            return by(way * bar.large_change);
        case 36:
            return to(bar.minimum);
        case 35:
            return to(bar.maximum);
        default:
            return KeyResult::ignored;
    }
}

// The arrow keys go round the option buttons of a group.
void DrawnHost::next_option(const WindowId window, const bool forward) {
    std::vector<WindowId> group;
    for (const WindowId id : children(find(window)->parent)) {
        const Window& entry = *find(id);
        if (entry.kind == "OptionButton" && entry.enabled) {
            group.push_back(id);
        }
    }
    const auto at = std::find(group.begin(), group.end(), window);
    if (at == group.end() || group.size() < 2U) {
        return;
    }
    const auto index = static_cast<std::size_t>(at - group.begin());
    const std::size_t next =
        (index + (forward ? 1U : group.size() - 1U)) % group.size();
    queue_.push_back(UiEvent{group[next], "Click", {}});
}

void DrawnHost::key(const DisplayEvent& event) {
    using Kind = DisplayEvent::Kind;
    const WindowId form = form_at(event.window);
    if (event.kind == Kind::key && !popups_.empty() && popup_key(event)) {
        paint_popups();
        return;
    }
    if (form == kNoWindow || blocked(form)) {
        return;
    }
    const WindowId target =
        focus_ != kNoWindow && form_of(focus_) == form ? focus_ : form;
    if (event.kind == Kind::key_up) {
        if (event.code == 18 && menu_alone_ && !menu_titles(form).empty()) {
            // Alt alone, like F10, opens the first menu.
            open_title(form, menu_titles(form).front().first);
        }
        menu_alone_ = false;
        if (event.code != 0) {
            queue_.push_back(
                UiEvent{target, "KeyUp", {event.code, event.shift}});
        }
        return;
    }
    menu_alone_ = event.code == 18;
    if (mdi_key(form, event)) {
        return;
    }
    if (event.code == 121 && event.shift == 0 && !menu_titles(form).empty()) {
        open_title(form, menu_titles(form).front().first);
        return;
    }
    if ((event.shift & 4) != 0 && event.character > 32U) {
        // Alt and the letter of a title of the menu bar.
        const auto lower = [](const char32_t c) {
            return c >= U'A' && c <= U'Z' ? c + 32U : c;
        };
        for (const auto& [title, box] : menu_titles(form)) {
            const Caption caption = caption_of(find(title)->text);
            if (caption.access >= 0 &&
                lower(caption.text[static_cast<std::size_t>(caption.access)]) ==
                    lower(event.character)) {
                open_title(form, title);
                return;
            }
        }
    }
    if (event.code == 115 && event.shift == 4) {  // Alt+F4
        queue_.push_back(UiEvent{form, "Close", {}});
        return;
    }
    if (event.code != 0) {
        queue_.push_back(UiEvent{target, "KeyDown", {event.code, event.shift}});
    }
    long ascii = 0;
    if (event.code == 13 || event.code == 27 || event.code == 8 ||
        event.code == 9) {
        ascii = event.code;
    } else if ((event.shift & 2) != 0 && (event.shift & 4) == 0 &&
               event.code >= 'A' && event.code <= 'Z') {
        ascii = event.code - 'A' + 1;  // Ctrl+A is 1
    } else if (event.character >= 32U && (event.shift & 6) == 0) {
        ascii = static_cast<long>(wfc::detail::unicode_to_ansi(
            static_cast<std::uint32_t>(event.character)));
    } else if (event.character >= 32U && (event.shift & 6) == 6) {
        ascii = static_cast<long>(wfc::detail::unicode_to_ansi(
            static_cast<std::uint32_t>(event.character)));  // AltGr
    }
    if (ascii != 0) {
        // The host takes the character itself off again (next_event).
        queue_.push_back(UiEvent{
            target, "KeyPress", {ascii, static_cast<long>(event.character)}});
    }
}

// ----- The mouse ------------------------------------------------------------

void DrawnHost::press_on(const Hit& hit, const DisplayEvent& event) {
    Window& entry = *find(hit.window);
    const std::string& kind = entry.kind;
    const int edge = 2;
    if (takes_focus(kind)) {
        queue_.push_back(UiEvent{hit.window, "UserFocus", {}});
    }
    if (entry.common != nullptr && kind != "ComboBox") {
        press_common(hit, event);
        return;
    }
    if (kind == "TextBox" || (kind == "ComboBox" && !entry.drop_list &&
                              event.x < hit.whole.right - edge - kBar)) {
        if (entry.multi_line &&
            !text_box_inside(entry, hit.whole).holds(event.x, event.y)) {
            const TextFlow flow = flow_of(entry, hit.whole);
            const long most =
                std::max(static_cast<long>(flow.lines.size()) - flow.rows, 0L);
            if ((entry.bars & 2) != 0 && event.x >= flow.inside.right) {
                const int length = flow.inside.bottom - hit.whole.top - edge;
                const int at = event.y - hit.whole.top - edge;
                const long step = at < kBar             ? -1
                                  : at >= length - kBar ? 1
                                  : at < length / 2     ? -flow.rows
                                                        : flow.rows;
                entry.top = std::clamp(entry.top + step, 0L, most);
            } else if ((entry.bars & 1) != 0 && event.y >= flow.inside.bottom) {
                entry.scroll = std::max(
                    entry.scroll +
                        (event.x < hit.whole.left + hit.whole.width() / 2 ? -40
                                                                          : 40),
                    0);
            }
            captured_ = kNoWindow;
            return;
        }
        const std::size_t place = place_at(entry, hit.whole, event.x, event.y);
        if (double_click_) {
            // The word at the pointer.
            const auto& text = entry.area.text();
            std::size_t from = place;
            std::size_t to = place;
            while (from > 0U && text[from - 1U] > 32U) {
                --from;
            }
            while (to < text.size() && text[to] > 32U) {
                ++to;
            }
            while (to < text.size() && text[to] == U' ') {
                ++to;
            }
            entry.area.move_to(from, false);
            entry.area.move_to(to, true);
        } else {
            entry.area.move_to(place, (event.shift & 1) != 0);
        }
        return;
    }
    if (kind == "ComboBox" || kind == "DriveListBox") {
        open_list(hit.window);
        return;
    }
    if (kind == "ListBox" || kind == "DirListBox" || kind == "FileListBox") {
        const int row = std::max(font_of(entry.font).height(), 1);
        const long rows = std::max((hit.whole.height() - 4) / row, 1);
        const long count = static_cast<long>(entry.items.size());
        if (count > rows && event.x >= hit.whole.right - edge - kBar) {
            const Box track{hit.whole.right - edge - kBar, hit.whole.top + edge,
                            hit.whole.right - edge, hit.whole.bottom - edge};
            const Box thumb = scroll_thumb(
                track, false, static_cast<double>(count),
                static_cast<double>(rows), static_cast<double>(entry.top));
            if (thumb.holds(event.x, event.y)) {
                dragging_ = hit.window;
                drag_from_ = event.y;
                drag_value_ = entry.top;
                return;
            }
            const long step = event.y < track.top + kBar       ? -1
                              : event.y >= track.bottom - kBar ? 1
                              : event.y < thumb.top            ? -rows
                                                               : rows;
            entry.top = std::clamp(entry.top + step, 0L, count - rows);
            return;
        }
        const long index = entry.top + (event.y - hit.whole.top - edge) / row;
        if (index >= 0 && index < count) {
            const bool box = entry.check_list &&
                             event.x < hit.whole.left + 4 + std::min(row, 13);
            queue_.push_back(UiEvent{hit.window, "UserSelect", {index}});
            if (box) {
                queue_.push_back(UiEvent{hit.window, "UserCheck", {index}});
            }
        }
        return;
    }
    if (kind == "HScrollBar" || kind == "VScrollBar") {
        scroll_press(hit, event.x, event.y);
    }
}

void DrawnHost::scroll_press(const Hit& hit, const int x, const int y) {
    const Window& entry = *find(hit.window);
    const bool flat = entry.kind == "HScrollBar";
    const Box thumb = bar_thumb(entry, hit.whole);
    if (thumb.holds(x, y)) {
        dragging_ = hit.window;
        drag_from_ = flat ? x : y;
        drag_value_ = entry.value;
        return;
    }
    const int at = flat ? x - hit.whole.left : y - hit.whole.top;
    const int length = flat ? hit.whole.width() : hit.whole.height();
    const int end = std::min(kBar, length / 2);
    const int middle = thumb.empty() ? length / 2
                       : flat        ? thumb.left - hit.whole.left
                                     : thumb.top - hit.whole.top;
    static_cast<void>(scroll_key(hit.window, entry,
                                 at < end             ? 37
                                 : at >= length - end ? 39
                                 : at < middle        ? 33
                                                      : 34));
}

void DrawnHost::wheel_on(const Hit& hit, const int direction) {
    Window& entry = *find(hit.window);
    const long step = -3L * direction;
    if (entry.common != nullptr) {
        wheel_common(entry, hit.whole, step);
        return;
    }
    if (entry.kind == "TextBox" && entry.multi_line) {
        const TextFlow flow = flow_of(entry, hit.whole);
        entry.top = std::clamp(
            entry.top + step, 0L,
            std::max(static_cast<long>(flow.lines.size()) - flow.rows, 0L));
    } else if (entry.kind == "ListBox" || entry.kind == "DirListBox" ||
               entry.kind == "FileListBox") {
        entry.top = std::max(entry.top + step, 0L);  // the painting has the end
    } else if (entry.kind == "HScrollBar" || entry.kind == "VScrollBar") {
        static_cast<void>(
            scroll_key(hit.window, entry, direction > 0 ? 38 : 40));
    }
}

void DrawnHost::mouse(const DisplayEvent& event) {
    using Kind = DisplayEvent::Kind;
    if (!popups_.empty()) {
        captured_ = kNoWindow;  // the press that opened it is over
        popup_mouse(event);
        paint_popups();
        return;
    }
    const WindowId form = form_at(event.window);
    if (form == kNoWindow) {
        return;
    }
    if (blocked(form)) {
        if (event.kind == Kind::press && display_ != nullptr) {
            display_->beep();
            if (const Window* top = find(modal_.back());
                top != nullptr && top->native != 0) {
                display_->raise(top->native);
            }
        }
        return;
    }
    if (frame_drag_.window != kNoWindow && event.kind != Kind::press) {
        drag_child(event);
        return;
    }
    if (event.kind == Kind::press && event.y < bar_height(form)) {
        for (const auto& [what, box] : bar_buttons(form)) {
            if (box.holds(event.x, event.y) && event.button == 1) {
                frame_action(active_child(form), what);
                return;
            }
        }
        for (const auto& [title, box] : menu_titles(form)) {
            if (box.holds(event.x, event.y) && event.button == 1) {
                open_title(form, title);
                paint_popups();
            }
        }
        return;
    }
    const std::vector<Hit> hits = layout(form);
    const Hit* over = nullptr;
    for (const Hit& hit : hits) {
        if (hit.area.holds(event.x, event.y) && find(hit.window)->enabled) {
            over = &hit;  // a disabled control lets the mouse through
        }
    }
    if (over != nullptr && captured_ == kNoWindow && dragging_ == kNoWindow) {
        const WindowId child = child_of(over->window);
        for (const Hit& hit : hits) {
            if (hit.window == child &&
                (event.kind == Kind::press
                     ? press_child(hit, event)
                     : !hit.inside.holds(event.x, event.y))) {
                return;  // the frame of an MDI child
            }
        }
    }
    const Hit* target = over;
    if (captured_ != kNoWindow || dragging_ != kNoWindow) {
        const WindowId held = captured_ != kNoWindow ? captured_ : dragging_;
        target = nullptr;
        for (const Hit& hit : hits) {
            if (hit.window == held) {
                target = &hit;
            }
        }
    }
    if (target == nullptr) {
        if (event.kind == Kind::release) {
            captured_ = kNoWindow;
            dragging_ = kNoWindow;
        }
        return;
    }
    const WindowId window = target->window;
    Window& entry = *find(window);
    if (event.kind == Kind::wheel) {
        wheel_on(*target, event.button);
        changed(form);
        return;
    }
    const auto where = [&](const long buttons) {
        return std::vector<EventArgument>{
            buttons, event.shift, (event.x - target->inside.left) * 15.0,
            (event.y - target->inside.top) * 15.0};
    };
    if (event.kind == Kind::move) {
        if (over != nullptr) {
            if (Window& under = *find(over->window); under.common != nullptr) {
                const long hot = under.hot;
                hover_common(under, over->whole, event.x, event.y);
                if (under.hot != hot) {
                    changed(form);
                }
            }
            hover(form, over->window, event.x, event.y);
        }
        if (dragging_ != kNoWindow && entry.common != nullptr) {
            drag_common(window, entry, event.x, event.y);
            changed(form);
            return;
        }
        if (dragging_ != kNoWindow) {
            // The thumb follows the pointer.
            const bool flat = entry.kind == "HScrollBar";
            const bool list =
                entry.kind != "HScrollBar" && entry.kind != "VScrollBar";
            const int moved = (flat ? event.x : event.y) - drag_from_;
            const Box& box = target->whole;
            if (list) {
                const long rows =
                    std::max((box.height() - 4) /
                                 std::max(font_of(entry.font).height(), 1),
                             1);
                const long most =
                    std::max(static_cast<long>(entry.items.size()) - rows, 0L);
                const double room =
                    std::max(box.height() - 4 - 2 * kBar - 9, 1);
                entry.top = std::clamp(
                    drag_value_ + std::lround(static_cast<double>(moved) *
                                              static_cast<double>(most) / room),
                    0L, most);
            } else {
                const Box thumb = bar_thumb(entry, box);
                const int length = flat ? box.width() : box.height();
                const double room =
                    std::max(length - 2 * std::min(kBar, length / 2) -
                                 (flat ? thumb.width() : thumb.height()),
                             1);
                const double span = static_cast<double>(entry.maximum) -
                                    static_cast<double>(entry.minimum);
                const double low =
                    static_cast<double>(std::min(entry.minimum, entry.maximum));
                const double high =
                    static_cast<double>(std::max(entry.minimum, entry.maximum));
                const double value =
                    std::clamp(std::round(static_cast<double>(drag_value_) +
                                          moved * span / room),
                               low, high);
                if (value != static_cast<double>(entry.value)) {
                    queue_.push_back(UiEvent{window, "UserScroll", {value}});
                }
            }
            changed(form);
            return;
        }
        if (captured_ == window && entry.ole_source &&
            (event.buttons & 1) != 0 &&
            std::abs(event.x - clicked_x_) + std::abs(event.y - clicked_y_) >
                4) {
            captured_ = kNoWindow;
            queue_.push_back(UiEvent{window, "OleBegin", {}});
            return;
        }
        const bool inside = target->whole.holds(event.x, event.y);
        if (captured_ != kNoWindow && inside != pressed_inside_) {
            pressed_inside_ = inside;
            changed(form);
        }
        if (captured_ == window && (event.buttons & 1) != 0 &&
            (entry.kind == "TextBox" || entry.kind == "ComboBox") &&
            !double_click_) {
            entry.area.move_to(place_at(entry, target->whole, event.x, event.y),
                               true);
            entry.follow = true;
            changed(form);
        }
        if (captured_ == window && entry.month_from != 0) {
            month_drag(window, entry, target->whole, event.x, event.y);
            changed(form);
        }
        // Only the last of a run of moves counts.
        std::erase_if(queue_, [&](const UiEvent& queued) {
            return queued.window == window && queued.name == "MouseMove";
        });
        queue_.push_back(UiEvent{window, "MouseMove",
                                 where(static_cast<long>(event.buttons))});
        return;
    }
    changed(form);
    if (event.kind == Kind::press) {
        hide_tip();
        const auto now = Clock::now();
        double_click_ = event.button == 1 && clicked_ == window &&
                        now - clicked_at_ < kDoubleClick &&
                        std::abs(event.x - clicked_x_) < 5 &&
                        std::abs(event.y - clicked_y_) < 5;
        clicked_ = event.button == 1 && !double_click_ ? window : kNoWindow;
        clicked_at_ = now;
        clicked_x_ = event.x;
        clicked_y_ = event.y;
        captured_ = window;
        pressed_inside_ = true;
        // A calendar tells its dates after the press.
        const bool later = entry.kind == "MonthView";
        if (event.button == 1 && !later) {
            press_on(*target, event);
        }
        // VB raises DblClick in place of the second MouseDown.
        queue_.push_back(double_click_ && entry.kind != "CommandButton"
                             ? UiEvent{window, "DblClick", {}}
                             : UiEvent{window, "MouseDown",
                                       where(static_cast<long>(event.button))});
        if (event.button == 1 && later) {
            press_on(*target, event);
        }
        return;
    }
    // Released.
    if (drag_source_ != kNoWindow) {
        // The end of a drag of VB (DragMode): over which control?
        const WindowId source = std::exchange(drag_source_, kNoWindow);
        captured_ = kNoWindow;
        dragging_ = kNoWindow;
        pressed_inside_ = false;
        if (over != nullptr) {
            queue_.push_back(UiEvent{over->window,
                                     "DropOn",
                                     {static_cast<long>(source),
                                      (event.x - over->inside.left) * 15.0,
                                      (event.y - over->inside.top) * 15.0}});
        }
        return;
    }
    const bool inside = target->whole.holds(event.x, event.y);
    const bool held = captured_ == window;
    captured_ = kNoWindow;
    dragging_ = kNoWindow;
    pressed_inside_ = false;
    queue_.push_back(
        UiEvent{window, "MouseUp", where(static_cast<long>(event.button))});
    const std::string& kind = entry.kind;
    const bool lists = kind == "ListBox" || kind == "DirListBox" ||
                       kind == "FileListBox" || kind == "ComboBox" ||
                       kind == "DriveListBox" || kind == "HScrollBar" ||
                       kind == "VScrollBar" ||
                       (entry.common != nullptr && kind != "ProgressBar");
    if (held && inside && kind == "MonthView" && event.button != 4 &&
        !double_click_) {
        queue_.push_back(UiEvent{window, "Click", {}});
    }
    if (held && event.button == 1 && entry.common != nullptr) {
        release_common(*target, event.x, event.y, inside);
    }
    if (held && inside && event.button == 1 && !lists &&
        (!double_click_ || kind == "CommandButton")) {
        queue_.push_back(UiEvent{window, "Click", {}});
    }
    double_click_ = false;
}

// ----- The pointer ----------------------------------------------------------

void DrawnHost::hover(const WindowId form, const WindowId window, const int x,
                      const int y) {
    hover_x_ = x;
    hover_y_ = y;
    const Window& entry = *find(window);
    const NativeId native = find(form)->native;
    long shape = screen_pointer_ != 0 ? screen_pointer_ : entry.pointer;
    if (shape == 0 && (entry.kind == "TextBox" ||
                       (entry.kind == "ComboBox" && !entry.drop_list))) {
        shape = 3;
    }
    if (pointers_[native] != shape) {
        pointers_[native] = shape;
        display_->pointer(native, shape);
    }
    if (hovered_ != window) {
        hide_tip();
        hovered_ = window;
        tip_waits_ = !entry.tip.empty() || !entry.item_tip.empty();
    }
    if (tip_ == 0) {
        tip_due_ = Clock::now() + std::chrono::milliseconds(500);
    }
}

void DrawnHost::show_tip() {
    tip_waits_ = false;
    const Window* entry = find(hovered_);
    const Window* form = find(form_of(hovered_));
    if (entry == nullptr || form == nullptr || form->native == 0 ||
        (entry->tip.empty() && entry->item_tip.empty()) || !popups_.empty()) {
        return;
    }
    const Font font = font_of(FontSpec{});
    const auto text =
        decode_utf8(entry->item_tip.empty() ? entry->tip : entry->item_tip);
    const int width = font.width(text) + 8;
    const int height = font.height() + 5;
    const auto [left, top] = display_->origin(form->native);
    const auto [across, down] = display_->screen_size();
    const int x = std::clamp(left + hover_x_, 0, std::max(across - width, 0));
    int y = top + hover_y_ + 20;
    if (y + height > down) {
        y = top + hover_y_ - height - 4;
    }
    WindowStyle style;
    style.popup = true;
    style.takes_mouse = false;
    tip_ = display_->open(width, height, std::pair{x, y}, style);
    display_->show(tip_, true);
    Canvas canvas(width, height, 0xFFFFE1);
    canvas.rim(canvas.whole(), kGray, kGray);
    canvas.text(4, 2, text, font, kText);
    display_->present(tip_, canvas);
}

void DrawnHost::hide_tip() {
    if (tip_ != 0) {
        display_->close(std::exchange(tip_, 0));
    }
    tip_waits_ = false;
}

// ----- The loop -------------------------------------------------------------

void DrawnHost::read_events() {
    using Kind = DisplayEvent::Kind;
    if (display_ == nullptr) {
        return;
    }
    while (const auto event = display_->next()) {
        switch (event->kind) {
            case Kind::press:
            case Kind::release:
            case Kind::move:
            case Kind::wheel:
                mouse(*event);
                break;
            case Kind::key:
            case Kind::key_up:
                key(*event);
                break;
            default:
                window_event(*event);
                break;
        }
    }
}

// What the window manager did to a form.
void DrawnHost::window_event(const DisplayEvent& event) {
    using Kind = DisplayEvent::Kind;
    const WindowId form = form_at(event.window);
    if (form == kNoWindow) {
        return;
    }
    Window& entry = *find(form);
    const auto resized = [&] {
        changed(form);
        std::erase_if(queue_, [&](const UiEvent& queued) {
            return queued.window == form && queued.name == "Resize";
        });
        queue_.push_back(UiEvent{form, "Resize", {}});
    };
    switch (event.kind) {
        case Kind::paint:
            changed(form);
            break;
        case Kind::close:
            if (!blocked(form)) {
                queue_.push_back(UiEvent{form, "Close", {}});
            }
            break;
        case Kind::activate:
            if (!blocked(form) && !forms_.empty() && forms_.back() != form &&
                !entry.dialog) {
                raise_form(form);
                const auto last = last_focus_.find(form);
                const bool known =
                    last != last_focus_.end() && find(last->second) != nullptr;
                queue_.push_back(
                    UiEvent{known ? last->second : form, "UserFocus", {}});
            }
            break;
        case Kind::resize: {
            const int height = event.y - bar_height(form);
            if (px(entry.bounds.width) != event.x ||
                px(entry.bounds.height) != height) {
                entry.bounds.width = event.x * 15.0;
                entry.bounds.height = std::max(height, 0) * 15.0;
                resized();
            }
            break;
        }
        case Kind::moved:
            entry.bounds.left = event.x * 15.0;
            entry.bounds.top = event.y * 15.0;
            break;
        case Kind::state:
            if (entry.state != event.x) {
                entry.state = event.x;
                resized();
            }
            break;
        default:
            break;
    }
}

void DrawnHost::queue_timers() {
    const auto now = Clock::now();
    for (auto& [window, timer] : timers_) {
        if (timer.interval > 0 && timer.due <= now) {
            const bool waiting = std::any_of(
                queue_.begin(), queue_.end(),
                [&, id = window](const UiEvent& event) {
                    return event.window == id && event.name == "Timer";
                });
            if (!waiting) {
                queue_.push_back(UiEvent{window, "Timer", {}});
            }
            timer.due = now + std::chrono::milliseconds(timer.interval);
        }
    }
    if (wakes_[0].interval > 0 && wakes_[0].due <= now) {
        queue_.push_back(UiEvent{kNoWindow, "WfcWake", {}});
        wakes_[0].due = now + std::chrono::milliseconds(wakes_[0].interval);
    }
    if (wakes_[1].interval > 0 && wakes_[1].due <= now) {
        queue_.push_back(UiEvent{kNoWindow, "WfcExit", {}});
        wakes_[1].interval = 0;
    }
}

int DrawnHost::until_timer(int most) const {
    const auto now = Clock::now();
    const auto look = [&](const Timer& timer) {
        if (timer.interval > 0) {
            const auto left =
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    timer.due - now)
                    .count() +
                1;
            most = static_cast<int>(std::clamp<long long>(left, 0, most));
        }
    };
    for (const auto& [window, timer] : timers_) {
        look(timer);
    }
    look(wakes_[0]);
    look(wakes_[1]);
    if (tip_waits_) {
        look(Timer{1, tip_due_});
    }
    return most;
}

void DrawnHost::repaint() {
    if (display_ == nullptr) {
        return;
    }
    for (auto& [id, entry] : windows_) {
        if (entry.native != 0 && entry.visible && entry.dirty) {
            const int bar = bar_height(id);
            if (entry.kind == "MDIForm" && entry.shown_height != 0 &&
                entry.shown_bar != bar) {
                // The menus of another child: the window keeps its size.
                entry.bounds.height = std::max(
                    entry.bounds.height - (bar - entry.shown_bar) * 15.0, 0.0);
                queue_.push_back(UiEvent{id, "Resize", {}});
            }
            entry.shown_bar = bar;
            // The menu bar may have come or gone.
            const int height = px(entry.bounds.height) + bar_height(id);
            if (entry.shown_height != height) {
                if (entry.shown_height != 0) {
                    display_->size(entry.native,
                                   std::max(px(entry.bounds.width), 1),
                                   std::max(height, 1),
                                   entry.frame.border_style == 2 ||
                                       entry.frame.border_style == 5);
                }
                entry.shown_height = height;
            }
            entry.dirty = false;
            display_->present(entry.native, paint(id));
        }
    }
    if (!popups_.empty()) {
        paint_popups();
    }
}

void DrawnHost::pump() {
    read_events();
    repaint();
}
void DrawnHost::refresh_window(const WindowId window) {
    changed(window);
    if (Window* entry = find(window); entry != nullptr && entry->paints) {
        entry->exposed = true;  // the Paint event shows it
        return;
    }
    repaint();
}

void DrawnHost::set_paints(const WindowId window, const bool paints) {
    if (Window* entry = find(window)) {
        entry->paints = paints;
    }
}

void DrawnHost::expose(const WindowId window, const std::optional<Rect>& area,
                       const bool /*at_once*/) {
    if (Window* entry = find(window)) {
        entry->exposed = entry->exposed || !area.has_value() ||
                         (area->width > 0.0 && area->height > 0.0);
    }
}

WindowId DrawnHost::take_paint(const WindowId window) {
    for (auto& [id, entry] : windows_) {
        if ((window != kNoWindow && id != window) || !entry.paints ||
            !entry.exposed) {
            continue;
        }
        const Window* around = &entry;
        while (around != nullptr && around->visible) {
            around = find(around->parent);
        }
        if (around == nullptr) {  // it and all around it is visible
            entry.exposed = false;
            return id;
        }
    }
    return kNoWindow;
}

std::optional<Rect> DrawnHost::begin_paint(const WindowId window,
                                           const long background,
                                           const bool /*whole*/) {
    const Window* entry = find(window);
    if (entry == nullptr) {
        return std::nullopt;
    }
    DrawOp clear;
    clear.kind = "cls";
    clear.color = background;
    draw(window, clear);
    return Rect{0.0, 0.0, entry->bounds.width, entry->bounds.height};
}

void DrawnHost::end_paint(const WindowId window) {
    changed(window);
    repaint();
}

std::optional<UiEvent> DrawnHost::next_event(const bool wait) {
    while (true) {
        pump();
        if (queue_.empty() && popup_request_ == nullptr) {
            // Painting waits for everything but timers.
            if (const WindowId due = take_paint(kNoWindow); due != kNoWindow) {
                return UiEvent{due, "Paint", {}};
            }
        }
        if (queue_.empty()) {
            queue_timers();  // the last of all, as in Windows
        }
        if (tip_waits_ && tip_due_ <= Clock::now()) {
            show_tip();
        }
        if (!queue_.empty()) {
            UiEvent event = std::move(queue_.front());
            queue_.pop_front();
            if (event.name == "KeyPress") {
                typed_ = 0;
                if (event.arguments.size() == 2U) {
                    typed_ansi_ = std::get<long>(event.arguments[0]);
                    typed_ = static_cast<char32_t>(
                        std::get<long>(event.arguments[1]));
                    event.arguments.pop_back();
                }
            }
            if (const Window* entry = find(event.window);
                event.name == "UserSelect" && entry != nullptr &&
                entry->common != nullptr) {
                // An ImageCombo is told as the common controls are.
                event = UiEvent{
                    event.window,
                    "ComctlInput",
                    {std::string{"select"},
                     std::to_string(std::get<long>(event.arguments[0]) + 1)}};
            }
            return event;
        }
        if (!wait || exhausted() ||
            (popup_request_ != nullptr && popups_.empty())) {
            return std::nullopt;  // (the last: PopupMenu's menu has closed)
        }
        if (display_ != nullptr) {
            display_->wait(until_timer(1000));
        }
    }
}

long DrawnHost::text_position(const WindowId window, const double x,
                              const double y) const {
    const Window* entry = find(window);
    if (entry == nullptr || entry->kind != "TextBox") {
        return -1;
    }
    const Box whole{0, 0, px(entry->bounds.width), px(entry->bounds.height)};
    const std::size_t place = place_at(*entry, whole, px(x), px(y));
    return place >= entry->area.text().size() ? -1L : static_cast<long>(place);
}

}  // namespace wfc::ui
