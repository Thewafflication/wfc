// The window-system abstraction behind forms and intrinsic controls
// (ADR-0005). The form model and the interpreter see only this interface;
// the Win32 host and the scripted headless host implement it. Internal to the
// WFC runtime; not part of the public API.

#ifndef WFC_UI_UI_HOST_HPP
#define WFC_UI_UI_HOST_HPP

#include <algorithm>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace wfc::ui {

using WindowId = std::uint32_t;
inline constexpr WindowId kNoWindow = 0;

// Geometry is in twips relative to the parent's client area.
struct Rect {
    double left{};
    double top{};
    double width{};
    double height{};
};

using EventArgument = std::variant<long, double, std::string>;

// One event a host delivers: `name` is the type-library event name ("Click",
// "KeyDown", "Change") and `arguments` follow the event's parameter order.
struct UiEvent {
    WindowId window{kNoWindow};
    std::string name;
    std::vector<EventArgument> arguments;
    // KeyPress: the character the control has not got yet, for `type_char`;
    // 0 for none.
    std::uint64_t held{0};
};

// A font as a form or control describes it.
struct FontSpec {
    std::string name{"MS Sans Serif"};
    double size{8.25};  // points
    bool bold{false};
    bool italic{false};
    bool underline{false};
    bool strikethrough{false};
};

struct TextMetrics {
    double width{0};   // twips
    double height{0};  // twips
};

// One drawing operation on a window surface. Coordinates are twips from the
// surface's top-left corner; colors are 0x00BBGGRR.
struct DrawOp {
    // "cls", "pset", "line", "circle", "text", "shape", "picture" or "edge":
    // the edge of a BorderStyle inside (x1, y1, x2, y2 = left, top, width,
    // height), sunken, or one line when `flat`.
    std::string kind;
    double x1{0};
    double y1{0};
    double x2{0};
    double y2{0};
    double radius{0};
    double start{0};   // circle arc start, radians (0 when absent)
    double end{0};     // circle arc end, radians
    bool arc{false};   // a partial circle (start/end given)
    double aspect{1};  // circle aspect ratio
    long color{0};
    long fill_color{0};
    int fill_style{1};  // 1 = transparent
    int draw_width{1};
    int draw_style{0};
    bool box{false};
    bool filled{false};
    bool flat{false};
    std::string text;
    FontSpec font;
    long back_color{0};
    // "picture": a host picture id (see UiHost::load_picture) drawn into the
    // rectangle (x1, y1, x2, y2 = left, top, width, height); `source` selects
    // a part of the image in twips when `has_source`.
    long picture{0};
    bool has_source{false};
    double source_x{0};
    double source_y{0};
    double source_width{0};
    double source_height{0};
    // Drawn by the program on a surface whose AutoRedraw is False: it shows
    // on the screen at once, not when the window next repaints.
    bool immediate{false};
};

// One element of a common control (tab, panel, button, node, list item,
// combo item or column) as the host needs it to draw the control.
// Requests and results of the Common Dialog control.
struct FileDialogRequest {
    bool save{false};
    std::string title;
    std::string initial_directory;
    std::string file_name;
    std::string filter;  // "Text|*.txt|All|*.*"
    std::string default_extension;
    long filter_index{1};
    long flags{0};
};
struct FileDialogResult {
    std::string file_name;  // the full path
    long filter_index{1};
};
struct FontDialogRequest {
    std::string name{"MS Sans Serif"};
    double size{8.0};
    bool bold{false};
    bool italic{false};
    bool strikethrough{false};
    bool underline{false};
    long color{0};
    long flags{0};
};
// The printer dialog (ShowPrinter, REQ-0321). The flags are the Common
// Dialog's cdlPD values, which are PRINTDLG's.
struct PrinterDialogRequest {
    long flags{0};
    long copies{1};
    long from_page{0};
    long to_page{0};
    long min_page{0};
    long max_page{0};
    long orientation{1};
    std::string device;  // the printer to show selected; empty: the default
};
struct PrinterDialogResult {
    std::string device;
    long flags{0};
    long copies{1};
    long from_page{0};
    long to_page{0};
    long orientation{1};
    std::intptr_t hdc{0};  // with cdlPDReturnDC; the program owns it
};

struct CommonItem {
    std::string text;
    std::string key;
    std::string tip;  // ToolTipText of a button, tab or panel
    bool selected{false};
    bool checked{false};
    bool bold{false};
    bool expanded{false};
    bool visible{true};
    bool enabled{true};
    long image{-1};   // 0-based index in the image list, or -1
    long image2{-1};  // selected / small image
    long style{0};
    long value{0};
    long width{0};
    long alignment{0};
    long indent{0};
    long parent{-1};  // tree: index of the parent in the snapshot
    long index{0};    // the 1-based index the model uses for the item
    std::vector<std::string> cells;  // sub items; drop-down menu texts
};

