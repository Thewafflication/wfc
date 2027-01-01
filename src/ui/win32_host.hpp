// The Win32 UiHost (ADR-0005): real windows, standard controls and a message
// loop. Windows only. Internal to the WFC runtime; not part of the public API.

#ifndef WFC_UI_WIN32_HOST_HPP
#define WFC_UI_WIN32_HOST_HPP

#ifdef _WIN32

#include <deque>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "ui_host.hpp"

struct HWND__;
struct HMENU__;
struct HFONT__;
struct HDC__;
struct tagRECT;
struct HBRUSH__;
struct HBITMAP__;

namespace wfc::ui {

// The module with this code goes away (an ActiveX DLL): so do its window
// classes.
void unregister_window_classes();

class Win32Host final : public UiHost {
public:
    Win32Host();
    ~Win32Host() override;

    // False when the process has no usable desktop (a service session).
    [[nodiscard]] bool usable() const noexcept { return usable_; }

    // Full-screen mode: every window is scaled by one factor so that a form
    // of `reference_width` x `reference_height` twips (the largest form of
    // the program) fills the screen, forms have no frame, and the forms that
    // are about that large become screen-sized windows with the form drawn in
    // the middle of its own background. `screen` is "WIDTHxHEIGHT" to use a
    // screen of that size at the top left (for tests), or empty for the
    // primary monitor. Call before any window is created.
    void set_fit(double reference_width, double reference_height,
                 const std::string& screen);

