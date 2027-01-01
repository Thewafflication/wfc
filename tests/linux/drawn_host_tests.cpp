// The window host of Linux programs (ADR-0016) on a display that exists only
// in memory: the tests press keys and buttons and read the events and pixels.

#include <chrono>
#include <deque>
#include <iostream>
#include <map>
#include <memory>
#include <thread>

#include "check.hpp"
#include "drawn/drawn_host.hpp"
#include "drawn/drawn_look.hpp"

namespace {

using wfc::ui::DrawnHost;
using wfc::ui::Rect;
using wfc::ui::UiEvent;
using wfc::ui::WindowId;
using wfc::ui::drawn::Canvas;
using wfc::ui::drawn::DisplayEvent;
using wfc::ui::drawn::NativeId;
using wfc::ui::drawn::WindowStyle;
using Kind = DisplayEvent::Kind;

struct Screen {
    struct Shown {
        int x{0};
        int y{0};
        int width{0};
        int height{0};
        bool visible{false};
        WindowStyle style;
        std::string title;
        std::shared_ptr<Canvas> picture;
    };
    std::map<NativeId, Shown> windows;
    std::deque<DisplayEvent> events;
    std::string copied;
    NativeId last{0};
    int beeps{0};
    long pointer{0};
    int idle{0};
};

class FakeDisplay final : public wfc::ui::drawn::Display {
public:
    explicit FakeDisplay(Screen& screen) : screen_(screen) {}
    NativeId open(const int width, const int height,
                  const std::optional<std::pair<int, int>> place,
                  const WindowStyle& style) override {
        const auto at = place.value_or(std::pair{0, 0});
        screen_.windows[++screen_.last] = {at.first, at.second, width, height,
                                           false,    style,     {},    nullptr};
        return screen_.last;
    }
    void close(const NativeId window) override {
        screen_.windows.erase(window);
    }
    void show(const NativeId window, const bool visible) override {
        screen_.windows.at(window).visible = visible;
    }
    void raise(NativeId) override {}
    void size(const NativeId window, const int width, const int height,
              bool) override {
        screen_.windows.at(window).width = width;
        screen_.windows.at(window).height = height;
    }
    void move(const NativeId window, const int x, const int y) override {
        screen_.windows.at(window).x = x;
        screen_.windows.at(window).y = y;
    }
    void title(const NativeId window, const std::string& text) override {
        screen_.windows.at(window).title = text;
    }
    void state(NativeId, int) override {}
    void present(const NativeId window, const Canvas& picture) override {
        screen_.windows.at(window).picture = std::make_shared<Canvas>(picture);
    }
    std::pair<int, int> origin(const NativeId window) override {
        const auto& shown = screen_.windows.at(window);
        return {shown.x, shown.y};
    }
    std::pair<int, int> screen_size() override { return {1024, 768}; }
    std::optional<DisplayEvent> next() override {
        if (screen_.events.empty()) {
            return std::nullopt;
        }
        const DisplayEvent event = screen_.events.front();
        screen_.events.pop_front();
        return event;
    }
    // A test that waits for input that never comes must end.
    void wait(int) override {
        if (++screen_.idle > 200) {
            std::cerr << "the host waits for input that never comes\n";
            std::exit(1);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    void beep() override { ++screen_.beeps; }
    void icon(NativeId, const wfc::ui::drawn::Image&) override {}
    void pointer(NativeId, const long shape) override {
        screen_.pointer = shape;
    }
    std::string clipboard() override { return screen_.copied; }
    void set_clipboard(const std::string& text) override {
        screen_.copied = text;
    }

private:
    Screen& screen_;
};

struct Bench {
    Screen screen;
    DrawnHost host{std::make_unique<FakeDisplay>(screen)};
    WindowId form{0};

    explicit Bench(const std::string& kind = "Form") {
        form = host.create_window(kind, 0);
        host.set_text(form, "Bench");
        host.set_bounds(form, Rect{1500, 1500, 4500, 3000});
    }
    WindowId add(const std::string& kind, const Rect& place,
                 const std::string& text = {}, WindowId parent = 0) {
        const WindowId id =
            host.create_window(kind, parent == 0 ? form : parent);
        host.set_bounds(id, place);
        host.set_text(id, text);
        host.set_visible(id, true);
        return id;
    }
    void show() {
        host.set_visible(form, true);
        static_cast<void>(drain());
    }
    // Everything that waits, as "id:Name(arguments) ".
    std::string drain() {
        std::string all;
        while (const auto event = host.next_event(false)) {
            if (event->name == "UserFocus") {
                host.set_focus(event->window);
            }
            all += text_of(*event) + ' ';
        }
        return all;
    }
    static std::string text_of(const UiEvent& event) {
        std::string out = std::to_string(event.window) + ':' + event.name;
        for (const auto& argument : event.arguments) {
            if (const auto* number = std::get_if<long>(&argument)) {
                out += ',' + std::to_string(*number);
            } else if (const auto* real = std::get_if<double>(&argument)) {
                out += ',' + std::to_string(std::lround(*real));
            }
        }
        return out;
    }
    void mouse(const Kind kind, const int x, const int y, const int button = 1,
               NativeId window = 0) {
        DisplayEvent event;
        event.kind = kind;
        event.window = window == 0 ? screen.windows.begin()->first : window;
        event.x = x;
        event.y = y;
        event.button = button;
        event.buttons = kind == Kind::move ? button : 0;
        screen.events.push_back(event);
    }
    void click(const int x, const int y, const NativeId window = 0) {
        mouse(Kind::press, x, y, 1, window);
        mouse(Kind::release, x, y, 1, window);
    }
    void key(const long code, const char32_t character = 0,
             const long shift = 0) {
        DisplayEvent event;
        event.kind = Kind::key;
        event.window = screen.windows.begin()->first;
        event.code = code;
        event.character = character;
        event.shift = shift;
        screen.events.push_back(event);
    }
    [[nodiscard]] std::uint32_t pixel(const int x, const int y) const {
        const Canvas& picture = *screen.windows.begin()->second.picture;
        return picture
            .pixels()[static_cast<std::size_t>(y * picture.width() + x)];
    }
};

void mouse_and_focus() {
    Bench bench;
    const WindowId button =
        bench.add("CommandButton", Rect{150, 150, 1200, 375}, "&Go");
    const WindowId off =
        bench.add("CommandButton", Rect{1500, 150, 1200, 375}, "Off");
    bench.host.set_enabled(off, false);
    bench.show();
    CHECK(bench.screen.windows.begin()->second.title == "Bench");
    CHECK(bench.screen.windows.begin()->second.width == 300);
    bench.click(20, 20);
    const std::string id = std::to_string(button);
    CHECK(bench.drain() == id + ":UserFocus " + id + ":MouseDown,1,0,150,150 " +
                               id + ":MouseUp,1,0,150,150 " + id + ":Click ");
    CHECK(bench.host.focus() == button);
    // Let go outside: no Click.
    bench.mouse(Kind::press, 20, 20);
    bench.mouse(Kind::move, 20, 150);
    bench.mouse(Kind::release, 20, 150);
    CHECK(bench.drain().find("Click") == std::string::npos);
    // A disabled control is not there for the mouse: the form gets it.
    bench.click(110, 20);
    const std::string form = std::to_string(bench.form);
    CHECK(bench.drain() == form + ":MouseDown,1,0,1650,300 " + form +
                               ":MouseUp,1,0,1650,300 " + form + ":Click ");
}

void text_editing() {
    using Result = wfc::ui::UiHost::KeyResult;
    Bench bench;
    const WindowId box = bench.add("TextBox", Rect{150, 150, 3000, 300}, "abc");
    bench.show();
    auto& host = bench.host;
    host.set_focus(box);
    host.set_edit_selection(box, 3, 0);
    CHECK(host.control_key(box, 0, 0, 'd') == Result::text_changed);
    CHECK(host.text(box) == "abcd");
    CHECK(host.control_key(box, 37, 1, 0) == Result::handled);
    CHECK(host.control_key(box, 37, 1, 0) == Result::handled);
    CHECK(host.edit_selection(box) == std::pair(2L, 2L));
    CHECK(host.control_key(box, 'X', 2, 0) == Result::text_changed);
    CHECK(host.text(box) == "ab" && bench.screen.copied == "cd");
    CHECK(host.control_key(box, 'V', 2, 0) == Result::text_changed);
    CHECK(host.control_key(box, 'V', 2, 0) == Result::text_changed);
    CHECK(host.text(box) == "abcdcd");
    CHECK(host.control_key(box, 'Z', 2, 0) == Result::text_changed);
    CHECK(host.text(box) == "abcd");
    // A one-line box leaves Enter to the form.
    CHECK(host.control_key(box, 13, 0, 0) == Result::ignored);
    // MaxLength cuts what is pasted; a locked box changes nothing.
    host.set_edit_options(box, {"", 5, false, true});
    host.set_edit_selection(box, 4, 0);
    bench.screen.copied = "xyz";
    CHECK(host.control_key(box, 'V', 2, 0) == Result::text_changed);
    CHECK(host.text(box) == "abcdx");
    host.set_edit_options(box, {"", 0, true, true});
    CHECK(host.control_key(box, 0, 0, 8) == Result::handled);
    CHECK(host.text(box) == "abcdx");
    // A password is not copied.
    host.set_edit_options(box, {"*", 0, false, true});
    host.set_edit_selection(box, 0, 5);
    bench.screen.copied = "old";
    static_cast<void>(host.control_key(box, 'C', 2, 0));
    CHECK(bench.screen.copied == "old");
    // Typed letters keep the character a keyboard gave, beyond ANSI too.
    host.set_edit_options(box, {});
    host.set_text(box, "");
    bench.key(0, U'\u017E');
    bench.key(0, U'\u03A9');
    while (const auto event = host.next_event(false)) {
        if (event->name == "KeyPress") {
            CHECK(event->arguments.size() == 1U);
            static_cast<void>(host.control_key(
                box, 0, 0, std::get<long>(event->arguments[0])));
        }
    }
    CHECK(host.text(box) == "\xC5\xBE\xCE\xA9");
}

void many_lines() {
    using Result = wfc::ui::UiHost::KeyResult;
    Bench bench;
    const WindowId box =
        bench.add("TextBox:2", Rect{150, 150, 1500, 900}, "one\r\ntwo");
    bench.show();
    auto& host = bench.host;
    host.set_edit_selection(box, 3, 0);
    CHECK(host.control_key(box, 13, 0, 0) == Result::handled);
    CHECK(host.control_key(box, 0, 0, 13) == Result::text_changed);
    CHECK(host.text(box) == "one\r\n\r\ntwo");
    CHECK(host.control_key(box, 0, 0, 8) == Result::text_changed);
    CHECK(host.text(box) == "one\r\ntwo");
    CHECK(host.control_key(box, 40, 0, 0) == Result::handled);  // Down
    CHECK(host.edit_selection(box) == std::pair(8L, 0L));
    CHECK(host.control_key(box, 36, 0, 0) == Result::handled);  // Home
    CHECK(host.edit_selection(box) == std::pair(5L, 0L));
    // Long lines are broken at blanks and scroll the box to the caret.
    host.set_text(box,
                  "aaaa bbbb cccc dddd eeee ffff gggg hhhh iiii jjjj kkkk "
                  "llll mmmm nnnn oooo pppp");
    CHECK(host.control_key(box, 35, 2, 0) == Result::handled);
    host.pump();
    CHECK(host.top_index(box).value_or(0) > 0);
    // A click puts the caret there.
    host.set_top_index(box, 0);
    host.set_text(box, "one\r\ntwo");
    bench.click(80, 15);
    static_cast<void>(bench.drain());
    CHECK(host.edit_selection(box) == std::pair(3L, 0L));
}

void lists_and_bars() {
    using Result = wfc::ui::UiHost::KeyResult;
    Bench bench;
    const WindowId list = bench.add("ListBox", Rect{0, 0, 1500, 900});
    const WindowId bar = bench.add("HScrollBar", Rect{0, 1500, 3000, 255});
    auto& host = bench.host;
    std::vector<std::string> items;
    for (int i = 0; i < 20; ++i) {
        items.push_back("item " + std::to_string(i));
    }
    host.set_items(list, items);
    host.set_scroll(bar, 0, 100, 0, 1, 10);
    bench.show();
    const std::string id = std::to_string(list);
    bench.click(10, 4);
    CHECK(bench.drain().find(id + ":UserSelect,0 ") != std::string::npos);
    host.set_selection(list, 0);
    CHECK(host.control_key(list, 35, 0, 0) == Result::handled);
    CHECK(bench.drain() == id + ":UserSelect,19 ");
    host.set_selection(list, 19);
    CHECK(host.top_index(list).value_or(0) > 10);
    bench.mouse(Kind::wheel, 10, 10, 1);
    static_cast<void>(bench.drain());
    CHECK(host.top_index(list).value_or(99) < 17);
    // The arrows, the track and the thumb of a scroll bar.
    const std::string at = std::to_string(bar);
    bench.click(195, 108);
    CHECK(bench.drain().find(at + ":UserScrollBy,1 ") != std::string::npos);
    bench.click(150, 108);
    CHECK(bench.drain().find(at + ":UserScrollBy,10 ") != std::string::npos);
    bench.mouse(Kind::press, 20, 108);
    bench.mouse(Kind::move, 300, 108);
    bench.mouse(Kind::release, 300, 108);
    CHECK(bench.drain().find(at + ":UserScroll,100 ") != std::string::npos);
}

void combo_box() {
    Bench bench;
    const WindowId combo = bench.add("ComboBox", Rect{150, 150, 1500, 315});
    bench.host.set_combo_style(combo, 2);
    bench.host.set_items(combo, {"red", "green", "blue"});
    bench.show();
    bench.click(20, 20);
    static_cast<void>(bench.drain());
    CHECK(bench.screen.windows.size() == 2U);
    const auto& [popup, shown] = *bench.screen.windows.rbegin();
    CHECK(shown.style.popup && shown.visible && shown.picture != nullptr);
    CHECK(shown.y == 100 + 31);
    bench.click(20, shown.height - 5, popup);
    CHECK(bench.drain() == std::to_string(combo) + ":UserSelect,2 ");
    CHECK(bench.screen.windows.size() == 1U);
    // The next click is not for the combo box any more.
    bench.click(200, 150);
    CHECK(bench.drain().starts_with(std::to_string(bench.form) + ":Mouse"));
}

void menus() {
    Bench bench;
    auto& host = bench.host;
    const auto menu = [&](const WindowId parent, const std::string& text) {
        const WindowId id = host.create_window("Menu", parent);
        host.set_text(id, text);
        host.set_visible(id, true);
        return id;
    };
    const WindowId file = menu(bench.form, "&File");
    const WindowId open = menu(file, "&Open");
    static_cast<void>(menu(file, "-"));
    const WindowId more = menu(file, "&More");
    const WindowId deep = menu(more, "&Deep");
    const WindowId edit = menu(bench.form, "&Edit");
    const WindowId copy = menu(edit, "&Copy");
    host.set_menu_shortcut(copy, 'C', 2);
    const auto text = [](const WindowId id, const char* what) {
        return std::to_string(id) + ':' + what + ' ';
    };
    const WindowId button =
        bench.add("CommandButton", Rect{0, 0, 900, 300}, "Under");
    bench.show();
    // The bar adds its height to the window; the controls lie below it.
    CHECK(bench.screen.windows.begin()->second.height == 220);
    bench.click(5, 25);
    CHECK(bench.drain().find(text(button, "Click")) != std::string::npos);
    bench.click(10, 10);
    CHECK(bench.drain() == text(file, "Click"));  // raised as it opens
    CHECK(bench.screen.windows.size() == 2U);
    bench.key(40);
    bench.key(13);
    CHECK(bench.drain() == text(open, "Click"));
    CHECK(bench.screen.windows.size() == 1U);
    // Alt+F, M, D reaches into the menu of an item.
    bench.key('F', U'f', 4);
    bench.key('M', U'm');
    bench.key('D', U'd');
    CHECK(bench.drain() ==
          text(file, "Click") + text(more, "Click") + text(deep, "Click"));
    // Right goes to the next title, Esc closes.
    bench.key(121);
    bench.key(39);
    CHECK(bench.drain() == text(file, "Click") + text(edit, "Click"));
    bench.key(27);
    CHECK(bench.drain().empty() && bench.screen.windows.size() == 1U);
    // A press elsewhere closes the menu and does nothing else.
    bench.click(10, 10);
    bench.click(150, 150);
    CHECK(bench.drain().find("MouseDown") == std::string::npos);
    CHECK(bench.screen.windows.size() == 1U);
    // PopupMenu gives the item chosen.
    bench.key(40);
    bench.key(13);
    wfc::ui::PopupMenuRequest request;
    request.owner = bench.form;
    request.menu = edit;
    CHECK(host.popup_menu(request) == copy);
    bench.key(27);
    CHECK(!host.popup_menu(request));
}

void dialogs() {
    Bench bench;
    auto& host = bench.host;
    const WindowId box = bench.add("TextBox", Rect{0, 0, 900, 300}, "stays");
    bench.show();
    host.set_focus(box);
    const auto in_dialog = [&](const long code, const char32_t character = 0) {
        // The dialog's window is the next one to be opened.
        bench.key(code, character);
        bench.screen.events.back().window = bench.screen.last + 1U;
    };
    in_dialog(13);
    CHECK(host.message_box(bench.form, "Hello", "Title", 0) == 1);
    in_dialog(39);
    in_dialog(13);
    CHECK(host.message_box(bench.form, "Sure?", "Title", 4 + 32) == 7);
    in_dialog(0, U'y');
    CHECK(host.message_box(bench.form, "Sure?", "Title", 4 + 256) == 6);
    in_dialog(27);
    CHECK(host.message_box(bench.form, "Sure?", "Title", 1) == 2);
    // The form behind takes no input meanwhile.
    bench.click(5, 5);
    in_dialog(13);
    CHECK(host.message_box(bench.form, "Hello", "Title", 16) == 1);
    CHECK(bench.screen.beeps == 1);
    CHECK(bench.screen.windows.size() == 1U);
    CHECK(host.focus() == box && host.text(box) == "stays");
    // InputBox: the text given is selected, typing replaces it.
    bool supported = false;
    in_dialog('H', U'H');
    in_dialog('I', U'i');
    in_dialog(13);
    CHECK(host.input_box(bench.form, "Name?", "Ask", "old", supported) == "Hi");
    CHECK(supported);
    in_dialog(27);
    CHECK(!host.input_box(bench.form, "Name?", "Ask", "old", supported));
}

void color_and_font() {
    Bench bench;
    auto& host = bench.host;
    bench.show();
    const auto next = [&] {
        bench.screen.events.back().window = bench.screen.last + 1U;
    };
    bool supported = false;
    bench.key(13);
    next();
    CHECK(host.color_dialog(bench.form, 0x123456, 1, supported) == 0x123456);
    CHECK(supported);
    // The first field has the focus and its text selected: red.
    bench.key('7', U'7');
    next();
    bench.key(13);
    next();
    CHECK(host.color_dialog(bench.form, 0x123456, 1, supported) == 0x123407);
    // The ninth basic color is pure red.
    bench.mouse(Kind::press, 15, 40);
    next();
    bench.mouse(Kind::release, 15, 40);
    next();
    bench.key(13);
    next();
    CHECK(host.color_dialog(bench.form, 0, 0, supported) == 0x0000FF);
    bench.key(27);
    next();
    CHECK(!host.color_dialog(bench.form, 0, 0, supported));

    wfc::ui::FontDialogRequest request;
    request.name = "Arial";
    request.size = 10;
    request.italic = true;
    request.flags = 0x100;
    request.color = 0x0000FF;
    bench.key(13);
    next();
    const auto same = host.font_dialog(bench.form, request, supported);
    CHECK(same && same->name == "Arial" && same->size == 10 && same->italic &&
          !same->bold && same->color == 0x0000FF);
    // Bold in the list of styles, underline by its box.
    for (const auto& [x, y] : {std::pair{200, 56}, std::pair{16, 196}}) {
        bench.mouse(Kind::press, x, y);
        next();
        bench.mouse(Kind::release, x, y);
        next();
    }
    bench.key(13);
    next();
    const auto other = host.font_dialog(bench.form, request, supported);
    CHECK(other && other->bold && !other->italic && other->underline);
    bench.key(27);
    next();
    CHECK(!host.font_dialog(bench.form, request, supported));
}

void painting() {
    Bench bench;
    auto& host = bench.host;
    wfc::ui::DrawOp op;
    op.kind = "cls";
    op.color = 0x0000FF;  // red
    host.draw(bench.form, op);
    op.kind = "line";
    op.box = true;
    op.filled = true;
    op.color = 0x00FF00;
    op.x1 = op.y1 = 1500;
    op.x2 = op.y2 = 2250;
    host.draw(bench.form, op);
    const WindowId below = bench.add("PictureBox", Rect{0, 0, 750, 750});
    const WindowId above = bench.add("PictureBox", Rect{300, 300, 750, 750});
    op.kind = "cls";
    op.color = 0xFF0000;
    host.draw(below, op);
    op.color = 0xFFFFFF;
    host.draw(above, op);
    bench.show();
    CHECK(bench.pixel(200, 5) == 0xFF0000);
    CHECK(bench.pixel(120, 120) == 0x00FF00);
    CHECK(bench.pixel(10, 10) == 0x0000FF);
    CHECK(bench.pixel(40, 40) == 0xFFFFFF);
    CHECK(host.pixel(bench.form, 1800, 1800) == 0x00FF00);
    host.set_z_order(below, true);
    host.pump();
    CHECK(bench.pixel(40, 40) == 0x0000FF);
    host.set_visible(below, false);
    host.pump();
    CHECK(bench.pixel(10, 10) == 0xFF0000);
    // Text is drawn and measured alike.
    const auto small = host.measure_text(bench.form, "ab", {});
    const auto large = host.measure_text(bench.form, "abab\nab", {});
    CHECK(large.width > small.width * 1.9 && large.height > small.height * 1.9);
}

// A bitmap of two by two pixels: red, green, blue and white.
std::string small_bitmap() {
    std::string bytes(
        "BM\x46\0\0\0\0\0\0\0\x36\0\0\0\x28\0\0\0\2\0\0\0"
        "\2\0\0\0\1\0\x18\0\0\0\0\0\x10\0\0\0",
        38);
    bytes.append(16U, '\0');
    bytes += std::string("\xFF\0\0\xFF\xFF\xFF\0\0", 8);  // the lower row
    bytes += std::string("\0\0\xFF\0\xFF\0\0\0", 8);
    return bytes;
}

void pictures_and_pointer() {
    Bench bench;
    auto& host = bench.host;
    const long id = host.load_picture(small_bitmap());
    CHECK(id != 0 && host.load_picture(small_bitmap()) == id);
    CHECK(host.load_picture("no picture of any known kind") == 0);
    wfc::ui::DrawOp op;
    op.kind = "picture";
    op.picture = id;
    op.x2 = op.y2 = 300;  // ten times as large
    host.draw(bench.form, op);
    op.x1 = 750;
    op.has_source = true;  // the right half
    op.source_x = 15;
    op.source_width = 15;
    op.source_height = 30;
    host.draw(bench.form, op);
    bench.show();
    CHECK(bench.pixel(3, 3) == 0xFF0000 && bench.pixel(15, 3) == 0x00FF00);
    CHECK(bench.pixel(3, 15) == 0x0000FF && bench.pixel(15, 15) == 0xFFFFFF);
    CHECK(bench.pixel(52, 3) == 0x00FF00 && bench.pixel(52, 15) == 0xFFFFFF);
    host.release_picture(id);
    host.release_picture(id);
    CHECK(wfc::ui::drawn::decode_image(host.surface_image(bench.form))
              ->pixels[3] == 0xFFFF0000);
    // The pointer over a text box, and a tip that comes after a while.
    const WindowId box = bench.add("TextBox", Rect{1500, 0, 900, 300});
    host.set_tooltip(box, "A tip");
    bench.mouse(Kind::move, 120, 5, 0);
    static_cast<void>(bench.drain());
    CHECK(bench.screen.pointer == 3);
    CHECK(bench.screen.windows.size() == 1U);
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (bench.screen.windows.size() == 1U &&
           std::chrono::steady_clock::now() < end) {
        static_cast<void>(host.next_event(false));
    }
    CHECK(bench.screen.windows.size() == 2U);
    bench.mouse(Kind::move, 20, 100, 0);
    static_cast<void>(bench.drain());
    CHECK(bench.screen.windows.size() == 1U && bench.screen.pointer == 0);
    // A drag of VB ends on the control under the pointer.
    bench.mouse(Kind::press, 120, 5);
    static_cast<void>(bench.drain());
    host.begin_drag(box);
    bench.mouse(Kind::release, 20, 100);
    CHECK(bench.drain() == std::to_string(bench.form) + ":DropOn," +
                               std::to_string(box) + ",300,1500 ");
}

// Drags inside the program, and what the program answers.
class Site final : public wfc::ui::OleDragSite {
public:
    std::string log;
    long drag_over(const WindowId window, wfc::ui::OleReader& data, long, long,
                   long, const double x, double, const int state) override {
        log += "over " + std::to_string(window) + ' ' + std::to_string(state) +
               ' ' + std::to_string(std::lround(x)) +
               (data.has(1) ? " text; " : "; ");
        return 1;
    }
    long drag_drop(const WindowId window, wfc::ui::OleReader& data, long, long,
                   long, double, double) override {
        log += "drop " + std::to_string(window) + ' ' +
               data.get(1).value_or("nothing") + "; ";
        return 1;
    }
    std::string late_data(long) override { return "late"; }
    bool give_feedback(long) override { return true; }
    [[nodiscard]] bool failed() const override { return false; }
};

void ole_drag() {
    Bench bench;
    auto& host = bench.host;
    const WindowId from = bench.add("PictureBox", Rect{0, 0, 750, 750});
    const WindowId to = bench.add("TextBox", Rect{1500, 0, 1500, 750});
    Site site;
    host.set_ole_site(&site);
    host.set_ole_source(from, true);
    host.accept_ole_drops(to);
    bench.show();
    bench.mouse(Kind::press, 10, 10);
    bench.mouse(Kind::move, 20, 10);
    CHECK(bench.drain().find(std::to_string(from) + ":OleBegin ") !=
          std::string::npos);
    bench.mouse(Kind::move, 60, 10);  // over the form: no target
    bench.mouse(Kind::move, 120, 10);
    bench.mouse(Kind::move, 130, 10);
    bench.mouse(Kind::release, 130, 10);
    CHECK(host.ole_drag(from, {{1, "", true, true}}, 1) == 1);
    const std::string id = std::to_string(to);
    CHECK(site.log == "over " + id + " 0 300 text; over " + id +
                          " 2 450 text; drop " + id + " late; ");
    site.log.clear();
    bench.mouse(Kind::move, 120, 10);
    bench.key(27);
    CHECK(host.ole_drag(from, {{1, "x", true, false}}, 1) == 0);
    CHECK(site.log == "over " + id + " 0 300 text; over " + id + " 1 0 text; ");
}

void window_manager() {
    Bench bench;
    auto& host = bench.host;
    host.set_form_frame(bench.form, {});
    bench.show();
    const auto place = host.form_place(bench.form);
    CHECK(place && place->client_width == 4500 && place->window.width == 4740 &&
          place->window.height == 3585);
    bench.mouse(Kind::resize, 400, 250);
    CHECK(bench.drain() == std::to_string(bench.form) + ":Resize ");
    CHECK(host.form_place(bench.form)->client_width == 6000);
    bench.mouse(Kind::state, 1, 0);
    CHECK(bench.drain() == std::to_string(bench.form) + ":Resize ");
    CHECK(host.form_place(bench.form)->state == 1);
    CHECK(host.form_place(bench.form)->client_width == 0);
}

wfc::ui::CommonItem common_item(const std::string& text, const long index) {
    wfc::ui::CommonItem item;
    item.text = text;
    item.index = index;
    return item;
}

void trees_and_list_views() {
    Bench bench;
    auto& host = bench.host;
    const WindowId tree = bench.add("TreeView", Rect{0, 0, 1500, 1500});
    const WindowId list = bench.add("ListView", Rect{1500, 0, 3000, 1500});
    wfc::ui::CommonSnapshot data;
    data.kind = "treeview";
    data.style = 6;  // lines and buttons
    data.items = {common_item("root", 1), common_item("child", 2),
                  common_item("other", 3)};
    data.items[1].parent = 0;
    host.sync_common(tree, data);
    wfc::ui::CommonSnapshot report;
    report.kind = "listview";
    report.view = 3;
    report.columns = {common_item("Name", 0), common_item("Size", 0)};
    for (auto& column : report.columns) {
        column.width = 1200;
    }
    for (long i = 1; i <= 30; ++i) {
        report.items.push_back(common_item("item" + std::to_string(i), i));
        report.items.back().cells = {std::to_string(i * 10)};
    }
    host.sync_common(list, report);
    bench.show();
    const auto told = [&](const int x, const int y) {
        bench.click(x, y);
        std::string all;
        while (const auto event = host.next_event(false)) {
            if (event->name == "ComctlInput") {
                all += std::get<std::string>(event->arguments[0]) + ' ' +
                       std::get<std::string>(event->arguments[1]) + ';';
            }
        }
        return all;
    };
    CHECK(told(10, 10) == "expand 1;");  // the button
    CHECK(told(40, 10) == "click 1;");
    data.items[0].expanded = true;
    data.selected = 0;
    host.sync_common(tree, data);
    CHECK(told(60, 28) == "click 2;");
    CHECK(told(40, 45) == "click 3;");
    const auto key = [&](const WindowId window, const long code) {
        static_cast<void>(host.control_key(window, code, 0, 0));
        const auto event = host.next_event(false);
        return event ? std::get<std::string>(event->arguments[0]) + ' ' +
                           std::get<std::string>(event->arguments[1])
                     : std::string{};
    };
    CHECK(key(tree, 40) == "click 2");
    CHECK(key(tree, 37) == "collapse 1");
    CHECK(told(120, 8) == "columnclick 1;");
    CHECK(told(120, 25) == "click 1;");
    CHECK(told(295, 90).empty());  // the scroll bar, down by a page
    CHECK(told(120, 25) != "click 1;");
    report.selected = 29;
    report.items[29].selected = true;
    host.sync_common(list, report);
    CHECK(key(list, 38) == "click 29");
    for (const long view : {0L, 1L, 2L}) {
        report.view = view;
        host.sync_common(list, report);
        CHECK(!host.surface_image(bench.form).empty());
        CHECK(!key(list, 36).empty());
    }
}

void bars() {
    Bench bench;
    auto& host = bench.host;
    const WindowId bar = bench.add("Toolbar", Rect{0, 0, 4500, 630});
    const WindowId tabs = bench.add("TabStrip", Rect{0, 750, 3000, 900});
    const WindowId slider = bench.add("Slider", Rect{0, 1800, 3000, 450});
    const WindowId spin = bench.add("UpDown", Rect{3600, 750, 300, 600});
    const WindowId status = bench.add("StatusBar", Rect{0, 2700, 4500, 300});
    const WindowId progress =
        bench.add("ProgressBar", Rect{0, 2300, 1500, 300});
    wfc::ui::CommonSnapshot data;
    data.kind = "toolbar";
    data.items = {common_item("New", 1), common_item("", 2),
                  common_item("Open", 3)};
    data.items[1].style = 3;
    data.items[2].style = 5;
    data.items[2].cells = {"One", "Two"};
    host.sync_common(bar, data);
    data = {};
    data.kind = "tabstrip";
    data.items = {common_item("First", 1), common_item("Second", 2)};
    data.selected = 0;
    host.sync_common(tabs, data);
    data = {};
    data.kind = "slider";
    data.max = 10;
    data.value = 5;
    host.sync_common(slider, data);
    data.kind = "updown";
    data.vertical = true;
    host.sync_common(spin, data);
    data = {};
    data.kind = "statusbar";
    data.items = {common_item("Ready", 1)};
    host.sync_common(status, data);
    data = {};
    data.kind = "progressbar";
    data.value = 50;
    data.smooth = true;
    host.sync_common(progress, data);
    bench.show();
    const auto told = [&] {
        std::string all;
        while (const auto event = host.next_event(false)) {
            if (event->name == "ComctlInput") {
                all += std::get<std::string>(event->arguments[0]) + ' ' +
                       std::get<std::string>(event->arguments[1]) + ';';
            }
        }
        return all;
    };
    bench.click(10, 20);
    CHECK(told() == "button 1;");
    bench.click(40, 20);  // the separator
    CHECK(told().empty());
    // The arrow of a drop-down button opens its menu.
    int arrow = 60;
    std::string answer;
    while (arrow < 140 && answer.find("dropdown") == std::string::npos) {
        bench.click(++arrow, 20);
        answer = told();
    }
    CHECK(answer == "dropdown 3;");
    CHECK(bench.screen.windows.size() == 2U);
    bench.key(40);
    bench.key(40);
    bench.key(13);
    CHECK(told() == "menu 3 2;");
    CHECK(bench.screen.windows.size() == 1U);
    bench.click(70, 62);
    CHECK(told() == "select 2;");
    bench.mouse(Kind::press, 100, 134);
    bench.mouse(Kind::move, 187, 134);
    bench.mouse(Kind::release, 187, 134);
    CHECK(told() == "value 10;");
    static_cast<void>(host.control_key(slider, 37, 0, 0));
    CHECK(told() == "value 4;");
    bench.click(250, 55);
    CHECK(told() == "step up;release up;");
    bench.click(20, 190);
    CHECK(told() == "panel 1;");
    CHECK(host.pixel(bench.form, 100, 100).has_value());
}

void calendars() {
    Bench bench;
    auto& host = bench.host;
    const WindowId month = bench.add("MonthView", Rect{0, 0, 2550, 2550});
    const WindowId date = bench.add("DTPicker:10", Rect{0, 2700, 3000, 330});
    wfc::ui::CommonSnapshot data;
    data.kind = "monthview";
    data.date_first = 46357;  // 2026-12-01, a Tuesday
    data.date_shown = 46355;
    data.days_shown = 42;
    data.date_start = 46387;
    data.date_end = 46387;
    data.date_value = 46387;
    data.date_min = -53688;
    data.date_max = 2958465;
    host.sync_common(month, data);
    wfc::ui::CommonSnapshot picker;
    picker.kind = "dtpicker";
    picker.style = 1;  // 12/31/2026
    picker.checkboxes = true;
    picker.date_value = 46387.5;
    picker.date_min = -53688;
    picker.date_max = 2958465;
    host.sync_common(date, picker);
    const auto told = [&] {
        std::string all;
        while (const auto event = host.next_event(false)) {
            if (event->name == "ComctlInput") {
                all += std::get<std::string>(event->arguments[0]) + ' ' +
                       std::get<std::string>(event->arguments[1]) + ';';
            }
        }
        return all;
    };
    CHECK(told() == "getdaybold 2026-11-29 42;");
    bench.show();
    long area = 0;
    double day = 0;
    CHECK(host.month_hit(month, 5 * 15.0, 9 * 15.0, area, day) && area == 9);
    // 170 pixels across and down: 9 lines of 18, days 23 pixels wide.
    CHECK(host.month_hit(month, 60 * 15.0, 45 * 15.0, area, day));
    CHECK(area == 1 && day == 46357.0);
    bench.click(60, 45);
    CHECK(told() ==
          "selchange 2026-12-01 2026-12-01 click;dateclick 2026-12-01;");
    bench.click(5, 9);
    CHECK(told() == "scroll 2026-11-01;");
    bench.click(165, 9);
    CHECK(told() == "scroll 2027-01-01;");
    static_cast<void>(host.control_key(month, 33, 0, 0));
    CHECK(told() == "selchange 2026-11-30 2026-11-30;");
    data.multi_select = true;
    host.sync_common(month, data);
    static_cast<void>(told());
    bench.mouse(Kind::press, 60, 45);
    bench.mouse(Kind::move, 106, 45);
    bench.mouse(Kind::release, 106, 45);
    CHECK(told() ==
          "selchange 2026-12-01 2026-12-01;selchange 2026-12-01 2026-12-03;"
          "dateclick 2026-12-01;");
    // The picker: its check box, a field by key and by digits.
    bench.click(8, 191);
    CHECK(told() == "check off;");
    const auto key = [&](const long code, const long ascii = 0) {
        static_cast<void>(host.control_key(date, code, 0, ascii));
        return told();
    };
    CHECK(key(39).empty());
    CHECK(key(38) == "value 2026-01-31 12:00:00;");
    CHECK(key(50, '2').empty());
    CHECK(key(39) == "value 2026-02-28 12:00:00;");
    CHECK(key(40) == "value 2026-12-30 12:00:00;");
    // The calendar drops down; a day of it is taken.
    CHECK(key(115) == "dropdown ;");
    CHECK(bench.screen.windows.size() == 2U);
    bench.key(37);
    bench.key(13);
    CHECK(told() == "value 2026-12-30 12:00:00;closeup ;");
    CHECK(bench.screen.windows.size() == 1U);
}

void mdi_forms() {
    Bench bench("MDIForm");
    auto& host = bench.host;
    host.set_bounds(bench.form, Rect{0, 0, 6000, 4500});
    host.set_mdi_client(bench.form, Rect{0, 0, 6000, 4500});
    const WindowId menu = bench.add("Menu", {}, "&Window");
    host.set_menu_window_list(menu, true);
    bench.show();
    // 100 by 80 pixels inside a frame of 8, with a title of 23.
    const WindowId one = bench.add("Form", Rect{0, 0, 1500, 1200}, "One");
    const WindowId two = bench.add("Form", Rect{3000, 0, 1500, 1200}, "Two");
    const WindowId text = bench.add("TextBox", Rect{0, 0, 900, 300}, "", two);
    const auto name = [](const WindowId id, const std::string& event) {
        return std::to_string(id) + ':' + event + ' ';
    };
    const auto told = [&](const std::string& what) {
        return bench.drain().find(what) != std::string::npos;
    };
    const int bar = 20;
    CHECK(told(name(two, "UserFocus")));
    CHECK(host.form_place(one)->frame_height == 585.0);
    // A press in a child goes there.
    bench.click(50, bar + 60);
    CHECK(told(name(one, "UserFocus")));
    host.set_focus(one);
    // The title moves it, the edge makes it wider.
    bench.mouse(Kind::press, 40, bar + 20);
    bench.mouse(Kind::move, 70, bar + 40);
    bench.mouse(Kind::release, 70, bar + 40);
    static_cast<void>(bench.drain());
    CHECK(host.bounds(one).left == 450.0 && host.bounds(one).top == 300.0);
    bench.mouse(Kind::press, 146, bar + 90);
    bench.mouse(Kind::move, 166, bar + 90);
    bench.mouse(Kind::release, 166, bar + 90);
    CHECK(told(name(one, "Resize")));
    CHECK(host.bounds(one).width == 1800.0);
    // Maximized it fills the form, whose title and menu bar tell so.
    bench.click(126, bar + 38);
    CHECK(told(name(one, "Resize")));
    CHECK(host.bounds(one).width == 5940.0);
    CHECK(host.form_place(one)->state == 2);
    CHECK(bench.screen.windows.begin()->second.title == "Bench - [One]");
    // So is another child that comes to the front.
    host.set_focus(text);
    CHECK(host.form_place(one)->state == 0 && host.form_place(two)->state == 2);
    static_cast<void>(bench.drain());
    bench.click(366, 10);
    static_cast<void>(bench.drain());
    CHECK(host.bounds(two).width == 1500.0);
    CHECK(bench.screen.windows.begin()->second.title == "Bench");
    // The menu lists them; the second goes to the front again.
    bench.click(10, 10);
    static_cast<void>(bench.drain());
    CHECK(bench.screen.windows.size() == 2U);
    bench.key(40);
    bench.key(13);
    CHECK(told(name(one, "UserFocus")));
    bench.click(212, bar + 80);
    static_cast<void>(bench.drain());
    host.arrange(bench.form, 1);
    CHECK(host.bounds(one).top != host.bounds(two).top);
    CHECK(host.bounds(one).left == host.bounds(two).left);
    host.arrange(bench.form, 2);
    CHECK(host.bounds(one).top == host.bounds(two).top);
    host.arrange(bench.form, 0);
    CHECK(host.bounds(one).left != host.bounds(two).left);
    host.set_window_state(one, 1);
    CHECK(host.form_place(one)->state == 1);
    host.destroy_window(two);
    static_cast<void>(bench.drain());
    host.set_window_state(one, 0);
    host.destroy_window(one);
    CHECK(!host.surface_image(bench.form).empty());
}

void timers_and_modal_forms() {
    Bench bench;
    auto& host = bench.host;
    bench.show();
    const WindowId timer = host.create_window("Timer", bench.form);
    host.set_timer(timer, 1);
    const auto event = host.next_event(true);
    CHECK(event && event->window == timer && event->name == "Timer");
    host.kill_timer(timer);
    static_cast<void>(bench.drain());
    host.wake_timer(1, 1);
    CHECK(host.next_event(true)->name == "WfcExit");
    // The window of a blocked form cannot be closed.
    const WindowId second = host.create_window("Form", 0);
    host.set_bounds(second, Rect{0, 0, 1500, 1500});
    host.set_modal(second, true);
    host.set_visible(second, true);
    static_cast<void>(bench.drain());
    bench.mouse(Kind::close, 0, 0);
    CHECK(bench.drain().empty());
    host.set_modal(second, false);
    host.destroy_window(second);
    // The form below is active again.
    CHECK(bench.drain() == std::to_string(bench.form) + ":UserFocus ");
    bench.mouse(Kind::close, 0, 0);
    CHECK(bench.drain() == std::to_string(bench.form) + ":Close ");
    CHECK(!host.exhausted());
    host.destroy_window(bench.form);
    CHECK(host.exhausted());
}

// BorderStyle and Appearance: no edge, a sunken one, or one line.
void edges() {
    using wfc::ui::Edge;
    constexpr std::uint32_t kLine = 0x646464;
    constexpr std::uint32_t kSunken = 0xA0A0A0;
    Bench bench;
    auto& host = bench.host;
    const WindowId label = bench.add("Label", Rect{0, 0, 300, 300});
    const WindowId box = bench.add("PictureBox", Rect{300, 0, 300, 300});
    static_cast<void>(bench.add("TextBox/line", Rect{600, 0, 300, 300}));
    static_cast<void>(bench.add("TextBox/plain", Rect{900, 0, 300, 300}));
    for (const bool flat : {false, true}) {
        wfc::ui::DrawOp frame;  // an Image draws its edge on the form
        frame.kind = "edge";
        frame.x1 = flat ? 300 : 0;
        frame.y1 = 600;
        frame.x2 = frame.y2 = 300;
        frame.flat = flat;
        host.draw(bench.form, frame);
    }
    bench.show();
    const auto corner = [&](const int column, const int row = 0) {
        static_cast<void>(bench.drain());
        return bench.pixel(column * 20, row * 20);
    };
    CHECK(corner(0) != kSunken && corner(0) != kLine);
    CHECK(corner(1) == kSunken);
    CHECK(corner(2) == kLine);
    CHECK(corner(3) == 0xFFFFFF);
    CHECK(corner(0, 2) == kSunken);
    CHECK(corner(1, 2) == kLine);
    host.set_border(label, Edge::sunken);
    host.set_border(box, Edge::line);
    CHECK(corner(0) == kSunken);
    CHECK(corner(1) == kLine);
    host.set_border(label, Edge::line);
    host.set_border(box, Edge::none);
    CHECK(corner(0) == kLine);
    CHECK(corner(1) != kLine);
}

// What hangs is named by the last line.
void run(const char* const name, void (*const test)()) {
    std::printf("%s\n", name);
    std::fflush(stdout);
    test();
}

}  // namespace

// A program with a Paint event is told when a surface needs it, after
// everything else, and never for what it drew itself.
void paint_events() {
    Bench bench;
    auto& host = bench.host;
    const WindowId box = bench.add("PictureBox", Rect{0, 0, 1500, 1500});
    const WindowId plain = bench.add("TextBox/plain", Rect{1500, 0, 900, 300});
    // A text box without an edge.
    CHECK(plain != wfc::ui::kNoWindow);
    host.set_text(plain, "abc");
    // It is a text box.
    CHECK(host.text(plain) == "abc");
    host.set_paints(bench.form, true);
    host.set_paints(box, true);
    // Nothing to paint before the form shows.
    CHECK(host.take_paint(wfc::ui::kNoWindow) == wfc::ui::kNoWindow);
    bench.show();
    std::map<WindowId, int> paints;
    const auto count = [&] {
        paints.clear();
        while (const auto event = host.next_event(false)) {
            paints[event->window] += event->name == "Paint" ? 1 : 0;
        }
    };
    count();
    // (Bench.show may have read events already.)
    // Each is painted once.
    CHECK(host.take_paint(wfc::ui::kNoWindow) == wfc::ui::kNoWindow);
    const auto part = host.begin_paint(box, 0x0000FF, false);
    // All of it is painted.
    CHECK(part.has_value() && part->width == 1500.0);
    host.end_paint(box);
    // In the new background.
    CHECK(host.pixel(box, 300, 300) == 0x0000FFL);
    count();
    // Painting asks for no more.
    CHECK(paints[box] == 0);
    host.set_bounds(box, Rect{0, 0, 1200, 1500});
    count();
    // Nor does a smaller one.
    CHECK(paints[box] == 0);
    host.set_bounds(box, Rect{0, 0, 1800, 1500});
    count();
    // A larger one does.
    CHECK(paints[box] == 1 && paints[bench.form] == 0);
    host.set_visible(box, false);
    host.expose(bench.form, std::nullopt, false);
    count();
    // Not while hidden.
    CHECK(paints[box] == 0 && paints[bench.form] == 1);
    host.set_visible(box, true);
    count();
    // Shown again.
    CHECK(paints[box] == 1);
    host.refresh_window(box);
    // Refresh.
    CHECK(host.take_paint(box) == box);
    host.expose(box, Rect{}, true);
    // An empty part.
    CHECK(host.take_paint(box) == wfc::ui::kNoWindow);
}

int main() {
    run("edges", edges);
    run("mouse_and_focus", mouse_and_focus);
    run("text_editing", text_editing);
    run("many_lines", many_lines);
    run("lists_and_bars", lists_and_bars);
    run("combo_box", combo_box);
    run("menus", menus);
    run("dialogs", dialogs);
    run("color_and_font", color_and_font);
    run("painting", painting);
    run("paint_events", paint_events);
    run("pictures_and_pointer", pictures_and_pointer);
    run("ole_drag", ole_drag);
    run("window_manager", window_manager);
    run("trees_and_list_views", trees_and_list_views);
    run("bars", bars);
    run("calendars", calendars);
    run("mdi_forms", mdi_forms);
    run("timers_and_modal_forms", timers_and_modal_forms);
    return finish();
}