// The state of an MSComctlLib control (a snapshot of its model).
struct CommonSnapshot {
    std::string kind;  // lower-case class name: "tabstrip", "treeview", ...
    std::vector<CommonItem> items;
    std::vector<CommonItem> columns;
    long selected{-1};
    long min{0};
    long max{100};
    long value{0};
    long view{0};
    long style{0};
    long text_align{0};  // Toolbar: 0 text below the picture, 1 beside it
    bool vertical{false};
    bool smooth{false};
    bool show_tips{true};  // ShowTips: the tips of the items are shown
    bool hide_headers{false};
    bool checkboxes{false};
    bool gridlines{false};
    bool full_row{false};
    bool hover_selection{false};  // ListView: the pointer selects by waiting
    bool hot_tracking{false};
    bool column_reorder{false};
    bool flat_bars{false};
    bool sunken{false};  // MonthView: Appearance 1
    bool border{false};  // MonthView: BorderStyle 1
    long large_change{5};
    long small_change{1};
    long tick_frequency{1};
    long tick_style{0};
    long sel_start{0};
    long sel_length{0};
    bool select_range{false};
    bool locked{false};
    bool wrap{false};
    // A calendar (MonthView): date serials, and how it is shown.
    double date_value{0};
    double date_start{0};
    double date_end{0};
    double date_min{0};
    double date_max{0};
    double date_first{0};  // the 1st of the first month shown
    double date_shown{0};  // the first day shown, and how many there are
    long days_shown{0};
    long months{1};
    long scroll_rate{0};  // months a title button scrolls, 0 for all shown
    bool show_today{true};
    bool week_numbers{false};
    bool multi_select{false};
    // A calendar's colours: (MCSC_* index, OLE colour) of those set.
    std::vector<std::pair<int, long>> calendar_colors;
    std::vector<double> bold_days;  // MonthView: whole date serials in bold
    bool center{false};             // Animation: the clip is centred
    bool transparent{false};        // Animation: the background shows through
    long first_day{1};              // 1 is Sunday
    long max_select{7};
    std::string text;
    std::string simple_text;
    // Host picture ids of the images of the control's ImageList (and of the
    // small-icon list of a ListView), and their size in pixels.
    std::vector<long> images;
    std::vector<long> small_images;
    long image_width{16};
    long image_height{16};
    long small_width{16};
    long small_height{16};
};

// The frame of a form as its design-time properties ask (REQ-0110):
// BorderStyle 0 none, 1 fixed single, 2 sizable, 3 fixed dialog, 4 fixed
// tool window, 5 sizable tool window.
struct FormFrame {
    int border_style{2};
    bool control_box{true};
    bool min_button{true};
    bool max_button{true};
    bool moveable{true};
    bool show_in_taskbar{true};
    bool caption{true};  // false: no ControlBox and no Caption, no title bar
    bool menu{false};    // the form has a menu bar
};

// Where a form's window is, in twips: its rectangle (in its MDI form for a
// child), the size of the client area inside, what the frame with its caption
// and menu bar adds to a client area, and the state (0 normal, 1 minimized,
// 2 maximized).
struct FormPlace {
    Rect window;
    double client_width{0.0};
    double client_height{0.0};
    double frame_width{0.0};
    double frame_height{0.0};
    int state{0};
};

// What a TextBox's properties ask of its edit window (REQ-0118): the
// PasswordChar (empty for none), MaxLength (0 for no limit), Locked and
// HideSelection.
struct EditOptions {
    std::string password_char;
    long max_length{0};
    bool locked{false};
    bool hide_selection{true};
};

// One format of the data of an OLE drag (REQ-0114). Text is ANSI; 15
// (vbCFFiles) holds file names, each ended by a zero, in UTF-8; 2 and 8
// (vbCFBitmap, vbCFDIB) hold the bytes of an image file.
struct OleItem {
    long format{0};
    std::string data;
    bool text{false};  // a string: ended by a zero outside the program
    bool late{false};  // no data yet: OleDragSite::late_data gives it
};
using OleData = std::vector<OleItem>;

// Reads the data dragged over a window of the program.
class OleReader {
public:
    OleReader() = default;
    OleReader(const OleReader&) = delete;
    OleReader& operator=(const OleReader&) = delete;
    virtual ~OleReader() = default;
    [[nodiscard]] virtual bool has(long format) = 0;
    [[nodiscard]] virtual std::optional<std::string> get(long format) = 0;
};

