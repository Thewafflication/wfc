// The common controls (MSComctlLib) of the drawn host: painted from the
// snapshot the model sends. What the user does goes back as "ComctlInput"
// events, an action word and its argument, as in the Win32 host.

#include <algorithm>
#include <cmath>
#include <functional>

#include "drawn_host.hpp"
#include "drawn_look.hpp"

namespace wfc::ui {

using namespace drawn;

namespace {

constexpr int kIndent = 19;     // of a level of a tree
constexpr int kDropArrow = 13;  // of a drop-down button of a toolbar

[[nodiscard]] Box inner(const Box& box, const int by) {
    return Box{box.left + by, box.top + by, box.right - by, box.bottom - by};
}

// As much of a text as fits, with "..." when it is cut.
[[nodiscard]] std::u32string fitted(std::u32string text, const Font& font,
                                    const int width) {
    if (font.width(text) <= width) {
        return text;
    }
    while (!text.empty() && font.width(text + U"...") > width) {
        text.pop_back();
    }
    return text + U"...";
}

[[nodiscard]] bool same_letter(const std::u32string& text, const char32_t c) {
    const auto lower = [](const char32_t a) {
        return a >= U'A' && a <= U'Z' ? a + 32U : a;
    };
    return !text.empty() && lower(text.front()) == lower(c);
}

}  // namespace

void DrawnHost::sync_common(const WindowId window,
                            const CommonSnapshot& snapshot) {
    Window* const entry = find(window);
    if (entry == nullptr || snapshot.kind == "flatscrollbar") {
        return;
    }
    const bool fresh = entry->common == nullptr;
    const long before = fresh ? -1 : entry->common->selected;
    entry->common = std::make_unique<CommonSnapshot>(snapshot);
    if (snapshot.kind == "imagecombo") {
        std::vector<std::string> texts;
        for (const auto& item : snapshot.items) {
            texts.push_back(item.text);
        }
        entry->items = std::move(texts);
        entry->selection = snapshot.selected;
        entry->drop_list = snapshot.style == 2;
        set_text(window, snapshot.text);
    }
    // A selection the program made is brought into view.
    entry->reveal = entry->reveal || snapshot.selected != before;
    ask_calendar(window, *entry);
    changed(window);
}

void DrawnHost::common_input(const WindowId window, const std::string& action,
                             const std::string& rest) {
    queue_.push_back(UiEvent{window, "ComctlInput", {action, rest}});
}

void DrawnHost::draw_picture(Canvas& canvas, const std::vector<long>& images,
                             const long index, const int x, const int y,
                             const long width, const long height) const {
    if (index < 0 || static_cast<std::size_t>(index) >= images.size()) {
        return;
    }
    const auto found = pictures_.find(images[static_cast<std::size_t>(index)]);
    if (found == pictures_.end()) {
        return;
    }
    const Image& image = found->second.image;
    canvas.draw(
        image,
        Box{x, y, x + static_cast<int>(width), y + static_cast<int>(height)}, 0,
        0, image.width, image.height, std::nullopt);
}

// ----- Trees and list views: what is where ----------------------------------

// The nodes that show, from the top: their index and level.
std::vector<std::pair<std::size_t, int>> DrawnHost::tree_rows(
    const CommonSnapshot& tree) {
    std::vector<std::pair<std::size_t, int>> rows;
    std::vector<int> level(tree.items.size(), -1);  // -1: hidden
    for (std::size_t i = 0; i < tree.items.size(); ++i) {
        const long parent = tree.items[i].parent;
        if (parent < 0) {
            level[i] = 0;
        } else if (const auto at = static_cast<std::size_t>(parent);
                   at < i && level[at] >= 0 && tree.items[at].expanded) {
            level[i] = level[at] + 1;
        }
        if (level[i] >= 0) {
            rows.emplace_back(i, level[i]);
        }
    }
    return rows;
}

DrawnHost::ScrollView DrawnHost::view_of(const Window& entry,
                                         const Box& whole) const {
    const CommonSnapshot& data = *entry.common;
    ScrollView view;
    const Font font = font_of(entry.font);
    view.area = inner(whole, 2);
    const bool tree = data.kind == "treeview";
    const long count = static_cast<long>(data.items.size());
    const bool report = !tree && data.view == 3;
    const bool large = !tree && data.view == 0;
    const bool pictures =
        large ? !data.images.empty() : !data.small_images.empty();
    int widest = 0;
    if (!tree && !report) {
        for (const auto& item : data.items) {
            widest = std::max(widest, font.width(decode_utf8(item.text)));
        }
    }
    const int small = pictures ? static_cast<int>(data.small_width) + 3 : 0;
    const int box = data.checkboxes ? 17 : 0;
    if (tree) {
        view.count = static_cast<long>(tree_rows(data).size());
        view.row = std::max(font.height() + 3, 16);
        if (!data.images.empty()) {
            view.row =
                std::max(view.row, static_cast<int>(data.image_height) + 1);
        }
        for (const auto& [index, level] : tree_rows(data)) {
            view.width =
                std::max(view.width,
                         node_left(data, level) + 6 +
                             font.width(decode_utf8(data.items[index].text)));
        }
        view.cell = view.width;
    } else if (report) {
        view.count = count;
        view.row = std::max(font.height() + 2, 17);
        if (pictures) {
            view.row =
                std::max(view.row, static_cast<int>(data.small_height) + 1);
        }
        for (const auto& column : data.columns) {
            view.width += px(static_cast<double>(column.width));
        }
        view.cell = view.width;
        if (!data.hide_headers) {
            view.header = Box{view.area.left, view.area.top, view.area.right,
                              view.area.top + font.height() + 7};
            view.area.top = view.header.bottom;
        }
    } else if (large) {
        view.cell = 75;
        view.row = 2 * font.height() + 12 +
                   (pictures ? static_cast<int>(data.image_height) : 0);
    } else {
        view.cell = std::max(widest + small + box + 12, 40);
        view.row = std::max(font.height() + 2, 17);
        if (pictures) {
            view.row =
                std::max(view.row, static_cast<int>(data.small_height) + 1);
        }
    }
    const Box room = view.area;
    const bool flows = !tree && !report;
    // A bar takes room, which may ask for the other one.
    for (int pass = 0; pass < 3; ++pass) {
        view.area =
            Box{room.left, room.top, room.right - (view.vertical ? kBar : 0),
                room.bottom - (view.horizontal ? kBar : 0)};
        const int across = std::max(view.area.width(), 1);
        const int down = std::max(view.area.height(), 1);
        view.rows = std::max(down / std::max(view.row, 1), 1);
        if (flows && data.view == 2) {
            // Down and then across: the bar moves whole columns.
            view.columns = std::max(across / view.cell, 1);
            view.count = (count + view.rows - 1) / view.rows;
            view.horizontal = view.count > view.columns;
            continue;
        }
        if (flows) {
            view.columns = std::max(across / view.cell, 1);
            view.count = (count + view.columns - 1) / view.columns;
        }
        view.vertical = view.count > view.rows;
        view.horizontal = !flows && view.width > across;
    }
    if (view.vertical) {
        view.down =
            Box{view.area.right, room.top, room.right, view.area.bottom};
    }
    if (view.horizontal) {
        view.across =
            Box{room.left, view.area.bottom, view.area.right, room.bottom};
    }
    const bool list = flows && data.view == 2;
    view.most_top =
        std::max(view.count - (list ? view.columns : view.rows), 0L);
    view.most_left = std::max(view.width - view.area.width(), 0);
    return view;
}

// Where the item at a place of a list view is (in all of its width).
Box DrawnHost::item_box(const Window& entry, const ScrollView& view,
                        const long index) const {
    const CommonSnapshot& data = *entry.common;
    long across = 0;
    long down = index - entry.top;
    if (data.kind == "listview" && data.view == 2) {
        across = index / view.rows - entry.top;
        down = index % view.rows;
    } else if (data.kind == "listview" && data.view != 3) {
        across = index % view.columns;
        down = index / view.columns - entry.top;
    }
    const int left = view.area.left + static_cast<int>(across) * view.cell -
                     (view.most_left > 0 ? entry.scroll : 0);
    const int top = view.area.top + static_cast<int>(down) * view.row;
    return Box{left, top, left + std::max(view.cell, 1), top + view.row};
}

int DrawnHost::node_left(const CommonSnapshot& tree, const int level) {
    int left = 3 + level * kIndent;
    if ((tree.style & 6) != 0) {
        left += kIndent - 3;  // the button or the line to it
    }
    if (tree.checkboxes) {
        left += 17;
    }
    if (!tree.images.empty()) {
        left += static_cast<int>(tree.image_width) + 3;
    }
    return left;
}

// The item under a point, as a place among those shown.
long DrawnHost::item_at(const Window& entry, const ScrollView& view,
                        const int x, const int y) const {
    if (!view.area.holds(x, y)) {
        return -1;
    }
    const CommonSnapshot& data = *entry.common;
    const long count = data.kind == "treeview"
                           ? view.count
                           : static_cast<long>(data.items.size());
    for (long i = 0; i < count; ++i) {
        if (item_box(entry, view, i).holds(x, y)) {
            return i;
        }
    }
    return -1;
}

void DrawnHost::keep_in_view(Window& entry, const ScrollView& view) const {
    const CommonSnapshot& data = *entry.common;
    if (std::exchange(entry.reveal, false) && data.selected >= 0) {
        long at = data.selected;
        if (data.kind == "treeview") {
            at = -1;
            const auto rows = tree_rows(data);
            for (std::size_t i = 0; i < rows.size(); ++i) {
                if (static_cast<long>(rows[i].first) == data.selected) {
                    at = static_cast<long>(i);
                }
            }
        } else if (data.view == 2) {
            at /= view.rows;
        } else if (data.view != 3) {
            at /= view.columns;
        }
        const long shown =
            view.horizontal && data.view == 2 ? view.columns : view.rows;
        if (at >= 0) {
            entry.top = std::clamp(entry.top, std::max(at - shown + 1, 0L), at);
        }
    }
    entry.top = std::clamp(entry.top, 0L, view.most_top);
    entry.scroll = std::clamp(entry.scroll, 0, view.most_left);
}

void DrawnHost::paint_view_bars(Canvas& canvas, const Window& entry,
                                const ScrollView& view) const {
    if (view.vertical) {
        draw_scroll(
            canvas, view.down, false,
            scroll_thumb(view.down, false, static_cast<double>(view.count),
                         static_cast<double>(view.rows),
                         static_cast<double>(entry.top)),
            entry.enabled);
    }
    if (view.horizontal) {
        const bool columns = view.most_left == 0;
        draw_scroll(canvas, view.across, true,
                    columns ? scroll_thumb(view.across, true,
                                           static_cast<double>(view.count),
                                           static_cast<double>(view.columns),
                                           static_cast<double>(entry.top))
                            : scroll_thumb(view.across, true, view.width,
                                           view.area.width(), entry.scroll),
                    entry.enabled);
    }
    if (view.vertical && view.horizontal) {
        canvas.fill(Box{view.across.right, view.down.bottom, view.down.right,
                        view.across.bottom},
                    kFace);
    }
}

// A press on a scroll bar of the view. False: it was elsewhere.
bool DrawnHost::press_view_bar(const WindowId window, Window& entry,
                               const ScrollView& view, const int x,
                               const int y) {
    const bool vertical = view.vertical && view.down.holds(x, y);
    if (!vertical && !(view.horizontal && view.across.holds(x, y))) {
        return false;
    }
    const Box& bar = vertical ? view.down : view.across;
    const bool pixels = !vertical && view.most_left > 0;
    const long page = pixels     ? view.area.width()
                      : vertical ? view.rows
                                 : view.columns;
    const long range = pixels ? view.width : view.count;
    const long now = pixels ? entry.scroll : entry.top;
    const Box thumb =
        scroll_thumb(bar, !vertical, static_cast<double>(range),
                     static_cast<double>(page), static_cast<double>(now));
    const int at = vertical ? y - bar.top : x - bar.left;
    const int length = vertical ? bar.height() : bar.width();
    const int end = std::min(kBar, length / 2);
    if (thumb.holds(x, y)) {
        dragging_ = window;
        drag_from_ = vertical ? y : x;
        drag_value_ = now;
        drag_flat_ = !vertical;
        drag_most_ = range - page;
        drag_room_ = std::max(
            length - 2 * end - (vertical ? thumb.height() : thumb.width()), 1);
        return true;
    }
    const int middle = vertical ? thumb.top - bar.top : thumb.left - bar.left;
    const long small = pixels ? 20 : 1;
    const long next = now + (at < end             ? -small
                             : at >= length - end ? small
                             : at < middle        ? -page
                                                  : page);
    if (pixels) {
        entry.scroll = static_cast<int>(
            std::clamp(next, 0L, static_cast<long>(view.most_left)));
    } else {
        entry.top = std::clamp(next, 0L, view.most_top);
    }
    return true;
}

// The pointer moves with the thumb of a view or a slider held.
void DrawnHost::drag_common(const WindowId window, Window& entry, const int x,
                            const int y) {
    const double moved = (drag_flat_ ? x : y) - drag_from_;
    const long value = std::clamp(
        drag_value_ +
            std::lround(moved * static_cast<double>(drag_most_) / drag_room_),
        0L, std::max(drag_most_, 0L));
    const CommonSnapshot& data = *entry.common;
    if (data.kind == "slider") {
        const long position = data.min + value;
        if (position != slider_told_) {
            slider_told_ = position;
            common_input(window, "value", std::to_string(position));
        }
    } else if (drag_flat_ && !(data.kind == "listview" && data.view == 2)) {
        entry.scroll = static_cast<int>(value);
    } else {
        entry.top = value;
    }
}

// ----- Bars: toolbar, status bar, tabs --------------------------------------

std::vector<Box> DrawnHost::bar_items(const Window& entry,
                                      const Box& whole) const {
    const CommonSnapshot& data = *entry.common;
    const Font font = font_of(entry.font);
    std::vector<Box> boxes;
    const int image_width =
        data.images.empty() ? 16 : static_cast<int>(data.image_width);
    if (data.kind == "statusbar") {
        int x = whole.left;
        for (const auto& panel : data.items) {
            const int width = !panel.visible ? 0
                              : panel.width > 0
                                  ? px(static_cast<double>(panel.width))
                                  : 96;
            boxes.push_back(Box{x, whole.top + 2, x + width, whole.bottom});
            x += width + (width > 0 ? 2 : 0);
        }
        return boxes;
    }
    if (data.kind == "tabstrip") {
        const int height =
            std::max(font.height(), data.images.empty()
                                        ? 0
                                        : static_cast<int>(data.image_height)) +
            7;
        int x = whole.left + 2;
        for (const auto& tab : data.items) {
            const int picture = tab.image >= 0 ? image_width + 4 : 0;
            const int width = std::max(
                font.width(caption_of(tab.text).text) + picture + 14, 42);
            boxes.push_back(
                Box{x, whole.top + 2, x + width, whole.top + 2 + height});
            x += width;
        }
        return boxes;
    }
    // A toolbar: a picture with its text below or beside it.
    const bool beside = data.text_align == 1;
    const int image_height =
        data.images.empty() ? 15 : static_cast<int>(data.image_height);
    bool texts = false;
    for (const auto& button : data.items) {
        texts = texts || !button.text.empty();
    }
    int height = image_height + 7;
    if (beside) {
        height = std::max(height, font.height() + 7);
    } else if (texts || data.images.empty()) {
        height += font.height() + 1;
    }
    height = std::max(height, 22);
    // The model gives a bar of one row its height.
    int x = whole.left;
    int y = whole.top + 2;
    for (const auto& button : data.items) {
        const int text = button.text.empty()
                             ? 0
                             : font.width(caption_of(button.text).text) + 7;
        int width =
            beside ? image_width + 7 + text : std::max(image_width + 7, text);
        if (data.images.empty() && !beside) {
            width = std::max(width, 36);
        }
        if (button.style == 3) {
            width = 8;
        } else if (button.style == 4) {
            width = std::max(px(static_cast<double>(button.width)), 8);
        } else if (button.style == 5) {
            width += kDropArrow;
        }
        if (!button.visible) {
            width = 0;
        }
        if (x > whole.left && x + width > whole.right) {
            x = whole.left;
            y += height;
        }
        boxes.push_back(Box{x, y, x + width, y + height});
        x += width;
    }
    return boxes;
}

long DrawnHost::bar_item_at(const Window& entry, const Box& whole, const int x,
                            const int y) const {
    const auto boxes = bar_items(entry, whole);
    for (std::size_t i = 0; i < boxes.size(); ++i) {
        if (boxes[i].holds(x, y)) {
            return static_cast<long>(i);
        }
    }
    return -1;
}

namespace {

// The way of a slider's thumb: its middle at the lowest and highest value.
struct SliderTrack {
    int first{0};
    int last{0};
    int middle{0};  // across
};
[[nodiscard]] SliderTrack track_of(const CommonSnapshot& data,
                                   const Box& whole) {
    SliderTrack track;
    const int length = data.vertical ? whole.height() : whole.width();
    const int start = data.vertical ? whole.top : whole.left;
    track.first = start + 13;
    track.last = std::max(start + length - 14, track.first + 1);
    const int breadth = data.vertical ? whole.width() : whole.height();
    const int side = data.vertical ? whole.left : whole.top;
    track.middle = side + std::min(breadth / 2, data.tick_style == 2   ? breadth
                                                : data.tick_style == 1 ? 22
                                                                       : 14);
    return track;
}
[[nodiscard]] int slider_at(const CommonSnapshot& data,
                            const SliderTrack& track, const long value) {
    const double span = std::max(static_cast<double>(data.max - data.min), 1.0);
    return track.first +
           static_cast<int>(std::lround(
               std::clamp(static_cast<double>(value - data.min) / span, 0.0,
                          1.0) *
               (track.last - track.first)));
}
[[nodiscard]] Box slider_thumb(const CommonSnapshot& data, const Box& whole) {
    const SliderTrack track = track_of(data, whole);
    const int at = slider_at(data, track, data.value);
    return data.vertical
               ? Box{track.middle - 10, at - 5, track.middle + 10, at + 6}
               : Box{at - 5, track.middle - 10, at + 6, track.middle + 10};
}

}  // namespace

// ----- Painting -------------------------------------------------------------

void DrawnHost::paint_common(Canvas& canvas, Window& entry, const Hit& hit,
                             const bool focused) {
    const CommonSnapshot& data = *entry.common;
    const Box& box = hit.whole;
    if (data.kind == "treeview" || data.kind == "listview") {
        paint_view(canvas, entry, hit, focused);
        return;
    }
    if (data.kind == "monthview") {
        paint_month(canvas, entry, box);
        return;
    }
    if (data.kind == "dtpicker") {
        paint_picker(canvas, entry, hit, focused);
        return;
    }
    const Font font = font_of(entry.font);
    canvas.fill(box, kFace);
    if (data.kind == "progressbar") {
        canvas.edge(box, true);
        const Box room = inner(box, 3);
        const double span =
            std::max(static_cast<double>(data.max - data.min), 1.0);
        const double part = std::clamp(
            static_cast<double>(data.value - data.min) / span, 0.0, 1.0);
        const int length = data.vertical ? room.height() : room.width();
        const int breadth = data.vertical ? room.width() : room.height();
        const int full = static_cast<int>(std::lround(part * length));
        const int block =
            data.smooth ? std::max(length, 1) : std::max(breadth * 2 / 3, 3);
        for (int at = 0; at < full; at += block + 2) {
            const int end = std::min(data.smooth ? full : at + block, length);
            canvas.fill(data.vertical ? Box{room.left, room.bottom - end,
                                            room.right, room.bottom - at}
                                      : Box{room.left + at, room.top,
                                            room.left + end, room.bottom},
                        kChosen);
        }
    } else if (data.kind == "slider") {
        const SliderTrack track = track_of(data, box);
        const bool flat = !data.vertical;
        const auto place = [&](const int from, const int to, const int upper,
                               const int lower) {
            return flat ? Box{from, upper, to, lower}
                        : Box{upper, from, lower, to};
        };
        canvas.edge(place(track.first - 5, track.last + 6, track.middle - 2,
                          track.middle + 2),
                    true);
        if (data.select_range && data.sel_length > 0) {
            canvas.fill(
                place(slider_at(data, track, data.sel_start),
                      slider_at(data, track, data.sel_start + data.sel_length) +
                          1,
                      track.middle - 1, track.middle + 1),
                kChosen);
        }
        if (data.tick_style != 3) {
            const auto tick = [&](const long value) {
                const int at = slider_at(data, track, value);
                if (data.tick_style != 1) {
                    canvas.fill(
                        place(at, at + 1, track.middle + 12, track.middle + 16),
                        kGray);
                }
                if (data.tick_style != 0) {
                    canvas.fill(
                        place(at, at + 1, track.middle - 16, track.middle - 12),
                        kGray);
                }
            };
            // No denser than a tick on every second pixel.
            const long least =
                2 * (data.max - data.min) / (track.last - track.first) + 1;
            const long step = std::max(
                {data.tick_frequency, 1L,
                 data.max - data.min > track.last - track.first ? least : 1L});
            for (long value = data.min; value < data.max; value += step) {
                tick(value);
            }
            tick(data.max);
        }
        const Box thumb = slider_thumb(data, box);
        canvas.fill(thumb, kFace);
        canvas.edge(thumb, false);
        if (focused) {
            canvas.rim(box, kShade, kShade);
        }
    } else if (data.kind == "updown") {
        const bool tall = data.vertical;
        const int half =
            tall ? (box.top + box.bottom) / 2 : (box.left + box.right) / 2;
        const bool held = captured_ == hit.window && pressed_inside_;
        const auto part = [&](const Box& button, const int direction,
                              const bool up) {
            draw_arrow(canvas, button, direction, entry.enabled);
            if (held && entry.selection == (up ? 1 : 2)) {
                canvas.rim(button, kGray, kGray);
            }
        };
        if (tall) {
            part(Box{box.left, box.top, box.right, half}, 0, true);
            part(Box{box.left, half, box.right, box.bottom}, 1, false);
        } else {
            part(Box{box.left, box.top, half, box.bottom}, 2, false);
            part(Box{half, box.top, box.right, box.bottom}, 3, true);
        }
    } else if (data.kind == "statusbar") {
        const auto panel = [&](const Box& place, const std::string& text,
                               const long alignment, const bool enabled) {
            canvas.clip(common(hit.area, place));
            canvas.rim(place, kShade, kField);
            const auto shown =
                fitted(decode_utf8(text), font, place.width() - 6);
            const int spare = place.width() - font.width(shown);
            canvas.text(alignment == 1   ? place.left + spare / 2
                        : alignment == 2 ? place.left + spare - 3
                                         : place.left + 3,
                        (place.top + place.bottom - font.height()) / 2, shown,
                        font, enabled ? kText : kGray);
        };
        if (data.style == 1) {
            panel(Box{box.left, box.top + 2, box.right, box.bottom},
                  data.simple_text, 0, true);
        } else {
            const auto places = bar_items(entry, box);
            for (std::size_t i = 0; i < places.size(); ++i) {
                if (!places[i].empty()) {
                    panel(places[i], data.items[i].text,
                          data.items[i].alignment, data.items[i].enabled);
                }
            }
        }
        canvas.clip(hit.area);
    } else if (data.kind == "tabstrip") {
        const auto places = bar_items(entry, box);
        const int below = places.empty() ? box.top : places.front().bottom;
        canvas.edge(Box{box.left, below, box.right, box.bottom}, false);
        for (std::size_t i = 0; i < places.size(); ++i) {
            const auto& tab = data.items[i];
            const bool front = static_cast<long>(i) == data.selected;
            Box place = places[i];
            if (front) {
                place = Box{place.left - 2, place.top - 2, place.right + 2,
                            place.bottom + 2};
            }
            canvas.fill(place, kFace);
            canvas.fill(Box{place.left, place.top + 2, place.left + 1,
                            place.bottom - (front ? 1 : 0)},
                        kField);
            canvas.fill(
                Box{place.left + 2, place.top, place.right - 2, place.top + 1},
                kField);
            canvas.fill(Box{place.right - 1, place.top + 2, place.right,
                            place.bottom - (front ? 1 : 0)},
                        kGray);
            int x = place.left + 7 + (front ? 2 : 0);
            if (tab.image >= 0) {
                draw_picture(canvas, data.images, tab.image, x,
                             (place.top + place.bottom -
                              static_cast<int>(data.image_height)) /
                                 2,
                             data.image_width, data.image_height);
                x += static_cast<int>(data.image_width) + 4;
            }
            draw_caption(
                canvas, x, (place.top + place.bottom - font.height()) / 2,
                caption_of(tab.text), font, entry.enabled ? kText : kGray);
            if (front && focused) {
                canvas.rim(inner(place, 3), kShade, kShade);
            }
        }
    } else if (data.kind == "toolbar") {
        const auto places = bar_items(entry, box);
        const bool beside = data.text_align == 1;
        const int image_width =
            data.images.empty() ? 16 : static_cast<int>(data.image_width);
        const int image_height =
            data.images.empty() ? 15 : static_cast<int>(data.image_height);
        for (std::size_t i = 0; i < places.size(); ++i) {
            const auto& button = data.items[i];
            const Box& place = places[i];
            if (place.empty() || button.style == 4) {
                continue;
            }
            if (button.style == 3) {
                if (data.style == 1) {
                    const int middle = (place.left + place.right) / 2;
                    canvas.fill(Box{middle - 1, place.top + 2, middle,
                                    place.bottom - 2},
                                kShade);
                    canvas.fill(Box{middle, place.top + 2, middle + 1,
                                    place.bottom - 2},
                                kField);
                }
                continue;
            }
            const long index = static_cast<long>(i);
            const bool held = captured_ == hit.window && pressed_inside_ &&
                              entry.selection == index;
            const bool down = held || button.value == 1;
            if (down) {
                if (!held) {
                    canvas.fill(place, kTrack);
                }
                canvas.rim(place, kShade, kField);
            } else if (data.style != 1) {
                canvas.edge(place, false);
            } else if (entry.hot == index && button.enabled) {
                canvas.rim(place, kField, kShade);
            }
            const int shift = down ? 1 : 0;
            const int right =
                place.right - (button.style == 5 ? kDropArrow : 0);
            const Caption label = caption_of(button.text);
            const int text_width = font.width(label.text);
            const std::uint32_t ink = button.enabled ? kText : kGray;
            int x = place.left + 3;
            int y = (place.top + place.bottom - image_height) / 2;
            if (!beside) {
                x = (place.left + right - image_width) / 2;
                y = button.text.empty() && !data.images.empty() ? y
                                                                : place.top + 3;
            }
            draw_picture(canvas, data.images, button.image, x + shift,
                         y + shift, image_width, image_height);
            draw_caption(
                canvas,
                shift + (beside ? x + image_width + 4
                                : (place.left + right - text_width) / 2),
                shift + (beside ? (place.top + place.bottom - font.height()) / 2
                                : y + image_height + 1),
                label, font, ink);
            if (button.style == 5) {
                const int middle = (right + place.right) / 2 - 1;
                const int top = (place.top + place.bottom) / 2 - 1;
                for (int step = 0; step < 3; ++step) {
                    canvas.fill(Box{middle - 2 + step, top + step,
                                    middle + 3 - step, top + step + 1},
                                ink);
                }
            }
        }
    }
}

void DrawnHost::paint_view(Canvas& canvas, Window& entry, const Hit& hit,
                           const bool focused) {
    const CommonSnapshot& data = *entry.common;
    const Font font = font_of(entry.font);
    canvas.fill(hit.whole, entry.back >= 0 ? rgb(entry.back) : kField);
    canvas.edge(hit.whole, true);
    const ScrollView view = view_of(entry, hit.whole);
    keep_in_view(entry, view);
    const std::uint32_t ink = !entry.enabled    ? kGray
                              : entry.fore >= 0 ? rgb(entry.fore)
                                                : kText;
    const auto mark = [&](const int x, const Box& row, const bool checked) {
        const int top = (row.top + row.bottom - 13) / 2;
        const Box square{x, top, x + 13, top + 13};
        canvas.fill(square, kField);
        canvas.edge(square, true);
        if (checked) {
            draw_check(canvas, x + 3, top + 2, kText);
        }
    };
    canvas.clip(common(hit.area, view.area));
    if (data.kind == "treeview") {
        const auto rows = tree_rows(data);
        const bool buttons = (data.style & 2) != 0;
        const bool lines = (data.style & 4) != 0;
        for (long i = entry.top; i < view.count && i <= entry.top + view.rows;
             ++i) {
            const auto& [index, level] = rows[static_cast<std::size_t>(i)];
            const auto& node = data.items[index];
            const Box row = item_box(entry, view, i);
            const int middle = (row.top + row.bottom) / 2;
            const int button = row.left + 3 + level * kIndent + 5;
            const bool parent =
                index + 1U < data.items.size() &&
                data.items[index + 1U].parent == static_cast<long>(index);
            if (lines) {
                // To the row above and below, and to the node.
                const auto has_next = [&](const std::size_t of) {
                    for (std::size_t n = of + 1U; n < data.items.size(); ++n) {
                        if (data.items[n].parent == data.items[of].parent) {
                            return true;
                        }
                    }
                    return false;
                };
                if (i > 0) {
                    canvas.fill(Box{button, row.top, button + 1, middle},
                                kShade);
                }
                if (has_next(index)) {
                    canvas.fill(Box{button, middle, button + 1, row.bottom},
                                kShade);
                }
                canvas.fill(Box{button, middle, button + 10, middle + 1},
                            kShade);
                long above = node.parent;
                for (int up = level - 1; up >= 0 && above >= 0; --up) {
                    const auto at = static_cast<std::size_t>(above);
                    if (has_next(at)) {
                        const int x = button - (level - up) * kIndent;
                        canvas.fill(Box{x, row.top, x + 1, row.bottom}, kShade);
                    }
                    above = data.items[at].parent;
                }
            }
            if (buttons && parent) {
                const Box square{button - 4, middle - 4, button + 5,
                                 middle + 5};
                canvas.fill(square, kField);
                canvas.rim(square, kShade, kShade);
                canvas.fill(Box{button - 2, middle, button + 3, middle + 1},
                            kText);
                if (!node.expanded) {
                    canvas.fill(Box{button, middle - 2, button + 1, middle + 3},
                                kText);
                }
            }
            int x = row.left + node_left(data, level);
            const bool chosen = static_cast<long>(index) == data.selected;
            if (!data.images.empty()) {
                x -= static_cast<int>(data.image_width) + 3;
                draw_picture(
                    canvas, data.images,
                    chosen && node.image2 >= 0 ? node.image2 : node.image, x,
                    (row.top + row.bottom -
                     static_cast<int>(data.image_height)) /
                        2,
                    data.image_width, data.image_height);
            }
            if (data.checkboxes) {
                mark(x - 17, row, node.checked);
            }
            x = row.left + node_left(data, level);
            Font own = font;
            own.bold = own.bold || node.bold;
            const auto text = decode_utf8(node.text);
            if (chosen) {
                canvas.fill(
                    Box{x, row.top, x + own.width(text) + 4, row.bottom},
                    focused ? kChosen : kTrack);
            }
            canvas.text(x + 2, middle - own.height() / 2, text, own,
                        chosen && focused ? kField : ink);
        }
    } else {
        const bool report = data.view == 3;
        const bool large = data.view == 0;
        const auto& images = large ? data.images : data.small_images;
        const long width = large ? data.image_width : data.small_width;
        const long height = large ? data.image_height : data.small_height;
        const long count = static_cast<long>(data.items.size());
        for (long i = 0; i < count; ++i) {
            const Box row = item_box(entry, view, i);
            if (common(row, view.area).empty()) {
                continue;
            }
            const auto& item = data.items[static_cast<std::size_t>(i)];
            const bool chosen = item.selected;
            const std::uint32_t color = chosen && focused ? kField : ink;
            const std::uint32_t mark_color = focused ? kChosen : kTrack;
            const auto text = decode_utf8(item.text);
            if (large) {
                const int picture =
                    images.empty() ? 0 : static_cast<int>(height);
                draw_picture(
                    canvas, images, item.image,
                    (row.left + row.right - static_cast<int>(width)) / 2,
                    row.top + 2, width, height);
                const auto shown = fitted(text, font, view.cell - 6);
                const int long_ = font.width(shown);
                const int x = (row.left + row.right - long_) / 2;
                const int y = row.top + picture + 5;
                if (chosen) {
                    canvas.fill(
                        Box{x - 2, y - 1, x + long_ + 2, y + font.height() + 1},
                        mark_color);
                }
                canvas.text(x, y, shown, font, color);
                if (data.checkboxes) {
                    mark(row.left + 2, Box{0, row.top + 2, 0, row.top + 17},
                         item.checked);
                }
                continue;
            }
            const int first = report ? (data.columns.empty()
                                            ? 0
                                            : px(static_cast<double>(
                                                  data.columns.front().width)))
                                     : view.cell;
            const Box cell{row.left, row.top, row.left + first, row.bottom};
            canvas.clip(common(common(hit.area, view.area),
                               report && data.full_row ? row : cell));
            int x = row.left + 2;
            if (data.checkboxes) {
                mark(x, row, item.checked);
                x += 17;
            }
            if (!images.empty()) {
                draw_picture(
                    canvas, images, item.image2, x,
                    (row.top + row.bottom - static_cast<int>(height)) / 2,
                    width, height);
                x += static_cast<int>(width) + 3;
            }
            if (chosen) {
                const int end =
                    report && data.full_row
                        ? row.right
                        : std::min(x + font.width(text) + 4, cell.right);
                canvas.fill(Box{x, row.top, end, row.bottom}, mark_color);
            }
            const int y = (row.top + row.bottom - font.height()) / 2;
            canvas.clip(common(common(hit.area, view.area), cell));
            canvas.text(x + 2, y, fitted(text, font, cell.right - x - 4), font,
                        color);
            canvas.clip(common(hit.area, view.area));
            if (!report) {
                continue;
            }
            int left = cell.right;
            for (std::size_t c = 1; c < data.columns.size(); ++c) {
                const auto& column = data.columns[c];
                const int wide = px(static_cast<double>(column.width));
                if (c - 1U < item.cells.size() && wide > 0) {
                    const auto shown =
                        fitted(decode_utf8(item.cells[c - 1U]), font, wide - 8);
                    const int spare = wide - font.width(shown);
                    canvas.text(column.alignment == 1   ? left + spare - 6
                                : column.alignment == 2 ? left + spare / 2
                                                        : left + 6,
                                y, shown, font, data.full_row ? color : ink);
                }
                left += wide;
            }
        }
        if (report && data.gridlines) {
            for (int y = view.area.top + view.row - 1; y < view.area.bottom;
                 y += view.row) {
                canvas.fill(Box{view.area.left, y, view.area.right, y + 1},
                            kTrack);
            }
            int x = view.area.left - entry.scroll;
            for (const auto& column : data.columns) {
                x += px(static_cast<double>(column.width));
                canvas.fill(Box{x - 1, view.area.top, x, view.area.bottom},
                            kTrack);
            }
        }
    }
    canvas.clip(common(hit.area, view.header));
    if (!view.header.empty()) {
        canvas.fill(view.header, kFace);
        int x = view.header.left - entry.scroll;
        for (std::size_t i = 0; i < data.columns.size(); ++i) {
            const auto& column = data.columns[i];
            const Box place{x, view.header.top,
                            x + px(static_cast<double>(column.width)),
                            view.header.bottom};
            const bool down = captured_ == hit.window && pressed_inside_ &&
                              header_ == static_cast<long>(i);
            if (down) {
                canvas.rim(place, kShade, kShade);
            } else {
                canvas.edge(place, false);
            }
            const auto shown =
                fitted(decode_utf8(column.text), font, place.width() - 10);
            const int spare = place.width() - font.width(shown);
            canvas.text(column.alignment == 1   ? place.left + spare - 5
                        : column.alignment == 2 ? place.left + spare / 2
                                                : place.left + 5,
                        place.top + 3 + (down ? 1 : 0), shown, font, kText);
            x = place.right;
        }
        if (x < view.header.right) {
            canvas.edge(Box{x, view.header.top, view.header.right + 2,
                            view.header.bottom},
                        false);
        }
    }
    canvas.clip(hit.area);
    paint_view_bars(canvas, entry, view);
}

// ----- The mouse ------------------------------------------------------------

void DrawnHost::press_common(const Hit& hit, const DisplayEvent& event) {
    Window& entry = *find(hit.window);
    const CommonSnapshot& data = *entry.common;
    const int x = event.x;
    const int y = event.y;
    if (data.kind == "monthview") {
        press_month(hit, event);
        return;
    }
    if (data.kind == "dtpicker") {
        press_picker(hit, event);
        return;
    }
    if (data.kind == "slider") {
        const Box thumb = slider_thumb(data, hit.whole);
        const SliderTrack track = track_of(data, hit.whole);
        slider_told_ = data.value;
        if (thumb.holds(x, y)) {
            dragging_ = hit.window;
            drag_flat_ = !data.vertical;
            drag_from_ = data.vertical ? y : x;
            drag_value_ = data.value - data.min;
            drag_most_ = data.max - data.min;
            drag_room_ = std::max(track.last - track.first, 1);
        } else {
            const bool before = data.vertical ? y < thumb.top : x < thumb.left;
            static_cast<void>(common_key(hit.window, entry, hit.whole,
                                         before ? 33 : 34, 0, 0));
        }
        return;
    }
    if (data.kind == "updown") {
        const bool up = data.vertical
                            ? y < (hit.whole.top + hit.whole.bottom) / 2
                            : x >= (hit.whole.left + hit.whole.right) / 2;
        entry.selection = up ? 1 : 2;
        common_input(hit.window, "step", up ? "up" : "down");
        return;
    }
    if (data.kind == "statusbar" || data.kind == "tabstrip" ||
        data.kind == "toolbar") {
        const long at = bar_item_at(entry, hit.whole, x, y);
        entry.selection = at;
        if (at < 0) {
            return;
        }
        const auto& item = data.items[static_cast<std::size_t>(at)];
        const std::string number = std::to_string(at + 1);
        if (data.kind == "tabstrip") {
            if (at != data.selected) {
                common_input(hit.window, "select", number);
            }
        } else if (data.kind == "statusbar" && data.style != 1) {
            if (double_click_) {
                common_input(hit.window, "paneldbl", number);
            }
        } else if (data.kind == "toolbar") {
            if (!item.enabled || item.style == 3 || item.style == 4) {
                entry.selection = -1;
            } else if (item.style == 5 &&
                       x >= bar_items(entry,
                                      hit.whole)[static_cast<std::size_t>(at)]
                                    .right -
                                kDropArrow) {
                common_input(hit.window, "dropdown", number);
                open_button_menu(hit.window, at);
            }
        }
        return;
    }
    if (data.kind != "treeview" && data.kind != "listview") {
        return;
    }
    const ScrollView view = view_of(entry, hit.whole);
    header_ = -1;
    if (press_view_bar(hit.window, entry, view, x, y)) {
        captured_ = kNoWindow;
        return;
    }
    if (view.header.holds(x, y)) {
        int left = view.header.left - entry.scroll;
        for (std::size_t i = 0; i < data.columns.size(); ++i) {
            const int right =
                left + px(static_cast<double>(data.columns[i].width));
            if (x >= left && x < right) {
                header_ = static_cast<long>(i);
            }
            left = right;
        }
        return;
    }
    const long at = item_at(entry, view, x, y);
    if (at < 0) {
        return;
    }
    const Box row = item_box(entry, view, at);
    if (data.kind == "treeview") {
        const auto rows = tree_rows(data);
        const auto& [index, level] = rows[static_cast<std::size_t>(at)];
        const auto& node = data.items[index];
        const std::string number = std::to_string(node.index);
        const int inside = x - row.left;
        const int text = node_left(data, level);
        const int check =
            text - 17 -
            (data.images.empty() ? 0 : static_cast<int>(data.image_width) + 3);
        const bool parent =
            index + 1U < data.items.size() &&
            data.items[index + 1U].parent == static_cast<long>(index);
        const int button = 3 + level * kIndent;
        const bool on_node =
            inside >= check + (data.checkboxes ? 0 : 17) &&
            inside <
                text + 6 + font_of(entry.font).width(decode_utf8(node.text));
        if (parent && (((data.style & 2) != 0 && inside >= button &&
                        inside < button + 12) ||
                       (double_click_ && on_node))) {
            common_input(hit.window, node.expanded ? "collapse" : "expand",
                         number);
        } else if (data.checkboxes && inside >= check && inside < check + 15) {
            common_input(hit.window, "check", number);
        } else if (on_node && static_cast<long>(index) != data.selected) {
            common_input(hit.window, "click", number);
        }
        return;
    }
    const auto& item = data.items[static_cast<std::size_t>(at)];
    const std::string number = std::to_string(item.index);
    if (data.checkboxes && x < row.left + 17) {
        common_input(hit.window, "check", number);
    } else if (double_click_) {
        common_input(hit.window, "dblclick", number);
    } else if ((event.shift & 2) != 0) {
        common_input(hit.window, "click", number + " ctrl");
    } else if (!item.selected) {
        common_input(hit.window, "click", number);
    }
}

void DrawnHost::release_common(const Hit& hit, const int x, const int y,
                               const bool inside) {
    Window& entry = *find(hit.window);
    const CommonSnapshot& data = *entry.common;
    if (data.kind == "monthview") {
        release_month(hit.window, entry);
    } else if (data.kind == "updown" && entry.selection > 0) {
        common_input(hit.window, "release",
                     entry.selection == 1 ? "up" : "down");
        entry.selection = -1;
    } else if (data.kind == "toolbar" || data.kind == "statusbar") {
        const long at = entry.selection;
        entry.selection = -1;
        if (inside && at >= 0 && bar_item_at(entry, hit.whole, x, y) == at &&
            !double_click_ && !(data.kind == "statusbar" && data.style == 1)) {
            common_input(hit.window,
                         data.kind == "toolbar" ? "button" : "panel",
                         std::to_string(at + 1));
        } else if (inside && at >= 0 && data.kind == "toolbar") {
            common_input(hit.window, "button", std::to_string(at + 1));
        }
    } else if (data.kind == "listview" && header_ >= 0) {
        if (inside && view_of(entry, hit.whole).header.holds(x, y)) {
            common_input(hit.window, "columnclick",
                         std::to_string(header_ + 1));
        }
        header_ = -1;
    }
}

// The menu of a drop-down button, below it.
void DrawnHost::open_button_menu(const WindowId window, const long button) {
    Window& entry = *find(window);
    const auto& cells =
        entry.common->items[static_cast<std::size_t>(button)].cells;
    if (cells.empty()) {
        return;
    }
    entry.items = cells;
    entry.top = 0;
    open_list(window);
    if (popups_.empty()) {
        return;
    }
    popups_.back().button = button;
    popups_.back().index = -1;
    const Window& form = *find(form_of(window));
    const auto [left, top] = display_->origin(form.native);
    for (const Hit& hit : layout(form_of(window))) {
        if (hit.window == window) {
            const Box place =
                bar_items(entry, hit.whole)[static_cast<std::size_t>(button)];
            popups_.back().x = left + place.left;
            popups_.back().y = top + place.bottom;
        }
    }
    display_->move(popups_.back().native, popups_.back().x, popups_.back().y);
    entry.selection = -1;
}

// What the pointer is over: the tip of a button, tab or panel.
void DrawnHost::hover_common(Window& entry, const Box& whole, const int x,
                             const int y) {
    const CommonSnapshot& data = *entry.common;
    if (data.kind != "toolbar" && data.kind != "tabstrip" &&
        data.kind != "statusbar") {
        return;
    }
    const long at = bar_item_at(entry, whole, x, y);
    if (at == entry.hot) {
        return;
    }
    entry.hot = at;
    entry.item_tip = at >= 0 && data.show_tips
                         ? data.items[static_cast<std::size_t>(at)].tip
                         : std::string{};
    hide_tip();
    hovered_ = kNoWindow;  // looked at anew
}

void DrawnHost::wheel_common(Window& entry, const Box& whole, const long step) {
    if (entry.common->kind == "treeview" || entry.common->kind == "listview") {
        const ScrollView view = view_of(entry, whole);
        entry.top = std::clamp(entry.top + step, 0L, view.most_top);
    }
}

// ----- Keys -----------------------------------------------------------------

UiHost::KeyResult DrawnHost::common_key(const WindowId window, Window& entry,
                                        const Box& whole, const long code,
                                        const long shift, const long ascii) {
    const CommonSnapshot& data = *entry.common;
    const auto post = [&](const std::string& action, const std::string& rest) {
        common_input(window, action, rest);
        return KeyResult::handled;
    };
    if (data.kind == "monthview") {
        return ascii == 0 ? month_key(window, entry, code) : KeyResult::ignored;
    }
    if (data.kind == "dtpicker") {
        return picker_key(window, entry, code, shift, ascii);
    }
    if (data.kind == "slider") {
        if (ascii != 0) {
            return KeyResult::ignored;
        }
        const long small = std::max(data.small_change, 1L);
        const long large = std::max(data.large_change, 1L);
        long value = data.value;
        switch (code) {
            case 37:
            case 38:
                value -= small;
                break;
            case 39:
            case 40:
                value += small;
                break;
            case 33:
                value -= large;
                break;
            case 34:
                value += large;
                break;
            case 36:
                value = data.min;
                break;
            case 35:
                value = data.max;
                break;
            default:
                return KeyResult::ignored;
        }
        value = std::clamp(value, std::min(data.min, data.max),
                           std::max(data.min, data.max));
        return value == data.value ? KeyResult::handled
                                   : post("value", std::to_string(value));
    }
    if (data.kind == "updown") {
        const bool up = code == 38 || code == 39;
        return ascii == 0 && code >= 37 && code <= 40
                   ? post(up ? "up" : "down", "")
                   : KeyResult::ignored;
    }
    if (data.kind == "tabstrip") {
        const long next = data.selected + (code == 39 ? 1 : -1);
        if (ascii != 0 || (code != 37 && code != 39)) {
            return KeyResult::ignored;
        }
        return next >= 0 && next < static_cast<long>(data.items.size())
                   ? post("select", std::to_string(next + 1))
                   : KeyResult::handled;
    }
    const bool tree = data.kind == "treeview";
    if (!tree && data.kind != "listview") {
        return KeyResult::ignored;
    }
    // The items as they show, and the selected one's place among them.
    std::vector<std::size_t> shown;
    if (tree) {
        for (const auto& [index, level] : tree_rows(data)) {
            shown.push_back(index);
        }
    } else {
        for (std::size_t i = 0; i < data.items.size(); ++i) {
            shown.push_back(i);
        }
    }
    const long count = static_cast<long>(shown.size());
    long at = -1;
    for (long i = 0; i < count; ++i) {
        if (static_cast<long>(shown[static_cast<std::size_t>(i)]) ==
            data.selected) {
            at = i;
        }
    }
    if (count == 0) {
        return KeyResult::ignored;
    }
    const auto item = [&](const long place) -> const CommonItem& {
        return data.items[shown[static_cast<std::size_t>(place)]];
    };
    const auto number = [&](const long place) {
        return std::to_string(item(place).index);
    };
    long next = at;
    if (ascii == 32) {
        return data.checkboxes && at >= 0 ? post("check", number(at))
                                          : KeyResult::ignored;
    }
    if (ascii > 32) {
        for (long step = 1; step <= count; ++step) {
            const long place = (at + step + count) % count;
            if (same_letter(decode_utf8(item(place).text),
                            static_cast<char32_t>(ascii))) {
                next = place;
                break;
            }
        }
    } else if (ascii != 0 || shift != 0) {
        return KeyResult::ignored;
    } else {
        const ScrollView view = view_of(entry, whole);
        const bool flows = !tree && data.view != 3;
        const bool list = flows && data.view == 2;
        const long line = flows && !list ? view.columns : 1;
        const long side = list ? view.rows : 1;
        const CommonItem* const now = at >= 0 ? &item(at) : nullptr;
        const bool parent =
            tree && now != nullptr &&
            data.selected + 1 < static_cast<long>(data.items.size()) &&
            data.items[static_cast<std::size_t>(data.selected) + 1U].parent ==
                data.selected;
        switch (code) {
            case 38:
                next = at < 0 ? 0 : at - line;
                break;
            case 40:
                next = at < 0 ? 0 : at + line;
                break;
            case 37:
                if (tree && parent && now->expanded) {
                    return post("collapse", number(at));
                }
                if (tree && now != nullptr && now->parent >= 0) {
                    for (long i = 0; i < count; ++i) {
                        if (static_cast<long>(
                                shown[static_cast<std::size_t>(i)]) ==
                            now->parent) {
                            next = i;
                        }
                    }
                } else if (flows) {
                    next = at - side;
                } else if (!tree) {
                    entry.scroll = std::max(entry.scroll - 20, 0);
                    changed(window);
                }
                break;
            case 39:
                if (tree && parent) {
                    if (!now->expanded) {
                        return post("expand", number(at));
                    }
                    next = at + 1;
                } else if (flows) {
                    next = at + side;
                } else if (!tree) {
                    entry.scroll = std::min(entry.scroll + 20, view.most_left);
                    changed(window);
                }
                break;
            case 33:
                next = std::max(at - view.rows * line, 0L);
                break;
            case 34:
                next = std::min(std::max(at, 0L) + view.rows * line, count - 1);
                break;
            case 36:
                next = 0;
                break;
            case 35:
                next = count - 1;
                break;
            case 107:  // + and - of the number pad
                return parent ? post("expand", number(at)) : KeyResult::handled;
            case 109:
                return parent ? post("collapse", number(at))
                              : KeyResult::handled;
            default:
                return KeyResult::ignored;
        }
    }
    if (next != at && next >= 0 && next < count) {
        return post("click", number(next));
    }
    return KeyResult::handled;
}

}  // namespace wfc::ui