    [[nodiscard]] WindowId create_window(const std::string& kind,
                                         WindowId parent) override;
    void destroy_window(WindowId window) override;
    void set_parent(WindowId window, WindowId parent) override;
    void set_bounds(WindowId window, const Rect& bounds) override;
    [[nodiscard]] Rect bounds(WindowId window) const override;
    void set_visible(WindowId window, bool visible) override;
    [[nodiscard]] bool visible(WindowId window) const override;
    void set_enabled(WindowId window, bool enabled) override;
    void set_border(WindowId window, Edge edge) override;
    [[nodiscard]] std::string surface_image(WindowId window) override;
    void set_form_style(WindowId window, int border_style) override;
    void set_form_frame(WindowId window, const FormFrame& frame) override;
    void set_window_state(WindowId window, int state) override;
    void set_tooltip(WindowId window, const std::string& text) override;
    void set_mouse_pointer(WindowId window, long pointer,
                           long picture) override;
    void set_mnemonic(WindowId window, bool mnemonic) override;
    void set_z_order(WindowId window, bool front) override;
    void set_menu_window_list(WindowId menu, bool list) override;
    void set_menu_shortcut(WindowId menu, long code, long shift) override;
    [[nodiscard]] std::optional<WindowId> popup_menu(
        const PopupMenuRequest& request) override;
    void set_form_icon(WindowId form, long picture) override;
    void set_screen_pointer(long pointer) override;
    void set_right_to_left(WindowId window, bool right_to_left) override;
    void set_list_checks(WindowId window,
                         const std::vector<bool>& checks) override;
    void set_edit_options(WindowId window, const EditOptions& options) override;
    void set_edit_selection(WindowId window, long start, long length) override;
    [[nodiscard]] std::optional<std::pair<long, long>> edit_selection(
        WindowId window) const override;
    [[nodiscard]] std::optional<FormPlace> form_place(
        WindowId window) const override;
    void set_mdi_client(WindowId window, const Rect& area) override;
    [[nodiscard]] std::optional<std::pair<double, double>> center_form(
        WindowId window, int position) override;
    void set_font(WindowId window, const FontSpec& font) override;
    void set_alignment(WindowId window, int alignment) override;
    [[nodiscard]] bool screen_metric(long index, long& value) const override;
    void set_label_style(WindowId window, long fore, long back,
                         bool transparent) override;
    // The brush for a Label drawn by its parent (WM_CTLCOLORSTATIC), or null.
    [[nodiscard]] HBRUSH__* label_brush(HWND__* label, HDC__* dc);
    // Shows the MousePointer of the window under the pointer; false when it
    // has none.
    bool apply_cursor(HWND__* hwnd);
    [[nodiscard]] bool enabled(WindowId window) const override;
    void set_text(WindowId window, const std::string& text) override;
    [[nodiscard]] std::string text(WindowId window) const override;
    void set_items(WindowId window,
                   const std::vector<std::string>& items) override;
    void set_selection(WindowId window, long index) override;
    [[nodiscard]] long selection(WindowId window) const override;
    [[nodiscard]] std::optional<long> top_index(WindowId window) const override;
    void set_top_index(WindowId window, long index) override;
    void set_value(WindowId window, long value) override;
    void set_flat_bar(WindowId window, bool horizontal, long appearance,
                      long arrows) override;
    void set_scroll(WindowId window, long minimum, long maximum, long value,
                    long small_change, long large_change) override;
    [[nodiscard]] std::optional<long> message_box(WindowId owner,
                                                  const std::string& text,
                                                  const std::string& title,
                                                  long style) override;
    [[nodiscard]] std::optional<FileDialogResult> file_dialog(
        WindowId owner, const FileDialogRequest& request,
        bool& supported) override;
    [[nodiscard]] std::optional<long> color_dialog(WindowId owner, long initial,
                                                   long flags,
                                                   bool& supported) override;
    [[nodiscard]] std::optional<PrinterDialogResult> printer_dialog(
        WindowId owner, const PrinterDialogRequest& request,
        bool& supported) override;
    [[nodiscard]] std::optional<FontDialogRequest> font_dialog(
        WindowId owner, const FontDialogRequest& request,
        bool& supported) override;
    void wake() override;
    void wake_timer(int slot, long interval_ms) override;
    [[nodiscard]] std::intptr_t native_handle(WindowId window) const override;
    [[nodiscard]] std::intptr_t surface_dc(WindowId window) override;
    void refresh_surfaces() override;
    void refresh_window(WindowId window) override;
    void set_paints(WindowId window, bool paints) override;
    void expose(WindowId window, const std::optional<Rect>& area,
                bool at_once) override;
    [[nodiscard]] WindowId take_paint(WindowId window) override;
    [[nodiscard]] std::uint64_t paints_raised() const override {
        return paints_raised_;
    }
    [[nodiscard]] std::optional<Rect> begin_paint(WindowId window,
                                                  long background,
                                                  bool whole) override;
    void unlimit_paint(WindowId window) override;
    void end_paint(WindowId window) override;
    void type_char(std::uint64_t held, long code) override;
    [[nodiscard]] std::optional<std::string> input_box(
        WindowId owner, const std::string& prompt, const std::string& title,
        const std::string& initial, bool& supported) override;
    [[nodiscard]] bool send_key(long code, long shift, long ascii) override;
    void pump() override;
    void repaint() override;
    void arrange(WindowId mdi_form, long mode) override;
    void set_button_image(WindowId window, long picture, long down,
                          long mask) override;
    void begin_drag(WindowId window) override;
    void accept_ole_drops(WindowId window) override;
    void set_ole_source(WindowId window, bool automatic) override;
    [[nodiscard]] long ole_drag(WindowId window, const OleData& data,
                                long allowed) override;
    [[nodiscard]] long text_position(WindowId window, double x,
                                     double y) const override;
    void sync_common(WindowId window, const CommonSnapshot& snapshot) override;
    bool month_hit(WindowId window, double x, double y, long& area,
                   double& date) override;
    bool month_size(WindowId window, long rows, long columns, double& width,
                    double& height) override;
    bool animate(WindowId window, const std::string& action,
                 const std::string& path, long repeat, long first,
                 long last) override;
    // A WM_NOTIFY of a common control (true when it was handled).
    bool common_notify(const void* header, std::intptr_t lparam);
    void ask_callbacks(WindowId window, const std::string& format,
                       const std::string& when);
    // An image list (HIMAGELIST) of the pictures `ids`, each scaled to the
    // size in pixels; nullptr when there are none.
    [[nodiscard]] void* build_image_list(const std::vector<long>& ids,
                                         long width, long height);
    [[nodiscard]] void* activex_object(WindowId window) override;
    [[nodiscard]] bool capture(WindowId window,
                               const std::string& path) override;
    [[nodiscard]] long load_picture(const std::string& bytes) override;
    void release_picture(long id) override;
    void draw(WindowId window, const DrawOp& operation) override;
    [[nodiscard]] std::optional<long> pixel(WindowId window, double x,
                                            double y) const override;
    [[nodiscard]] TextMetrics measure_text(WindowId window,
                                           const std::string& text,
                                           const FontSpec& font) const override;
    void set_focus(WindowId window) override;
    [[nodiscard]] WindowId focus() const override;
    void set_timer(WindowId window, long interval_ms) override;
    void kill_timer(WindowId window) override;
    [[nodiscard]] std::optional<UiEvent> next_event(bool wait) override;
    void post_event(UiEvent event) override;
    void set_guest(GuestCalls calls) override;
    void something_waits() override { tell_guest(); }
    [[nodiscard]] std::optional<UiEvent> queued_event() override;
    [[nodiscard]] bool exhausted() const override;