// What the program does in an OLE drag; the host calls it while the drag
// runs. Effects: 1 copy, 2 move, 4 link.
class OleDragSite {
public:
    OleDragSite() = default;
    OleDragSite(const OleDragSite&) = delete;
    OleDragSite& operator=(const OleDragSite&) = delete;
    virtual ~OleDragSite() = default;
    // The pointer is over `window` at (x, y) twips. `state` is 0 when it
    // enters, 1 when it leaves, else 2. The result is the effect of a drop.
    [[nodiscard]] virtual long drag_over(WindowId window, OleReader& data,
                                         long allowed, long button, long shift,
                                         double x, double y, int state) = 0;
    [[nodiscard]] virtual long drag_drop(WindowId window, OleReader& data,
                                         long allowed, long button, long shift,
                                         double x, double y) = 0;
    // The data of a late format of the program's own drag.
    [[nodiscard]] virtual std::string late_data(long format) = 0;
    // The effect changed or the pointer moved; false when the program shows
    // a pointer of its own.
    [[nodiscard]] virtual bool give_feedback(long effect) = 0;
    // A handler failed: the drag ends.
    [[nodiscard]] virtual bool failed() const = 0;
};

// A menu's Shortcut as VB6 writes it at the right of the item: Ctrl+O,
// Shift+Ctrl+F8, Ctrl+Ins, Del, Alt+Bksp. Empty for no shortcut.
[[nodiscard]] inline std::string menu_shortcut_text(const long code,
                                                    const long shift) {
    std::string key;
    if (code >= 112 && code <= 135) {
        key = "F" + std::to_string(code - 111);
    } else if (code == 45) {
        key = "Ins";
    } else if (code == 46) {
        key = "Del";
    } else if (code == 8) {
        key = "Bksp";
    } else if (code > 32 && code < 127) {
        key = static_cast<char>(code);
    } else {
        return {};
    }
    return std::string((shift & 1) != 0 ? "Shift+" : "") +
           ((shift & 2) != 0 ? "Ctrl+" : "") +
           ((shift & 4) != 0 ? "Alt+" : "") + key;
}

// PopupMenu: the items of `menu` open at a point of the window `owner`
// (twips; the pointer's place for a coordinate not given). `flags` has the
// bits of TrackPopupMenu, as VB's do; `default_item` is shown in bold.
struct PopupMenuRequest {
    WindowId owner{kNoWindow};
    WindowId menu{kNoWindow};
    WindowId default_item{kNoWindow};
    long flags{0};
    std::optional<double> x;
    std::optional<double> y;
};

// Runs an event while a menu is open, as VB6 does: the Click of a menu before
// its items show (the handler may change them), and what else happens
// meanwhile (timers). "WfcWake" lets the program do its own waiting work.
// False: a handler failed, and the menu closes.
using MenuEvents = std::function<bool(const UiEvent&)>;

// What a host tells a program whose windows are guests of another one.
struct GuestCalls final {
    // Events wait to be taken with `queued_event` (or something else may have
    // to be done: a repaint). Called from the message loop.
    std::function<void()> wait;
    // The focus came into the form, to `window`, or left it from there.
    std::function<void(WindowId form, WindowId window, bool inside)> focus;
};

// The edge of a control: none (BorderStyle 0), sunken, or one line (flat,
// Appearance 0).
enum class Edge { none, sunken, line };

// The end of the kind of a text box made without an edge, or with one line:
// Windows keeps the place of the text from the creation on.
inline constexpr std::string_view kPlainEdge = "/plain";
inline constexpr std::string_view kLineEdge = "/line";

// `kind` without that end.
[[nodiscard]] inline std::string without_edge(const std::string& kind) {
    for (const auto end : {kPlainEdge, kLineEdge}) {
        if (kind.ends_with(end)) {
            return kind.substr(0, kind.size() - end.size());
        }
    }
    return kind;
}

class UiHost {
public:
    UiHost() = default;
    UiHost(const UiHost&) = delete;
    UiHost& operator=(const UiHost&) = delete;
    virtual ~UiHost() = default;

    // `kind` is the control class name ("Form", "CommandButton", ...). That of
    // a text box may end in kPlainEdge or kLineEdge.
    [[nodiscard]] virtual WindowId create_window(const std::string& kind,
                                                 WindowId parent) = 0;
    virtual void destroy_window(WindowId window) = 0;
    // Moves a control into another container; the caller sets its bounds.
    virtual void set_parent(WindowId window, WindowId parent) = 0;

