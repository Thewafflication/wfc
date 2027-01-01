// The window host of Linux programs (ADR-0016): WFC draws the forms, controls,
// menus and dialogs itself, in the look of the classic Windows controls, and
// a Display shows the pictures. Internal to the WFC runtime; not part of the
// public API.
#pragma once

#include <chrono>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../ui/ui_host.hpp"
#include "canvas.hpp"
#include "display.hpp"
#include "text_area.hpp"

namespace wfc::ui {

class DrawnHost final : public UiHost {
public:
    explicit DrawnHost(std::unique_ptr<drawn::Display> display);
    ~DrawnHost() override;

    [[nodiscard]] WindowId create_window(const std::string& kind,
                                         WindowId parent) override;
    void destroy_window(WindowId window) override;
    void set_parent(WindowId window, WindowId parent) override;
    void set_bounds(WindowId window, const Rect& bounds) override;
    [[nodiscard]] Rect bounds(WindowId window) const override;
    void set_visible(WindowId window, bool visible) override;
    [[nodiscard]] bool visible(WindowId window) const override;
    void set_enabled(WindowId window, bool enabled) override;
    [[nodiscard]] bool enabled(WindowId window) const override;
    void set_alignment(WindowId window, int alignment) override;
    void set_font(WindowId window, const FontSpec& font) override;
    void set_label_style(WindowId window, long fore, long back,
                         bool transparent) override;
    void set_form_frame(WindowId window, const FormFrame& frame) override;
    void set_window_state(WindowId window, int state) override;
    [[nodiscard]] std::optional<FormPlace> form_place(
        WindowId window) const override;
    [[nodiscard]] std::optional<std::pair<double, double>> center_form(
        WindowId window, int position) override;
    void set_border(WindowId window, Edge edge) override;
    void set_edit_options(WindowId window, const EditOptions& options) override;
    void set_combo_style(WindowId window, int style) override;
    void set_edit_selection(WindowId window, long start, long length) override;
    [[nodiscard]] std::optional<std::pair<long, long>> edit_selection(
        WindowId window) const override;
    void set_list_checks(WindowId window,
                         const std::vector<bool>& checks) override;
    void set_menu_shortcut(WindowId menu, long code, long shift) override;
    [[nodiscard]] std::optional<WindowId> popup_menu(
        const PopupMenuRequest& request) override;
    void set_z_order(WindowId window, bool front) override;
    void set_mnemonic(WindowId window, bool mnemonic) override;
    void set_text(WindowId window, const std::string& text) override;
    [[nodiscard]] std::string text(WindowId window) const override;
    void set_items(WindowId window,
                   const std::vector<std::string>& items) override;
    void set_selection(WindowId window, long index) override;
    [[nodiscard]] long selection(WindowId window) const override;
    [[nodiscard]] std::optional<long> top_index(WindowId window) const override;
    void set_top_index(WindowId window, long index) override;
    void set_value(WindowId window, long value) override;
    void set_scroll(WindowId window, long minimum, long maximum, long value,
                    long small_change, long large_change) override;
    [[nodiscard]] std::optional<long> message_box(WindowId owner,
                                                  const std::string& text,
                                                  const std::string& title,
                                                  long style) override;
    [[nodiscard]] std::optional<std::string> input_box(
        WindowId owner, const std::string& prompt, const std::string& title,
        const std::string& initial, bool& supported) override;
    [[nodiscard]] std::optional<FileDialogResult> file_dialog(
        WindowId owner, const FileDialogRequest& request,
        bool& supported) override;
    [[nodiscard]] std::optional<long> color_dialog(WindowId owner, long initial,
                                                   long flags,
                                                   bool& supported) override;
    [[nodiscard]] std::optional<FontDialogRequest> font_dialog(
        WindowId owner, const FontDialogRequest& request,
        bool& supported) override;
    [[nodiscard]] KeyResult control_key(WindowId window, long code, long shift,
                                        long ascii) override;
    void set_modal(WindowId form, bool modal) override;
    void pump() override;
    void repaint() override;
    void refresh_window(WindowId window) override;
    // The Paint event. A surface keeps what was drawn on it, so it comes when
    // the surface is first seen, shown again or grows, and for what the
    // program exposes; then all of it is painted.
    void set_paints(WindowId window, bool paints) override;
    void expose(WindowId window, const std::optional<Rect>& area,
                bool at_once) override;
    [[nodiscard]] WindowId take_paint(WindowId window) override;
    [[nodiscard]] std::optional<Rect> begin_paint(WindowId window,
                                                  long background,
                                                  bool whole) override;
    void end_paint(WindowId window) override;
    [[nodiscard]] bool capture(WindowId window,
                               const std::string& path) override;
    void draw(WindowId window, const DrawOp& operation) override;
    [[nodiscard]] long load_picture(const std::string& bytes) override;
    void release_picture(long id) override;
    void set_button_image(WindowId window, long picture, long down,
                          long mask) override;
    void set_form_icon(WindowId form, long picture) override;
    [[nodiscard]] std::string surface_image(WindowId window) override;
    void set_tooltip(WindowId window, const std::string& text) override;
    void set_mouse_pointer(WindowId window, long pointer,
                           long picture) override;
    void set_screen_pointer(long pointer) override;
    void begin_drag(WindowId window) override;
    void sync_common(WindowId window, const CommonSnapshot& snapshot) override;
    [[nodiscard]] bool echoes_common() const override { return true; }
    void set_mdi_client(WindowId window, const Rect& area) override;
    void arrange(WindowId mdi_form, long mode) override;
    void set_menu_window_list(WindowId menu, bool list) override;
    bool month_hit(WindowId window, double x, double y, long& area,
                   double& date) override;
    void accept_ole_drops(WindowId window) override;
    void set_ole_source(WindowId window, bool automatic) override;
    [[nodiscard]] long ole_drag(WindowId window, const OleData& data,
                                long allowed) override;
    [[nodiscard]] std::intptr_t native_handle(WindowId window) const override;
    [[nodiscard]] std::optional<long> pixel(WindowId window, double x,
                                            double y) const override;
    [[nodiscard]] long text_position(WindowId window, double x,
                                     double y) const override;
    [[nodiscard]] TextMetrics measure_text(WindowId window,
                                           const std::string& text,
                                           const FontSpec& font) const override;
    void set_focus(WindowId window) override;
    [[nodiscard]] WindowId focus() const override;
    void set_timer(WindowId window, long interval_ms) override;
    void kill_timer(WindowId window) override;
    void wake() override;
    void wake_timer(int slot, long interval_ms) override;
    [[nodiscard]] std::optional<UiEvent> next_event(bool wait) override;
    void post_event(UiEvent event) override;
    [[nodiscard]] bool exhausted() const override;

private:
    using Clock = std::chrono::steady_clock;
    using Box = drawn::Box;