    // The native window handle of a host window (tests).
    [[nodiscard]] HWND__* handle_of(WindowId window) const;

private:
    struct Entry;
    // The ToolTipText of a Toolbar button or a tab, asked by the tip window
    // of the control; and the tips of the panels of a StatusBar.
    bool item_tip(const void* header, std::intptr_t lparam);
    void panel_tips(Entry& entry, std::size_t panels);
    bool make_tooltip();
    std::wstring item_tip_text_;
    WindowId drag_source_{kNoWindow};
    friend struct Win32Support;
    friend class Win32DropTarget;
    friend struct FitSupport;
    friend class WindowAccess;

    [[nodiscard]] Entry* find(WindowId window);
    [[nodiscard]] const Entry* find(WindowId window) const;
    void queue(UiEvent event);
    // OLE drag and drop (win32_ole.inc).
    void ole_happened();
    void refuse_ole_drops(HWND__* top);
    // A calendar: the left button goes down at a pixel and up again, and
    // another window when MultiSelect changes.
    void month_pressed(Entry& entry, int x, int y, bool again);
    void month_released(Entry& entry);
    void month_broken_off(Entry& entry);
    HWND__* replace_calendar(Entry& entry, bool multi_select);
    std::map<HWND__*, class Win32DropTarget*> drop_targets_;
    bool ole_ready_{false};
    // How many calls wait for input: only then may a drop run handlers.
    int accepting_{0};
    void refresh_menu_bar(WindowId form);
    // Makes `menu` show the items of the menu (or form) `owner`, in creation
    // order. Only what differs is changed, so the menu may be open; what
    // Windows added to it stays. `window_list` gets the first WindowList
    // menu. Whether an item of `menu` itself changed.
    bool fill_menu(HMENU__* menu, WindowId owner, HMENU__** window_list);
    // A menu of the bar or of PopupMenu is about to open; it is idle.
    void menu_opening(HMENU__* menu);
    void menu_idle();
    // Runs what is queued while a menu is open. False: a handler failed.
    bool run_in_menu();
    void menu_failed();
    void menu_loop(WindowId window, bool begins);
    const PopupMenuRequest* popup_{nullptr};
    HMENU__* popup_shown_{nullptr};  // the menu it opened
    WindowId bar_open_{kNoWindow};   // whose menu bar is in use
    WindowId bar_stale_{kNoWindow};  // whose bar waits for that to end
    WindowId opening_{kNoWindow};    // the menu about to open
    bool menu_failed_{false};        // a handler that ran meanwhile failed
    bool menu_busy_{false};          // such a handler runs
    // Whether `code` with the modifiers `shift`, pressed in `target`, is the
    // Shortcut of an enabled, shown menu item of the form holding it.
    [[nodiscard]] bool is_menu_shortcut(HWND__* target, long code,
                                        long shift) const;
    std::map<long, HBRUSH__*> label_brushes_;
    // Paints the persistent surface of the window `hwnd` onto `target`;
    // or its background where it has none; false for a form never drawn on.
    bool paint_surface(HWND__* hwnd, HDC__* target,
                       const tagRECT* area = nullptr);
    // The window's drawing surface, sized to its client area.
    Entry* ensure_surface(WindowId window);
    // Paints a Frame's BackColor, and over it what its surface holds for the
    // Shapes, Lines and Images inside the frame.
    void paint_frame(const Entry& frame, HDC__* target);
    // Repaints the frames of a surface that show a part of it.
    void invalidate_frames(const Entry& surface, const tagRECT& area);
    // The nearest form or picture box around a control, which the windowless
    // controls inside it are drawn on.
    [[nodiscard]] const Entry* surface_around(const Entry& control) const;