    virtual void set_bounds(WindowId window, const Rect& bounds) = 0;
    [[nodiscard]] virtual Rect bounds(WindowId window) const = 0;
    virtual void set_visible(WindowId window, bool visible) = 0;
    [[nodiscard]] virtual bool visible(WindowId window) const = 0;
    virtual void set_enabled(WindowId window, bool enabled) = 0;
    // Colors of a Label (-1: the default) and whether it is transparent.
    // The font a control with a window of its own draws its text in.
    // The screen as the program sees it in full-screen mode: `index` 0 and 1
    // the width and height in pixels, 2 and 3 the pixels per inch the
    // program is scaled to. False when the host does not scale the program.
    [[nodiscard]] virtual bool screen_metric(long index, long& value) const {
        static_cast<void>(index);
        static_cast<void>(value);
        return false;
    }
    // A Label's text alignment: 0 left, 1 right, 2 centered (VB's values).
    virtual void set_alignment(WindowId window, int alignment) {
        static_cast<void>(window);
        static_cast<void>(alignment);
    }
    virtual void set_font(WindowId window, const FontSpec& font) {
        static_cast<void>(window);
        static_cast<void>(font);
    }
    virtual void set_label_style(WindowId window, long fore, long back,
                                 bool transparent) {
        static_cast<void>(window);
        static_cast<void>(fore);
        static_cast<void>(back);
        static_cast<void>(transparent);
    }
    // A form's BorderStyle (0 none, 1 fixed single, 2 sizable, 3 fixed
    // dialog); applied before its size is set.
    virtual void set_form_style(WindowId window, int border_style) {
        static_cast<void>(window);
        static_cast<void>(border_style);
    }
    // The whole frame of a form (BorderStyle and the design-time ControlBox,
    // MinButton, MaxButton, Moveable and ShowInTaskbar).
    virtual void set_form_frame(WindowId window, const FormFrame& frame) {
        set_form_style(window, frame.border_style);
    }
    // WindowState: 0 normal, 1 minimized, 2 maximized; a hidden form takes
    // it when it is shown.
    virtual void set_window_state(WindowId window, int state) {
        static_cast<void>(window);
        static_cast<void>(state);
    }
    // Nothing when the host has no window for the form or places it itself.
    [[nodiscard]] virtual std::optional<FormPlace> form_place(
        WindowId window) const {
        static_cast<void>(window);
        return std::nullopt;
    }
    // The part of an MDI form's client area its children have (twips).
    virtual void set_mdi_client(WindowId window, const Rect& area) {
        static_cast<void>(window);
        static_cast<void>(area);
    }
    // StartUpPosition 1 (center owner) or 2 (center screen) at the first
    // Show: the form's new position in twips, or nothing when the host does
    // not place windows.
    [[nodiscard]] virtual std::optional<std::pair<double, double>> center_form(
        WindowId window, int position) {
        static_cast<void>(window);
        static_cast<void>(position);
        return std::nullopt;
    }
    // The drawing surface of a form or picture box as the bytes of a .bmp
    // file (the `Image` property); empty when the host has none.
    [[nodiscard]] virtual std::string surface_image(WindowId window) {
        static_cast<void>(window);
        return {};
    }
    // The edge of a text box, a picture box, a label, a user control or an
    // OLE container (BorderStyle and Appearance). A frame without one shows
    // neither its box nor its caption.
    virtual void set_border(WindowId window, Edge edge) {
        static_cast<void>(window);
        static_cast<void>(edge);
    }
    // A text box's options, and its selection in UTF-16 units: the host's
    // selection is what the user last selected.
    // A ComboBox's Style: 0 drop-down, 1 simple, 2 a list without typing.
    virtual void set_combo_style(WindowId window, int style) {
        static_cast<void>(window);
        static_cast<void>(style);
    }
    virtual void set_edit_options(WindowId window, const EditOptions& options) {
        static_cast<void>(window);
        static_cast<void>(options);
    }
    virtual void set_edit_selection(WindowId window, long start, long length) {
        static_cast<void>(window);
        static_cast<void>(start);
        static_cast<void>(length);
    }
    [[nodiscard]] virtual std::optional<std::pair<long, long>> edit_selection(
        WindowId window) const {
        static_cast<void>(window);
        return std::nullopt;
    }
    // ToolTipText (empty for none), MousePointer (a MousePointerConstants
    // value; 99 shows the picture MouseIcon) and a Label's UseMnemonic
    // (REQ-0112, REQ-0117).
    virtual void set_tooltip(WindowId window, const std::string& text) {
        static_cast<void>(window);
        static_cast<void>(text);
    }
    virtual void set_mouse_pointer(WindowId window, long pointer,
                                   long picture) {
        static_cast<void>(window);
        static_cast<void>(pointer);
        static_cast<void>(picture);
    }
    // The check marks of a ListBox with check boxes (Style = 1), one per
    // item. Its user toggles a check with a "UserCheck" event (the item).
    virtual void set_list_checks(WindowId window,
                                 const std::vector<bool>& checks) {
        static_cast<void>(window);
        static_cast<void>(checks);
    }
    // RightToLeft, as on a bidirectional Windows: right-to-left reading,
    // text aligned the other way, the vertical scroll bar on the left.
    virtual void set_right_to_left(WindowId window, bool right_to_left) {
        static_cast<void>(window);
        static_cast<void>(right_to_left);
    }
    // Screen.MousePointer: while not 0 it is shown over every window.
    virtual void set_screen_pointer(long pointer) {
        static_cast<void>(pointer);
    }
    // A menu's Shortcut as a key code with the Shift/Ctrl/Alt bits (0 for
    // none): the host keeps that key from the focused control, as VB's
    // accelerator table does, so that Ctrl+V on a text box does not paste
    // there before Edit > Paste runs. The menu shows the key beside the item.
    virtual void set_menu_shortcut(WindowId menu, long code, long shift) {
        static_cast<void>(menu);
        static_cast<void>(code);
        static_cast<void>(shift);
    }
    // Opens a menu and waits until it closes; the chosen item, whose Click
    // the caller raises. A host without a user has nobody to choose.
    [[nodiscard]] virtual std::optional<WindowId> popup_menu(
        const PopupMenuRequest& request) {
        static_cast<void>(request);
        return std::nullopt;
    }
    // A form's Icon (a picture id, 0 for none): its title bar shows it.
    virtual void set_form_icon(WindowId form, long picture) {
        static_cast<void>(form);
        static_cast<void>(picture);
    }
    // A menu's WindowList: on an MDI form, the menu lists its children.
    virtual void set_menu_window_list(WindowId menu, bool list) {
        static_cast<void>(menu);
        static_cast<void>(list);
    }
    // ZOrder: brings a window to the front of its siblings, or sends it to
    // the back.
    virtual void set_z_order(WindowId window, bool front) {
        static_cast<void>(window);
        static_cast<void>(front);
    }
    virtual void set_mnemonic(WindowId window, bool mnemonic) {
        static_cast<void>(window);
        static_cast<void>(mnemonic);
    }
    [[nodiscard]] virtual bool enabled(WindowId window) const = 0;
    virtual void set_text(WindowId window, const std::string& text) = 0;
    [[nodiscard]] virtual std::string text(WindowId window) const = 0;