    struct Window {
        std::string kind;
        WindowId parent{kNoWindow};
        long order{0};  // among its siblings: the higher one is on top
        Rect bounds;
        bool visible{false};
        bool enabled{true};
        std::string text;
        bool mnemonic{true};
        std::vector<std::string> items;
        std::vector<bool> checks;
        bool check_list{false};
        long selection{-1};
        long value{0};
        long minimum{0};
        long maximum{32767};
        long small_change{1};
        long large_change{1};
        int alignment{0};
        long fore{-1};
        long back{-1};
        bool transparent{false};
        Edge edge{Edge::sunken};
        FontSpec font;
        long top{0};            // the first item or line shown
        bool follow{false};     // the caret is brought into view when painted
        bool drop_list{false};  // a combo box without typing (Style 2)
        // A text box.
        drawn::TextArea area;
        EditOptions edit;
        bool multi_line{false};
        int bars{0};    // 1 horizontal, 2 vertical
        int scroll{0};  // pixels to the left of what shows
        // A button with a picture, and the pointer over a window.
        long picture{0};
        long down_picture{0};
        long mask{-1};
        std::string tip;
        long pointer{0};
        long icon{0};
        // A menu.
        std::string shortcut;
        // A common control: what it shows, the button or panel under the
        // pointer and its tip. (`selection` is the one pressed.)
        std::unique_ptr<CommonSnapshot> common;
        long hot{-1};
        std::string item_tip;
        // Calendars: what the program was asked, the dates held with the
        // button down (0: none), the field of a picker the keys change (-1 is
        // its check box) and the digits typed into it.
        std::string asked;
        std::string asked_format;
        long month_from{0};
        long month_to{0};
        long field{-1};
        std::string digits;
        bool up_down{false};
        bool reveal{false};  // the selected item is brought into view
        // A form or picture box: what the program drew.
        std::unique_ptr<drawn::Canvas> surface;
        std::uint32_t paper{0xF0F0F0};  // the color of the last Cls
        bool paints{false};             // the program has a Paint event for it
        bool exposed{true};             // ... and one is due
        // A form.
        FormFrame frame;
        int state{0};
        bool ole_target{false};
        bool ole_source{false};
        drawn::NativeId native{0};
        bool dirty{true};
        int shown_height{0};  // of the picture last shown
        bool dialog{false};   // one of the host's own
        // An MDI form: the part of its client area for the children. A
        // child: its place while it is neither minimized nor maximized, and
        // that in the row of the minimized ones.
        Rect mdi_area;
        int shown_bar{0};  // the height of the menu bar last shown
        Rect normal;
        int icon_place{0};
        // A menu that lists the children, and an item of that list.
        bool window_list{false};
        WindowId listed{kNoWindow};
        WindowId owner{kNoWindow};
    };
    struct Picture {
        std::string bytes;
        drawn::Image image;
        long uses{0};
    };
    struct Timer {
        long interval{};
        Clock::time_point due;
    };
    // A window in the picture of its form, in the order they are painted.
    struct Hit {
        WindowId window{kNoWindow};
        Box area;  // what of it shows
        Box whole;
        Box inside;  // where its children lie
    };
    // An open menu or the list of a combo box.
    // The frame of an MDI child held with the mouse.
    struct FrameDrag {
        WindowId window{kNoWindow};
        char button{0};
        bool moves{false};
        int across{0};  // the side that moves: -1 left, 1 right
        int down{0};
        int x{0};
        int y{0};
        Rect start;
    };
    struct Popup {
        WindowId source{kNoWindow};
        drawn::NativeId native{0};
        int x{0};
        int y{0};
        int width{0};
        int height{0};
        int index{-1};    // the item highlighted
        int row{0};       // the height of an item
        long button{-1};  // of the toolbar whose menu it is
        long month{0};    // a calendar: the month, the date marked
        long date{0};
        bool held{false};
    };

