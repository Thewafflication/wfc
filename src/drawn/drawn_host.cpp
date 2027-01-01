// The windows of the drawn host and what the program sets of them.

#include "drawn_host.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>

#include "drawn_look.hpp"

namespace wfc::ui {

using namespace drawn;

DrawnHost::DrawnHost(std::unique_ptr<Display> display)
    : display_(std::move(display)) {}

DrawnHost::~DrawnHost() {
    if (display_ != nullptr) {
        hide_tip();
        close_popups();
    }
}

DrawnHost::Window* DrawnHost::find(const WindowId window) {
    const auto found = windows_.find(window);
    return found == windows_.end() ? nullptr : &found->second;
}
const DrawnHost::Window* DrawnHost::find(const WindowId window) const {
    const auto found = windows_.find(window);
    return found == windows_.end() ? nullptr : &found->second;
}

bool DrawnHost::is_form(const Window& window) {
    return window.kind == "Form" || window.kind == "MDIForm";
}

WindowId DrawnHost::form_of(WindowId window) const {
    while (const Window* entry = find(window)) {
        if (entry->parent == kNoWindow) {
            return window;
        }
        window = entry->parent;
    }
    return kNoWindow;
}

WindowId DrawnHost::form_at(const NativeId native) const {
    for (const auto& [id, entry] : windows_) {
        if (entry.native != 0 && entry.native == native) {
            return id;
        }
    }
    return kNoWindow;
}

// While a modal form runs, the user reaches no other.
bool DrawnHost::blocked(const WindowId form) const {
    return !modal_.empty() && modal_.back() != form;
}

void DrawnHost::changed(const WindowId window) {
    if (Window* form = find(form_of(window))) {
        form->dirty = true;
    }
}

WindowId DrawnHost::create_window(const std::string& wanted,
                                  const WindowId parent) {
    const std::string kind = without_edge(wanted);
    const WindowId id = next_id_++;
    Window entry;
    // What follows a colon are creation flags of the kind.
    const auto colon = kind.find(':');
    const std::string flags =
        colon == std::string::npos ? "" : kind.substr(colon + 1U);
    entry.kind = kind.substr(0, colon);
    if (entry.kind == "TextBox" && colon != std::string::npos) {
        entry.multi_line = true;
        entry.bars = std::atoi(flags.c_str());
    } else if (entry.kind == "ListBox") {
        entry.check_list = flags.find('c') != std::string::npos;
    } else if (entry.kind == "FlatHScrollBar") {
        entry.kind = "HScrollBar";
    } else if (entry.kind == "FlatVScrollBar") {
        entry.kind = "VScrollBar";
    } else if (entry.kind == "ImageCombo") {
        entry.kind = "ComboBox";
    }
    entry.up_down = entry.kind == "DTPicker" && flags.ends_with('1');
    if (wanted.ends_with(kLineEdge)) {
        entry.edge = Edge::line;
    } else if (wanted.ends_with(kPlainEdge) || entry.kind == "Label") {
        entry.edge = Edge::none;
    }
    entry.parent = parent;
    entry.order = ++last_order_;
    windows_.emplace(id, std::move(entry));
    changed(id);
    return id;
}

void DrawnHost::destroy_window(const WindowId window) {
    if (find(window) == nullptr) {
        return;
    }
    std::vector<WindowId> inner;
    for (const auto& [id, entry] : windows_) {
        if (entry.parent == window) {
            inner.push_back(id);
        }
    }
    for (const WindowId child : inner) {
        destroy_window(child);
    }
    for (std::size_t i = 0; i < popups_.size(); ++i) {
        if (popups_[i].source == window) {
            close_popups(i);
            break;
        }
    }
    changed(window);
    const Window& entry = *find(window);
    const NativeId native = entry.native;
    const bool top = entry.parent == kNoWindow;
    const bool active = top && !forms_.empty() && forms_.back() == window;
    const WindowId mdi = is_child(entry) && active_child(entry.parent) == window
                             ? entry.parent
                             : kNoWindow;
    const bool zoomed = entry.state == 2;
    windows_.erase(window);
    timers_.erase(window);
    last_focus_.erase(window);
    std::erase(forms_, window);
    std::erase(modal_, window);
    std::erase_if(queue_,
                  [&](const UiEvent& event) { return event.window == window; });
    for (WindowId* const held : {&focus_, &captured_, &dragging_, &clicked_,
                                 &hovered_, &drag_source_}) {
        if (*held == window) {
            *held = kNoWindow;
        }
    }
    if (hovered_ == window || top) {
        hide_tip();
    }
    if (native != 0) {
        pointers_.erase(native);
        display_->close(native);
    }
    if (active) {
        focus_back(window);
    }
    next_child(mdi, zoomed);
}

void DrawnHost::set_parent(const WindowId window, const WindowId parent) {
    if (Window* entry = find(window)) {
        changed(window);
        entry->parent = parent;
        changed(window);
    }
}

// Makes the native window of a form when it is first shown.
void DrawnHost::open_native(const WindowId form) {
    Window& entry = *find(form);
    if (display_ == nullptr || entry.native != 0) {
        return;
    }
    WindowStyle style;
    style.frame = entry.frame.border_style != 0;
    style.resizable =
        entry.frame.border_style == 2 || entry.frame.border_style == 5;
    style.taskbar = entry.frame.show_in_taskbar;
    if (const Window* owner = find(entry.owner); owner != nullptr) {
        style.owner = owner->native;
    }
    const int width = std::max(px(entry.bounds.width), 1);
    const int height = std::max(px(entry.bounds.height), 1) + bar_height(form);
    entry.native = display_->open(
        width, height, std::pair{px(entry.bounds.left), px(entry.bounds.top)},
        style);
    retitle(form);
    if (const auto icon = pictures_.find(entry.icon); icon != pictures_.end()) {
        display_->icon(entry.native, icon->second.image);
    }
    if (screen_pointer_ != 0) {
        pointers_[entry.native] = screen_pointer_;
        display_->pointer(entry.native, screen_pointer_);
    }
    if (entry.state != 0) {
        display_->state(entry.native, entry.state);
    }
}

void DrawnHost::set_bounds(const WindowId window, const Rect& bounds) {
    Window* entry = find(window);
    if (entry == nullptr) {
        return;
    }
    if (is_child(*entry)) {
        entry->normal = bounds;
        if (entry->state != 0) {
            return;  // for later
        }
    }
    const Rect old = entry->bounds;
    entry->bounds = bounds;
    entry->exposed = entry->exposed || px(bounds.width) > px(old.width) ||
                     px(bounds.height) > px(old.height);
    changed(window);
    if (entry->native == 0) {
        return;
    }
    if (px(old.width) != px(bounds.width) ||
        px(old.height) != px(bounds.height)) {
        display_->size(
            entry->native, std::max(px(bounds.width), 1),
            std::max(px(bounds.height), 1) + bar_height(window),
            entry->frame.border_style == 2 || entry->frame.border_style == 5);
    }
    if (px(old.left) != px(bounds.left) || px(old.top) != px(bounds.top)) {
        display_->move(entry->native, px(bounds.left), px(bounds.top));
    }
}

Rect DrawnHost::bounds(const WindowId window) const {
    const Window* entry = find(window);
    return entry != nullptr ? entry->bounds : Rect{};
}

void DrawnHost::raise_form(const WindowId form) {
    std::erase(forms_, form);
    forms_.push_back(form);
}

void DrawnHost::focus_back(const WindowId leaving) {
    for (auto it = forms_.rbegin(); it != forms_.rend(); ++it) {
        const Window* entry = find(*it);
        if (*it == leaving || entry == nullptr || !entry->visible) {
            continue;
        }
        const auto last = last_focus_.find(*it);
        const bool known =
            last != last_focus_.end() && find(last->second) != nullptr;
        queue_.push_back(UiEvent{known ? last->second : *it, "UserFocus", {}});
        return;
    }
}

void DrawnHost::set_visible(const WindowId window, const bool visible) {
    Window* entry = find(window);
    if (entry == nullptr || entry->visible == visible) {
        return;
    }
    const WindowId mdi = is_child(*entry) ? entry->parent : kNoWindow;
    const bool front = mdi != kNoWindow && active_child(mdi) == window;
    entry->visible = visible;
    changed(window);
    if (!visible) {
        // What was hidden is painted again when it shows, with all in it.
        for (auto& [id, other] : windows_) {
            WindowId around = id;
            while (around != kNoWindow && around != window) {
                const Window* const step = find(around);
                around = step != nullptr ? step->parent : kNoWindow;
            }
            other.exposed = other.exposed || around == window;
        }
    }
    if (mdi != kNoWindow) {
        if (!visible) {
            if (front) {
                next_child(mdi, entry->state == 2);
            }
            return;
        }
        if (entry->normal.left == 0.0 && entry->normal.top == 0.0) {
            // Without a place of its own: below the one before it.
            const auto others =
                static_cast<double>((mdi_children(mdi).size() - 1U) % 8U);
            entry->normal.left = others * 26.0 * 15.0;
            entry->normal.top = others * 26.0 * 15.0;
        }
        if (entry->state != 1) {
            place_child(window);
        }
        activate_child(window);
        retitle(mdi);
        return;
    }
    if (entry->parent != kNoWindow || !is_form(*entry)) {
        return;
    }
    if (visible) {
        raise_form(window);
        open_native(window);
        if (entry->native != 0) {
            display_->show(entry->native, true);
        }
        if (!entry->dialog) {
            queue_.push_back(UiEvent{window, "UserFocus", {}});
        }
        return;
    }
    if (entry->native != 0) {
        display_->show(entry->native, false);
    }
    const bool active = !forms_.empty() && forms_.back() == window;
    std::erase(forms_, window);
    if (active) {
        focus_back(window);
    }
}

bool DrawnHost::visible(const WindowId window) const {
    const Window* entry = find(window);
    return entry != nullptr && entry->visible;
}

void DrawnHost::set_enabled(const WindowId window, const bool enabled) {
    if (Window* entry = find(window)) {
        entry->enabled = enabled;
        changed(window);
    }
}
bool DrawnHost::enabled(const WindowId window) const {
    const Window* entry = find(window);
    return entry != nullptr && entry->enabled;
}
void DrawnHost::set_alignment(const WindowId window, const int alignment) {
    if (Window* entry = find(window)) {
        entry->alignment = alignment;
        changed(window);
    }
}
void DrawnHost::set_font(const WindowId window, const FontSpec& font) {
    if (Window* entry = find(window)) {
        entry->font = font;
        changed(window);
    }
}
void DrawnHost::set_label_style(const WindowId window, const long fore,
                                const long back, const bool transparent) {
    if (Window* entry = find(window)) {
        entry->fore = fore;
        entry->back = back;
        entry->transparent = transparent;
        changed(window);
    }
}
void DrawnHost::set_form_frame(const WindowId window, const FormFrame& frame) {
    if (Window* entry = find(window)) {
        entry->frame = frame;
    }
}
void DrawnHost::set_window_state(const WindowId window, const int state) {
    if (Window* entry = find(window);
        entry != nullptr && entry->state != state) {
        if (is_child(*entry)) {
            set_child_state(window, state);
            return;
        }
        const int before = entry->state;
        entry->state = state;
        if (entry->native == 0) {
            return;
        }
        display_->state(entry->native, state);
        if (state != 1 && before != 1 && entry->visible) {
            // The program may ask for the new size at once: the window
            // manager gets a moment to give it.
            const Rect old = entry->bounds;
            for (int i = 0; i < 50; ++i) {
                read_events();
                entry = find(window);
                if (entry == nullptr || entry->bounds.width != old.width ||
                    entry->bounds.height != old.height) {
                    return;
                }
                display_->wait(20);
            }
        }
    }
}

// The frame belongs to the window manager; the program sees the sizes of the
// classic one, so that a form's Width and Height are the same everywhere.
std::optional<FormPlace> DrawnHost::form_place(const WindowId window) const {
    const Window* entry = find(window);
    if (entry == nullptr || !is_form(*entry)) {
        return std::nullopt;
    }
    FormPlace place;
    const int style = entry->frame.border_style;
    if (style != 0) {
        // As the form model has them for a host without windows.
        const double edge = style == 2 || style == 5             ? 240.0
                            : entry->frame.caption || style == 3 ? 90.0
                                                                 : 30.0;
        place.frame_width = edge;
        place.frame_height =
            edge + (entry->frame.caption ? 345.0 : 0.0) +
            (entry->frame.menu && entry->parent == kNoWindow ? kMenuRow * 15.0
                                                             : 0.0);
    }
    if (entry->state == 1) {
        place.window = Rect{entry->bounds.left, entry->bounds.top, 2400, 420};
        place.state = 1;
        return place;
    }
    // Whole pixels, as a window has them.
    place.client_width = std::round(entry->bounds.width / 15.0) * 15.0;
    place.client_height = std::round(entry->bounds.height / 15.0) * 15.0;
    place.window = Rect{entry->bounds.left, entry->bounds.top,
                        place.client_width + place.frame_width,
                        place.client_height + place.frame_height};
    place.state = entry->state;
    return place;
}

std::optional<std::pair<double, double>> DrawnHost::center_form(
    const WindowId window, const int position) {
    Window* entry = find(window);
    if (entry == nullptr || display_ == nullptr || !is_form(*entry) ||
        entry->parent != kNoWindow || (position != 1 && position != 2)) {
        return std::nullopt;
    }
    const auto [width, height] = display_->screen_size();
    const auto place = *form_place(window);
    const double left =
        std::max(0, (width - px(place.window.width)) / 2) * 15.0;
    const double top =
        std::max(0, (height - px(place.window.height)) / 2) * 15.0;
    set_bounds(window,
               Rect{left, top, entry->bounds.width, entry->bounds.height});
    return std::pair{left, top};
}

void DrawnHost::set_border(const WindowId window, const Edge edge) {
    if (Window* entry = find(window)) {
        entry->edge = edge;
        changed(window);
    }
}
void DrawnHost::set_edit_options(const WindowId window,
                                 const EditOptions& options) {
    if (Window* entry = find(window)) {
        entry->edit = options;
        changed(window);
    }
}
void DrawnHost::set_combo_style(const WindowId window, const int style) {
    if (Window* entry = find(window)) {
        entry->drop_list = style == 2;
        changed(window);
    }
}
void DrawnHost::set_edit_selection(const WindowId window, const long start,
                                   const long length) {
    if (Window* entry = find(window)) {
        entry->area.select(start, length);
        entry->follow = true;
        changed(window);
    }
}
std::optional<std::pair<long, long>> DrawnHost::edit_selection(
    const WindowId window) const {
    const Window* entry = find(window);
    if (entry == nullptr ||
        (entry->kind != "TextBox" && entry->kind != "ComboBox")) {
        return std::nullopt;
    }
    return entry->area.selection();
}
void DrawnHost::set_list_checks(const WindowId window,
                                const std::vector<bool>& checks) {
    if (Window* entry = find(window)) {
        entry->checks = checks;
        entry->check_list = true;
        changed(window);
    }
}
void DrawnHost::set_menu_shortcut(const WindowId menu, const long code,
                                  const long shift) {
    if (Window* entry = find(menu)) {
        entry->shortcut = menu_shortcut_text(code, shift);
    }
}
void DrawnHost::set_z_order(const WindowId window, const bool front) {
    if (Window* entry = find(window)) {
        entry->order = front ? ++last_order_ : --next_order_;
        changed(window);
        if (front && is_child(*entry)) {
            raise_child(window);
            retitle(entry->parent);
        }
        if (front && entry->native != 0 && entry->visible) {
            raise_form(window);
            display_->raise(entry->native);
        }
    }
}
void DrawnHost::set_mnemonic(const WindowId window, const bool mnemonic) {
    if (Window* entry = find(window)) {
        entry->mnemonic = mnemonic;
        changed(window);
    }
}

void DrawnHost::set_text(const WindowId window, const std::string& text) {
    Window* entry = find(window);
    if (entry == nullptr || entry->text == text) {
        return;
    }
    entry->text = text;
    if (is_child(*entry)) {
        retitle(entry->parent);
    }
    if (entry->kind == "TextBox" || entry->kind == "ComboBox") {
        entry->area.set(text);
        entry->scroll = 0;
        entry->top = 0;
    }
    changed(window);
    if (entry->native != 0) {
        retitle(window);
    }
}
std::string DrawnHost::text(const WindowId window) const {
    const Window* entry = find(window);
    return entry != nullptr ? entry->text : std::string{};
}
void DrawnHost::set_items(const WindowId window,
                          const std::vector<std::string>& items) {
    if (Window* entry = find(window)) {
        entry->items = items;
        changed(window);
    }
}
void DrawnHost::set_selection(const WindowId window, const long index) {
    Window* entry = find(window);
    if (entry == nullptr) {
        return;
    }
    entry->selection = index;
    if (entry->kind == "ListBox" || entry->kind == "FileListBox" ||
        entry->kind == "DirListBox") {
        // The current item is in view.
        const long rows = std::max(
            (px(entry->bounds.height) - 4) / font_of(entry->font).height(), 1);
        if (index >= 0) {
            entry->top = std::clamp(entry->top, index - rows + 1, index);
        }
    }
    changed(window);
}
long DrawnHost::selection(const WindowId window) const {
    const Window* entry = find(window);
    return entry != nullptr ? entry->selection : -1;
}
std::optional<long> DrawnHost::top_index(const WindowId window) const {
    const Window* entry = find(window);
    return entry != nullptr ? std::optional{entry->top} : std::nullopt;
}
void DrawnHost::set_top_index(const WindowId window, const long index) {
    if (Window* entry = find(window)) {
        entry->top = std::max(index, 0L);
        changed(window);
    }
}
void DrawnHost::set_value(const WindowId window, const long value) {
    if (Window* entry = find(window)) {
        entry->value = value;
        changed(window);
    }
}
void DrawnHost::set_scroll(const WindowId window, const long minimum,
                           const long maximum, const long value,
                           const long small_change, const long large_change) {
    if (Window* entry = find(window)) {
        entry->minimum = minimum;
        entry->maximum = maximum;
        entry->value = value;
        entry->small_change = small_change;
        entry->large_change = large_change;
        changed(window);
    }
}

void DrawnHost::set_button_image(const WindowId window, const long picture,
                                 const long down, const long mask) {
    if (Window* entry = find(window)) {
        entry->picture = picture;
        entry->down_picture = down;
        entry->mask = mask;
        changed(window);
    }
}
void DrawnHost::set_form_icon(const WindowId form, const long picture) {
    if (Window* entry = find(form)) {
        entry->icon = picture;
        const auto found = pictures_.find(picture);
        if (entry->native != 0 && found != pictures_.end()) {
            display_->icon(entry->native, found->second.image);
        }
    }
}
void DrawnHost::set_tooltip(const WindowId window, const std::string& text) {
    if (Window* entry = find(window)) {
        entry->tip = text;
    }
}
void DrawnHost::set_mouse_pointer(const WindowId window, const long pointer,
                                  const long picture) {
    static_cast<void>(picture);  // a pointer of the program's own: the arrow
    if (Window* entry = find(window)) {
        entry->pointer = pointer;
    }
}
void DrawnHost::set_screen_pointer(const long pointer) {
    screen_pointer_ = pointer;
    for (const auto& [id, entry] : windows_) {
        if (entry.native != 0 && entry.visible && display_ != nullptr) {
            pointers_[entry.native] = pointer;
            display_->pointer(entry.native, pointer);
        }
    }
}
void DrawnHost::begin_drag(const WindowId window) {
    drag_source_ = window;
}
// There is no handle of Windows; a number that names the window.
std::intptr_t DrawnHost::native_handle(const WindowId window) const {
    return find(window) != nullptr ? static_cast<std::intptr_t>(window) : 0;
}

void DrawnHost::set_modal(const WindowId form, const bool modal) {
    std::erase(modal_, form);
    if (modal) {
        modal_.push_back(form);
    }
}

void DrawnHost::set_focus(const WindowId window) {
    if (focus_ == window) {
        return;
    }
    changed(focus_);
    focus_ = window;
    last_focus_[form_of(window)] = window;
    if (const WindowId child = child_of(window); child != kNoWindow) {
        last_focus_[child] = window;
        raise_child(child);
    }
    changed(window);
    if (Window* entry = find(window);
        entry != nullptr && entry->kind == "TextBox" && !entry->multi_line &&
        captured_ != window && entry->area.selection().second == 0 &&
        entry->dialog) {
        entry->area.select_all();
    }
}
WindowId DrawnHost::focus() const {
    return focus_;
}

void DrawnHost::set_timer(const WindowId window, const long interval_ms) {
    timers_[window] = Timer{
        interval_ms, Clock::now() + std::chrono::milliseconds(interval_ms)};
}
void DrawnHost::kill_timer(const WindowId window) {
    timers_.erase(window);
}
void DrawnHost::wake() {
    queue_.push_back(UiEvent{kNoWindow, "WfcWake", {}});
}
void DrawnHost::wake_timer(const int slot, const long interval_ms) {
    if (slot == 0 || slot == 1) {
        wakes_[slot] = Timer{
            interval_ms, Clock::now() + std::chrono::milliseconds(interval_ms)};
    }
}

bool DrawnHost::capture(const WindowId window, const std::string& path) {
    const WindowId form = form_of(window);
    if (form == kNoWindow) {
        return false;
    }
    const std::string bytes = png_of(paint(form));
    std::ofstream stream(path, std::ios::binary);
    stream.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(stream);
}

void DrawnHost::post_event(UiEvent event) {
    // (control_key has typed what "ScriptType" is about.)
    if (find(event.window) != nullptr && event.name != "ScriptType") {
        queue_.push_back(std::move(event));
    }
}

bool DrawnHost::exhausted() const {
    return queue_.empty() && std::none_of(windows_.begin(), windows_.end(),
                                          [](const auto& entry) {
                                              return is_form(entry.second);
                                          });
}

}  // namespace wfc::ui