    // List-like windows (ListBox, ComboBox): the items and the selected index
    // (-1 for none).
    virtual void set_items(WindowId window,
                           const std::vector<std::string>& items) = 0;
    virtual void set_selection(WindowId window, long index) = 0;
    [[nodiscard]] virtual long selection(WindowId window) const = 0;
    // The first visible item of a list (TopIndex); nothing when the host does
    // not scroll lists.
    [[nodiscard]] virtual std::optional<long> top_index(WindowId window) const {
        static_cast<void>(window);
        return std::nullopt;
    }
    virtual void set_top_index(WindowId window, long index) {
        static_cast<void>(window);
        static_cast<void>(index);
    }

    // A check box, option button or menu item's state (0 or 1; -1 unused).
    virtual void set_value(WindowId window, long value) {
        static_cast<void>(window);
        static_cast<void>(value);
    }
    // The MonthView: what is at a point in twips (an MCHT_* area mapped to the
    // MonthViewHitTestAreas values) and the date there, and the size in twips
    // of `rows` by `columns` months.
    virtual bool month_hit(WindowId window, double x, double y, long& area,
                           double& date) {
        static_cast<void>(window);
        static_cast<void>(x);
        static_cast<void>(y);
        static_cast<void>(area);
        static_cast<void>(date);
        return false;
    }
    virtual bool month_size(WindowId window, long rows, long columns,
                            double& width, double& height) {
        static_cast<void>(window);
        static_cast<void>(rows);
        static_cast<void>(columns);
        static_cast<void>(width);
        static_cast<void>(height);
        return false;
    }
    // The Animation control: "open" (a file path), "play" (repeat count, first
    // and last frame), "stop" and "close". False when the file did not open.
    virtual bool animate(WindowId window, const std::string& action,
                         const std::string& path, long repeat, long first,
                         long last) {
        static_cast<void>(window);
        static_cast<void>(action);
        static_cast<void>(path);
        static_cast<void>(repeat);
        static_cast<void>(first);
        static_cast<void>(last);
        return true;
    }
    // A scroll bar's range, position and step sizes.
    // How a FlatScrollBar looks: `appearance` 0 in relief, 1 flat, 2 flat
    // and raised under the pointer; `arrows` 0 both, 1 the left or upper one,
    // 2 the right or lower one.
    virtual void set_flat_bar(WindowId window, bool horizontal, long appearance,
                              long arrows) {
        static_cast<void>(window);
        static_cast<void>(horizontal);
        static_cast<void>(appearance);
        static_cast<void>(arrows);
    }
    virtual void set_scroll(WindowId window, long minimum, long maximum,
                            long value, long small_change, long large_change) {
        static_cast<void>(window);
        static_cast<void>(minimum);
        static_cast<void>(maximum);
        static_cast<void>(value);
        static_cast<void>(small_change);
        static_cast<void>(large_change);
    }