    // What of a tree or list view shows. `top` of the window counts rows, or
    // columns where the items flow down first; `scroll` counts pixels.
    struct ScrollView {
        Box area;  // of the items
        Box header;
        Box down;  // the bars
        Box across;
        int row{16};
        int cell{0};      // the breadth of an item
        int width{0};     // of all columns
        long count{0};    // of rows, or of columns
        long rows{1};     // that fit
        long columns{1};  // of items beside each other
        long most_top{0};
        int most_left{0};
        bool vertical{false};
        bool horizontal{false};
    };

    // The lines of a text box and what of them fits.
    struct TextFlow {
        Box inside;
        drawn::Font font;
        std::vector<drawn::TextArea::Line> lines;
        int rows{1};
    };

    [[nodiscard]] Window* find(WindowId window);
    [[nodiscard]] const Window* find(WindowId window) const;
    [[nodiscard]] static bool is_form(const Window& window);
    [[nodiscard]] WindowId form_of(WindowId window) const;
    [[nodiscard]] WindowId form_at(drawn::NativeId native) const;
    [[nodiscard]] bool blocked(WindowId form) const;
    void changed(WindowId window);

    // drawn_paint.cpp
    [[nodiscard]] static drawn::Font font_of(const FontSpec& font);
    [[nodiscard]] std::vector<WindowId> children(WindowId parent) const;
    [[nodiscard]] int bar_height(WindowId form) const;
    [[nodiscard]] std::vector<Hit> layout(WindowId form) const;
    drawn::Canvas& surface(Window& window);
    [[nodiscard]] drawn::Canvas paint(WindowId form);
    void paint_window(drawn::Canvas& canvas, const Hit& hit);
    void paint_text_box(drawn::Canvas& canvas, Window& entry, const Hit& hit,
                        bool focused);
    void paint_list(drawn::Canvas& canvas, Window& entry, const Hit& hit,
                    bool focused);
    [[nodiscard]] static Box bar_thumb(const Window& entry, const Box& box);
    void paint_menu_bar(drawn::Canvas& canvas, WindowId form);
    // What a character of a text box takes: a password shows another.
    [[nodiscard]] static drawn::TextArea::Measure measure_of(
        const Window& entry, const drawn::Font& font);
    [[nodiscard]] static Box text_box_inside(const Window& entry,
                                             const Box& whole);
    [[nodiscard]] std::size_t place_at(const Window& entry, const Box& whole,
                                       int x, int y) const;
    void show_caret(Window& entry, const Box& whole) const;
    [[nodiscard]] TextFlow flow_of(const Window& entry, const Box& whole) const;

