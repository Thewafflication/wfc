// The color and font dialogs of the drawn host.

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <string>

#include "drawn_host.hpp"
#include "drawn_look.hpp"

namespace wfc::ui {

using namespace drawn;

namespace {

// The basic colors of the Windows dialog, as RGB, row by row.
constexpr std::array<std::uint32_t, 48> kBasicColors = {
    0xFF8080, 0xFFFF80, 0x80FF80, 0x00FF80, 0x80FFFF, 0x0080FF, 0xFF80C0,
    0xFF80FF, 0xFF0000, 0xFFFF00, 0x80FF00, 0x00FF40, 0x00FFFF, 0x0080C0,
    0x8080C0, 0xFF00FF, 0x804040, 0xFF8040, 0x00FF00, 0x008080, 0x004080,
    0x8080FF, 0x800040, 0xFF0080, 0x800000, 0xFF8000, 0x008000, 0x008040,
    0x0000FF, 0x0000A0, 0x800080, 0x8000FF, 0x400000, 0x804000, 0x004000,
    0x004040, 0x000080, 0x000040, 0x400040, 0x400080, 0x000000, 0x808000,
    0x808040, 0x808080, 0x408080, 0xC0C0C0, 0x400040, 0xFFFFFF};

// The 16 colors of the font dialog, as VB6 has them (red in the low byte).
struct NamedColor {
    const char* name;
    long color;
};
constexpr std::array<NamedColor, 16> kFontColors = {{{"Black", 0x000000},
                                                     {"Maroon", 0x000080},
                                                     {"Green", 0x008000},
                                                     {"Olive", 0x008080},
                                                     {"Navy", 0x800000},
                                                     {"Purple", 0x800080},
                                                     {"Teal", 0x808000},
                                                     {"Gray", 0x808080},
                                                     {"Silver", 0xC0C0C0},
                                                     {"Red", 0x0000FF},
                                                     {"Lime", 0x00FF00},
                                                     {"Yellow", 0x00FFFF},
                                                     {"Blue", 0xFF0000},
                                                     {"Fuchsia", 0xFF00FF},
                                                     {"Aqua", 0xFFFF00},
                                                     {"White", 0xFFFFFF}}};

// RGB as VB6 has it, red in the low byte, and back.
[[nodiscard]] long swapped(const long color) {
    return ((color & 0xFF) << 16) | (color & 0xFF00) | ((color >> 16) & 0xFF);
}

[[nodiscard]] std::string size_text(const double size) {
    const long tenths = std::lround(size * 10.0);
    std::string text = std::to_string(tenths / 10);
    if (tenths % 10 != 0) {
        text += '.' + std::to_string(tenths % 10);
    }
    return text;
}

}  // namespace

std::optional<long> DrawnHost::color_dialog(const WindowId owner,
                                            const long initial,
                                            const long flags, bool& supported) {
    supported = display_ != nullptr;
    if (!supported) {
        return std::nullopt;
    }
    constexpr long kUseInitial = 0x1;  // cdlCCRGBInit
    long color = (flags & kUseInitial) != 0 ? initial & 0xFFFFFF : 0;
    const WindowId form = dialog_form("Color", 330, 230, owner);
    std::array<WindowId, kBasicColors.size()> swatches{};
    for (std::size_t i = 0; i < swatches.size(); ++i) {
        const int x = 10 + static_cast<int>(i % 8U) * 26;
        const int y = 10 + static_cast<int>(i / 8U) * 24;
        swatches[i] = dialog_part(form, "Label", Box{x, y, x + 22, y + 19}, "");
        set_label_style(swatches[i], 0,
                        swapped(static_cast<long>(kBasicColors[i])), false);
    }
    constexpr const char* kNames[] = {"&Red:", "&Green:", "Bl&ue:"};
    std::array<WindowId, 3> fields{};
    for (std::size_t i = 0; i < fields.size(); ++i) {
        const int y = 10 + static_cast<int>(i) * 26;
        static_cast<void>(dialog_part(form, "Label",
                                      Box{228, y + 3, 272, y + 19}, kNames[i]));
        fields[i] = dialog_part(form, "TextBox", Box{276, y, 320, y + 21}, "");
    }
    const WindowId sample =
        dialog_part(form, "Label", Box{228, 92, 320, 149}, "");
    const WindowId ok =
        dialog_part(form, "CommandButton", Box{10, 196, 85, 219}, "OK");
    const WindowId cancel =
        dialog_part(form, "CommandButton", Box{93, 196, 168, 219}, "Cancel");
    const auto show_sample = [&] {
        set_label_style(sample, 0, color, false);
        changed(sample);
    };
    const auto show = [&] {
        for (std::size_t i = 0; i < fields.size(); ++i) {
            set_text(fields[i], std::to_string((color >> (8U * i)) & 0xFF));
        }
        show_sample();
    };
    show();
    find(fields[0])->area.select_all();
    const auto read = [&] {
        long typed = 0;
        for (std::size_t i = 0; i < fields.size(); ++i) {
            const std::string text = find(fields[i])->area.utf8();
            long part = 0;
            std::from_chars(text.data(), text.data() + text.size(), part);
            typed |= std::clamp(part, 0L, 255L) << (8U * i);
        }
        color = typed;
    };
    const WindowId chosen =
        run_dialog(form, fields[0], cancel, [&](const UiEvent& event) {
            const auto at =
                std::find(swatches.begin(), swatches.end(), event.window);
            if (event.name == "KeyUp") {
                read();
                show_sample();
            } else if (at != swatches.end() && event.name == "MouseDown") {
                color = swapped(
                    static_cast<long>(kBasicColors[static_cast<std::size_t>(
                        at - swatches.begin())]));
                show();
            } else if (at != swatches.end() && event.name == "DblClick") {
                return true;
            }
            return false;
        });
    if (chosen == ok) {
        read();
    }
    destroy_window(form);
    return chosen == ok ? std::optional{color} : std::nullopt;
}

std::optional<FontDialogRequest> DrawnHost::font_dialog(
    const WindowId owner, const FontDialogRequest& request, bool& supported) {
    supported = display_ != nullptr;
    if (!supported) {
        return std::nullopt;
    }
    constexpr long kEffects = 0x100;  // cdlCFEffects
    const bool effects = (request.flags & kEffects) != 0;
    FontDialogRequest result = request;
    const WindowId form = dialog_form("Font", 430, 300, owner);
    const auto label = [&](const Box& place, const std::string& text) {
        static_cast<void>(dialog_part(form, "Label", place, text));
    };
    label(Box{10, 8, 170, 24}, "Font:");
    label(Box{180, 8, 280, 24}, "Font style:");
    label(Box{290, 8, 340, 24}, "Size:");
    const WindowId name =
        dialog_part(form, "TextBox", Box{10, 24, 170, 45}, request.name);
    const WindowId names =
        dialog_part(form, "ListBox", Box{10, 46, 170, 150}, "");
    const WindowId styles =
        dialog_part(form, "ListBox", Box{180, 24, 280, 150}, "");
    const WindowId size = dialog_part(form, "TextBox", Box{290, 24, 340, 45},
                                      size_text(request.size));
    const WindowId sizes =
        dialog_part(form, "ListBox", Box{290, 46, 340, 150}, "");
    WindowId strike = kNoWindow;
    WindowId under = kNoWindow;
    WindowId colors = kNoWindow;
    if (effects) {
        strike =
            dialog_part(form, "CheckBox", Box{10, 165, 170, 183}, "Stri&keout");
        under =
            dialog_part(form, "CheckBox", Box{10, 187, 170, 205}, "&Underline");
        set_value(strike, request.strikethrough ? 1 : 0);
        set_value(under, request.underline ? 1 : 0);
        label(Box{10, 212, 60, 228}, "Color:");
        colors = dialog_part(form, "ComboBox", Box{64, 208, 170, 229}, "");
        find(colors)->drop_list = true;
        std::vector<std::string> shown;
        for (std::size_t i = 0; i < kFontColors.size(); ++i) {
            shown.emplace_back(kFontColors[i].name);
            if (kFontColors[i].color == request.color) {
                set_text(colors, kFontColors[i].name);
                set_selection(colors, static_cast<long>(i));
            }
        }
        set_items(colors, shown);
    }
    const WindowId sample =
        dialog_part(form, "Label", Box{180, 165, 420, 245}, "AaBbYyZz");
    set_alignment(sample, 2);
    const WindowId ok =
        dialog_part(form, "CommandButton", Box{350, 24, 420, 47}, "OK");
    const WindowId cancel =
        dialog_part(form, "CommandButton", Box{350, 53, 420, 76}, "Cancel");
    std::vector<std::string> known = installed_fonts();
    // The names a VB6 program uses always have a font that stands for them.
    for (const char* const common :
         {"Arial", "Courier New", "MS Sans Serif", "Times New Roman"}) {
        if (std::find(known.begin(), known.end(), common) == known.end()) {
            known.emplace_back(common);
        }
    }
    std::sort(known.begin(), known.end());
    set_items(names, known);
    if (const auto at = std::find(known.begin(), known.end(), request.name);
        at != known.end()) {
        const long index = static_cast<long>(at - known.begin());
        set_selection(names, index);
        set_top_index(names, index);
    }
    set_items(styles, {"Regular", "Italic", "Bold", "Bold Italic"});
    set_selection(styles, (request.bold ? 2 : 0) + (request.italic ? 1 : 0));
    const std::vector<std::string> points = {"8",  "9",  "10", "11", "12", "14",
                                             "16", "18", "20", "22", "24", "26",
                                             "28", "36", "48", "72"};
    set_items(sizes, points);
    if (const auto at =
            std::find(points.begin(), points.end(), size_text(request.size));
        at != points.end()) {
        set_selection(sizes, static_cast<long>(at - points.begin()));
    }
    const auto read = [&] {
        result.name = find(name)->area.utf8();
        const std::string typed = find(size)->area.utf8();
        double value = 0;
        std::from_chars(typed.data(), typed.data() + typed.size(), value);
        result.size = value >= 1.0 && value <= 1638.0 ? value : request.size;
        const long style = std::max(selection(styles), 0L);
        result.bold = style >= 2;
        result.italic = style % 2 != 0;
        if (effects) {
            result.strikethrough = find(strike)->value != 0;
            result.underline = find(under)->value != 0;
            if (const long at = selection(colors); at >= 0) {
                result.color = kFontColors[static_cast<std::size_t>(at)].color;
            }
            set_label_style(sample, result.color, -1, true);
        }
        set_font(sample,
                 FontSpec{result.name, result.size, result.bold, result.italic,
                          result.underline, result.strikethrough});
        changed(sample);
    };
    read();
    find(name)->area.select_all();
    const WindowId chosen =
        run_dialog(form, name, cancel, [&](const UiEvent& event) {
            if (event.name == "UserSelect") {
                const long index = std::get<long>(event.arguments.at(0));
                set_selection(event.window, index);
                if (event.window == names || event.window == sizes) {
                    set_text(event.window == names ? name : size,
                             find(event.window)
                                 ->items.at(static_cast<std::size_t>(index)));
                }
            } else if ((event.name == "Click" ||
                        (event.name == "KeyDown" &&
                         event.arguments.at(0) == EventArgument{32L})) &&
                       (event.window == strike || event.window == under)) {
                set_value(event.window, 1 - find(event.window)->value);
            } else if (event.name == "DblClick" &&
                       (event.window == names || event.window == sizes ||
                        event.window == styles)) {
                return true;
            }
            read();
            return false;
        });
    if (chosen == ok) {
        read();
    }
    destroy_window(form);
    return chosen == ok ? std::optional{result} : std::nullopt;
}

}  // namespace wfc::ui