    // A message box with VB MsgBox button/icon `style` bits; returns the VB
    // button result, or nullopt when the host shows no dialogs.
    [[nodiscard]] virtual std::optional<long> message_box(
        WindowId owner, const std::string& text, const std::string& title,
        long style) {
        static_cast<void>(owner);
        static_cast<void>(text);
        static_cast<void>(title);
        static_cast<void>(style);
        return std::nullopt;
    }
    // The Common Dialog control. Each returns an empty optional when the user
    // cancels; `supported` is false when the host shows no dialogs.
    [[nodiscard]] virtual std::optional<FileDialogResult> file_dialog(
        WindowId owner, const FileDialogRequest& request, bool& supported) {
        static_cast<void>(owner);
        static_cast<void>(request);
        supported = false;
        return std::nullopt;
    }
    [[nodiscard]] virtual std::optional<long> color_dialog(WindowId owner,
                                                           long initial,
                                                           long flags,
                                                           bool& supported) {
        static_cast<void>(owner);
        static_cast<void>(initial);
        static_cast<void>(flags);
        supported = false;
        return std::nullopt;
    }
    [[nodiscard]] virtual std::optional<FontDialogRequest> font_dialog(
        WindowId owner, const FontDialogRequest& request, bool& supported) {
        static_cast<void>(owner);
        static_cast<void>(request);
        supported = false;
        return std::nullopt;
    }
    [[nodiscard]] virtual std::optional<PrinterDialogResult> printer_dialog(
        WindowId owner, const PrinterDialogRequest& request, bool& supported) {
        static_cast<void>(owner);
        static_cast<void>(request);
        supported = false;
        return std::nullopt;
    }
    // An input box; returns the text, or an empty optional when cancelled.
    // `supported` is false when the host shows no dialogs.
    [[nodiscard]] virtual std::optional<std::string> input_box(
        WindowId owner, const std::string& prompt, const std::string& title,
        const std::string& initial, bool& supported) {
        static_cast<void>(owner);
        static_cast<void>(prompt);
        static_cast<void>(title);
        static_cast<void>(initial);
        supported = false;
        return std::nullopt;
    }
    // Injects one real keystroke into the system input queue (virtual-key
    // `code`, shift mask 1/2/4, `ascii` for a character key). Returns false
    // when the host cannot, and the caller delivers key events itself.
    [[nodiscard]] virtual bool send_key(long code, long shift, long ascii) {
        static_cast<void>(code);
        static_cast<void>(shift);
        static_cast<void>(ascii);
        return false;
    }
    // Arranges the child windows of an MDI form: 0 cascade, 1 tile
    // horizontally, 2 tile vertically, 3 arrange icons.
    virtual void arrange(WindowId mdi_form, long mode) {
        static_cast<void>(mdi_form);
        static_cast<void>(mode);
    }
    // A key a host-drawn control handles itself (the text host, ADR-0012),
    // after the program's KeyDown (`ascii` 0) or KeyPress (`code` 0) has
    // not cancelled it: a text box edits its text at the caret, arrow keys
    // move among option buttons, lists and scroll bars. `ignored`: the key
    // has its usual meaning (Enter presses the Default button); `handled`:
    // the control used it and the form does nothing more with it;
    // `text_changed`: handled, and the model takes the window's new text and
    // raises Change.
    enum class KeyResult { ignored, handled, text_changed };
    [[nodiscard]] virtual KeyResult control_key(WindowId window, long code,
                                                long shift, long ascii) {
        static_cast<void>(window);
        static_cast<void>(code);
        static_cast<void>(shift);
        static_cast<void>(ascii);
        return KeyResult::ignored;
    }
    // A form shown with `Show vbModal` starts (true) or ends (false) its
    // modal loop; while it runs, the host keeps the user on that form.
    virtual void set_modal(WindowId form, bool modal) {
        static_cast<void>(form);
        static_cast<void>(modal);
    }
    // Dispatches queued system messages without delivering events to the
    // caller (they stay queued), so painting is up to date.
    virtual void pump() {}
    // Paints what needs painting and takes no input (ADR-0013): a debugger
    // calls it while the program is stopped, as VB6's break mode leaves the
    // forms drawn but deaf.
    virtual void repaint() {}
    // Saves an image of the window (with its child controls) as a PNG file;
    // false when the host cannot (the headless host has no pixels).
    [[nodiscard]] virtual bool capture(WindowId window,
                                       const std::string& path) {
        static_cast<void>(window);
        static_cast<void>(path);
        return false;
    }
    // The color (0x00BBGGRR) of the surface pixel at (x, y) twips, or nullopt
    // outside the surface or when the host keeps no pixels.
    [[nodiscard]] virtual std::optional<long> pixel(WindowId window, double x,
                                                    double y) const {
        static_cast<void>(window);
        static_cast<void>(x);
        static_cast<void>(y);
        return std::nullopt;
    }
    // Decodes image bytes for drawing; returns a picture id (0 on failure).
    // The same bytes give the same id.
    [[nodiscard]] virtual long load_picture(const std::string& bytes) {
        static_cast<void>(bytes);
        return 0;
    }
    // Gives back an id from load_picture: each load counts once, and the
    // image is freed when the last one is given back.
    virtual void release_picture(long id) { static_cast<void>(id); }
    // The ActiveX control hosted by a window created with the kind
    // "ActiveX:{CLSID}": its IUnknown with one reference added, or nullptr
    // when the control could not be created. The caller releases it.
    [[nodiscard]] virtual void* activex_object(WindowId window) {
        static_cast<void>(window);
        return nullptr;
    }
    // Draws a common control from its model. User input comes back as
    // "ComctlInput" events (an action word and its argument).
    virtual void sync_common(WindowId window, const CommonSnapshot& snapshot) {
        static_cast<void>(window);
        static_cast<void>(snapshot);
    }
    // Whether it wants the snapshot again after such an event: it keeps no
    // state of its own, as the controls of Windows do.
    [[nodiscard]] virtual bool echoes_common() const { return false; }
    // Starts a mouse drag from `window` (DragMode = Automatic or `Drag`): the
    // host captures the mouse and, on release, posts a "DropOn" event to the
    // window under the pointer: arguments (source window, x, y twips).
    virtual void begin_drag(WindowId window) { static_cast<void>(window); }
    // OLE drag and drop. `accept_ole_drops` makes the window a target; every
    // drag over it is reported to the site.
    void set_ole_site(OleDragSite* site) { ole_site_ = site; }
    void set_menu_events(MenuEvents raise) { menu_events_ = std::move(raise); }
    virtual void accept_ole_drops(WindowId window) {
        static_cast<void>(window);
    }
    // A press and a move on the window post an "OleBegin" event
    // (OLEDragMode = Automatic).
    virtual void set_ole_source(WindowId window, bool automatic) {
        static_cast<void>(window);
        static_cast<void>(automatic);
    }
    // Drags `data` until it is dropped; returns the effect, 0 for none.
    [[nodiscard]] virtual long ole_drag(WindowId window, const OleData& data,
                                        long allowed) {
        static_cast<void>(window);
        static_cast<void>(data);
        static_cast<void>(allowed);
        return 0;
    }
    // The character position in a text box at (x, y) twips, -1 past the end.
    [[nodiscard]] virtual long text_position(WindowId window, double x,
                                             double y) const {
        static_cast<void>(window);
        static_cast<void>(x);
        static_cast<void>(y);
        return -1;
    }
    // Shows a picture on a graphical button (Style = 1) instead of its text,
    // and `down` (0 for none) while the left button holds it pressed; with a
    // `mask` color (UseMaskColor, -1 for none) the bitmap pixels of that
    // color show the button's background instead.
    virtual void set_button_image(WindowId window, long picture, long down,
                                  long mask) {
        static_cast<void>(window);
        static_cast<void>(picture);
        static_cast<void>(down);
        static_cast<void>(mask);
    }
    // Draws on the window's persistent surface.
    virtual void draw(WindowId window, const DrawOp& operation) {
        static_cast<void>(window);
        static_cast<void>(operation);
    }
    // The size `text` occupies in `font` on this host. The default is a
    // deterministic estimate (a proportional average-width model) so layouts
    // computed headless do not depend on installed fonts.
    [[nodiscard]] virtual TextMetrics measure_text(WindowId window,
                                                   const std::string& text,
                                                   const FontSpec& font) const {
        static_cast<void>(window);
        const double em = font.size * 20.0;  // twips per point
        std::size_t longest = 0;
        std::size_t current = 0;
        std::size_t lines = 1;
        for (const char c : text) {
            if (c == '\n') {
                longest = std::max(longest, current);
                current = 0;
                ++lines;
            } else if ((static_cast<unsigned char>(c) & 0xC0U) != 0x80U) {
                ++current;
            }
        }
        longest = std::max(longest, current);
        return TextMetrics{static_cast<double>(longest) * em * 0.55,
                           static_cast<double>(lines) * em * 1.18};
    }

