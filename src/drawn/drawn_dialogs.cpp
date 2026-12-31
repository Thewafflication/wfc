// MsgBox, InputBox and the file dialog of the drawn host: forms made of the
// host's own controls, with a loop of their own.

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iterator>
#include <system_error>

#include "drawn_host.hpp"
#include "drawn_look.hpp"

namespace wfc::ui {

using namespace drawn;

namespace {

namespace fs = std::filesystem;

[[nodiscard]] std::string lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](const char c) {
        return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    });
    return text;
}

// Whether a name matches one pattern with `*` and `?`, in any case.
[[nodiscard]] bool matches(const std::string& name, const std::string& mask,
                           const std::size_t n = 0, const std::size_t m = 0) {
    if (m == mask.size()) {
        return n == name.size();
    }
    if (mask[m] == '*') {
        return matches(name, mask, n, m + 1U) ||
               (n < name.size() && matches(name, mask, n + 1U, m));
    }
    return n < name.size() && (mask[m] == '?' || mask[m] == name[n]) &&
           matches(name, mask, n + 1U, m + 1U);
}
[[nodiscard]] bool passes(const std::string& name, const std::string& masks) {
    std::size_t from = 0;
    while (from <= masks.size()) {
        const auto end = std::min(masks.find(';', from), masks.size());
        const std::string mask = lower(masks.substr(from, end - from));
        if (mask == "*.*" || (!mask.empty() && matches(lower(name), mask))) {
            return true;
        }
        from = end + 1U;
    }
    return masks.empty();
}

}  // namespace

WindowId DrawnHost::dialog_form(const std::string& title, const int width,
                                const int height, const WindowId owner) {
    const WindowId form = create_window("Form", kNoWindow);
    Window& entry = *find(form);
    entry.dialog = true;
    entry.frame.border_style = 3;
    entry.frame.show_in_taskbar = false;
    entry.owner = form_of(owner);
    if (entry.owner == kNoWindow && !forms_.empty()) {
        entry.owner = forms_.back();
    }
    entry.text = title;
    // In the middle of its owner, or of the screen without one.
    auto [across, down] = display_->screen_size();
    int left = (across - width) / 2;
    int top = (down - height) / 3;
    if (const Window* above = find(entry.owner);
        above != nullptr && above->native != 0 && above->visible) {
        const auto [x, y] = display_->origin(above->native);
        left = std::clamp(x + (px(above->bounds.width) - width) / 2, 0,
                          std::max(across - width, 0));
        top = std::clamp(y + (px(above->bounds.height) - height) / 2, 0,
                         std::max(down - height, 0));
    }
    entry.bounds = Rect{left * 15.0, top * 15.0, width * 15.0, height * 15.0};
    return form;
}

WindowId DrawnHost::dialog_part(const WindowId form, const std::string& kind,
                                const Box& place, const std::string& text) {
    const WindowId part = create_window(kind, form);
    set_bounds(part, Rect{place.left * 15.0, place.top * 15.0,
                          place.width() * 15.0, place.height() * 15.0});
    set_text(part, text);
    set_visible(part, true);
    return part;
}

