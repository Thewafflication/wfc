// The child forms of an MDI form in the drawn host. They have no window of
// the window manager: the host draws their frames and moves them itself.

#include <algorithm>
#include <cmath>

#include "drawn_host.hpp"
#include "drawn_look.hpp"

namespace wfc::ui {

using namespace drawn;

namespace {

constexpr int kCaption = 23;  // what form_place says of a frame
constexpr int kButton = 21;   // the breadth of a button of the title bar
constexpr int kIconic = 160;  // of a minimized child

// The breadth of the frame at each side.
[[nodiscard]] int edge_of(const FormFrame& frame) {
    switch (frame.border_style) {
        case 0:
            return 0;
        case 2:
        case 5:
            return 8;
        default:
            return frame.caption || frame.border_style == 3 ? 3 : 1;
    }
}
[[nodiscard]] int caption_of_frame(const FormFrame& frame) {
    return frame.border_style != 0 && frame.caption ? kCaption : 0;
}

}  // namespace

bool DrawnHost::is_child(const Window& window) {
    return is_form(window) && window.parent != kNoWindow;
}

// The MDI child a window is in, or is.
WindowId DrawnHost::child_of(WindowId window) const {
    while (const Window* entry = find(window)) {
        if (is_child(*entry)) {
            return window;
        }
        window = entry->parent;
    }
    return kNoWindow;
}

// The children that show, the active one last.
std::vector<WindowId> DrawnHost::mdi_children(const WindowId form) const {
    std::vector<WindowId> out;
    if (const Window* entry = find(form);
        entry == nullptr || entry->kind != "MDIForm") {
        return out;
    }
    for (const WindowId id : children(form)) {
        if (is_form(*find(id))) {
            out.push_back(id);
        }
    }
    return out;
}
WindowId DrawnHost::active_child(const WindowId form) const {
    const auto all = mdi_children(form);
    return all.empty() ? kNoWindow : all.back();
}

// Whose menus are on the bar of a form: the active child's, if it has any.
WindowId DrawnHost::menu_owner(const WindowId form) const {
    const WindowId child = active_child(form);
    return child != kNoWindow && !menu_items(child).empty() ? child : form;
}

// The room of the children in the picture of the MDI form.
Box DrawnHost::mdi_room(const Window& form, const Box& inside) {
    const Rect& area = form.mdi_area;
    const int left = inside.left + px(area.left);
    const int top = inside.top + px(area.top);
    return Box{left + 2, top + 2, left + px(area.width) - 2,
               top + px(area.height) - 2};
}

// The frame of a child and its client area. `room` is that of the children.
std::pair<Box, Box> DrawnHost::child_boxes(const Window& child,
                                           const Box& room) {
    const int edge = edge_of(child.frame);
    const int caption = caption_of_frame(child.frame);
    if (child.state == 1) {
        // Only a title, in a row at the bottom.
        const int left = room.left + child.icon_place % 8 * kIconic;
        const int top = room.bottom - 29 * (child.icon_place / 8 + 1);
        const Box whole{left, top, left + kIconic, top + 29};
        return {whole, Box{whole.left, whole.bottom, whole.left, whole.bottom}};
    }
    const int left = room.left + px(child.bounds.left);
    const int top = room.top + px(child.bounds.top);
    const int width = std::max(px(child.bounds.width), 0);
    const int height = std::max(px(child.bounds.height), 0);
    const Box inside{left + edge, top + edge + caption, left + edge + width,
                     top + edge + caption + height};
    return {Box{left, top, inside.right + edge, inside.bottom + edge}, inside};
}

// The buttons of the title bar from the right: 'x' closes, 'm' maximizes or
// restores, 'i' minimizes.
std::vector<std::pair<char, Box>> DrawnHost::frame_buttons(const Window& child,
                                                           const Box& whole) {
    std::vector<std::pair<char, Box>> out;
    const FormFrame& frame = child.frame;
    if (caption_of_frame(frame) == 0 || !frame.control_box) {
        return out;
    }
    const int edge = edge_of(frame);
    int right = whole.right - edge;
    const auto add = [&](const char what) {
        out.emplace_back(what, Box{right - kButton, whole.top + edge, right,
                                   whole.top + edge + kCaption - 4});
        right -= kButton + 2;
    };
    add('x');
    const bool fixed = frame.border_style == 3 || frame.border_style == 4 ||
                       frame.border_style == 5;
    if (!fixed && frame.max_button) {
        add('m');
    }
    if (!fixed && frame.min_button) {
        add('i');
    }
    return out;
}

// The buttons of a maximized child stand on the menu bar.
std::vector<std::pair<char, Box>> DrawnHost::bar_buttons(
    const WindowId form) const {
    std::vector<std::pair<char, Box>> out;
    const Window* const child = find(active_child(form));
    if (child == nullptr || child->state != 2) {
        return out;
    }
    int right = px(find(form)->bounds.width) - 2;
    for (const char what : {'x', 'm', 'i'}) {
        out.emplace_back(what, Box{right - kButton, 2, right, kMenuRow - 2});
        right -= kButton;
    }
    return out;
}

void DrawnHost::paint_frame_button(Canvas& canvas, const Box& box,
                                   const char what, const bool restores) {
    canvas.fill(box, kFace);
    canvas.edge(box, false);
    const int x = (box.left + box.right) / 2;
    const int y = (box.top + box.bottom) / 2;
    if (what == 'x') {
        for (int at = -3; at <= 3; ++at) {
            canvas.fill(Box{x + at, y + at, x + at + 2, y + at + 1}, kText);
            canvas.fill(Box{x + at, y - at, x + at + 2, y - at + 1}, kText);
        }
    } else if (what == 'i') {
        canvas.fill(Box{x - 4, y + 2, x + 3, y + 4}, kText);
    } else if (restores) {
        canvas.rim(Box{x - 2, y - 4, x + 5, y + 2}, kText, kText);
        const Box front{x - 5, y - 1, x + 2, y + 5};
        canvas.fill(front, kFace);
        canvas.rim(front, kText, kText);
    } else {
        const Box square{x - 5, y - 4, x + 5, y + 5};
        canvas.rim(square, kText, kText);
        canvas.fill(Box{square.left, square.top, square.right, square.top + 2},
                    kText);
    }
}

void DrawnHost::paint_child(Canvas& canvas, const Hit& hit) const {
    const Window& child = *find(hit.window);
    const FormFrame& frame = child.frame;
    if (frame.border_style == 0) {
        return;
    }
    const bool active = active_child(child.parent) == hit.window;
    const Box& whole = hit.whole;
    canvas.fill(whole, kFace);
    canvas.edge(whole, false);
    const int edge = child.state == 1 ? 3 : edge_of(frame);
    const int caption = caption_of_frame(frame);
    if (caption > 0) {
        const Box title{whole.left + edge, whole.top + edge, whole.right - edge,
                        whole.top + edge + caption - 2};
        canvas.fill(title, active ? kChosen : kShade);
        const auto buttons = frame_buttons(child, whole);
        const Font font = font_of(FontSpec{});
        const int end =
            buttons.empty() ? title.right : buttons.back().second.left - 2;
        const Box clip{title.left, title.top, end, title.bottom};
        canvas.clip(common(hit.area, clip));
        canvas.text(title.left + 5,
                    (title.top + title.bottom - font.height()) / 2,
                    decode_utf8(child.text), font, kField);
        canvas.clip(hit.area);
        for (const auto& [what, box] : buttons) {
            paint_frame_button(canvas, box, what, child.state != 0);
        }
    }
    canvas.clip(common(hit.area, hit.inside));
}

// The title of the MDI form tells which child is maximized.
void DrawnHost::retitle(const WindowId form) {
    const Window* const entry = find(form);
    if (entry == nullptr || entry->native == 0) {
        return;
    }
    const Window* const child = find(active_child(form));
    display_->title(entry->native,
                    child != nullptr && child->state == 2
                        ? entry->text + " - [" + child->text + ']'
                        : entry->text);
}

// Gives a child the size its state asks for.
void DrawnHost::place_child(const WindowId window) {
    Window& child = *find(window);
    const Window& form = *find(child.parent);
    Rect now = child.bounds;
    if (child.state == 2) {
        // Its client area fills the room; the frame is outside of it.
        const double edge = edge_of(child.frame) * 15.0;
        now = Rect{-edge, -edge - caption_of_frame(child.frame) * 15.0,
                   std::max(form.mdi_area.width - 60.0, 0.0),
                   std::max(form.mdi_area.height - 60.0, 0.0)};
    } else if (child.state == 0) {
        now = child.normal;
    }
    const bool other =
        now.width != child.bounds.width || now.height != child.bounds.height;
    child.bounds = now;
    if (other && child.visible) {
        child_resized(window);
    }
    changed(window);
}

void DrawnHost::child_resized(const WindowId window) {
    std::erase_if(queue_, [&](const UiEvent& queued) {
        return queued.window == window && queued.name == "Resize";
    });
    queue_.push_back(UiEvent{window, "Resize", {}});
}

void DrawnHost::set_child_state(const WindowId window, const int state) {
    Window& child = *find(window);
    if (child.state == state) {
        return;
    }
    if (child.state == 0) {
        child.normal = child.bounds;
    }
    child.state = state;
    if (state == 1) {
        // The first free place at the bottom.
        child.icon_place = 0;
        const auto taken = [&] {
            for (const auto& [id, other] : windows_) {
                if (id != window && other.parent == child.parent &&
                    is_form(other) && other.state == 1 &&
                    other.icon_place == child.icon_place) {
                    return true;
                }
            }
            return false;
        };
        while (taken()) {
            ++child.icon_place;
        }
        child_resized(window);
    }
    place_child(window);
    retitle(child.parent);
}

// Brings a child to the front, which makes it the active one.
void DrawnHost::raise_child(const WindowId window) {
    const WindowId form = find(window)->parent;
    const WindowId before = active_child(form);
    if (before == window) {
        return;
    }
    Window& child = *find(window);
    child.order = ++last_order_;
    // While one is maximized, the one that comes to the front is too.
    if (Window* const last = find(before);
        last != nullptr && last->state == 2 && child.visible) {
        set_child_state(before, 0);
        set_child_state(window, 2);
    }
    retitle(form);
    changed(form);
}

// The active child is gone: the next one takes over.
void DrawnHost::next_child(const WindowId form, const bool zoomed) {
    const WindowId next = active_child(form);
    if (next != kNoWindow) {
        if (zoomed) {
            set_child_state(next, 2);
        }
        activate_child(next);
    }
    if (form != kNoWindow) {
        retitle(form);
    }
}

// The user goes to a child: the control that had the focus there gets it.
void DrawnHost::activate_child(const WindowId window) {
    raise_child(window);
    const auto last = last_focus_.find(window);
    const bool known =
        last != last_focus_.end() && find(last->second) != nullptr;
    queue_.push_back(UiEvent{known ? last->second : window, "UserFocus", {}});
}

void DrawnHost::set_mdi_client(const WindowId window, const Rect& area) {
    Window* const form = find(window);
    if (form == nullptr) {
        return;
    }
    form->mdi_area = area;
    for (const WindowId id : mdi_children(window)) {
        if (find(id)->state == 2) {
            place_child(id);
        }
    }
    changed(window);
}

void DrawnHost::arrange(const WindowId mdi_form, const long mode) {
    const Window* const form = find(mdi_form);
    if (form == nullptr || mode < 0 || mode > 2) {
        return;  // (minimized children are always in their row)
    }
    std::vector<WindowId> open;
    for (const WindowId id : mdi_children(mdi_form)) {
        if (find(id)->state == 2) {
            set_child_state(id, 0);
        }
        if (find(id)->state == 0) {
            open.push_back(id);
        }
    }
    const int count = static_cast<int>(open.size());
    const int width = px(form->mdi_area.width) - 4;
    const int height = px(form->mdi_area.height) - 4;
    const auto put = [&](const WindowId id, const Box& box) {
        Window& child = *find(id);
        const int edges = 2 * edge_of(child.frame);
        const bool fixed =
            child.frame.border_style != 2 && child.frame.border_style != 5;
        child.normal = Rect{box.left * 15.0, box.top * 15.0,
                            fixed ? child.bounds.width
                                  : std::max(box.width() - edges, 0) * 15.0,
                            fixed ? child.bounds.height
                                  : std::max(box.height() - edges -
                                                 caption_of_frame(child.frame),
                                             0) *
                                        15.0};
        place_child(id);
    };
    if (mode == 0) {
        for (int i = 0; i < count; ++i) {
            const int at = i % 8 * (kCaption + 3);
            put(open[static_cast<std::size_t>(i)],
                Box{at, at, at + width * 3 / 4, at + height * 3 / 4});
        }
        return;
    }
    // The active one first; up to three in one row or column, else a grid.
    std::reverse(open.begin(), open.end());
    const int lines =
        count <= 3 ? 1
                   : static_cast<int>(std::sqrt(static_cast<double>(count)));
    int next = 0;
    for (int line = 0; line < lines && count > 0; ++line) {
        const int in_line = count / lines + (line >= lines - count % lines);
        for (int i = 0; i < in_line; ++i) {
            const auto part = [](const int whole, const int at, const int of) {
                return whole * at / of;
            };
            const bool rows = mode == 1;  // one below the other
            const Box box =
                rows ? Box{part(width, line, lines), part(height, i, in_line),
                           part(width, line + 1, lines),
                           part(height, i + 1, in_line)}
                     : Box{part(width, i, in_line), part(height, line, lines),
                           part(width, i + 1, in_line),
                           part(height, line + 1, lines)};
            put(open[static_cast<std::size_t>(next++)], box);
        }
    }
}

// What a button of a frame, or of the menu bar, does.
void DrawnHost::frame_action(const WindowId window, const char what) {
    const int state = find(window)->state;
    if (what == 'x') {
        queue_.push_back(UiEvent{window, "Close", {}});
    } else if (what == 'm') {
        set_child_state(window, state != 0 ? 0 : 2);
    } else {
        set_child_state(window, state == 1 ? 0 : 1);
    }
}

// A press on a child. True: it was on the frame, which takes the mouse.
bool DrawnHost::press_child(const Hit& hit, const DisplayEvent& event) {
    Window& child = *find(hit.window);
    if (active_child(child.parent) != hit.window || !focus_in(hit.window)) {
        activate_child(hit.window);
    }
    if (hit.inside.holds(event.x, event.y)) {
        return false;
    }
    if (event.button != 1) {
        return true;
    }
    frame_drag_ = {};
    for (const auto& [what, box] : frame_buttons(child, hit.whole)) {
        if (box.holds(event.x, event.y)) {
            frame_drag_.button = what;
        }
    }
    const auto now = Clock::now();
    const bool again = frame_clicked_ == hit.window &&
                       now - frame_clicked_at_ < std::chrono::milliseconds(500);
    frame_clicked_ = again ? kNoWindow : hit.window;
    frame_clicked_at_ = now;
    const int edge = edge_of(child.frame);
    const bool title = event.y >= hit.whole.top + edge &&
                       event.y < hit.whole.top + edge + kCaption;
    if (frame_drag_.button == 0 && again && title &&
        (child.state != 0 || child.frame.max_button)) {
        frame_action(hit.window, child.state == 1 ? 'i' : 'm');
        return true;
    }
    frame_drag_.window = hit.window;
    frame_drag_.x = event.x;
    frame_drag_.y = event.y;
    frame_drag_.start = child.bounds;
    if (frame_drag_.button == 0) {
        const bool sizable =
            child.state == 0 &&
            (child.frame.border_style == 2 || child.frame.border_style == 5);
        const int corner = 16;
        const Box& whole = hit.whole;
        if (sizable && !(title && event.x >= whole.left + edge &&
                         event.x < whole.right - edge)) {
            frame_drag_.across = event.x < whole.left + corner     ? -1
                                 : event.x >= whole.right - corner ? 1
                                                                   : 0;
            frame_drag_.down = event.y < whole.top + corner       ? -1
                               : event.y >= whole.bottom - corner ? 1
                                                                  : 0;
        }
        frame_drag_.moves = frame_drag_.across == 0 && frame_drag_.down == 0 &&
                            child.state == 0 && child.frame.moveable;
    }
    return true;
}

// The mouse moves or lets go while the frame of a child is held.
void DrawnHost::drag_child(const DisplayEvent& event) {
    const FrameDrag held = frame_drag_;
    Window* const child = find(held.window);
    if (child == nullptr) {
        frame_drag_ = {};
        return;
    }
    if (event.kind == DisplayEvent::Kind::release) {
        frame_drag_ = {};
        if (held.button != 0) {
            for (const Hit& hit : layout(form_of(held.window))) {
                if (hit.window != held.window) {
                    continue;
                }
                for (const auto& [what, box] :
                     frame_buttons(*child, hit.whole)) {
                    if (what == held.button && box.holds(event.x, event.y)) {
                        frame_action(held.window, what);
                        return;
                    }
                }
            }
        }
        return;
    }
    const double x = (event.x - held.x) * 15.0;
    const double y = (event.y - held.y) * 15.0;
    Rect now = held.start;
    if (held.moves) {
        now.left += x;
        now.top += y;
    } else if (held.across != 0 || held.down != 0) {
        constexpr double kLeast = 1500.0;
        const double wide =
            std::max(now.width + held.across * x, std::min(kLeast, now.width));
        const double high = std::max(now.height + held.down * y, 0.0);
        now.left += held.across < 0 ? now.width - wide : 0.0;
        now.top += held.down < 0 ? now.height - high : 0.0;
        now.width = wide;
        now.height = high;
    } else {
        return;
    }
    const bool sized =
        now.width != child->bounds.width || now.height != child->bounds.height;
    child->bounds = now;
    child->normal = now;
    if (sized) {
        child_resized(held.window);
    }
    changed(held.window);
}

// Whether the focus is on a child form or inside it.
bool DrawnHost::focus_in(const WindowId child) const {
    return focus_ != kNoWindow && child_of(focus_) == child;
}

// Ctrl+F4 closes the active child, Ctrl+F6 and Ctrl+Tab go to the next one.
bool DrawnHost::mdi_key(const WindowId form, const DisplayEvent& event) {
    const auto all = mdi_children(form);
    if (all.empty() || (event.shift & 2) == 0 || (event.shift & 4) != 0) {
        return false;
    }
    if (event.code == 115) {
        queue_.push_back(UiEvent{all.back(), "Close", {}});
        return true;
    }
    if (event.code != 117 && event.code != 9) {
        return false;
    }
    if (all.size() > 1U) {
        if ((event.shift & 1) != 0) {
            activate_child(all[all.size() - 2U]);
        } else {
            find(all.back())->order = --next_order_;
            changed(form);
            const WindowId next = all.front();
            if (find(all.back())->state == 2) {
                set_child_state(all.back(), 0);
                set_child_state(next, 2);
            }
            activate_child(next);
        }
    }
    return true;
}

// ----- The menu that lists the children -------------------------------------

void DrawnHost::set_menu_window_list(const WindowId menu, const bool list) {
    if (Window* const entry = find(menu)) {
        entry->window_list = list;
    }
}

void DrawnHost::list_children(const WindowId menu) {
    const Window* const entry = find(menu);
    if (entry == nullptr || !entry->window_list) {
        return;
    }
    std::erase_if(windows_, [&](const auto& other) {
        return other.second.parent == menu && other.second.listed != 0;
    });
    // In the order they were made.
    const WindowId form = form_of(menu);
    const WindowId active = active_child(form);
    auto all = mdi_children(form);
    std::sort(all.begin(), all.end());
    const auto add = [&](const std::string& text, const WindowId child) {
        Window item;
        item.kind = "Menu";
        item.parent = menu;
        item.visible = true;
        item.text = text;
        item.listed = child;
        item.value = child == active ? 1 : 0;
        windows_.emplace(next_id_++, std::move(item));
    };
    if (!all.empty() && !menu_items(menu).empty()) {
        add("-", all.front());
    }
    int number = 0;
    for (const WindowId child : all) {
        if (++number > 9) {
            break;
        }
        std::string title;
        for (const char letter : find(child)->text) {
            title += letter;
            if (letter == '&') {
                title += '&';
            }
        }
        add('&' + std::to_string(number) + ' ' + title, child);
    }
}

}  // namespace wfc::ui
