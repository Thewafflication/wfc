// How the drawn host paints a form, its menu bar and its controls.

#include <algorithm>
#include <map>
#include <tuple>

#include "drawn_host.hpp"
#include "drawn_look.hpp"

namespace wfc::ui {

using namespace drawn;

namespace {

// Controls without a window of their own lie below all others in VB6.
[[nodiscard]] bool is_light(const std::string& kind) {
    return kind == "Label" || kind == "Image";
}
[[nodiscard]] bool is_seen(const std::string& kind) {
    return kind != "Menu" && kind != "Timer" && kind != "Shape" &&
           kind != "Line" && kind != "CommonDialog" && kind != "ImageList";
}

void dotted(Canvas& canvas, const Box& around) {
    for (int x = around.left; x < around.right; x += 2) {
        canvas.set(x, around.top, kText);
        canvas.set(x, around.bottom - 1, kText);
    }
    for (int y = around.top; y < around.bottom; y += 2) {
        canvas.set(around.left, y, kText);
        canvas.set(around.right - 1, y, kText);
    }
}

// Text wrapped in a box; alignment as VB's: 0 left, 1 right, 2 centered.
void wrapped(Canvas& canvas, const Box& box, const Caption& caption,
             const Font& font, const int alignment, const std::uint32_t ink,
             const bool middle) {
    TextArea area;
    area.set(encode_utf8(caption.text));
    const auto measure = [&](const char32_t c) {
        return font.advance(c);
    };
    const auto lines = area.lines(measure, box.width());
    int y = box.top;
    if (middle) {
        y = std::max(box.top, (box.top + box.bottom -
                               font.height() * static_cast<int>(lines.size())) /
                                  2);
    }
    for (const auto& line : lines) {
        if (y >= box.bottom) {
            break;
        }
        Caption part;
        part.text = area.text().substr(line.begin, line.end - line.begin);
        while (alignment != 0 && !part.text.empty() &&
               part.text.back() == U' ') {
            part.text.pop_back();
        }
        const auto access =
            static_cast<std::size_t>(std::max(caption.access, 0));
        if (caption.access >= 0 && access >= line.begin && access < line.end) {
            part.access = static_cast<int>(access - line.begin);
        }
        const int spare = box.width() - font.width(part.text);
        draw_caption(canvas,
                     box.left + (alignment == 1   ? spare
                                 : alignment == 2 ? spare / 2
                                                  : 0),
                     y, part, font, ink);
        y += font.height();
    }
}

}  // namespace

Font DrawnHost::font_of(const FontSpec& font) {
    using Key = std::tuple<std::string, double, int>;
    static std::map<Key, Font> known;
    const int style = (font.bold ? 1 : 0) | (font.italic ? 2 : 0) |
                      (font.underline ? 4 : 0) | (font.strikethrough ? 8 : 0);
    const Key key{font.name, font.size, style};
    const auto found = known.find(key);
    if (found != known.end()) {
        return found->second;
    }
    return known
        .emplace(key, find_font(font.name, font.size, font.bold, font.italic,
                                font.underline, font.strikethrough))
        .first->second;
}

// The windows inside another that show, the lowest first.
std::vector<WindowId> DrawnHost::children(const WindowId parent) const {
    std::vector<std::pair<std::pair<int, long>, WindowId>> found;
    for (const auto& [id, entry] : windows_) {
        if (entry.parent == parent && entry.visible && is_seen(entry.kind)) {
            found.push_back({{is_light(entry.kind) ? 0 : 1, entry.order}, id});
        }
    }
    std::sort(found.begin(), found.end());
    std::vector<WindowId> out;
    out.reserve(found.size());
    for (const auto& [place, id] : found) {
        out.push_back(id);
    }
    return out;
}

// Where the windows of a form are in its picture, in the order they are
// painted.
std::vector<DrawnHost::Hit> DrawnHost::layout(const WindowId form) const {
    std::vector<Hit> out;
    const Window* entry = find(form);
    if (entry == nullptr) {
        return out;
    }
    const int bar = bar_height(form);
    const Box whole{0, bar, std::max(px(entry->bounds.width), 1),
                    bar + std::max(px(entry->bounds.height), 1)};
    const std::function<void(WindowId, const Box&, const Box&)> add =
        [&](const WindowId id, const Box& box, const Box& clip) {
            const Box area = common(box, clip);
            if (area.empty()) {
                return;
            }
            const Window& window = *find(id);
            Box inside = box;
            if (window.kind == "PictureBox") {
                inside = within(box, window.edge);
            }
            out.push_back(Hit{id, area, box, inside});
            for (const WindowId child : children(id)) {
                const Rect& bounds = find(child)->bounds;
                if (is_child(*find(child))) {
                    // A form in an MDI form, with a frame of its own.
                    const Box room = common(mdi_room(window, inside), area);
                    const auto [frame, client] =
                        child_boxes(*find(child), mdi_room(window, inside));
                    if (common(frame, room).empty()) {
                        continue;
                    }
                    out.push_back(
                        Hit{child, common(frame, room), frame, client});
                    for (const WindowId inner : children(child)) {
                        const Rect& place = find(inner)->bounds;
                        const int x = client.left + px(place.left);
                        const int y = client.top + px(place.top);
                        add(inner,
                            Box{x, y, x + px(place.width),
                                y + px(place.height)},
                            common(client, room));
                    }
                    continue;
                }
                const int left = inside.left + px(bounds.left);
                const int top = inside.top + px(bounds.top);
                add(child,
                    Box{left, top, left + px(bounds.width),
                        top + px(bounds.height)},
                    common(inside, area));
            }
        };
    add(form, whole, whole);
    return out;
}

Canvas DrawnHost::paint(const WindowId form) {
    const Window& entry = *find(form);
    const int bar = bar_height(form);
    Canvas canvas(std::max(px(entry.bounds.width), 1),
                  bar + std::max(px(entry.bounds.height), 1), kFace);
    for (const Hit& hit : layout(form)) {
        canvas.clip(hit.area);
        paint_window(canvas, hit);
    }
    if (bar > 0) {
        canvas.clip(Box{0, 0, canvas.width(), bar});
        paint_menu_bar(canvas, form);
    }
    canvas.clip(canvas.whole());
    return canvas;
}

void DrawnHost::paint_menu_bar(Canvas& canvas, const WindowId form) {
    const Font font = font_of(FontSpec{});
    canvas.fill(Box{0, 0, canvas.width(), kMenuRow}, kFace);
    for (const auto& [id, box] : menu_titles(form)) {
        const Window& title = *find(id);
        const bool open = !popups_.empty() && popups_.front().source == id;
        if (open) {
            canvas.fill(box, kChosen);
        }
        draw_caption(canvas, box.left + 7,
                     box.top + (kMenuRow - font.height()) / 2,
                     caption_of(title.text), font,
                     !title.enabled ? kGray
                     : open         ? kField
                                    : kText);
    }
    for (const auto& [what, box] : bar_buttons(form)) {
        paint_frame_button(canvas, box, what, true);
    }
}

void DrawnHost::paint_window(Canvas& canvas, const Hit& hit) {
    Window& entry = *find(hit.window);
    const Box& box = hit.whole;
    const Font font = font_of(entry.font);
    const std::uint32_t ink = !entry.enabled    ? kGray
                              : entry.fore >= 0 ? rgb(entry.fore)
                                                : kText;
    const bool focused = hit.window == focus_;
    const std::string& kind = entry.kind;
    const Caption label = caption_of(entry.text, entry.mnemonic);
    const int middle = (box.top + box.bottom - font.height()) / 2;
    if (entry.common != nullptr && kind != "ComboBox") {
        paint_common(canvas, entry, hit, focused);
    } else if (is_form(entry) || kind == "PictureBox" ||
               kind == "UserControl") {
        if (is_child(entry)) {
            paint_child(canvas, hit);
        }
        canvas.copy(surface(entry), hit.inside.left, hit.inside.top);
        if (kind == "MDIForm") {
            const Box room = mdi_room(entry, hit.inside);
            if (entry.paper == kFace) {
                // The room of an MDI form, unless it has a color of its own.
                canvas.fill(room, 0xABABABU);
            }
            canvas.edge(Box{room.left - 2, room.top - 2, room.right + 2,
                            room.bottom + 2},
                        true);
        }
        if (kind == "PictureBox") {
            draw_edge(canvas, box, entry.edge);
        }
    } else if (kind == "Label") {
        if (!entry.transparent && entry.back >= 0) {
            canvas.fill(box, rgb(entry.back));
        }
        draw_edge(canvas, box, entry.edge);
        wrapped(canvas, within(box, entry.edge), label, font, entry.alignment,
                ink, false);
    } else if (kind == "CommandButton") {
        const bool down = captured_ == hit.window && pressed_inside_;
        canvas.fill(box, entry.back >= 0 ? rgb(entry.back) : kFace);
        Box edge = box;
        if (focused) {
            canvas.rim(box, kText, kText);
            edge =
                Box{box.left + 1, box.top + 1, box.right - 1, box.bottom - 1};
        }
        if (down) {
            canvas.rim(edge, kShade, kShade);
        } else {
            canvas.edge(edge, false);
        }
        const int shift = down ? 1 : 0;
        Box inside{box.left + 4 + shift, box.top + 3 + shift,
                   box.right - 4 + shift, box.bottom - 3 + shift};
        const auto image =
            pictures_.find(down && entry.down_picture != 0 ? entry.down_picture
                                                           : entry.picture);
        if (image != pictures_.end()) {
            // The picture over the caption, both in the middle.
            const Image& shown = image->second.image;
            const int below = label.text.empty() ? 0 : font.height() + 2;
            const int left = inside.left + (inside.width() - shown.width) / 2;
            const int top =
                inside.top + (inside.height() - shown.height - below) / 2;
            canvas.draw(shown,
                        Box{left, top, left + shown.width, top + shown.height},
                        0, 0, shown.width, shown.height,
                        entry.mask >= 0 ? std::optional{rgb(entry.mask)}
                                        : std::nullopt);
            inside.top = top + shown.height + 2;
            inside.bottom = inside.top + font.height();
        }
        if (!entry.enabled) {
            wrapped(canvas,
                    Box{inside.left + 1, inside.top + 1, inside.right + 1,
                        inside.bottom + 1},
                    label, font, 2, kField, true);
        }
        wrapped(canvas, inside, label, font, 2, ink, true);
        if (focused) {
            dotted(canvas, Box{box.left + 4, box.top + 4, box.right - 4,
                               box.bottom - 4});
        }
    } else if (kind == "CheckBox" || kind == "OptionButton") {
        if (entry.back >= 0) {
            canvas.fill(box, rgb(entry.back));
        }
        const bool right = entry.alignment == 1;
        const int top = (box.top + box.bottom - 13) / 2;
        const int left = right ? box.right - 13 : box.left;
        const Box mark{left, top, left + 13, top + 13};
        const bool down = captured_ == hit.window && pressed_inside_;
        const std::uint32_t field =
            down || !entry.enabled || entry.value == 2 ? kFace : kField;
        if (kind == "CheckBox") {
            canvas.fill(mark, field);
            canvas.edge(mark, true);
            if (entry.value != 0) {
                draw_check(canvas, mark.left + 3, mark.top + 2,
                           entry.value == 2 ? kShade
                           : entry.enabled  ? kText
                                            : kGray);
            }
        } else {
            for (int y = -6; y <= 6; ++y) {
                for (int x = -6; x <= 6; ++x) {
                    const int d = x * x + y * y;
                    const bool upper = x + y < 0;
                    if (d <= 42) {
                        canvas.set(mark.left + 6 + x, mark.top + 6 + y,
                                   d > 29   ? (upper ? kShade : kField)
                                   : d > 19 ? (upper ? kGray : kTrack)
                                   : entry.value != 0 && d <= 5
                                       ? (entry.enabled ? kText : kGray)
                                       : field);
                    }
                }
            }
        }
        const Box beside =
            right ? Box{box.left, box.top, box.right - 18, box.bottom}
                  : Box{box.left + 18, box.top, box.right, box.bottom};
        wrapped(canvas, beside, label, font, 0, ink, true);
        if (focused && !label.text.empty()) {
            const int width =
                std::min(font.width(label.text), beside.width() - 2);
            dotted(canvas,
                   Box{beside.left - 2, middle - 1, beside.left + width + 2,
                       middle + font.height() + 1});
        }
    } else if (kind == "Frame") {
        if (entry.back >= 0) {
            canvas.fill(box, rgb(entry.back));
        }
        if (entry.edge != Edge::none) {
            const int line =
                label.text.empty() ? box.top : box.top + font.height() / 2;
            const Box outer{box.left, line, box.right - 1, box.bottom - 1};
            canvas.rim(Box{outer.left + 1, outer.top + 1, outer.right + 1,
                           outer.bottom + 1},
                       kField, kField);
            canvas.rim(outer, kShade, kShade);
        }
        if (!label.text.empty() && entry.edge != Edge::none) {
            const Box title{box.left + 7, box.top,
                            box.left + 11 + font.width(label.text),
                            box.top + font.height()};
            canvas.fill(title, entry.back >= 0 ? rgb(entry.back) : kFace);
            draw_caption(canvas, box.left + 9, box.top, label, font, ink);
        }
    } else if (kind == "TextBox" || kind == "ComboBox" ||
               kind == "DriveListBox") {
        paint_text_box(canvas, entry, hit, focused);
    } else if (kind == "ListBox" || kind == "DirListBox" ||
               kind == "FileListBox") {
        paint_list(canvas, entry, hit, focused);
    } else if (kind == "HScrollBar" || kind == "VScrollBar") {
        const bool flat = kind == "HScrollBar";
        draw_scroll(canvas, box, flat, bar_thumb(entry, box), entry.enabled);
    } else if (kind != "Image") {  // (its picture is on what holds it)
        // Not drawn yet: its name in a box, so that it is not overlooked.
        canvas.fill(box, kFace);
        canvas.rim(box, kGray, kGray);
        canvas.text(box.left + 4, middle, decode_utf8(kind), font, kGray);
    }
}

Box DrawnHost::bar_thumb(const Window& entry, const Box& box) {
    const double span = std::abs(static_cast<double>(entry.maximum) -
                                 static_cast<double>(entry.minimum));
    const double at = std::abs(static_cast<double>(entry.value) -
                               static_cast<double>(entry.minimum));
    const double page = std::max(static_cast<double>(entry.large_change), 1.0);
    return scroll_thumb(box, entry.kind == "HScrollBar", span + page, page, at);
}

TextArea::Measure DrawnHost::measure_of(const Window& entry, const Font& font) {
    if (!entry.edit.password_char.empty() && !entry.multi_line) {
        const int width =
            font.advance(decode_utf8(entry.edit.password_char).front());
        return [width](char32_t) {
            return width;
        };
    }
    return [font](const char32_t c) {
        return c == U'\t' ? 8 * font.advance(U' ') : font.advance(c);
    };
}

Box DrawnHost::text_box_inside(const Window& entry, const Box& whole) {
    const int edge = edge_width(entry.edge);
    Box inside{whole.left + edge + 1, whole.top + edge, whole.right - edge - 1,
               whole.bottom - edge};
    if (entry.kind != "TextBox") {
        inside.right -= kBar;
        return inside;
    }
    if (entry.multi_line && (entry.bars & 2) != 0) {
        inside.right -= kBar;
    }
    if (entry.multi_line && (entry.bars & 1) != 0) {
        inside.bottom -= kBar;
    }
    return inside;
}

DrawnHost::TextFlow DrawnHost::flow_of(const Window& entry,
                                       const Box& whole) const {
    TextFlow flow;
    flow.inside = text_box_inside(entry, whole);
    flow.font = font_of(entry.font);
    if (entry.kind != "TextBox") {
        // The one line of a combo box is in the middle of its height.
        const int spare = (flow.inside.height() - flow.font.height()) / 2;
        flow.inside.top += std::max(spare, 0);
    }
    const bool wrap = entry.multi_line && (entry.bars & 1) == 0;
    if (entry.multi_line) {
        flow.lines =
            entry.area.lines(measure_of(entry, flow.font),
                             wrap ? std::max(flow.inside.width(), 1) : 0);
    } else {
        flow.lines = {{0, entry.area.text().size()}};
    }
    flow.rows =
        std::max(flow.inside.height() / std::max(flow.font.height(), 1), 1);
    return flow;
}

void DrawnHost::show_caret(Window& entry, const Box& whole) const {
    const TextFlow flow = flow_of(entry, whole);
    const auto measure = measure_of(entry, flow.font);
    std::size_t line = 0;
    while (line + 1U < flow.lines.size() &&
           flow.lines[line + 1U].begin <= entry.area.caret()) {
        ++line;
    }
    const long at = static_cast<long>(line);
    entry.top = std::clamp(entry.top, std::max(at - flow.rows + 1, 0L), at);
    int x = 0;
    for (std::size_t i = flow.lines[line].begin; i < entry.area.caret(); ++i) {
        x += measure(entry.area.text()[i]);
    }
    const int width = std::max(flow.inside.width() - 1, 1);
    if (x < entry.scroll) {
        entry.scroll = std::max(x - width / 4, 0);
    } else if (x > entry.scroll + width) {
        entry.scroll = x - width + (entry.multi_line ? width / 4 : 0);
    }
}

// The place in the text at a point of the form.
std::size_t DrawnHost::place_at(const Window& entry, const Box& whole,
                                const int x, const int y) const {
    const TextFlow flow = flow_of(entry, whole);
    const auto measure = measure_of(entry, flow.font);
    const int height = std::max(flow.font.height(), 1);
    const int row = y < flow.inside.top ? -1 : (y - flow.inside.top) / height;
    const auto index = static_cast<std::size_t>(std::clamp(
        entry.top + row, 0L, static_cast<long>(flow.lines.size()) - 1L));
    const auto& line = flow.lines[index];
    int at = flow.inside.left - entry.scroll;
    if (entry.alignment != 0) {
        int used = 0;
        for (std::size_t i = line.begin; i < line.end; ++i) {
            used += measure(entry.area.text()[i]);
        }
        const int spare = std::max(flow.inside.width() - used, 0);
        at += entry.alignment == 1 ? spare : spare / 2;
    }
    std::size_t place = line.begin;
    while (place < line.end) {
        const int width = measure(entry.area.text()[place]);
        if (at + width / 2 >= x) {
            break;
        }
        at += width;
        ++place;
    }
    return place;
}

void DrawnHost::paint_text_box(Canvas& canvas, Window& entry, const Hit& hit,
                               const bool focused) {
    const Box& box = hit.whole;
    const std::uint32_t paper = entry.back >= 0 ? rgb(entry.back)
                                : entry.enabled || entry.kind == "TextBox"
                                    ? kField
                                    : kFace;
    canvas.fill(box, paper);
    draw_edge(canvas, box, entry.edge);
    if (std::exchange(entry.follow, false)) {
        show_caret(entry, box);
    }
    const TextFlow flow = flow_of(entry, box);
    const auto measure = measure_of(entry, flow.font);
    const std::uint32_t ink = !entry.enabled    ? kGray
                              : entry.fore >= 0 ? rgb(entry.fore)
                                                : kText;
    const Box& inside = flow.inside;
    const int height = flow.font.height();
    const std::u32string& text = entry.area.text();
    const bool list = entry.kind != "TextBox";
    const bool editing =
        !list || (entry.kind == "ComboBox" && !entry.drop_list);
    const std::u32string hidden =
        list || entry.multi_line ? U"" : decode_utf8(entry.edit.password_char);
    const bool marks = editing && (focused || !entry.edit.hide_selection);
    canvas.clip(
        common(hit.area, Box{inside.left, inside.top, inside.right,
                             std::max(inside.bottom, inside.top + height)}));
    if (focused && !editing) {
        canvas.fill(Box{inside.left, box.top + 3, inside.right, box.bottom - 3},
                    kChosen);
    }
    int widest = 0;
    for (std::size_t row = 0; row < flow.lines.size(); ++row) {
        const auto& line = flow.lines[row];
        int used = 0;
        for (std::size_t i = line.begin; i < line.end; ++i) {
            used += measure(text[i]);
        }
        widest = std::max(widest, used);
        const long shown = static_cast<long>(row) - entry.top;
        if (shown < 0 || shown > flow.rows) {
            continue;
        }
        const int spare = std::max(inside.width() - used, 0);
        int x = inside.left - entry.scroll +
                (entry.alignment == 1   ? spare
                 : entry.alignment == 2 ? spare / 2
                                        : 0);
        const int y = inside.top + static_cast<int>(shown) * height;
        // Runs of the same color are drawn together.
        std::size_t at = line.begin;
        while (at < line.end) {
            const auto chosen_at = [&](const std::size_t place) {
                return marks && place >= entry.area.first() &&
                       place < entry.area.last();
            };
            const bool chosen = chosen_at(at);
            std::u32string run;
            int width = 0;
            while (at < line.end && chosen_at(at) == chosen &&
                   text[at] != U'\t') {
                run.push_back(hidden.empty() ? text[at] : hidden.front());
                width += measure(text[at]);
                ++at;
            }
            if (run.empty()) {  // a tab
                width = measure(text[at]);
                ++at;
            }
            if (chosen) {
                canvas.fill(Box{x, y, x + width, y + height}, kChosen);
            }
            canvas.text(x, y, run, flow.font,
                        chosen || (focused && !editing) ? kField : ink);
            x += width;
        }
        const bool last = row + 1U == flow.lines.size();
        if (focused && editing && entry.area.caret() >= line.begin &&
            (last ? entry.area.caret() <= line.end
                  : entry.area.caret() < flow.lines[row + 1U].begin)) {
            for (std::size_t i = std::min(entry.area.caret(), line.end);
                 i < line.end; ++i) {
                x -= measure(text[i]);
            }
            canvas.fill(Box{x, y, x + 1, y + height}, kText);
        }
    }
    canvas.clip(hit.area);
    if (list) {
        const int edge = edge_width(entry.edge);
        draw_arrow(canvas,
                   Box{box.right - edge - kBar, box.top + edge,
                       box.right - edge, box.bottom - edge},
                   1, entry.enabled);
        return;
    }
    if (entry.multi_line && entry.bars != 0) {
        const int edge = edge_width(entry.edge);
        const int right = box.right - edge;
        const int bottom = box.bottom - edge;
        const auto total = static_cast<double>(flow.lines.size());
        if ((entry.bars & 2) != 0) {
            const Box bar{right - kBar, box.top + edge, right, inside.bottom};
            draw_scroll(canvas, bar, false,
                        scroll_thumb(bar, false, total, flow.rows,
                                     static_cast<double>(entry.top)),
                        entry.enabled && total > flow.rows);
        }
        if ((entry.bars & 1) != 0) {
            const Box bar{box.left + edge, bottom - kBar, inside.right + 1,
                          bottom};
            draw_scroll(
                canvas, bar, true,
                scroll_thumb(bar, true, widest, inside.width(), entry.scroll),
                entry.enabled && widest > inside.width());
        }
        if (entry.bars == 3) {
            canvas.fill(Box{right - kBar, bottom - kBar, right, bottom}, kFace);
        }
    }
}

void DrawnHost::paint_list(Canvas& canvas, Window& entry, const Hit& hit,
                           const bool focused) {
    const Box& box = hit.whole;
    const Font font = font_of(entry.font);
    canvas.fill(box, entry.back >= 0 ? rgb(entry.back) : kField);
    canvas.edge(box, true);
    const int row = std::max(font.height(), 1);
    const long rows = std::max((box.height() - 4) / row, 1);
    const long count = static_cast<long>(entry.items.size());
    const bool bar = count > rows;
    const int right = box.right - 2 - (bar ? kBar : 0);
    entry.top = std::clamp(entry.top, 0L, std::max(count - rows, 0L));
    const std::uint32_t ink = !entry.enabled    ? kGray
                              : entry.fore >= 0 ? rgb(entry.fore)
                                                : kText;
    canvas.clip(common(hit.area,
                       Box{box.left + 2, box.top + 2, right, box.bottom - 2}));
    for (long i = 0; i <= rows && entry.top + i < count; ++i) {
        const long index = entry.top + i;
        const auto at = static_cast<std::size_t>(index);
        const int y = box.top + 2 + static_cast<int>(i) * row;
        const Box line{box.left + 2, y, right, y + row};
        const bool chosen = index == entry.selection;
        int x = line.left + 2;
        if (entry.check_list) {
            const int size = std::min(row - 1, 13);
            const Box mark{x, y + (row - size) / 2, x + size,
                           y + (row - size) / 2 + size};
            canvas.fill(mark, kField);
            canvas.edge(mark, true);
            if (at < entry.checks.size() && entry.checks[at]) {
                draw_check(canvas, mark.left + size / 2 - 3,
                           mark.top + size / 2 - 4, kText);
            }
            x += size + 3;
        }
        if (chosen) {
            canvas.fill(Box{x - 2, line.top, line.right, line.bottom}, kChosen);
        }
        canvas.text(x, y, decode_utf8(entry.items[at]), font,
                    chosen ? kField : ink);
        if (chosen && focused) {
            dotted(canvas, Box{x - 2, line.top, line.right, line.bottom});
        }
    }
    canvas.clip(hit.area);
    if (bar) {
        const Box track{right, box.top + 2, box.right - 2, box.bottom - 2};
        draw_scroll(canvas, track, false,
                    scroll_thumb(track, false, static_cast<double>(count),
                                 static_cast<double>(rows),
                                 static_cast<double>(entry.top)),
                    entry.enabled);
    }
}

}  // namespace wfc::ui