WindowId DrawnHost::run_dialog(const WindowId form, const WindowId initial,
                               const WindowId cancel,
                               const DialogEvent& event_first) {
    // The program's own events wait until the dialog has closed.
    std::deque<UiEvent> before;
    before.swap(queue_);
    const WindowId focus_before = focus_;
    set_visible(form, true);
    set_modal(form, true);
    set_focus(initial);
    // The buttons and fields in the order Tab visits them.
    std::vector<WindowId> stops;
    WindowId first_button = kNoWindow;
    for (const WindowId id : children(form)) {
        const std::string& kind = find(id)->kind;
        if (kind != "Label") {
            stops.push_back(id);
        }
        if (first_button == kNoWindow && kind == "CommandButton") {
            first_button = id;
        }
    }
    const auto is_button = [&](const WindowId id) {
        const Window* entry = find(id);
        return entry != nullptr && entry->kind == "CommandButton";
    };
    WindowId chosen = kNoWindow;
    bool done = false;
    while (!done) {
        const auto event = next_event(true);
        if (!event) {
            break;
        }
        if (event->name == "WfcWake" || event->name == "WfcExit" ||
            event->name == "Timer" || form_of(event->window) != form) {
            // VB6 holds timers back while a message box is open; the limit
            // on a program's run ends the dialog as well.
            if (event->name == "WfcExit") {
                before.push_back(*event);
                done = true;
            } else if (event->name != "Timer" && event->name != "WfcWake") {
                before.push_back(*event);
            }
            continue;
        }
        if (event_first && event_first(*event)) {
            chosen = first_button;
            break;
        }
        const auto number = [&](const std::size_t at) {
            return at < event->arguments.size() &&
                           std::holds_alternative<long>(event->arguments[at])
                       ? std::get<long>(event->arguments[at])
                       : 0L;
        };
        if (event->name == "Close") {
            if (cancel != kNoWindow) {
                chosen = cancel;
                done = true;
            }
        } else if (event->name == "Click") {
            if (is_button(event->window)) {
                chosen = event->window;
                done = true;
            }
        } else if (event->name == "UserFocus") {
            if (event->window != form) {
                set_focus(event->window);
            }
        } else if (event->name == "UserSelect") {
            Window& list = *find(event->window);
            set_selection(event->window, number(0));
            if (list.kind == "ComboBox") {
                set_text(event->window,
                         list.items[static_cast<std::size_t>(number(0))]);
            }
        } else if (event->name == "KeyPress") {
            static_cast<void>(control_key(event->window, 0, 0, number(0)));
            // The access key of a button.
            const long typed = std::toupper(static_cast<int>(number(0)));
            for (const WindowId id : stops) {
                const Caption caption = caption_of(find(id)->text);
                if (is_button(id) && is_button(focus_) && caption.access >= 0 &&
                    typed < 128 &&
                    static_cast<char32_t>(typed) ==
                        static_cast<char32_t>(std::toupper(static_cast<int>(
                            caption.text[static_cast<std::size_t>(
                                caption.access)] &
                            0x7FU)))) {
                    chosen = id;
                    done = true;
                }
            }
        } else if (event->name == "KeyDown") {
            const long code = number(0);
            const long shift = number(1);
            if (control_key(event->window, code, shift, 0) !=
                KeyResult::ignored) {
                continue;
            }
            const auto at = std::find(stops.begin(), stops.end(), focus_);
            const auto count = static_cast<std::ptrdiff_t>(stops.size());
            const bool arrows = is_button(focus_) && code >= 37 && code <= 40;
            if ((code == 9 || arrows) && at != stops.end()) {
                const bool back = arrows ? code < 39 : (shift & 1) != 0;
                const auto next =
                    (at - stops.begin() + (back ? count - 1 : 1)) % count;
                const WindowId stop = stops[static_cast<std::size_t>(next)];
                set_focus(stop);
                if (find(stop)->kind == "TextBox") {
                    find(stop)->area.select_all();
                }
            } else if (code == 13 || (code == 32 && is_button(focus_))) {
                chosen = is_button(focus_) ? focus_ : first_button;
                done = true;
            } else if (code == 27 && cancel != kNoWindow) {
                chosen = cancel;
                done = true;
            } else if (code == 'C' && shift == 2) {
                // Ctrl+C copies the message, as on Windows.
                std::string all = find(form)->text + "\r\n";
                for (const WindowId id : children(form)) {
                    if (find(id)->kind == "Label") {
                        all += find(id)->text + "\r\n";
                    }
                }
                display_->set_clipboard(all);
            }
        }
    }
    set_modal(form, false);
    set_visible(form, false);
    queue_ = std::move(before);
    focus_ = focus_before;
    changed(focus_);
    if (const WindowId above = form_of(focus_before); above != kNoWindow) {
        raise_form(above);
    }
    return chosen;
}