    // drawn_menus.cpp
    [[nodiscard]] std::vector<WindowId> menu_items(WindowId owner) const;
    [[nodiscard]] std::vector<std::pair<WindowId, Box>> menu_titles(
        WindowId form) const;
    void open_menu(WindowId menu, int x, int y);
    void open_title(WindowId form, WindowId title);
    void open_list(WindowId combo);
    void fit_popup(Popup& popup);
    void paint_popups();
    void close_popups(std::size_t keep = 0);
    [[nodiscard]] bool can_choose(const Popup& popup, int index) const;
    void choose(std::size_t level, int index);
    [[nodiscard]] bool popup_key(const drawn::DisplayEvent& event);
    void popup_mouse(const drawn::DisplayEvent& event);
    [[nodiscard]] int popup_item(const Popup& popup, int y) const;

    // drawn_input.cpp
    void read_events();
    void window_event(const drawn::DisplayEvent& event);
    void key(const drawn::DisplayEvent& event);
    void mouse(const drawn::DisplayEvent& event);
    void press_on(const Hit& hit, const drawn::DisplayEvent& event);
    void wheel_on(const Hit& hit, int direction);
    KeyResult list_key(WindowId window, Window& entry, long code, long shift,
                       long ascii);
    KeyResult scroll_key(WindowId window, const Window& entry, long code);
    KeyResult text_key(Window& entry, const Box& whole, long code, long shift,
                       long ascii);
    void next_option(WindowId window, bool forward);
    void scroll_press(const Hit& hit, int x, int y);
    void queue_timers();
    [[nodiscard]] int until_timer(int most) const;
    // The pointer is over a window: its shape there, and the tip to come.
    void hover(WindowId form, WindowId window, int x, int y);
    void show_tip();
    void hide_tip();
    void raise_form(WindowId form);
    // A form went away: the one now on top gets the focus back.
    void focus_back(WindowId leaving);
    void open_native(WindowId form);