    std::map<WindowId, std::unique_ptr<Entry>> windows_;
    // How many destroy_window calls are running (a form destroys its children
    // through the same call).
    int teardown_{0};
    std::deque<UiEvent> queue_;
    // As a guest (set_guest): who is told, the window that gets the message
    // about waiting events and the timers, and whether one is on its way.
    GuestCalls guest_;
    HWND__* guest_window_{nullptr};
    bool guest_told_{false};
    void tell_guest();
    [[nodiscard]] WindowId own_id(HWND__* window) const;
    [[nodiscard]] WindowId key_target(HWND__* window) const;
    long queue_key(HWND__* window, unsigned int message, std::uintptr_t key,
                   std::intptr_t details);
    void queue_paint(WindowId window);
    std::uint64_t paints_raised_{0};
    void show_clear_labels(const Entry& entry, const tagRECT& part);
    // Shows a part of the surface on the screen (all of it without `area`).
    void show_surface(const Entry& entry, const tagRECT* area = nullptr);
    // The characters that wait for the program's KeyPress (type_char).
    struct HeldChar {
        std::uint64_t id;
        HWND__* window;
        std::uintptr_t key;
        std::intptr_t details;
    };
    std::deque<HeldChar> held_chars_;
    std::uint64_t last_held_{0};
    bool typing_{false};     // type_char gives a control its character
    bool capturing_{false};  // painting for a picture of the window
    WindowId next_id_{1};
    int next_command_{1000};
    long screen_pointer_{0};  // Screen.MousePointer
    std::uintptr_t wake_timers_[2]{0, 0};
    bool usable_{false};
    long dpi_x_{96};
    long dpi_y_{96};
    // Full-screen mode (set_fit).
    bool fit_{false};
    long base_dpi_x_{96};
    long base_dpi_y_{96};
    double fit_width_{0.0};  // the reference form, in twips
    double fit_height_{0.0};
    int screen_x_{0};
    int screen_y_{0};
    int screen_width_{0};
    int screen_height_{0};
    HWND__* close_button_{nullptr};
    // The hidden owner of the forms with ShowInTaskbar = False.
    HWND__* taskbar_owner_{nullptr};
    HWND__* tooltip_{nullptr};  // shows every ToolTipText
    // Screen readers (win32_access.inc): the answer to WM_GETOBJECT, 0 for
    // the system's own; the name of a control without a caption; and this
    // host, as the objects given out know it (null once it is gone).
    [[nodiscard]] std::intptr_t answer_accessibility(HWND__* hwnd,
                                                     std::uintptr_t wparam,
                                                     std::intptr_t lparam);
    static void name_by_tip(Entry& entry);
    std::shared_ptr<Win32Host*> access_host_;
    // Sizes and places a form (and the controls placed inside it) in full-
    // screen mode.
    void place_fit_form(Entry& form);
    void integral_height(Entry& entry) const;
    // The topmost visible Image (a lightweight control with no window of its
    // own) under a point of the surface `owner`, with the point's offset from
    // the Image's corner in `origin_x` and `origin_y`; kNoWindow if none.
    [[nodiscard]] WindowId lightweight_at(WindowId owner, double x, double y,
                                          double& origin_x,
                                          double& origin_y) const;
    // Draws a colored push button (WM_DRAWITEM); false for any other.
    bool draw_button(const void* draw_item_struct);
    // Owner-drawn items: graphical buttons and check-box list items.
    bool draw_item(const void* draw_item_struct);
    // Whether a click on the control raises Click (buttons raise their own).
    [[nodiscard]] bool takes_click(WindowId window) const;
    // Mouse state for Click and DblClick of controls that have no click of
    // their own.
    WindowId press_target_{kNoWindow};
    double press_origin_x_{0.0};
    double press_origin_y_{0.0};
    WindowId last_click_target_{kNoWindow};
    unsigned long last_click_time_{0};
    int last_click_x_{0};
    int last_click_y_{0};
    bool swallow_click_{false};
    // A test script holds a mouse button down.
    bool script_holds_{false};
    void close_all_forms();
    HFONT__* font_{nullptr};
    // Decoded pictures (IPicture*) by id; the id of each small image by its
    // bytes (a large one is decoded for each load); and of each id the bytes
    // it is known by and how many loads use it.
    std::map<long, void*> pictures_;
    std::map<std::string, long> picture_ids_;
    struct PictureUse {
        std::string key;
        bool cached{false};
        long loads{0};
    };
    std::map<long, PictureUse> picture_uses_;
    long next_picture_id_{1};
};

}  // namespace wfc::ui

#endif

#endif