std::optional<long> DrawnHost::message_box(const WindowId owner,
                                           const std::string& text,
                                           const std::string& title,
                                           const long style) {
    if (display_ == nullptr) {
        return std::nullopt;
    }
    struct Set {
        std::vector<std::string> buttons;
        std::vector<long> results;
        int cancel;  // the button Esc gives, -1 for none
    };
    static const Set kSets[] = {
        {{"OK"}, {1}, 0},
        {{"OK", "Cancel"}, {1, 2}, 1},
        {{"&Abort", "&Retry", "&Ignore"}, {3, 4, 5}, -1},
        {{"&Yes", "&No", "Cancel"}, {6, 7, 2}, 2},
        {{"&Yes", "&No"}, {6, 7}, -1},
        {{"&Retry", "Cancel"}, {4, 2}, 1},
    };
    const auto kind = static_cast<std::size_t>(style & 7);
    const Set& set = kSets[kind < std::size(kSets) ? kind : 0];
    const Font font = font_of(FontSpec{});
    const int icon = static_cast<int>(style & 0x70);
    // As wide as the text, at most half of the screen.
    TextArea area;
    area.set(text);
    const auto measure = [&](const char32_t c) {
        return font.advance(c);
    };
    const int most = std::clamp(display_->screen_size().first / 2, 240, 640);
    const auto lines = area.lines(measure, most);
    int widest = 0;
    for (const auto& line : lines) {
        widest = std::max(widest, font.width(area.text().substr(
                                      line.begin, line.end - line.begin)));
    }
    const int count = static_cast<int>(set.buttons.size());
    const int left = icon != 0 ? 58 : 14;
    const int high = std::max(static_cast<int>(lines.size()) * font.height(),
                              icon != 0 ? 32 : 0);
    const int width = std::max({left + widest + 16, count * 82 + 20,
                                font.width(decode_utf8(title)) + 80});
    const int height = high + 68;
    const WindowId form = dialog_form(title, width, height, owner);
    if (icon != 0) {
        draw_icon(form, icon, 14, 14);
    }
    const int text_high = static_cast<int>(lines.size()) * font.height();
    const int text_top = 14 + (high - text_high) / 2;
    const WindowId label = dialog_part(
        form, "Label",
        Box{left, text_top, left + widest + 2, text_top + text_high}, text);
    find(label)->mnemonic = false;
    std::vector<WindowId> buttons;
    int x = (width - (count * 82 - 6)) / 2;
    for (const std::string& name : set.buttons) {
        buttons.push_back(dialog_part(form, "CommandButton",
                                      Box{x, height - 36, x + 76, height - 12},
                                      name));
        x += 82;
    }
    const int first = static_cast<int>((style >> 8) & 3);
    const WindowId initial =
        buttons[static_cast<std::size_t>(first < count ? first : 0)];
    const WindowId cancel = set.cancel >= 0
                                ? buttons[static_cast<std::size_t>(set.cancel)]
                                : kNoWindow;
    const WindowId chosen = run_dialog(form, initial, cancel);
    destroy_window(form);
    const auto at = std::find(buttons.begin(), buttons.end(), chosen);
    if (at == buttons.end()) {
        return set.results[static_cast<std::size_t>(std::max(set.cancel, 0))];
    }
    return set.results[static_cast<std::size_t>(at - buttons.begin())];
}

// The signs of a message box: 16 stop, 32 question, 48 warning, 64 note.
void DrawnHost::draw_icon(const WindowId window, const int icon, const int x,
                          const int y) {
    DrawOp shape;
    shape.kind = "circle";
    shape.x1 = (x + 16) * 15.0;
    shape.y1 = (y + 16) * 15.0;
    shape.radius = 15 * 15.0;
    shape.fill_style = 0;
    shape.fill_color = icon == 16 ? 0x2B2BD6 : 0xD47800;
    shape.color = shape.fill_color;
    if (icon == 48) {
        Canvas& canvas = surface(*find(window));
        for (int row = 0; row < 30; ++row) {
            const int half = row / 2 + 1;
            canvas.fill(Box{x + 16 - half, y + row, x + 16 + half, y + row + 1},
                        0xFFCC00);
        }
    } else {
        draw(window, shape);
    }
    if (icon == 16) {
        DrawOp line;
        line.kind = "line";
        line.color = 0xFFFFFF;
        line.draw_width = 3;
        line.x1 = (x + 10) * 15.0;
        line.y1 = (y + 10) * 15.0;
        line.x2 = (x + 22) * 15.0;
        line.y2 = (y + 22) * 15.0;
        draw(window, line);
        std::swap(line.x1, line.x2);
        draw(window, line);
        return;
    }
    DrawOp letter;
    letter.kind = "text";
    letter.text = icon == 32 ? "?" : icon == 48 ? "!" : "i";
    letter.font.size = 16;
    letter.font.bold = true;
    letter.color = icon == 48 ? 0 : 0xFFFFFF;
    const Font font = font_of(letter.font);
    letter.x1 = (x + 16 - font.width(decode_utf8(letter.text)) / 2) * 15.0;
    letter.y1 = (y + (icon == 48 ? 18 : 16) - font.height() / 2) * 15.0;
    draw(window, letter);
}