    // drawn_common.cpp
    void common_input(WindowId window, const std::string& action,
                      const std::string& rest);
    void draw_picture(drawn::Canvas& canvas, const std::vector<long>& images,
                      long index, int x, int y, long width, long height) const;
    [[nodiscard]] static std::vector<std::pair<std::size_t, int>> tree_rows(
        const CommonSnapshot& tree);
    [[nodiscard]] static int node_left(const CommonSnapshot& tree, int level);
    [[nodiscard]] ScrollView view_of(const Window& entry,
                                     const Box& whole) const;
    [[nodiscard]] Box item_box(const Window& entry, const ScrollView& view,
                               long index) const;
    [[nodiscard]] long item_at(const Window& entry, const ScrollView& view,
                               int x, int y) const;
    void keep_in_view(Window& entry, const ScrollView& view) const;
    void paint_view_bars(drawn::Canvas& canvas, const Window& entry,
                         const ScrollView& view) const;
    [[nodiscard]] bool press_view_bar(WindowId window, Window& entry,
                                      const ScrollView& view, int x, int y);
    void drag_common(WindowId window, Window& entry, int x, int y);
    [[nodiscard]] std::vector<Box> bar_items(const Window& entry,
                                             const Box& whole) const;
    [[nodiscard]] long bar_item_at(const Window& entry, const Box& whole, int x,
                                   int y) const;
    void paint_common(drawn::Canvas& canvas, Window& entry, const Hit& hit,
                      bool focused);
    void paint_view(drawn::Canvas& canvas, Window& entry, const Hit& hit,
                    bool focused);
    void press_common(const Hit& hit, const drawn::DisplayEvent& event);
    void release_common(const Hit& hit, int x, int y, bool inside);
    void open_button_menu(WindowId window, long button);
    void hover_common(Window& entry, const Box& whole, int x, int y);
    void wheel_common(Window& entry, const Box& whole, long step);
    KeyResult common_key(WindowId window, Window& entry, const Box& whole,
                         long code, long shift, long ascii);

    // drawn_mdi.cpp
    [[nodiscard]] static bool is_child(const Window& window);
    [[nodiscard]] WindowId child_of(WindowId window) const;
    [[nodiscard]] std::vector<WindowId> mdi_children(WindowId form) const;
    [[nodiscard]] WindowId active_child(WindowId form) const;
    [[nodiscard]] WindowId menu_owner(WindowId form) const;
    [[nodiscard]] static Box mdi_room(const Window& form, const Box& inside);
    [[nodiscard]] static std::pair<Box, Box> child_boxes(const Window& child,
                                                         const Box& room);
    [[nodiscard]] static std::vector<std::pair<char, Box>> frame_buttons(
        const Window& child, const Box& whole);
    [[nodiscard]] std::vector<std::pair<char, Box>> bar_buttons(
        WindowId form) const;
    static void paint_frame_button(drawn::Canvas& canvas, const Box& box,
                                   char what, bool restores);
    void paint_child(drawn::Canvas& canvas, const Hit& hit) const;
    void retitle(WindowId form);
    void place_child(WindowId window);
    void child_resized(WindowId window);
    void set_child_state(WindowId window, int state);
    void raise_child(WindowId window);
    void activate_child(WindowId window);
    void next_child(WindowId form, bool zoomed);
    void frame_action(WindowId window, char what);
    [[nodiscard]] bool press_child(const Hit& hit,
                                   const drawn::DisplayEvent& event);
    void drag_child(const drawn::DisplayEvent& event);
    [[nodiscard]] bool focus_in(WindowId child) const;
    [[nodiscard]] bool mdi_key(WindowId form, const drawn::DisplayEvent& event);
    void list_children(WindowId menu);