    // Keyboard focus.
    virtual void set_focus(WindowId window) = 0;
    [[nodiscard]] virtual WindowId focus() const = 0;

    // Timers deliver a "Timer" event to `window` every `interval_ms`.
    virtual void set_timer(WindowId window, long interval_ms) = 0;
    virtual void kill_timer(WindowId window) = 0;

    // The host window exposed to VB6 code through hWnd, or zero.
    [[nodiscard]] virtual std::intptr_t native_handle(WindowId window) const {
        static_cast<void>(window);
        return 0;
    }
    // The device context of the drawing surface of a form or picture box
    // (0 when the host has none), so GDI calls made through `Declare` draw on
    // it; `refresh_surfaces` then shows what such calls drew.
    [[nodiscard]] virtual std::intptr_t surface_dc(WindowId window) {
        static_cast<void>(window);
        return 0;
    }
    virtual void refresh_surfaces() {}
    // The windows live in a program that has the message loop (an ActiveX
    // control): `calls` says when something waits and where the focus goes.
    virtual void set_guest(GuestCalls calls) { static_cast<void>(calls); }
    // The program has something to do that is no event (a repaint).
    virtual void something_waits() {}
    // The next event that waits, without a look at the messages.
    [[nodiscard]] virtual std::optional<UiEvent> queued_event() {
        return std::nullopt;
    }
    // The Refresh method: `window` is repainted now, before the program
    // returns to the message loop.
    virtual void refresh_window(WindowId window) { static_cast<void>(window); }