std::optional<std::string> DrawnHost::input_box(const WindowId owner,
                                                const std::string& prompt,
                                                const std::string& title,
                                                const std::string& initial,
                                                bool& supported) {
    supported = display_ != nullptr;
    if (!supported) {
        return std::nullopt;
    }
    const WindowId form = dialog_form(title, 360, 126, owner);
    const WindowId label =
        dialog_part(form, "Label", Box{10, 10, 266, 84}, prompt);
    find(label)->mnemonic = false;
    const WindowId field =
        dialog_part(form, "TextBox", Box{10, 94, 350, 115}, initial);
    const WindowId ok =
        dialog_part(form, "CommandButton", Box{278, 10, 350, 33}, "OK");
    const WindowId cancel =
        dialog_part(form, "CommandButton", Box{278, 39, 350, 62}, "Cancel");
    find(field)->area.select_all();
    const bool accepted = run_dialog(form, field, cancel) == ok;
    std::string text = find(field)->area.utf8();
    destroy_window(form);
    return accepted ? std::optional{std::move(text)} : std::nullopt;
}

std::optional<FileDialogResult> DrawnHost::file_dialog(
    const WindowId owner, const FileDialogRequest& request, bool& supported) {
    supported = display_ != nullptr;
    if (!supported) {
        return std::nullopt;
    }
    std::vector<std::string> names;
    std::vector<std::string> masks;
    std::string part;
    for (const char c : request.filter + "|") {
        if (c != '|') {
            part.push_back(c);
            continue;
        }
        (names.size() == masks.size() ? names : masks).push_back(part);
        part.clear();
    }
    names.resize(masks.size());
    std::error_code error;
    fs::path folder = fs::current_path(error);
    std::string start = request.initial_directory;
    std::replace(start.begin(), start.end(), '\\', '/');
    if (!start.empty() && fs::is_directory(start, error)) {
        folder = fs::absolute(start, error);
    }
    std::string file = request.file_name;
    std::replace(file.begin(), file.end(), '\\', '/');
    if (const fs::path given = file;
        given.has_parent_path() &&
        fs::is_directory(given.parent_path(), error)) {
        folder = fs::absolute(given.parent_path(), error);
        file = given.filename().string();
    }
    const WindowId form = dialog_form(!request.title.empty() ? request.title
                                      : request.save         ? "Save As"
                                                             : "Open",
                                      460, 330, owner);
    const WindowId where = dialog_part(form, "Label", Box{10, 10, 450, 26}, "");
    find(where)->mnemonic = false;
    const WindowId list =
        dialog_part(form, "ListBox", Box{10, 30, 450, 246}, "");
    static_cast<void>(
        dialog_part(form, "Label", Box{10, 258, 90, 274}, "File name:"));
    const WindowId field =
        dialog_part(form, "TextBox", Box{92, 254, 366, 275}, file);
    static_cast<void>(
        dialog_part(form, "Label", Box{10, 288, 90, 304}, "Files of type:"));
    const WindowId types =
        dialog_part(form, "ComboBox", Box{92, 284, 366, 305}, "");
    find(types)->drop_list = true;
    const WindowId ok =
        dialog_part(form, "CommandButton", Box{376, 253, 450, 276},
                    request.save ? "&Save" : "&Open");
    const WindowId cancel =
        dialog_part(form, "CommandButton", Box{376, 283, 450, 306}, "Cancel");
    long filter = std::clamp(request.filter_index - 1, 0L,
                             std::max(static_cast<long>(names.size()) - 1, 0L));
    if (!names.empty()) {
        set_items(types, names);
        set_selection(types, filter);
        set_text(types, names[static_cast<std::size_t>(filter)]);
    }
    const auto fill = [&] {
        std::vector<std::string> folders;
        std::vector<std::string> files;
        const std::string mask =
            masks.empty() ? "" : masks[static_cast<std::size_t>(filter)];
        fs::directory_iterator it(
            folder, fs::directory_options::skip_permission_denied, error);
        for (; !error && it != fs::directory_iterator(); it.increment(error)) {
            const std::string name = it->path().filename().string();
            if (name.empty() || name.front() == '.') {
                continue;
            }
            std::error_code ignored;
            if (it->is_directory(ignored)) {
                folders.push_back(name + "/");
            } else if (passes(name, mask)) {
                files.push_back(name);
            }
        }
        const auto by_name = [](const std::string& a, const std::string& b) {
            return lower(a) < lower(b);
        };
        std::sort(folders.begin(), folders.end(), by_name);
        std::sort(files.begin(), files.end(), by_name);
        std::vector<std::string> items;
        if (folder.has_parent_path() && folder != folder.root_path()) {
            items.emplace_back("../");
        }
        items.insert(items.end(), folders.begin(), folders.end());
        items.insert(items.end(), files.begin(), files.end());
        set_items(list, items);
        set_selection(list, -1);
        set_top_index(list, 0);
        set_text(where, folder.string());
    };
    fill();
    // A folder is entered; a file is the answer.
    fs::path answer;
    const auto accept = [&](std::string name) {
        std::replace(name.begin(), name.end(), '\\', '/');
        if (name.empty()) {
            return false;
        }
        fs::path target = folder / name;
        if (fs::is_directory(target, error)) {
            folder = fs::canonical(target, error);
            set_text(field, "");
            fill();
            return false;
        }
        if (!target.has_extension() && !request.default_extension.empty() &&
            (request.save || !fs::exists(target, error))) {
            target += (request.default_extension.front() == '.' ? "" : ".") +
                      request.default_extension;
        }
        constexpr long kOverwritePrompt = 0x2;
        constexpr long kPathMustExist = 0x800;
        constexpr long kFileMustExist = 0x1000;
        const auto refuse = [&](const std::string& text, const long style) {
            return message_box(form, text, find(form)->text, style);
        };
        if (!request.save && (request.flags & kFileMustExist) != 0 &&
            !fs::exists(target, error)) {
            static_cast<void>(
                refuse(target.string() + "\nFile not found.", 48));
            return false;
        }
        if ((request.flags & kPathMustExist) != 0 &&
            !fs::is_directory(target.parent_path(), error)) {
            static_cast<void>(
                refuse(target.string() + "\nPath not found.", 48));
            return false;
        }
        if (request.save && (request.flags & kOverwritePrompt) != 0 &&
            fs::exists(target, error) &&
            refuse(target.string() +
                       " already exists.\nDo you want to replace it?",
                   4 + 48 + 256)
                    .value_or(7) != 6) {
            return false;
        }
        answer = target.lexically_normal();
        return true;
    };
    WindowId chosen = kNoWindow;
    while (true) {
        chosen = run_dialog(form, field, cancel, [&](const UiEvent& event) {
            if (event.name == "UserSelect" && event.window == list) {
                const auto index = static_cast<std::size_t>(
                    std::get<long>(event.arguments.at(0)));
                set_text(field, find(list)->items.at(index));
            } else if (event.name == "UserSelect" && event.window == types) {
                filter = std::get<long>(event.arguments.at(0));
                fill();
            } else if (event.name == "DblClick" && event.window == list) {
                return true;
            }
            return false;
        });
        if (chosen != ok || accept(find(field)->area.utf8())) {
            break;
        }
    }
    destroy_window(form);
    if (chosen != ok) {
        return std::nullopt;
    }
    return FileDialogResult{answer.string(), filter + 1};
}

}  // namespace wfc::ui