    // drawn_calendar.cpp
    void ask_calendar(WindowId window, Window& entry);
    [[nodiscard]] static Box calendar_box(const CommonSnapshot& data,
                                          const Box& whole);
    void paint_month(drawn::Canvas& canvas, const Window& entry,
                     const Box& whole) const;
    void month_drag(WindowId window, Window& entry, const Box& whole, int x,
                    int y);
    void press_month(const Hit& hit, const drawn::DisplayEvent& event);
    void release_month(WindowId window, Window& entry);
    KeyResult month_key(WindowId window, const Window& entry, long code);
    [[nodiscard]] static long moved_date(long date, long code);
    void paint_picker(drawn::Canvas& canvas, const Window& entry,
                      const Hit& hit, bool focused) const;
    void give_moment(WindowId window, const std::string& moment);
    void end_digits(WindowId window, Window& entry);
    void step_field(WindowId window, Window& entry, int step);
    void press_picker(const Hit& hit, const drawn::DisplayEvent& event);
    KeyResult picker_key(WindowId window, Window& entry, long code, long shift,
                         long ascii);
    void open_calendar(Popup& popup);
    void fit_calendar(Popup& popup) const;
    void paint_dropped(drawn::Canvas& canvas, const Popup& popup) const;
    void pick_date(long date);
    void calendar_mouse(const drawn::DisplayEvent& event);
    bool calendar_key(long code);

    // drawn_dialogs.cpp
    [[nodiscard]] WindowId dialog_form(const std::string& title, int width,
                                       int height, WindowId owner);
    [[nodiscard]] WindowId dialog_part(WindowId form, const std::string& kind,
                                       const Box& place,
                                       const std::string& text);
    void draw_icon(WindowId window, int icon, int x, int y);
    using DialogEvent = std::function<bool(const UiEvent&)>;
    // Runs until a button is pressed: that button, or kNoWindow when the
    // dialog was closed. `event` sees each event first; true ends the dialog
    // with the default button.
    [[nodiscard]] WindowId run_dialog(WindowId form, WindowId initial,
                                      WindowId cancel,
                                      const DialogEvent& event = {});

    std::unique_ptr<drawn::Display> display_;
    std::map<WindowId, Window> windows_;
    std::map<WindowId, Timer> timers_;
    std::map<long, Picture> pictures_;
    long next_picture_{1};
    Timer wakes_[2];
    std::deque<UiEvent> queue_;
    std::vector<WindowId> forms_;  // those shown, the active one last
    std::vector<WindowId> modal_;
    // The control of each form that had the focus last.
    std::map<WindowId, WindowId> last_focus_;
    std::vector<Popup> popups_;
    const PopupMenuRequest* popup_request_{nullptr};
    WindowId popup_chosen_{kNoWindow};
    long next_order_{0};
    long last_order_{0};
    WindowId next_id_{1};
    WindowId focus_{kNoWindow};
    WindowId captured_{kNoWindow};  // a button went down on it
    bool pressed_inside_{false};    // and the pointer is still there
    WindowId dragging_{kNoWindow};  // the thumb of a scroll bar
    int drag_from_{0};
    bool drag_flat_{false};  // of a common control: across, and how far
    long drag_most_{0};
    int drag_room_{1};
    long slider_told_{0};
    FrameDrag frame_drag_;
    WindowId frame_clicked_{kNoWindow};
    Clock::time_point frame_clicked_at_;
    long header_{-1};  // the column header pressed
    long drag_value_{0};
    WindowId clicked_{kNoWindow};  // for a double click
    Clock::time_point clicked_at_;
    WindowId drag_source_{kNoWindow};  // DragMode: what is being dragged
    long screen_pointer_{0};
    std::map<drawn::NativeId, long> pointers_;  // the shapes shown
    WindowId hovered_{kNoWindow};
    Clock::time_point tip_due_;
    bool tip_waits_{false};
    drawn::NativeId tip_{0};
    int hover_x_{0};
    int hover_y_{0};
    int clicked_x_{0};
    int clicked_y_{0};
    bool double_click_{false};
    // The character of the last KeyPress given out, and its ANSI code.
    char32_t typed_{0};
    long typed_ansi_{0};
    bool menu_alone_{false};  // Alt is down and nothing else was pressed
};

}  // namespace wfc::ui
