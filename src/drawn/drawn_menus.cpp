// The menus of the drawn host and the open lists of combo boxes: windows of
// their own, so that they reach beyond the form.

#include <algorithm>

#include "drawn_host.hpp"
#include "drawn_look.hpp"

namespace wfc::ui {

using namespace drawn;

namespace {

constexpr int kSeparatorRow = 9;

[[nodiscard]] char32_t folded(const char32_t c) {
    return c >= U'A' && c <= U'Z' ? c + 32U : c;
}
[[nodiscard]] char32_t access_letter(const Caption& caption) {
    return caption.access < 0
               ? 0U
               : folded(caption.text[static_cast<std::size_t>(caption.access)]);
}

}  // namespace

std::vector<WindowId> DrawnHost::menu_items(const WindowId owner) const {
    std::vector<WindowId> items;
    for (const auto& [id, entry] : windows_) {
        if (entry.kind == "Menu" && entry.parent == owner && entry.visible) {
            items.push_back(id);
        }
    }
    return items;
}

int DrawnHost::bar_height(const WindowId form) const {
    return menu_items(menu_owner(form)).empty() && bar_buttons(form).empty()
               ? 0
               : kMenuRow;
}

// The titles on the menu bar and where they are.
std::vector<std::pair<WindowId, Box>> DrawnHost::menu_titles(
    const WindowId form) const {
    std::vector<std::pair<WindowId, Box>> out;
    const Font font = font_of(FontSpec{});
    int x = 0;
    for (const WindowId id : menu_items(menu_owner(form))) {
        const int width = font.width(caption_of(find(id)->text).text) + 14;
        out.emplace_back(id, Box{x, 0, x + width, kMenuRow});
        x += width;
    }
    return out;
}

bool DrawnHost::can_choose(const Popup& popup, const int index) const {
    const Window* source = find(popup.source);
    if (source == nullptr || index < 0) {
        return false;
    }
    if (source->kind != "Menu") {
        return index < static_cast<int>(source->items.size());
    }
    const auto items = menu_items(popup.source);
    if (index >= static_cast<int>(items.size())) {
        return false;
    }
    const Window* item = find(items[static_cast<std::size_t>(index)]);
    return item->enabled && item->text != "-";
}

// The size of an open menu or list for what it holds now.
void DrawnHost::fit_popup(Popup& popup) {
    const Window& source = *find(popup.source);
    if (source.kind == "DTPicker") {
        fit_calendar(popup);
        return;
    }
    if (source.kind != "Menu") {
        popup.row = font_of(source.font).height();
        if (source.common != nullptr && !source.common->images.empty()) {
            popup.row = std::max(
                popup.row, static_cast<int>(source.common->image_height) + 1);
        }
        popup.width = std::max(px(source.bounds.width), 20);
        if (source.kind == "Toolbar") {
            popup.row += 5;
            popup.width = 60;
            for (const auto& item : source.items) {
                popup.width = std::max(
                    popup.width,
                    font_of(source.font).width(decode_utf8(item)) + 24);
            }
        }
        popup.height =
            popup.row *
                std::clamp(static_cast<int>(source.items.size()), 1, 8) +
            2;
        return;
    }
    const Font font = font_of(FontSpec{});
    popup.row = std::max(font.height() + 5, 19);
    int widest = 0;
    int keys = 0;
    popup.height = 6;
    for (const WindowId id : menu_items(popup.source)) {
        const Window& item = *find(id);
        widest = std::max(widest, font.width(caption_of(item.text).text));
        keys = std::max(keys, font.width(decode_utf8(item.shortcut)));
        popup.height += item.text == "-" ? kSeparatorRow : popup.row;
    }
    popup.width = widest + (keys > 0 ? keys + 16 : 0) + 52;
}

void DrawnHost::open_menu(const WindowId menu, const int x, const int y) {
    list_children(menu);
    if (display_ == nullptr || menu_items(menu).empty()) {
        return;
    }
    Popup popup;
    popup.source = menu;
    fit_popup(popup);
    const auto [width, height] = display_->screen_size();
    popup.x = std::clamp(x, 0, std::max(width - popup.width, 0));
    popup.y = std::clamp(y, 0, std::max(height - popup.height, 0));
    WindowStyle style;
    style.popup = true;
    popup.native = display_->open(popup.width, popup.height,
                                  std::pair{popup.x, popup.y}, style);
    display_->show(popup.native, true);
    popups_.push_back(popup);
    // VB raises a menu's Click as it opens, so that its items can be set.
    // (That of PopupMenu's menu has run.)
    if (popup_request_ == nullptr || popups_.size() > 1U) {
        queue_.push_back(UiEvent{menu, "Click", {}});
    }
}

void DrawnHost::open_title(const WindowId form, const WindowId title) {
    close_popups();
    const Window* entry = find(title);
    Window* owner = find(form);
    if (entry == nullptr || owner == nullptr || !entry->enabled ||
        owner->native == 0) {
        return;
    }
    list_children(title);
    if (menu_items(title).empty()) {
        queue_.push_back(UiEvent{title, "Click", {}});
        return;
    }
    const auto [left, top] = display_->origin(owner->native);
    for (const auto& [id, box] : menu_titles(form)) {
        if (id == title) {
            open_menu(title, left + box.left, top + box.bottom);
        }
    }
    changed(form);
}

void DrawnHost::open_list(const WindowId combo) {
    close_popups();
    Window* entry = find(combo);
    Window* form = find(form_of(combo));
    if (display_ == nullptr || entry == nullptr || form == nullptr ||
        form->native == 0) {
        return;
    }
    Popup popup;
    popup.source = combo;
    if (entry->kind == "DTPicker") {
        open_calendar(popup);
    }
    fit_popup(popup);
    popup.index = static_cast<int>(entry->selection);
    const int rows = (popup.height - 2) / popup.row;
    entry->top =
        std::clamp(entry->selection - rows / 2, 0L,
                   std::max(static_cast<long>(entry->items.size()) - rows, 0L));
    const auto [left, top] = display_->origin(form->native);
    for (const Hit& hit : layout(form_of(combo))) {
        if (hit.window == combo) {
            popup.x = left + hit.whole.left;
            popup.y = top + hit.whole.bottom;
            if (popup.y + popup.height > display_->screen_size().second) {
                popup.y = top + hit.whole.top - popup.height;
            }
        }
    }
    WindowStyle style;
    style.popup = true;
    popup.native = display_->open(popup.width, popup.height,
                                  std::pair{popup.x, popup.y}, style);
    display_->show(popup.native, true);
    popups_.push_back(popup);
    if (entry->common != nullptr &&
        (entry->kind == "ComboBox" || entry->kind == "DTPicker")) {
        common_input(combo, "dropdown", "");
    }
}

void DrawnHost::close_popups(const std::size_t keep) {
    while (popups_.size() > keep) {
        const Popup popup = popups_.back();
        popups_.pop_back();
        changed(popup.source);
        if (popup.native != 0) {
            display_->close(popup.native);
        }
        if (const Window* const source = find(popup.source);
            source != nullptr && source->kind == "DTPicker") {
            common_input(popup.source, "closeup", "");
        }
    }
}

void DrawnHost::paint_popups() {
    const Font font = font_of(FontSpec{});
    for (std::size_t level = 0; level < popups_.size(); ++level) {
        Popup& popup = popups_[level];
        const Window* source = find(popup.source);
        if (source == nullptr) {
            close_popups(level);
            return;
        }
        const int width = popup.width;
        const int height = popup.height;
        fit_popup(popup);
        if (popup.width != width || popup.height != height) {
            display_->size(popup.native, popup.width, popup.height, true);
        }
        Canvas canvas(popup.width, popup.height,
                      source->kind == "Menu" ? kFace : kField);
        if (source->kind == "DTPicker") {
            paint_dropped(canvas, popup);
            display_->present(popup.native, canvas);
            continue;
        }
        if (source->kind != "Menu") {
            const Font own = font_of(source->font);
            const int count = static_cast<int>(source->items.size());
            const int rows = (popup.height - 2) / popup.row;
            const bool bar = count > rows;
            const int right = popup.width - 1 - (bar ? kBar : 0);
            for (int i = 0; i < rows && source->top + i < count; ++i) {
                const int index = static_cast<int>(source->top) + i;
                const Box row{1, 1 + i * popup.row, right,
                              1 + (i + 1) * popup.row};
                const bool chosen = index == popup.index;
                canvas.clip(row);
                if (chosen) {
                    canvas.fill(row, kChosen);
                }
                int left = 4;
                if (source->common != nullptr && source->kind == "ComboBox" &&
                    static_cast<std::size_t>(index) <
                        source->common->items.size()) {
                    const CommonSnapshot& data = *source->common;
                    const auto& item =
                        data.items[static_cast<std::size_t>(index)];
                    left += static_cast<int>(item.indent) * 10;
                    if (!data.images.empty()) {
                        draw_picture(
                            canvas, data.images,
                            chosen && item.image2 >= 0 ? item.image2
                                                       : item.image,
                            left,
                            row.top + (popup.row -
                                       static_cast<int>(data.image_height)) /
                                          2,
                            data.image_width, data.image_height);
                        left += static_cast<int>(data.image_width) + 4;
                    }
                }
                canvas.text(
                    left, row.top + (popup.row - own.height()) / 2,
                    decode_utf8(source->items[static_cast<std::size_t>(index)]),
                    own, chosen ? kField : kText);
            }
            canvas.clip(canvas.whole());
            canvas.rim(canvas.whole(), kText, kText);
            if (bar) {
                const Box track{right, 1, popup.width - 1, popup.height - 1};
                draw_scroll(canvas, track, false,
                            scroll_thumb(track, false, count, rows,
                                         static_cast<double>(source->top)),
                            true);
            }
            display_->present(popup.native, canvas);
            continue;
        }
        canvas.edge(canvas.whole(), false);
        int y = 3;
        const auto items = menu_items(popup.source);
        for (std::size_t i = 0; i < items.size(); ++i) {
            const Window& item = *find(items[i]);
            if (item.text == "-") {
                canvas.fill(Box{4, y + 4, popup.width - 4, y + 5}, kShade);
                canvas.fill(Box{4, y + 5, popup.width - 4, y + 6}, kField);
                y += kSeparatorRow;
                continue;
            }
            const Box row{3, y, popup.width - 3, y + popup.row};
            const bool chosen = static_cast<int>(i) == popup.index;
            if (chosen) {
                canvas.fill(row, kChosen);
            }
            const std::uint32_t ink = !item.enabled ? kGray
                                      : chosen      ? kField
                                                    : kText;
            Font own = font;
            own.bold = popup_request_ != nullptr &&
                       popup_request_->default_item == items[i];
            const int base = y + (popup.row - font.height()) / 2;
            if (item.value > 0) {
                draw_check(canvas, 9, y + popup.row / 2 - 4, ink);
            }
            draw_caption(canvas, 24, base, caption_of(item.text), own, ink);
            if (!item.shortcut.empty()) {
                const auto keys = decode_utf8(item.shortcut);
                canvas.text(popup.width - 20 - font.width(keys), base, keys,
                            font, ink);
            }
            if (!menu_items(items[i]).empty()) {
                for (int step = 0; step < 4; ++step) {
                    const int x = popup.width - 14 + step;
                    const int middle = y + popup.row / 2;
                    canvas.fill(
                        Box{x, middle - 3 + step, x + 1, middle + 4 - step},
                        ink);
                }
            }
            y += popup.row;
        }
        display_->present(popup.native, canvas);
    }
}

// The item at a height of an open menu or list; -1 for none.
int DrawnHost::popup_item(const Popup& popup, const int y) const {
    const Window& source = *find(popup.source);
    if (source.kind != "Menu") {
        if (y < 1 || y >= popup.height - 1) {
            return -1;
        }
        return static_cast<int>(source.top) + (y - 1) / popup.row;
    }
    int at = 3;
    int index = 0;
    for (const WindowId id : menu_items(popup.source)) {
        const int next =
            at + (find(id)->text == "-" ? kSeparatorRow : popup.row);
        if (y >= at && y < next) {
            return index;
        }
        at = next;
        ++index;
    }
    return -1;
}

void DrawnHost::choose(const std::size_t level, const int index) {
    if (level >= popups_.size() || !can_choose(popups_[level], index)) {
        return;
    }
    Popup& popup = popups_[level];
    popup.index = index;
    const Window& source = *find(popup.source);
    if (source.kind != "Menu") {
        const WindowId combo = popup.source;
        const long button = popup.button;
        close_popups();
        if (button >= 0) {
            common_input(
                combo, "menu",
                std::to_string(button + 1) + ' ' + std::to_string(index + 1));
            return;
        }
        queue_.push_back(
            UiEvent{combo, "UserSelect", {static_cast<long>(index)}});
        return;
    }
    const WindowId item =
        menu_items(popup.source)[static_cast<std::size_t>(index)];
    if (const WindowId child = find(item)->listed; child != kNoWindow) {
        close_popups();
        if (find(child) != nullptr) {
            if (find(child)->state == 1) {
                set_child_state(child, 0);
            }
            activate_child(child);
        }
        return;
    }
    if (!menu_items(item).empty()) {
        if (popups_.size() > level + 1U && popups_[level + 1U].source == item) {
            return;
        }
        close_popups(level + 1U);
        int y = 3;
        const auto items = menu_items(popups_[level].source);
        for (int i = 0; i < index; ++i) {
            y += find(items[static_cast<std::size_t>(i)])->text == "-"
                     ? kSeparatorRow
                     : popups_[level].row;
        }
        int x = popups_[level].x + popups_[level].width - 3;
        Popup probe;
        probe.source = item;
        fit_popup(probe);
        if (x + probe.width > display_->screen_size().first) {
            x = popups_[level].x - probe.width + 3;
        }
        open_menu(item, x, popups_[level].y + y - 3);
        return;
    }
    close_popups();
    if (popup_request_ != nullptr) {
        popup_chosen_ = item;  // PopupMenu returns it
        return;
    }
    queue_.push_back(UiEvent{item, "Click", {}});
}

// A key while a menu or list is open. False: it is not for the menu.
bool DrawnHost::popup_key(const DisplayEvent& event) {
    if (popups_.empty()) {
        return false;
    }
    const std::size_t level = popups_.size() - 1U;
    const WindowId source = popups_[level].source;
    if (find(source)->kind == "DTPicker") {
        return calendar_key(event.code);
    }
    const bool menu = find(source)->kind == "Menu";
    const int count = menu ? static_cast<int>(menu_items(source).size())
                           : static_cast<int>(find(source)->items.size());
    const auto move = [&](const int step) {
        int at = popups_[level].index;
        for (int tries = 0; tries < count; ++tries) {
            at = at < 0 ? (step > 0 ? 0 : count - 1) : at + step;
            if (!menu && (at < 0 || at >= count)) {
                return;
            }
            at = (at % count + count) % count;
            if (can_choose(popups_[level], at)) {
                popups_[level].index = at;
                break;
            }
        }
        if (!menu && popups_[level].index >= 0) {
            Window& combo = *find(source);
            const long rows = (popups_[level].height - 2) / popups_[level].row;
            const long index = popups_[level].index;
            combo.top = std::clamp(combo.top, index - rows + 1, index);
        }
    };
    const auto next_title = [&](const int step) {
        const WindowId form = form_of(source);
        const auto titles = menu_titles(form);
        if (popup_request_ != nullptr || titles.empty()) {
            return;
        }
        const auto at =
            std::find_if(titles.begin(), titles.end(), [&](const auto& title) {
                return title.first == popups_.front().source;
            });
        const auto total = static_cast<std::ptrdiff_t>(titles.size());
        auto index = at == titles.end() ? 0 : at - titles.begin();
        for (std::ptrdiff_t tries = 0; tries < total; ++tries) {
            index = ((index + step) % total + total) % total;
            const WindowId title =
                titles[static_cast<std::size_t>(index)].first;
            if (find(title)->enabled) {
                open_title(form, title);
                return;
            }
        }
    };
    switch (event.code) {
        case 38:
            move(-1);
            return true;
        case 40:
            if (!menu && (event.shift & 4) != 0) {
                close_popups();
            } else {
                move(1);
            }
            return true;
        case 37:
            if (menu && popups_.size() > 1U) {
                close_popups(popups_.size() - 1U);
            } else if (menu) {
                next_title(-1);
            }
            return true;
        case 39:
            if (menu) {
                const int index = popups_[level].index;
                if (index >= 0 &&
                    !menu_items(
                         menu_items(source)[static_cast<std::size_t>(index)])
                         .empty()) {
                    choose(level, index);
                } else {
                    next_title(1);
                }
            }
            return true;
        case 13:
            choose(level, popups_[level].index);
            return true;
        case 27:
            close_popups(popups_.size() - 1U);
            return true;
        case 115:  // F4
        case 121:  // F10
            close_popups();
            return true;
        default:
            break;
    }
    if (menu && event.character > 32U) {
        const auto items = menu_items(source);
        for (std::size_t i = 0; i < items.size(); ++i) {
            if (access_letter(caption_of(find(items[i])->text)) ==
                folded(event.character)) {
                choose(level, static_cast<int>(i));
                break;
            }
        }
    }
    return true;
}

void DrawnHost::popup_mouse(const DisplayEvent& event) {
    using Kind = DisplayEvent::Kind;
    std::size_t level = popups_.size();
    for (std::size_t i = 0; i < popups_.size(); ++i) {
        if (popups_[i].native == event.window && event.x >= 0 && event.y >= 0 &&
            event.x < popups_[i].width && event.y < popups_[i].height) {
            level = i;
        }
    }
    if (level == popups_.size()) {
        // Outside: over another title of the bar that menu opens; a press
        // anywhere else closes them.
        const WindowId form = form_of(popups_.front().source);
        const Window* owner = find(form);
        const bool bar = popup_request_ == nullptr && owner != nullptr &&
                         find(popups_.front().source)->kind == "Menu";
        if (bar && event.window == owner->native) {
            for (const auto& [title, box] : menu_titles(form)) {
                if (box.holds(event.x, event.y)) {
                    if (title != popups_.front().source) {
                        open_title(form, title);
                    } else if (event.kind == Kind::press) {
                        close_popups();
                    }
                    return;
                }
            }
        }
        if (event.kind == Kind::press) {
            close_popups();
        }
        return;
    }
    Window& source = *find(popups_[level].source);
    if (source.kind == "DTPicker") {
        calendar_mouse(event);
        return;
    }
    if (source.kind != "Menu") {
        const int rows = (popups_[level].height - 2) / popups_[level].row;
        const long most =
            std::max(static_cast<long>(source.items.size()) - rows, 0L);
        const bool bar = most > 0 && event.x >= popups_[level].width - kBar;
        if (event.kind == Kind::wheel) {
            source.top = std::clamp(source.top - 3L * event.button, 0L, most);
        } else if (bar && event.kind == Kind::press) {
            const int height = popups_[level].height;
            const long step = event.y < kBar            ? -1
                              : event.y > height - kBar ? 1
                              : event.y < height / 2    ? -rows
                                                        : rows;
            source.top = std::clamp(source.top + step, 0L, most);
        } else if (!bar) {
            const int index = popup_item(popups_[level], event.y);
            if (can_choose(popups_[level], index)) {
                popups_[level].index = index;
                if (event.kind == Kind::release && event.button == 1) {
                    choose(level, index);
                }
            }
        }
        return;
    }
    const int index = popup_item(popups_[level], event.y);
    if (event.kind == Kind::move) {
        if (popups_[level].index != index) {
            popups_[level].index =
                can_choose(popups_[level], index) ? index : -1;
            close_popups(level + 1U);
            // Resting on an item with a menu of its own opens it.
            if (popups_[level].index >= 0 &&
                !menu_items(
                     menu_items(
                         source.kind == "Menu"
                             ? popups_[level].source
                             : kNoWindow)[static_cast<std::size_t>(index)])
                     .empty()) {
                choose(level, index);
            }
        }
        return;
    }
    if (event.kind == Kind::release && event.button != 4) {
        choose(level, index);
    }
}

std::optional<WindowId> DrawnHost::popup_menu(const PopupMenuRequest& request) {
    const Window* form = find(form_of(request.owner));
    if (popup_request_ != nullptr || display_ == nullptr || form == nullptr ||
        form->native == 0 || find(request.menu) == nullptr ||
        menu_items(request.menu).empty()) {
        return std::nullopt;
    }
    close_popups();
    const auto [left, top] = display_->origin(form->native);
    int x = left + clicked_x_;
    int y = top + clicked_y_;
    for (const Hit& hit : layout(form_of(request.owner))) {
        if (hit.window == request.owner) {
            x = request.x ? left + hit.inside.left + px(*request.x) : x;
            y = request.y ? top + hit.inside.top + px(*request.y) : y;
        }
    }
    Popup probe;
    probe.source = request.menu;
    fit_popup(probe);
    if ((request.flags & 8) != 0) {
        x -= probe.width;  // vbPopupMenuRightAlign
    } else if ((request.flags & 4) != 0) {
        x -= probe.width / 2;  // vbPopupMenuCenterAlign
    }
    // What was queued before comes after the menu.
    std::deque<UiEvent> before;
    before.swap(queue_);
    popup_request_ = &request;
    popup_chosen_ = kNoWindow;
    open_menu(request.menu, x, y);
    while (!popups_.empty()) {
        const auto event = next_event(true);
        if (event && !raise_in_menu(*event)) {
            popup_chosen_ = kNoWindow;
            close_popups();
        }
    }
    popup_request_ = nullptr;
    queue_.insert(queue_.begin(), before.begin(), before.end());
    const WindowId chosen = std::exchange(popup_chosen_, kNoWindow);
    return chosen != kNoWindow ? std::optional{chosen} : std::nullopt;
}

}  // namespace wfc::ui