    // The Paint event (REQ-0290). With `set_paints` the surface gets "Paint"
    // events when a part of it has to be painted again; what the program
    // draws on it raises none.
    virtual void set_paints(WindowId window, bool paints) {
        static_cast<void>(window);
        static_cast<void>(paints);
    }
    // A part of the surface (twips; all of it without `area`) has to be
    // painted again: when the program next waits, or `at_once` (then
    // `take_paint` has the event).
    virtual void expose(WindowId window, const std::optional<Rect>& area,
                        bool at_once) {
        static_cast<void>(window);
        static_cast<void>(area);
        static_cast<void>(at_once);
    }
    // Takes the "Paint" event that waits for the window (kNoWindow: for any)
    // and returns whose it is; kNoWindow for none.
    [[nodiscard]] virtual WindowId take_paint(WindowId window) {
        static_cast<void>(window);
        return kNoWindow;
    }
    // How many of them came so far: a call outside the program (UpdateWindow)
    // that made this grow wants them raised before it returns.
    [[nodiscard]] virtual std::uint64_t paints_raised() const { return 0; }
    // Starts to paint what has to be (`whole`: all of it): that part gets the
    // background color, and drawing is limited to it until `unlimit_paint`. The
    // bounds of the part in twips; none when there is none.
    [[nodiscard]] virtual std::optional<Rect> begin_paint(WindowId window,
                                                          long background,
                                                          bool whole) {
        static_cast<void>(window);
        static_cast<void>(background);
        static_cast<void>(whole);
        return std::nullopt;
    }
    virtual void unlimit_paint(WindowId window) { static_cast<void>(window); }
    // The painting is done: the screen shows it.
    virtual void end_paint(WindowId window) { static_cast<void>(window); }

    // Gives the control the character it has not got yet (UiEvent::held), as
    // the program's KeyPress left it: `code` is KeyAscii, 0 for no character.
    virtual void type_char(std::uint64_t held, long code) {
        static_cast<void>(held);
        static_cast<void>(code);
    }

    // Has a blocking message loop deliver "WfcWake", so that the program polls
    // its sockets. Called from the message loop.
    virtual void wake() {}

    // A host-wide wake-up timer (not tied to a window) so a blocking message
    // loop can end after a deadline. Slot 0 delivers
    // "WfcWake" every `interval_ms`, slot 1 delivers "WfcExit" once;
    // `interval_ms` 0 stops the timer.
    virtual void wake_timer(int slot, long interval_ms) {
        static_cast<void>(slot);
        static_cast<void>(interval_ms);
    }

    // The next pending event, or nullopt when none is queued. A host that can
    // block (Win32) waits when `wait` is true; the headless host never waits.
    [[nodiscard]] virtual std::optional<UiEvent> next_event(bool wait) = 0;
    // Queues an event as if the user or system had produced it.
    virtual void post_event(UiEvent event) = 0;
    // True when nothing can produce another event (no windows, timers or
    // queued events), so a message loop may end.
    [[nodiscard]] virtual bool exhausted() const = 0;

protected:
    // Whether the program ran the event; without one there is nothing to run.
    [[nodiscard]] bool raise_in_menu(const UiEvent& event) const {
        return !menu_events_ || menu_events_(event);
    }
    OleDragSite* ole_site_{nullptr};
    MenuEvents menu_events_;
};

}  // namespace wfc::ui

#endif
