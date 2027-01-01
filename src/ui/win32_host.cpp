// The Win32 UiHost: real windows, standard controls, menus and a message loop.
// Internal to the WFC runtime; not part of the public API.

#ifdef _WIN32

#include "win32_host.hpp"

#include "../old_windows.hpp"
#include "gdi_draw.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <commctrl.h>
#include <commdlg.h>
#include <objbase.h>
#include <ocidl.h>
#include <oleacc.h>
#include <olectl.h>
#include <shellapi.h>
#include <shlobj.h>
// The headers above stay before initguid.h: libuuid has their GUIDs.
#ifdef __WINE__
// Wine's headers give SetWindowTheme C++ linkage and leave the WIC class id
// undefined in the import libraries.
extern "C" {
#include <uxtheme.h>
}
#include <initguid.h>
#include <wincodec.h>
#else
#include <uxtheme.h>
#include <wincodec.h>
#endif

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <set>
#include <string_view>
#include <utility>

namespace wfc::ui {
namespace {

// True under Wine, which exports `wine_get_version` from ntdll.
bool running_under_wine() {
    static const bool wine = [] {
        const HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
        return ntdll != nullptr &&
               GetProcAddress(ntdll, "wine_get_version") != nullptr;
    }();
    return wine;
}

// The program or DLL this code is in: an ActiveX DLL and the program that uses
// it may both carry WFC's runtime, each with window classes of its own.
HINSTANCE own_module() {
    static const HINSTANCE module = [] {
        HMODULE found = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                               GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&running_under_wine),
                           &found);
        return found;
    }();
    return module;
}

constexpr wchar_t kInputClass[] = L"WfcInputBox";
constexpr wchar_t kFormClass[] = L"WfcForm";
constexpr wchar_t kPictureClass[] = L"WfcPicture";
constexpr wchar_t kIdProperty[] = L"WfcId";
constexpr wchar_t kRoleGiven[] = L"WfcRole";
constexpr wchar_t kCloseClass[] = L"WfcClose";
constexpr wchar_t kGuestClass[] = L"WfcGuest";

[[nodiscard]] std::wstring widen(const std::string& text) {
    if (text.empty()) {
        return {};
    }
    const int length = MultiByteToWideChar(
        CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring wide(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                        wide.data(), length);
    return wide;
}

[[nodiscard]] std::string narrow(const std::wstring& text) {
    if (text.empty()) {
        return {};
    }
    const int length = WideCharToMultiByte(CP_UTF8, 0, text.data(),
                                           static_cast<int>(text.size()),
                                           nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<std::size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                        result.data(), length, nullptr, nullptr);
    return result;
}

}  // namespace

#include "win32_flat_bar.inc"

// Kinds that are LISTBOX windows (the others with items are COMBOBOXes).
// A ListBox kind may carry flags fixed at creation: "ListBox:" then 'c'
// (Style = 1, check boxes) and 'n' (IntegralHeight = False).
[[nodiscard]] static bool list_box_kind(const std::string& kind) {
    return kind == "ListBox" || kind.rfind("ListBox:", 0) == 0 ||
           kind == "FileListBox" || kind == "DirListBox";
}

struct Win32Host::Entry {
    std::string kind;
    WindowId id{kNoWindow};
    WindowId parent{kNoWindow};
    HWND hwnd{nullptr};
    int command{0};  // menu command id
    bool is_form{false};
    bool mdi_child{false};
    HWND client{nullptr};  // MDICLIENT of an MDI form
    // What the form's aligned controls take from each side of it (pixels).
    RECT client_edges{0, 0, 0, 0};
    bool is_menu{false};
    bool lightweight{false};
    Rect bounds;
    // The window rectangle last handed to SetWindowPos (pixels), so that an
    // unchanged placement costs nothing.
    int placed[4]{0, 0, 0, 0};
    bool is_placed{false};
    bool visible{false};
    bool enabled{true};
    bool checked{false};
    bool window_list{false};  // a menu's WindowList
    long shortcut_code{0};    // a menu's Shortcut key, 0 for none
    long shortcut_shift{0};   // and its Shift/Ctrl/Alt bits
    HICON icon{nullptr};      // a form's Icon, owned
    // The extended list-view style the properties last asked for, so that
    // bits the program set through the window stay (VB6 keeps them).
    unsigned long list_extended{0};
    bool list_styled{false};
    // What a list view in the report view shows, so that a change of one row
    // does not make every row again; none after the user checked one.
    std::optional<CommonSnapshot> list_shown;
    std::string caption;
    std::string tip;           // ToolTipText
    bool asked{false};         // a screen reader asked for the window
    bool named_by_tip{false};  // and knows it by the ToolTipText
    long timer_interval{0};
    // The persistent drawing surface of a form or picture box.
    HDC surface_dc{nullptr};
    HBITMAP surface_bitmap{nullptr};
    int surface_width{0};
    int surface_height{0};
    long surface_background{0xF0F0F0};
    // The program has a Paint event for the surface (set_paints): the part
    // that waits for it, and whether it runs now.
    bool paints{false};
    HRGN exposed{nullptr};
    int painting{0};
    long label_fore{-1};
    long label_back{-1};
    bool label_transparent{false};
    bool plain_frame{false};  // BorderStyle 0
    bool applying{false};     // a snapshot is being applied to a common control
    // Full-screen mode: where the form's own area starts inside its window.
    int off_x{0};
    int off_y{0};
    bool screen_form{false};
    HFONT font{nullptr};            // set by set_font, owned by the entry
    FontSpec font_spec;             // what `font` was made from
    double font_dpi{0.0};           // and at which resolution
    void* images{nullptr};          // HIMAGELIST handed to the control
    std::vector<double> bold_days;  // MonthView days drawn in bold
    // ToolTipText of the buttons, tabs or panels, "" for none.
    std::vector<std::string> item_tips;
    std::size_t panel_tools{0};  // tools of a StatusBar in the tip window
    std::vector<CommonItem> callbacks;  // DTPicker: callback fields
    std::string callback_format;  // DTPicker: whose fields were asked a size
    std::string callback_asked;   // DTPicker: the date the fields show
    int arrow{0};                 // UpDown: 1 up or 2 down is held, 3 let go
    bool arrow_told{false};       // UpDown: the step of the press is told
    std::string bold_asked;    // MonthView range GetDayBold was last asked for
    int month_press{0};        // MonthView: 1 a day, 2 a title button is held
    bool month_again{false};   // the press was the second of a double click
    bool month_day{false};     // the press was on a day
    long month_buttons{0};     // MonthView: the mouse buttons held on it
    std::string month_scroll;  // the month the user scrolled to, not yet told
    std::string month_start;   // the date selected when a button went down
    void* small_images{nullptr};
    bool moveable{true};      // a form's Moveable
    int window_state{0};      // a form's WindowState (0, 1 minimized, 2 max)
    long mouse_pointer{0};    // MousePointer; 99 shows mouse_icon
    long mouse_icon{0};       // a picture id
    bool ole_source{false};   // OLEDragMode = Automatic
    bool ole_pressed{false};  // the button went down on it
    bool ole_held{false};     // ... on a text box's selection
    int ole_press_x{0};       // where, in pixels
    int ole_press_y{0};
    bool check_list{false};    // a ListBox with check boxes (Style = 1)
    std::vector<bool> checks;  // and its items' check marks
    // A graphical button's pictures, normal and pressed: the handle shown,
    // whether it is an icon, and the masked copy the entry owns.
    struct ButtonImage {
        HANDLE shown{nullptr};
        bool icon{false};
        HBITMAP owned{nullptr};
    };
    ButtonImage button_image;
    ButtonImage button_down;
};

// Window procedure and helpers that need the host's internals.
struct Win32Support {
    // A check-box list's items are as tall as a line of its font.
    static void fit_check_items(Win32Host::Entry& entry, HFONT font) {
        HDC dc = GetDC(entry.hwnd);
        const HGDIOBJ old = font != nullptr ? SelectObject(dc, font) : nullptr;
        TEXTMETRICW metrics{};
        GetTextMetricsW(dc, &metrics);
        if (old != nullptr) {
            SelectObject(dc, old);
        }
        ReleaseDC(entry.hwnd, dc);
        SendMessageW(
            entry.hwnd, LB_SETITEMHEIGHT, 0,
            MAKELPARAM(std::max(1, static_cast<int>(metrics.tmHeight)), 0));
    }

    // Draws one item of a check-box list: the box, then the text.
    static bool draw_check_item(const Win32Host::Entry& entry,
                                const DRAWITEMSTRUCT& item) {
        if (item.itemID == static_cast<UINT>(-1)) {
            return true;
        }
        const bool selected = (item.itemState & ODS_SELECTED) != 0;
        const bool focused = (item.itemState & ODS_FOCUS) != 0;
        RECT area = item.rcItem;
        FillRect(item.hDC, &area,
                 GetSysColorBrush(selected ? COLOR_HIGHLIGHT : COLOR_WINDOW));
        const int size =
            std::max(6, static_cast<int>(area.bottom - area.top) - 2);
        RECT box{area.left + 2, area.top + 1, area.left + 2 + size,
                 area.top + 1 + size};
        const bool checked =
            item.itemID < entry.checks.size() && entry.checks[item.itemID];
        DrawFrameControl(
            item.hDC, &box, DFC_BUTTON,
            DFCS_BUTTONCHECK | DFCS_FLAT | (checked ? DFCS_CHECKED : 0U));
        const auto length =
            SendMessageW(item.hwndItem, LB_GETTEXTLEN, item.itemID, 0);
        std::wstring text(
            static_cast<std::size_t>(std::max<LRESULT>(0, length)), L'\0');
        if (length > 0) {
            SendMessageW(item.hwndItem, LB_GETTEXT, item.itemID,
                         reinterpret_cast<LPARAM>(text.data()));
        }
        RECT text_area = area;
        text_area.left = box.right + 4;
        SetBkMode(item.hDC, TRANSPARENT);
        SetTextColor(item.hDC, GetSysColor(selected ? COLOR_HIGHLIGHTTEXT
                                                    : COLOR_WINDOWTEXT));
        DrawTextW(item.hDC, text.c_str(), -1, &text_area,
                  DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        if (focused) {
            DrawFocusRect(item.hDC, &area);
        }
        return true;
    }

    // A press on a check-box list: on the box, or on the item that is
    // already current, it toggles the check ("UserCheck", ItemCheck), and
    // the item becomes current ("UserSelect", Click), in VB6's order.
    static void press_check_list(Win32Host& host, Win32Host::Entry& entry,
                                 const LPARAM point) {
        const LRESULT hit =
            SendMessageW(entry.hwnd, LB_ITEMFROMPOINT, 0, point);
        if (HIWORD(hit) != 0) {
            return;  // below the last item
        }
        const long index = LOWORD(hit);
        const long current =
            static_cast<long>(SendMessageW(entry.hwnd, LB_GETCURSEL, 0, 0));
        const auto height =
            static_cast<int>(SendMessageW(entry.hwnd, LB_GETITEMHEIGHT, 0, 0));
        const int x = static_cast<short>(LOWORD(point));
        if (x < height + 2 || index == current) {
            host.queue(UiEvent{entry.id, "UserCheck", {index}});
        }
        if (index == current) {
            // The list sends no LBN_SELCHANGE for the current item.
            host.queue(UiEvent{entry.id, "UserSelect", {index}});
        }
    }

    // Shows a graphical button's normal or pressed picture.
    static void show_button_image(Win32Host::Entry& entry, const bool pressed) {
        const Win32Host::Entry::ButtonImage& image =
            pressed && entry.button_down.shown != nullptr ? entry.button_down
                                                          : entry.button_image;
        if (image.shown == nullptr || entry.hwnd == nullptr) {
            return;
        }
        LONG_PTR style = GetWindowLongPtrW(entry.hwnd, GWL_STYLE);
        style &= ~static_cast<LONG_PTR>(BS_BITMAP | BS_ICON);
        style |= image.icon ? BS_ICON : BS_BITMAP;
        SetWindowLongPtrW(entry.hwnd, GWL_STYLE, style);
        SendMessageW(entry.hwnd, BM_SETIMAGE,
                     image.icon ? IMAGE_ICON : IMAGE_BITMAP,
                     reinterpret_cast<LPARAM>(image.shown));
    }

    // A 32-bit copy of `source` whose pixels of the `mask` color are `back`
    // (a graphical button's MaskColor); null when it cannot be made.
    static HBITMAP masked_copy(HBITMAP source, const COLORREF mask,
                               const COLORREF back) {
        BITMAP info{};
        if (source == nullptr || GetObjectW(source, sizeof(info), &info) == 0 ||
            info.bmWidth <= 0 || info.bmHeight == 0) {
            return nullptr;
        }
        const int width = info.bmWidth;
        const int height = std::abs(info.bmHeight);
        BITMAPINFO header{};
        header.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        header.bmiHeader.biWidth = width;
        header.bmiHeader.biHeight = -height;
        header.bmiHeader.biPlanes = 1;
        header.bmiHeader.biBitCount = 32;
        header.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        HDC screen = GetDC(nullptr);
        HBITMAP copy = CreateDIBSection(screen, &header, DIB_RGB_COLORS, &bits,
                                        nullptr, 0);
        HDC from = CreateCompatibleDC(screen);
        HDC to = CreateCompatibleDC(screen);
        ReleaseDC(nullptr, screen);
        if (copy == nullptr || from == nullptr || to == nullptr) {
            if (copy != nullptr) {
                DeleteObject(copy);
            }
            DeleteDC(from);
            DeleteDC(to);
            return nullptr;
        }
        const HGDIOBJ old_from = SelectObject(from, source);
        const HGDIOBJ old_to = SelectObject(to, copy);
        BitBlt(to, 0, 0, width, height, from, 0, 0, SRCCOPY);
        GdiFlush();
        SelectObject(from, old_from);
        SelectObject(to, old_to);
        DeleteDC(from);
        DeleteDC(to);
        // DIB pixels are 0x00RRGGBB; a COLORREF is 0x00BBGGRR.
        const auto dib = [](const COLORREF color) {
            return static_cast<std::uint32_t>((GetRValue(color) << 16U) |
                                              (GetGValue(color) << 8U) |
                                              GetBValue(color));
        };
        const std::uint32_t wanted = dib(mask);
        const std::uint32_t replacement = dib(back);
        auto* const pixel = static_cast<std::uint32_t*>(bits);
        const auto count =
            static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
        for (std::size_t i = 0; i < count; ++i) {
            if ((pixel[i] & 0x00FFFFFFU) == wanted) {
                pixel[i] = replacement;
            }
        }
        return copy;
    }

    using AtlAxWinInitFunction = BOOL(WINAPI*)();
    using AtlAxGetControlFunction = HRESULT(WINAPI*)(HWND, IUnknown**);
    static inline AtlAxGetControlFunction atl_get_control{nullptr};

    // Loads the system ATL library, whose "AtlAxWin" window class is a full
    // ActiveX control container.
    static bool load_atl() {
        static const bool loaded = [] {
            const HMODULE module = LoadLibraryW(L"atl.dll");
            if (module == nullptr) {
                return false;
            }
            const auto init = reinterpret_cast<AtlAxWinInitFunction>(
                reinterpret_cast<void (*)()>(
                    GetProcAddress(module, "AtlAxWinInit")));
            atl_get_control = reinterpret_cast<AtlAxGetControlFunction>(
                reinterpret_cast<void (*)()>(
                    GetProcAddress(module, "AtlAxGetControl")));
            return init != nullptr && atl_get_control != nullptr &&
                   init() != FALSE;
        }();
        return loaded;
    }

    // A key for a window of a guest; true when the control must not have it
    // yet: it gets a character after the KeyPress (type_char).
    static bool guest_key(Win32Host& host, HWND hwnd, const UINT message,
                          const WPARAM wparam, const LPARAM lparam) {
        if (host.guest_window_ == nullptr || host.typing_ ||
            (message != WM_KEYDOWN && message != WM_KEYUP &&
             message != WM_CHAR)) {
            return false;
        }
        host.queue_key(hwnd, message, static_cast<std::uintptr_t>(wparam),
                       static_cast<std::intptr_t>(lparam));
        return message == WM_CHAR;
    }

    // The field inside a combo box, for its keys in a guest.
    static LRESULT CALLBACK field_proc(HWND hwnd, UINT message, WPARAM wparam,
                                       LPARAM lparam, UINT_PTR,
                                       DWORD_PTR data) {
        auto* const host = reinterpret_cast<Win32Host*>(data);
        return host != nullptr &&
                       guest_key(*host, hwnd, message, wparam, lparam)
                   ? 0
                   : DefSubclassProc(hwnd, message, wparam, lparam);
    }

    // Mouse input of every hosted window (subclassed): MouseDown / MouseUp /
    // MouseMove events in twips, and the drop that ends a drag.
    // The pixels a label's edge takes on each side. VB6 measures the mouse
    // from the corner of the label, outside of the edge.
    static int label_edge(const Win32Host::Entry* const entry) {
        if (entry == nullptr || entry->kind != "Label") {
            return 0;
        }
        RECT outer{};
        RECT inner{};
        GetWindowRect(entry->hwnd, &outer);
        GetClientRect(entry->hwnd, &inner);
        return static_cast<int>(outer.right - outer.left - inner.right) / 2;
    }

    static LRESULT CALLBACK mouse_proc(HWND hwnd, UINT message, WPARAM wparam,
                                       LPARAM lparam, UINT_PTR,
                                       DWORD_PTR data) {
        auto* const host = reinterpret_cast<Win32Host*>(data);
        if (host != nullptr &&
            (message == WM_COMMAND || message == WM_NOTIFY ||
             message == WM_HSCROLL || message == WM_VSCROLL)) {
            const auto* entry = host->find(id_of(hwnd));
            if (entry != nullptr && entry->kind == "Frame" &&
                control_message(*host, message, wparam, lparam)) {
                return 0;
            }
        }
        if (host != nullptr &&
            (message == WM_SETFOCUS || message == WM_KILLFOCUS) &&
            host->guest_window_ != nullptr) {
            guest_message(*host, hwnd, message, wparam);
        }
        if (host != nullptr &&
            guest_key(*host, hwnd, message, wparam, lparam)) {
            return 0;
        }
        if (const auto* entry =
                host != nullptr ? host->find(id_of(hwnd)) : nullptr;
            entry != nullptr && entry->plain_frame) {
            // Only its background shows: no box and no caption.
            if (message == WM_PAINT && wparam == 0) {
                PAINTSTRUCT paint;
                BeginPaint(hwnd, &paint);  // erases
                EndPaint(hwnd, &paint);
                return 0;
            }
            if (message == WM_PAINT || message == WM_PRINTCLIENT) {
                return 0;
            }
            if (message == WM_SETTEXT || message == WM_ENABLE) {
                // The group box paints these at once.
                const LRESULT result =
                    DefSubclassProc(hwnd, message, wparam, lparam);
                InvalidateRect(hwnd, nullptr, TRUE);
                return result;
            }
        }
        long button = 0;
        bool down = false;
        bool up = false;
        switch (message) {
            case WM_ERASEBKGND:
                if (const auto* entry =
                        host != nullptr ? host->find(id_of(hwnd)) : nullptr;
                    entry != nullptr && entry->kind == "Frame") {
                    host->paint_frame(*entry, reinterpret_cast<HDC>(wparam));
                    return 1;
                }
                return DefSubclassProc(hwnd, message, wparam, lparam);
            case WM_PAINT: {
                const LRESULT result =
                    DefSubclassProc(hwnd, message, wparam, lparam);
                if (const auto* entry =
                        host != nullptr ? host->find(id_of(hwnd)) : nullptr;
                    entry != nullptr && entry->label_transparent &&
                    label_edge(entry) != 0) {
                    // What is under a transparent label was painted over its
                    // edge too.
                    DefSubclassProc(hwnd, WM_NCPAINT, 1, 0);
                }
                return result;
            }
            case WM_CTLCOLORSTATIC:
            case WM_CTLCOLOREDIT:
            case WM_CTLCOLORLISTBOX:
            case WM_CTLCOLORBTN:
                // Controls inside a frame report to the frame's window.
                if (host != nullptr) {
                    if (HBRUSH brush =
                            host->label_brush(reinterpret_cast<HWND>(lparam),
                                              reinterpret_cast<HDC>(wparam))) {
                        return reinterpret_cast<LRESULT>(brush);
                    }
                }
                return DefSubclassProc(hwnd, message, wparam, lparam);
            case WM_CONTEXTMENU:
                if (const auto* own =
                        host != nullptr ? host->find(id_of(hwnd)) : nullptr;
                    own != nullptr && own->kind == "MonthView") {
                    return 0;  // the original has no "Go to today" menu
                }
                return DefSubclassProc(hwnd, message, wparam, lparam);
            case WM_DRAWITEM:
                if (host != nullptr &&
                    host->draw_item(reinterpret_cast<const void*>(lparam))) {
                    return TRUE;
                }
                return DefSubclassProc(hwnd, message, wparam, lparam);
            case WM_SETCURSOR:
                // The window under the pointer shows its own MousePointer;
                // its parent (asked first by DefWindowProc) does not.
                if (host != nullptr && reinterpret_cast<HWND>(wparam) == hwnd &&
                    LOWORD(lparam) == HTCLIENT && host->apply_cursor(hwnd)) {
                    return TRUE;
                }
                return DefSubclassProc(hwnd, message, wparam, lparam);
            case WM_GETOBJECT:
                if (host != nullptr) {
                    if (const LRESULT answer =
                            host->answer_accessibility(hwnd, wparam, lparam)) {
                        return answer;
                    }
                }
                return DefSubclassProc(hwnd, message, wparam, lparam);
            case WM_NCHITTEST: {
                wchar_t class_name[16]{};
                GetClassNameW(hwnd, class_name, 16);
                // (The animation window also lets the mouse through.)
                if (std::wstring_view(class_name) == L"Static" ||
                    std::wstring_view(class_name) == L"SysAnimate32") {
                    return HTCLIENT;
                }
                return DefSubclassProc(hwnd, message, wparam, lparam);
            }
            case WM_CANCELMODE:
                if (auto* own =
                        host != nullptr ? host->find(id_of(hwnd)) : nullptr;
                    own != nullptr && own->kind == "MonthView") {
                    host->month_broken_off(*own);
                }
                return DefSubclassProc(hwnd, message, wparam, lparam);
            case WM_LBUTTONDBLCLK: {
                const auto* own =
                    host != nullptr ? host->find(id_of(hwnd)) : nullptr;
                if (own == nullptr ||
                    (own->kind != "MonthView" && own->kind != "Animation")) {
                    return DefSubclassProc(hwnd, message, wparam, lparam);
                }
                button = 1;
                down = true;
                break;
            }
            case WM_LBUTTONDOWN:
                button = 1;
                down = true;
                break;
            case WM_RBUTTONDOWN:
                button = 2;
                down = true;
                break;
            case WM_MBUTTONDOWN:
                button = 4;
                down = true;
                break;
            case WM_LBUTTONUP:
                button = 1;
                up = true;
                break;
            case WM_RBUTTONUP:
                button = 2;
                up = true;
                break;
            case WM_MBUTTONUP:
                button = 4;
                up = true;
                break;
            case WM_MOUSEMOVE:
                break;
            default:
                return DefSubclassProc(hwnd, message, wparam, lparam);
        }
        const WindowId window = id_of(hwnd);
        if (host == nullptr || window == kNoWindow) {
            return DefSubclassProc(hwnd, message, wparam, lparam);
        }
        if (button == 1 && down) {
            if (auto* own = host->find(window);
                own != nullptr && own->check_list) {
                press_check_list(*host, *own, lparam);
            }
        }
        if (button == 1 && (down || up)) {
            if (auto* own = host->find(window);
                own != nullptr && own->kind == "UpDown") {
                press_arrow(*host, *own, down, lparam);
            }
        }
        if (button == 1 && (down || up)) {
            // A CommandButton's DownPicture while it is held.
            if (auto* own = host->find(window);
                own != nullptr && own->button_down.shown != nullptr) {
                show_button_image(*own, down);
            }
        }
        if (down || up) {
            if (auto* own = host->find(window);
                own != nullptr && own->kind == "MonthView") {
                if (up && (own->month_buttons & button) == 0 &&
                    host->drag_source_ == kNoWindow) {
                    // Not pressed here, or the press was broken off.
                    const bool last = own->month_buttons == 0;
                    const LRESULT result =
                        DefSubclassProc(hwnd, message, wparam, lparam);
                    if (last) {
                        hold_mouse(hwnd, false);
                    }
                    return result;
                }
                own->month_buttons = down ? own->month_buttons | button
                                          : own->month_buttons & ~button;
                if (button == 2 || message == WM_LBUTTONDBLCLK) {
                    // The original holds the mouse here too; the system
                    // calendar only does for the first press.
                    hold_mouse(hwnd, down || own->month_buttons != 0);
                }
            }
        }
        const auto to_twips = [&](const int pixels, const int dpi) {
            return static_cast<double>(pixels) * 1440.0 /
                   static_cast<double>(dpi);
        };
        // A full-screen form's own area starts at an offset in its window.
        int pointer_off_x = 0;
        int pointer_off_y = 0;
        if (const auto* own = host->find(window);
            own != nullptr && own->is_form) {
            pointer_off_x = own->off_x;
            pointer_off_y = own->off_y;
        } else if (const int edge = label_edge(own); edge != 0) {
            pointer_off_x = -edge;
            pointer_off_y = -edge;
        }
        if (up && host->drag_source_ != kNoWindow) {
            // The drag ends over whichever hosted window is under the pointer.
            const WindowId source = host->drag_source_;
            host->drag_source_ = kNoWindow;
            ReleaseCapture();
            POINT screen{static_cast<LONG>(static_cast<short>(LOWORD(lparam))),
                         static_cast<LONG>(static_cast<short>(HIWORD(lparam)))};
            ClientToScreen(hwnd, &screen);
            HWND target = WindowFromPoint(screen);
            while (target != nullptr && id_of(target) == kNoWindow) {
                target = GetParent(target);
            }
            if (target == nullptr) {
                target = hwnd;  // nothing of ours is there: the source itself
            }
            if (target != nullptr) {
                POINT inside = screen;
                ScreenToClient(target, &inside);
                if (const auto* over = host->find(id_of(target));
                    over != nullptr && over->is_form) {
                    inside.x -= over->off_x;
                    inside.y -= over->off_y;
                } else if (const int edge = label_edge(over); edge != 0) {
                    inside.x += edge;
                    inside.y += edge;
                }
                WindowId drop_window = id_of(target);
                double drop_x = to_twips(inside.x, host->dpi_x_);
                double drop_y = to_twips(inside.y, host->dpi_y_);
                double origin_x = 0.0;
                double origin_y = 0.0;
                if (const WindowId light = host->lightweight_at(
                        drop_window, drop_x, drop_y, origin_x, origin_y);
                    light != kNoWindow) {
                    drop_window = light;
                    drop_x -= origin_x;
                    drop_y -= origin_y;
                }
                host->queue(
                    UiEvent{drop_window,
                            "DropOn",
                            {static_cast<long>(source), drop_x, drop_y}});
            }
            return 0;
        }
        long shift = 0;
        shift |= (GetKeyState(VK_SHIFT) & 0x8000) != 0 ? 1 : 0;
        shift |= (GetKeyState(VK_CONTROL) & 0x8000) != 0 ? 2 : 0;
        shift |= (GetKeyState(VK_MENU) & 0x8000) != 0 ? 4 : 0;
        if (message == WM_MOUSEMOVE) {
            button = ((wparam & MK_LBUTTON) != 0 ? 1 : 0) |
                     ((wparam & MK_RBUTTON) != 0 ? 2 : 0) |
                     ((wparam & MK_MBUTTON) != 0 ? 4 : 0);
            if (button == 0 && host->script_holds_) {
                // The real pointer, which lies somewhere on the window, would
                // tell the program that the button of the script is up.
                return DefSubclassProc(hwnd, message, wparam, lparam);
            }
        }
        const int x_pixels = static_cast<short>(LOWORD(lparam)) - pointer_off_x;
        const int y_pixels = static_cast<short>(HIWORD(lparam)) - pointer_off_y;
        const double x_twips = to_twips(x_pixels, host->dpi_x_);
        const double y_twips = to_twips(y_pixels, host->dpi_y_);
        // The event goes to the Image under the pointer if there is one, else
        // to the window itself.
        double origin_x = 0.0;
        double origin_y = 0.0;
        const WindowId light =
            host->lightweight_at(window, x_twips, y_twips, origin_x, origin_y);
        const WindowId target = light != kNoWindow ? light : window;
        if (automatic_drag(*host, hwnd, target, message, wparam, lparam)) {
            return 0;
        }
        const unsigned long now = GetTickCount();
        const auto report = [&](const WindowId to, const char* name,
                                const double ox, const double oy) {
            host->queue(
                UiEvent{to, name, {button, shift, x_twips - ox, y_twips - oy}});
        };
        if (down) {
            const auto* own = host->find(target);
            // These two take the double click Windows found.
            const bool told = own != nullptr && (own->kind == "MonthView" ||
                                                 own->kind == "Animation");
            const bool double_click =
                told ? message == WM_LBUTTONDBLCLK
                     : button == 1 && host->last_click_target_ == target &&
                           now - host->last_click_time_ <=
                               GetDoubleClickTime() &&
                           std::abs(x_pixels - host->last_click_x_) <=
                               GetSystemMetrics(SM_CXDOUBLECLK) / 2 &&
                           std::abs(y_pixels - host->last_click_y_) <=
                               GetSystemMetrics(SM_CYDOUBLECLK) / 2;
            host->press_target_ = target;
            host->press_origin_x_ = origin_x;
            host->press_origin_y_ = origin_y;
            if (double_click && host->takes_click(target)) {
                // Click, DblClick, then the second release.
                host->queue(UiEvent{target, "DblClick", {}});
                host->swallow_click_ = true;
                host->last_click_target_ = kNoWindow;
            } else {
                report(target, "MouseDown", origin_x, origin_y);
            }
        } else if (up) {
            const WindowId pressed =
                host->press_target_ != kNoWindow ? host->press_target_ : target;
            const auto* own = host->find(pressed);
            const bool animation = own != nullptr && own->kind == "Animation";
            // (An Animation does not tell the release after a double click.)
            if (!animation || !host->swallow_click_) {
                report(pressed, "MouseUp",
                       pressed == host->press_target_ ? host->press_origin_x_
                                                      : origin_x,
                       pressed == host->press_target_ ? host->press_origin_y_
                                                      : origin_y);
            }
            if (button == 1 || animation ||
                (button == 2 && own != nullptr && own->kind == "MonthView")) {
                // (The right button clicks a calendar too, and every button
                // an Animation.)
                if (host->swallow_click_) {
                    host->swallow_click_ = false;
                } else if (pressed == target && host->takes_click(target)) {
                    host->queue(UiEvent{target, "Click", {}});
                    host->last_click_target_ = target;
                    host->last_click_time_ = now;
                    host->last_click_x_ = x_pixels;
                    host->last_click_y_ = y_pixels;
                } else {
                    host->last_click_target_ = kNoWindow;
                }
            }
            host->press_target_ = kNoWindow;
        } else {
            report(target, "MouseMove", origin_x, origin_y);
        }
        if (const auto* own = host->find(target);
            down && own != nullptr && own->ole_held) {
            return 0;  // the selection stays while it may be dragged
        }
        if (auto* own = host->find(window);
            button == 1 && down && own != nullptr && own->kind == "MonthView") {
            host->month_pressed(*own, x_pixels, y_pixels,
                                message == WM_LBUTTONDBLCLK);
        }
        const LRESULT result = DefSubclassProc(hwnd, message, wparam, lparam);
        if (button == 1 && up) {
            if (auto* own = host->find(window); own != nullptr) {
                own->arrow = 0;
                host->month_released(*own);
                if (own->kind == "MonthView" && own->month_buttons == 0) {
                    hold_mouse(hwnd, false);
                }
            }
        }
        return result;
    }

    static void hold_mouse(HWND hwnd, const bool hold) {
        if (hold == (GetCapture() == hwnd)) {
            return;
        }
        if (hold) {
            SetCapture(hwnd);
        } else {
            ReleaseCapture();
        }
    }

    // OLEDragMode = Automatic: a press and a move start a drag. On a text box
    // the press must be on the selection. True: the move started one.
    static bool automatic_drag(Win32Host& host, HWND hwnd,
                               const WindowId target, const UINT message,
                               const WPARAM wparam, const LPARAM lparam) {
        auto* own = host.find(target);
        if (own == nullptr || !own->ole_source) {
            return false;
        }
        const int x = static_cast<short>(LOWORD(lparam));
        const int y = static_cast<short>(HIWORD(lparam));
        const bool text = own->kind.rfind("TextBox", 0) == 0;
        if (message == WM_LBUTTONDOWN) {
            own->ole_pressed = true;
            own->ole_press_x = x;
            own->ole_press_y = y;
            if (text) {
                DWORD from = 0;
                DWORD to = 0;
                SendMessageW(hwnd, EM_GETSEL, reinterpret_cast<WPARAM>(&from),
                             reinterpret_cast<LPARAM>(&to));
                const DWORD at = LOWORD(
                    SendMessageW(hwnd, EM_CHARFROMPOS, 0, MAKELPARAM(x, y)));
                // Without the focus the press only gives it, as in VB6.
                own->ole_held =
                    GetFocus() == hwnd && from < to && at >= from && at < to;
                own->ole_pressed = own->ole_held;
            }
        } else if (message == WM_MOUSEMOVE && own->ole_pressed &&
                   (wparam & MK_LBUTTON) != 0) {
            if (std::abs(x - own->ole_press_x) >= GetSystemMetrics(SM_CXDRAG) ||
                std::abs(y - own->ole_press_y) >= GetSystemMetrics(SM_CYDRAG)) {
                own->ole_pressed = false;
                own->ole_held = false;
                host.press_target_ = kNoWindow;
                host.queue(UiEvent{target, "OleBegin", {}});
                return true;
            }
        } else if (message == WM_LBUTTONUP) {
            own->ole_pressed = false;
            if (std::exchange(own->ole_held, false)) {
                // It was a click after all.
                DefSubclassProc(hwnd, WM_LBUTTONDOWN, MK_LBUTTON, lparam);
            }
        }
        return false;
    }

    static Win32Host* host_of(HWND hwnd) {
        return reinterpret_cast<Win32Host*>(
            GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    static WindowId id_of(HWND hwnd) {
        return static_cast<WindowId>(
            reinterpret_cast<std::uintptr_t>(GetPropW(hwnd, kIdProperty)));
    }

    static bool toolbar_command(Win32Host& host, WPARAM wparam, LPARAM lparam) {
        const WindowId control = id_of(reinterpret_cast<HWND>(lparam));
        const auto* entry = host.find(control);
        if (entry == nullptr || entry->kind != "Toolbar") {
            return false;
        }
        host.queue(
            UiEvent{control,
                    "ComctlInput",
                    {std::string{"button"}, std::to_string(LOWORD(wparam))}});
        return true;
    }

    static bool control_command(Win32Host& host, WPARAM wparam, LPARAM lparam) {
        const int code = HIWORD(wparam);
        const WindowId control = id_of(reinterpret_cast<HWND>(lparam));
        if (control == kNoWindow) {
            return false;
        }
        const auto* entry = host.find(control);
        if (entry == nullptr) {
            return false;
        }
        if (toolbar_command(host, wparam, lparam)) {
            return true;
        }
        if (entry->kind == "Animation") {
            return true;  // it started (1) or stopped (2), which is no event
        }
        if (entry->kind == "ImageCombo") {
            if (entry->applying) {
                return true;
            }
            if (code == CBN_SELCHANGE) {
                host.queue(UiEvent{
                    control,
                    "ComctlInput",
                    {std::string{"select"},
                     std::to_string(SendMessageW(reinterpret_cast<HWND>(lparam),
                                                 CB_GETCURSEL, 0, 0) +
                                    1)}});
            } else if (code == CBN_DROPDOWN) {
                host.queue(UiEvent{control,
                                   "ComctlInput",
                                   {std::string{"dropdown"}, std::string{}}});
            } else if (code == CBN_EDITCHANGE) {
                host.queue(UiEvent{control,
                                   "ComctlInput",
                                   {std::string{"type"}, host.text(control)}});
            }
            return true;
        }
        if (code == BN_CLICKED && !list_box_kind(entry->kind) &&
            entry->kind != "ComboBox" && entry->kind != "DriveListBox") {
            host.queue(UiEvent{control, "Click", {}});
        } else if (code == BN_DBLCLK && !list_box_kind(entry->kind) &&
                   entry->kind != "ComboBox" && entry->kind != "DriveListBox") {
            // (The number is CBN_EDITCHANGE and LBN_KILLFOCUS too.)
            host.queue(UiEvent{control, "DblClick", {}});
        } else if (code == EN_CHANGE ||
                   (code == CBN_EDITCHANGE && !list_box_kind(entry->kind))) {
            host.queue(UiEvent{control, "Change", {}});
        } else if (code == LBN_SELCHANGE || code == CBN_SELCHANGE) {
            const LRESULT chosen = SendMessageW(
                reinterpret_cast<HWND>(lparam),
                list_box_kind(entry->kind) ? LB_GETCURSEL : CB_GETCURSEL, 0, 0);
            host.queue(
                UiEvent{control, "UserSelect", {static_cast<long>(chosen)}});
        } else if (code == LBN_DBLCLK) {
            host.queue(UiEvent{control, "DblClick", {}});
        }
        return true;
    }

    static void tell_arrow(Win32Host& host, const WindowId spin,
                           const char* action, const bool up) {
        host.queue(
            UiEvent{spin,
                    "ComctlInput",
                    {std::string{action}, std::string{up ? "up" : "down"}}});
    }

    // An arrow of an UpDown steps when it is pressed (the Windows control
    // waits for its timer or for the release) and counts as clicked when the
    // button goes up.
    static void press_arrow(Win32Host& host, Win32Host::Entry& spin,
                            const bool down, const LPARAM lparam) {
        if (down) {
            RECT area{};
            GetClientRect(spin.hwnd, &area);
            const bool flat =
                (GetWindowLongPtrW(spin.hwnd, GWL_STYLE) & UDS_HORZ) != 0;
            const bool up =
                flat ? static_cast<short>(LOWORD(lparam)) >= area.right / 2
                     : static_cast<short>(HIWORD(lparam)) < area.bottom / 2;
            spin.arrow = up ? 1 : 2;
            spin.arrow_told = true;
            if (IsWindowEnabled(spin.hwnd) != FALSE) {
                tell_arrow(host, spin.id, "step", up);
            }
        } else if (spin.arrow == 1 || spin.arrow == 2) {
            tell_arrow(host, spin.id, "release", spin.arrow == 1);
            spin.arrow = 3;
        }
    }

    static bool control_scroll(Win32Host& host, WPARAM wparam, LPARAM lparam) {
        const HWND bar = reinterpret_cast<HWND>(lparam);
        const WindowId control = bar != nullptr ? id_of(bar) : kNoWindow;
        if (control == kNoWindow) {
            return false;
        }
        if (const auto* spin = host.find(control);
            spin != nullptr && spin->kind == "UpDown") {
            return true;  // UDN_DELTAPOS told the arrow
        }
        if (const auto* slider = host.find(control);
            slider != nullptr && slider->kind == "Slider") {
            host.queue(
                UiEvent{control,
                        "ComctlInput",
                        {std::string{"value"},
                         std::to_string(SendMessageW(bar, TBM_GETPOS, 0, 0))}});
            return true;
        }
        SCROLLINFO info{};
        info.cbSize = sizeof(info);
        info.fMask = SIF_ALL;
        GetScrollInfo(bar, SB_CTL, &info);
        const int request = LOWORD(wparam);
        if (request == SB_THUMBTRACK || request == SB_THUMBPOSITION) {
            host.queue(UiEvent{
                control, "UserScroll", {static_cast<double>(info.nTrackPos)}});
        } else if (request != SB_ENDSCROLL) {
            const int delta =
                request == SB_LINEUP || request == SB_LINELEFT      ? -1
                : request == SB_LINEDOWN || request == SB_LINERIGHT ? 1
                : request == SB_PAGEUP || request == SB_PAGELEFT
                    ? -static_cast<int>(info.nPage)
                    : static_cast<int>(info.nPage);
            host.queue(
                UiEvent{control, "UserScrollBy", {static_cast<double>(delta)}});
        }
        return true;
    }

    static bool control_message(Win32Host& host, const UINT message,
                                const WPARAM wparam, const LPARAM lparam) {
        switch (message) {
            case WM_COMMAND:
                return lparam != 0 && control_command(host, wparam, lparam);
            case WM_NOTIFY: {
                const auto* header = reinterpret_cast<const NMHDR*>(lparam);
                return header != nullptr &&
                       host.common_notify(header,
                                          static_cast<std::intptr_t>(lparam));
            }
            case WM_HSCROLL:
            case WM_VSCROLL:
                return control_scroll(host, wparam, lparam);
            default:
                return false;
        }
    }

    // Adds to what waits for the Paint event of a surface.
    static void expose_part(Win32Host::Entry& entry, const HRGN part) {
        if (entry.exposed == nullptr) {
            entry.exposed = CreateRectRgn(0, 0, 0, 0);
        }
        CombineRgn(entry.exposed, entry.exposed, part, RGN_OR);
    }

    // A surface with another size is painted again. One with a Paint event is
    // not: VB6 raises it only for the part that is new.
    static void repaint_sized(Win32Host& host, HWND hwnd) {
        const auto* entry = host.find(id_of(hwnd));
        if (entry == nullptr || !entry->paints) {
            InvalidateRect(hwnd, nullptr, TRUE);
        }
    }

    // WM_PAINT of a form or picture box: the persistent surface is copied
    // to the screen. Drawing invalidates the window without erasing it, so
    // the background message alone would leave the new drawing unshown
    // until something else repainted the window.
    static void paint(Win32Host* host, HWND hwnd, WPARAM wparam) {
        if (wparam != 0) {
            host->paint_surface(hwnd, reinterpret_cast<HDC>(wparam));
            return;
        }
        if (auto* const entry = host->find(id_of(hwnd));
            entry != nullptr && entry->paints && !host->capturing_) {
            // The program's Paint draws that part, once what came before it
            // (a Resize) was handled.
            const HRGN part = CreateRectRgn(0, 0, 0, 0);
            if (GetUpdateRgn(hwnd, part, FALSE) > NULLREGION) {
                expose_part(*entry, part);
                host->queue_paint(entry->id);
            }
            DeleteObject(part);
        }
        PAINTSTRUCT paint;
        const HDC dc = BeginPaint(hwnd, &paint);
        if (dc != nullptr) {
            host->paint_surface(hwnd, dc, &paint.rcPaint);
        }
        EndPaint(hwnd, &paint);
        if (const auto* entry = host->find(id_of(hwnd))) {
            host->show_clear_labels(*entry, paint.rcPaint);
        }
    }

    static LRESULT CALLBACK form_proc(HWND hwnd, UINT message, WPARAM wparam,
                                      LPARAM lparam) {
        if (message == WM_NCCREATE) {
            const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lparam);
            void* parameter = create->lpCreateParams;
            if ((create->dwExStyle & WS_EX_MDICHILD) != 0) {
                // The system wraps the creation parameter for MDI children.
                parameter = reinterpret_cast<void*>(
                    static_cast<const MDICREATESTRUCTW*>(parameter)->lParam);
            }
            SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                              reinterpret_cast<LONG_PTR>(parameter));
        }
        Win32Host* const host = host_of(hwnd);
        if (host == nullptr) {
            return DefWindowProcW(hwnd, message, wparam, lparam);
        }
        const WindowId form = id_of(hwnd);
        switch (message) {
            case WM_SIZE:
                repaint_sized(*host, hwnd);
                if (const auto* frame = host->find(form);
                    frame != nullptr && frame->client != nullptr) {
                    RECT area;
                    GetClientRect(hwnd, &area);
                    const RECT& edges = frame->client_edges;
                    MoveWindow(frame->client, edges.left, edges.top,
                               std::max<LONG>(
                                   area.right - edges.left - edges.right, 0L),
                               std::max<LONG>(
                                   area.bottom - edges.top - edges.bottom, 0L),
                               TRUE);
                }
                host->queue(UiEvent{form, "Resize", {}});
                break;
            case WM_CLOSE:
                host->queue(UiEvent{form, "Close", {}});
                return 0;
            case WM_SYSCOMMAND:
                // Moveable = False: the window menu's Move does nothing.
                if ((wparam & 0xFFF0U) == SC_MOVE) {
                    if (const auto* entry = host->find(form);
                        entry != nullptr && !entry->moveable) {
                        return 0;
                    }
                }
                break;
            case WM_NCLBUTTONDOWN:
                // Moveable = False: the caption cannot be dragged.
                if (wparam == HTCAPTION) {
                    if (const auto* entry = host->find(form);
                        entry != nullptr && !entry->moveable) {
                        SetForegroundWindow(hwnd);
                        return 0;
                    }
                }
                break;
            case WM_NCRBUTTONUP:
                if (wparam == HTMENU && form != kNoWindow) {
                    POINT point{static_cast<short>(LOWORD(lparam)),
                                static_cast<short>(HIWORD(lparam))};
                    ScreenToClient(hwnd, &point);
                    host->queue(
                        UiEvent{form,
                                "MouseUp",
                                {2L, 0L,
                                 static_cast<double>(point.x) * 1440.0 /
                                     static_cast<double>(host->dpi_x_),
                                 static_cast<double>(point.y) * 1440.0 /
                                     static_cast<double>(host->dpi_y_)}});
                    return 0;
                }
                break;
            case WM_ERASEBKGND:
                if (host->paint_surface(hwnd, reinterpret_cast<HDC>(wparam))) {
                    return 1;
                }
                break;
            case WM_PAINT:
                if (const auto* frame = host->find(form);
                    frame == nullptr || frame->client == nullptr) {
                    paint(host, hwnd, wparam);
                    return 0;
                }
                break;
            case WM_CTLCOLORSTATIC:
            case WM_CTLCOLOREDIT:
            case WM_CTLCOLORLISTBOX:
            case WM_CTLCOLORBTN:
                if (HBRUSH brush =
                        host->label_brush(reinterpret_cast<HWND>(lparam),
                                          reinterpret_cast<HDC>(wparam))) {
                    return reinterpret_cast<LRESULT>(brush);
                }
                break;
            case WM_DRAWITEM:
                if (host->draw_item(reinterpret_cast<const void*>(lparam))) {
                    return TRUE;
                }
                break;
            case WM_TIMER:
                host->queue(
                    UiEvent{static_cast<WindowId>(wparam), "Timer", {}});
                if (host->bar_open_ != kNoWindow || host->popup_ != nullptr) {
                    // Windows says only once that an open menu is idle.
                    host->menu_idle();
                }
                return 0;
            case WM_NOTIFY: {
                if (control_message(*host, message, wparam, lparam)) {
                    return 0;
                }
                break;
            }
            case WM_ENTERMENULOOP:
            case WM_EXITMENULOOP:
                if (wparam == FALSE) {  // not PopupMenu's
                    host->menu_loop(form, message == WM_ENTERMENULOOP);
                }
                break;
            case WM_INITMENUPOPUP:
                if (HIWORD(lparam) == 0) {  // not the window's own menu
                    host->menu_opening(reinterpret_cast<HMENU>(wparam));
                }
                break;
            case WM_ENTERIDLE:
                if (wparam == MSGF_MENU) {
                    host->menu_idle();
                    return 0;
                }
                break;
            case WM_COMMAND: {
                if (lparam == 0) {
                    // A menu command.
                    for (const auto& [id, entry] : host->windows_) {
                        if (entry->is_menu &&
                            entry->command ==
                                static_cast<int>(LOWORD(wparam))) {
                            host->queue(UiEvent{id, "Click", {}});
                            break;
                        }
                    }
                    return 0;
                }
                if (control_message(*host, message, wparam, lparam)) {
                    return 0;
                }
                break;
            }
            case WM_HSCROLL:
            case WM_VSCROLL: {
                if (control_message(*host, message, wparam, lparam)) {
                    return 0;
                }
                break;
            }
            default:
                break;
        }
        if (const auto* entry = host->find(form)) {
            if (entry->client != nullptr) {
                return DefFrameProcW(hwnd, entry->client, message, wparam,
                                     lparam);
            }
        }
        if ((GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_MDICHILD) != 0) {
            // Also during creation, before the host registers the window.
            const LRESULT result =
                DefMDIChildProcW(hwnd, message, wparam, lparam);
            if (message == WM_MDIACTIVATE &&
                reinterpret_cast<HWND>(lparam) == hwnd) {
                // The MDI form shows the menus of its new active child.
                if (const auto* child = host->find(form)) {
                    host->refresh_menu_bar(child->parent);
                }
            }
            return result;
        }
        return DefWindowProcW(hwnd, message, wparam, lparam);
    }

    static LRESULT CALLBACK picture_proc(HWND hwnd, UINT message, WPARAM wparam,
                                         LPARAM lparam) {
        if (message == WM_NCCREATE) {
            const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lparam);
            SetWindowLongPtrW(
                hwnd, GWLP_USERDATA,
                reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        }
        Win32Host* const host = host_of(hwnd);
        if (host != nullptr && message == WM_ERASEBKGND &&
            host->paint_surface(hwnd, reinterpret_cast<HDC>(wparam))) {
            return 1;
        }
        if (host != nullptr && message == WM_PAINT) {
            paint(host, hwnd, wparam);
            return 0;
        }
        if (host != nullptr && message == WM_SIZE) {
            repaint_sized(*host, hwnd);
        }
        if (host != nullptr && message == WM_TIMER) {
            // A Timer on a UserControl.
            host->queue(UiEvent{static_cast<WindowId>(wparam), "Timer", {}});
            return 0;
        }
        if (host != nullptr &&
            control_message(*host, message, wparam, lparam)) {
            return 0;
        }
        if (host != nullptr &&
            (message == WM_CTLCOLORSTATIC || message == WM_CTLCOLOREDIT ||
             message == WM_CTLCOLORLISTBOX || message == WM_CTLCOLORBTN)) {
            if (HBRUSH brush =
                    host->label_brush(reinterpret_cast<HWND>(lparam),
                                      reinterpret_cast<HDC>(wparam))) {
                return reinterpret_cast<LRESULT>(brush);
            }
        }
        if (host != nullptr && message == WM_DRAWITEM &&
            host->draw_item(reinterpret_cast<const void*>(lparam))) {
            return TRUE;
        }
        return DefWindowProcW(hwnd, message, wparam, lparam);
    }

    // The window of a guest: the message about waiting events, and the timers
    // that belong to no window of the program.
    static LRESULT CALLBACK guest_proc(HWND hwnd, UINT message, WPARAM wparam,
                                       LPARAM lparam) {
        if (message == WM_NCCREATE) {
            const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lparam);
            SetWindowLongPtrW(
                hwnd, GWLP_USERDATA,
                reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        }
        Win32Host* const host = host_of(hwnd);
        if (host != nullptr && message == WM_APP) {
            host->guest_told_ = false;
            if (host->guest_.wait) {
                host->guest_.wait();
            }
            return 0;
        }
        if (host != nullptr && message == WM_TIMER) {
            host->queue(
                UiEvent{kNoWindow, wparam == 1U ? "WfcWake" : "WfcExit", {}});
            return 0;
        }
        return DefWindowProcW(hwnd, message, wparam, lparam);
    }

    // The focus of a window of a guest, which the message loop of
    // `next_event` sees otherwise.
    static void guest_message(Win32Host& host, HWND hwnd, const UINT message,
                              const WPARAM wparam) {
        // The form that holds the window.
        WindowId form = id_of(hwnd);
        const auto* entry = host.find(form);
        while (entry != nullptr && !entry->is_form) {
            form = entry->parent;
            entry = host.find(form);
        }
        const HWND other = reinterpret_cast<HWND>(wparam);
        if (entry == nullptr || !host.guest_.focus ||
            (other != nullptr &&
             (other == entry->hwnd || IsChild(entry->hwnd, other) != FALSE))) {
            return;  // from one of its windows to another
        }
        host.guest_.focus(form, id_of(hwnd), message == WM_SETFOCUS);
    }

    static bool register_form_class() {
        static const bool registered = [] {
            WNDCLASSEXW window_class{};
            window_class.cbSize = sizeof(window_class);
            // (No CS_HREDRAW: see repaint_sized.)
            window_class.lpfnWndProc = form_proc;
            window_class.hInstance = own_module();
            window_class.hCursor =
                LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
            window_class.hbrBackground = reinterpret_cast<HBRUSH>(
                static_cast<INT_PTR>(COLOR_BTNFACE + 1));
            window_class.lpszClassName = kFormClass;
            if (RegisterClassExW(&window_class) == 0) {
                return false;
            }
            window_class.lpfnWndProc = picture_proc;
            window_class.lpszClassName = kPictureClass;
            window_class.hbrBackground = nullptr;
            if (RegisterClassExW(&window_class) == 0) {
                return false;
            }
            window_class.lpfnWndProc = FlatBar::proc;
            window_class.lpszClassName = kFlatBarClass;
            if (RegisterClassExW(&window_class) == 0) {
                return false;
            }
            window_class.lpfnWndProc = guest_proc;
            window_class.lpszClassName = kGuestClass;
            return RegisterClassExW(&window_class) != 0;
        }();
        return registered;
    }
};

#include "win32_access.inc"

Win32Host::Win32Host() {
    INITCOMMONCONTROLSEX controls{
        sizeof(controls), ICC_WIN95_CLASSES | ICC_BAR_CLASSES |
                              ICC_TREEVIEW_CLASSES | ICC_LISTVIEW_CLASSES |
                              ICC_TAB_CLASSES | ICC_USEREX_CLASSES |
                              ICC_PROGRESS_CLASS};
    InitCommonControlsEx(&controls);
    // System DPI awareness: windows are laid out from twips at the system DPI
    // instead of being bitmap-scaled by Windows. (Already set is fine.)
    use_system_dpi();
    if (const HDC context = GetDC(nullptr)) {
        dpi_x_ = GetDeviceCaps(context, LOGPIXELSX);
        dpi_y_ = GetDeviceCaps(context, LOGPIXELSY);
        base_dpi_x_ = dpi_x_;
        base_dpi_y_ = dpi_y_;
        ReleaseDC(nullptr, context);
        usable_ =
            dpi_x_ > 0 && dpi_y_ > 0 && Win32Support::register_form_class();
    }
    if (usable_) {
        // A locked workstation shows the secure desktop: windows would be
        // created but never shown or painted, so report the host unusable.
        if (const HDESK input =
                OpenInputDesktop(0, FALSE, DESKTOP_READOBJECTS)) {
            CloseDesktop(input);
        } else {
            usable_ = false;
        }
    }
    if (usable_) {
        // MS Sans Serif 8.25 pt, as VB6 forms use by default.
        font_ = CreateFontW(-MulDiv(8, static_cast<int>(dpi_y_), 72), 0, 0, 0,
                            FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS,
                            L"MS Shell Dlg");
    }
}

void unregister_window_classes() {
    for (const wchar_t* const name : {kFormClass, kPictureClass, kFlatBarClass,
                                      kCloseClass, kInputClass, kGuestClass}) {
        UnregisterClassW(name, own_module());
    }
}

Win32Host::~Win32Host() {
    std::vector<WindowId> forms;
    for (const auto& [id, entry] : windows_) {
        if (entry->is_form) {
            forms.push_back(id);
        }
    }
    for (const WindowId id : forms) {
        destroy_window(id);
    }
    if (access_host_ != nullptr) {
        *access_host_ = nullptr;
    }
    for (auto& [id, picture] : pictures_) {
        static_cast<IPicture*>(picture)->Release();
    }
    if (close_button_ != nullptr) {
        DestroyWindow(close_button_);
    }
    if (tooltip_ != nullptr) {
        DestroyWindow(tooltip_);
    }
    if (taskbar_owner_ != nullptr) {
        DestroyWindow(taskbar_owner_);
    }
    if (font_ != nullptr) {
        DeleteObject(font_);
    }
    if (guest_window_ != nullptr) {
        DestroyWindow(guest_window_);
    }
}

// The window's id when it is one of this host: a program and the controls it
// holds can each have windows with the same id.
WindowId Win32Host::own_id(HWND__* const window) const {
    const WindowId id =
        window != nullptr ? Win32Support::id_of(window) : kNoWindow;
    const auto* entry = find(id);
    return entry != nullptr && entry->hwnd == window ? id : kNoWindow;
}

// The window whose keys these are: the field of a combo box is a window of its
// own inside it.
WindowId Win32Host::key_target(HWND__* const window) const {
    const WindowId id = own_id(window);
    if (id != kNoWindow || window == nullptr) {
        return id;
    }
    const WindowId outer = own_id(GetParent(window));
    const auto* entry = find(outer);
    return entry != nullptr && entry->kind == "ComboBox" ? outer : kNoWindow;
}

Win32Host::Entry* Win32Host::find(const WindowId window) {
    const auto found = windows_.find(window);
    return found == windows_.end() ? nullptr : found->second.get();
}

const Win32Host::Entry* Win32Host::find(const WindowId window) const {
    const auto found = windows_.find(window);
    return found == windows_.end() ? nullptr : found->second.get();
}

void Win32Host::queue(UiEvent event) {
    queue_.push_back(std::move(event));
    tell_guest();
}

// Posts one message, however much waits: the events run when the program that
// has the message loop comes to it.
void Win32Host::tell_guest() {
    if (guest_window_ != nullptr && !guest_told_) {
        guest_told_ = PostMessageW(guest_window_, WM_APP, 0, 0) != FALSE;
    }
}

void Win32Host::set_guest(GuestCalls calls) {
    guest_ = std::move(calls);
    if (guest_window_ == nullptr) {
        guest_window_ =
            CreateWindowExW(0, kGuestClass, L"", 0, 0, 0, 0, 0, HWND_MESSAGE,
                            nullptr, own_module(), this);
    }
    tell_guest();
}

std::optional<UiEvent> Win32Host::queued_event() {
    if (queue_.empty()) {
        return std::nullopt;
    }
    UiEvent event = std::move(queue_.front());
    queue_.pop_front();
    return event;
}

HWND__* Win32Host::handle_of(const WindowId window) const {
    const auto* entry = find(window);
    return entry != nullptr ? entry->hwnd : nullptr;
}

std::intptr_t Win32Host::native_handle(const WindowId window) const {
    return reinterpret_cast<std::intptr_t>(handle_of(window));
}

WindowId Win32Host::create_window(const std::string& wanted,
                                  const WindowId parent) {
    const std::string kind = without_edge(wanted);
    const DWORD text_edge = kind == wanted ? WS_EX_CLIENTEDGE : 0U;
    // (A text box takes this style as its own line, inside its client area.)
    const DWORD text_line = wanted.ends_with(kLineEdge) ? WS_BORDER : 0U;
    auto entry = std::make_unique<Entry>();
    entry->kind = kind;
    entry->id = next_id_++;
    entry->parent = parent;
    entry->is_form = kind == "Form" || kind == "MDIForm";
    entry->is_menu = kind == "Menu";
    HWND parent_handle = nullptr;
    if (const auto* parent_entry = find(parent)) {
        parent_handle = parent_entry->hwnd;
    }
    const HINSTANCE instance = own_module();
    const auto id_value =
        reinterpret_cast<HMENU>(static_cast<UINT_PTR>(entry->id));
    const auto make_child = [&](const wchar_t* class_name, DWORD style,
                                DWORD extended = 0) {
        entry->hwnd = CreateWindowExW(
            extended, class_name, L"", style | WS_CHILD | WS_CLIPSIBLINGS, 0, 0,
            0, 0, parent_handle, id_value, instance, nullptr);
    };
    if (kind.rfind("ActiveX:", 0) == 0 && parent_handle != nullptr) {
        // ATL's container window creates the control from its CLSID text and
        // sites it (in-place activation, ambient properties, sizing).
        if (Win32Support::load_atl()) {
            entry->hwnd = CreateWindowExW(
                0, L"AtlAxWin", widen(kind.substr(8)).c_str(),
                WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0, 0, 0, 0,
                parent_handle, id_value, instance, nullptr);
        }
        if (entry->hwnd == nullptr) {
            entry->lightweight = true;
        }
    } else if (entry->is_form) {
        const auto* frame = find(parent);
        if (frame != nullptr && frame->client != nullptr) {
            entry->mdi_child = true;
            entry->hwnd = CreateWindowExW(
                WS_EX_MDICHILD, kFormClass, L"", WS_OVERLAPPEDWINDOW,
                CW_USEDEFAULT, CW_USEDEFAULT, 400, 300, frame->client, nullptr,
                instance, this);
        } else {
            entry->hwnd = CreateWindowExW(
                0, kFormClass, L"",
                (fit_ ? WS_POPUP : WS_OVERLAPPEDWINDOW) | WS_CLIPCHILDREN,
                CW_USEDEFAULT, CW_USEDEFAULT, 400, 300, nullptr, nullptr,
                instance, this);
            if (kind == "MDIForm" && entry->hwnd != nullptr) {
                CLIENTCREATESTRUCT client_info{};
                client_info.idFirstChild = 50000;
                entry->client = CreateWindowExW(
                    WS_EX_CLIENTEDGE, L"MDICLIENT", L"",
                    WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS |
                        WS_VSCROLL | WS_HSCROLL,
                    0, 0, 0, 0, entry->hwnd, nullptr, instance, &client_info);
            }
        }
    } else if (entry->is_menu) {
        entry->command = next_command_++;
    } else if (parent_handle == nullptr) {
        entry->lightweight = true;
    } else if (kind == "CommandButton") {
        make_child(L"BUTTON", BS_PUSHBUTTON | BS_MULTILINE | WS_TABSTOP);
    } else if (kind == "CheckBox") {
        make_child(L"BUTTON", BS_CHECKBOX | WS_TABSTOP);
    } else if (kind == "OptionButton") {
        make_child(L"BUTTON", BS_RADIOBUTTON | WS_TABSTOP);
    } else if (kind == "Frame") {
        // A group box leaves its inside to others; paint_frame paints it.
        make_child(L"BUTTON", BS_GROUPBOX | WS_CLIPCHILDREN);
    } else if (kind == "Label") {
        make_child(L"STATIC", SS_LEFT);
    } else if (kind == "TextBox") {
        make_child(L"EDIT", ES_AUTOHSCROLL | WS_TABSTOP | text_line, text_edge);
    } else if (kind.rfind("TextBox:", 0) == 0) {
        // Multi-line: the scroll bars follow VB's ScrollBars setting.
        const int bars = std::atoi(kind.c_str() + 8);
        DWORD style =
            ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | WS_TABSTOP;
        if ((bars & 2) != 0) {
            style |= WS_VSCROLL;
        }
        if ((bars & 1) != 0) {
            style |= WS_HSCROLL | ES_AUTOHSCROLL;
        }
        make_child(L"EDIT", style | text_line, text_edge);
    } else if (list_box_kind(kind)) {
        const std::string flags =
            kind.rfind("ListBox:", 0) == 0 ? kind.substr(8) : std::string{};
        DWORD style = LBS_NOTIFY | WS_VSCROLL | WS_TABSTOP;
        if (flags.find('c') != std::string::npos) {
            style |= LBS_OWNERDRAWFIXED | LBS_HASSTRINGS;
            entry->check_list = true;
        }
        if (flags.find('n') != std::string::npos) {
            style |= LBS_NOINTEGRALHEIGHT;
        }
        make_child(L"LISTBOX", style, WS_EX_CLIENTEDGE);
    } else if (kind == "DriveListBox") {
        make_child(L"COMBOBOX", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP);
    } else if (kind == "ComboBox") {
        make_child(L"COMBOBOX",
                   CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL | WS_TABSTOP);
        if (HWND field = GetWindow(entry->hwnd, GW_CHILD)) {
            SetWindowSubclass(field, Win32Support::field_proc, 1,
                              reinterpret_cast<DWORD_PTR>(this));
        }
    } else if (kind == "TabStrip") {
        make_child(L"SysTabControl32", TCS_TABS | TCS_TOOLTIPS | WS_TABSTOP);
    } else if (kind == "Toolbar") {
        // Raised buttons with the text below, as Visual Basic 6 draws a
        // Toolbar; sync_common applies Style and TextAlignment.
        make_child(L"ToolbarWindow32", CCS_NOPARENTALIGN | CCS_NORESIZE |
                                           CCS_NODIVIDER | TBSTYLE_TOOLTIPS);
        SetWindowTheme(entry->hwnd, L"", L"");
    } else if (kind == "StatusBar") {
        make_child(L"msctls_statusbar32",
                   CCS_NOPARENTALIGN | CCS_NORESIZE | SBARS_TOOLTIPS);
    } else if (kind == "ProgressBar") {
        make_child(L"msctls_progress32", 0);
    } else if (kind == "Slider") {
        make_child(L"msctls_trackbar32", TBS_AUTOTICKS | WS_TABSTOP);
    } else if (kind == "UpDown") {
        make_child(L"msctls_updown32", UDS_ARROWKEYS | UDS_NOTHOUSANDS);
    } else if (kind.rfind("DTPicker:", 0) == 0) {
        DWORD style = WS_TABSTOP;
        if (kind.size() > 9 && kind[9] == '1') {
            style |= DTS_SHOWNONE;
        }
        if (kind.size() > 10 && kind[10] == '1') {
            style |= DTS_UPDOWN;
        }
        make_child(L"SysDateTimePick32", style);
    } else if (kind == "Animation") {
        // A timer plays the clip: the thread the control would start holds
        // up the program when a long repetition is stopped.
        make_child(L"SysAnimate32", ACS_TIMER);
    } else if (kind == "MonthView") {
        // sync_common makes it again when MultiSelect is True.
        make_child(L"SysMonthCal32", MCS_DAYSTATE | WS_TABSTOP);
        SetWindowTheme(entry->hwnd, L"", L"");  // classic, as VB6 draws it
    } else if (kind == "TreeView") {
        make_child(L"SysTreeView32",
                   TVS_HASBUTTONS | TVS_HASLINES | TVS_LINESATROOT |
                       TVS_SHOWSELALWAYS | WS_TABSTOP,
                   WS_EX_CLIENTEDGE);
    } else if (kind == "ListView") {
        make_child(L"SysListView32",
                   LVS_REPORT | LVS_SHOWSELALWAYS | WS_TABSTOP,
                   WS_EX_CLIENTEDGE);
    } else if (kind == "ImageCombo") {
        make_child(L"ComboBoxEx32", CBS_DROPDOWN | WS_TABSTOP);
    } else if (kind == "HScrollBar") {
        make_child(L"SCROLLBAR", SBS_HORZ | WS_TABSTOP);
    } else if (kind == "VScrollBar") {
        make_child(L"SCROLLBAR", SBS_VERT | WS_TABSTOP);
    } else if (kind == "FlatHScrollBar" || kind == "FlatVScrollBar") {
        make_child(kFlatBarClass, WS_TABSTOP);
    } else if (kind == "PictureBox" || kind == "UserControl" || kind == "OLE") {
        entry->hwnd = CreateWindowExW(
            kind == "UserControl" ? 0U : WS_EX_CLIENTEDGE, kPictureClass, L"",
            WS_CHILD | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0, 0, 0, 0,
            parent_handle, id_value, instance, this);
        entry->surface_background =
            kind == "OLE" ? 0xFFFFFF
                          : static_cast<long>(GetSysColor(COLOR_BTNFACE));
    } else {
        entry->lightweight = true;  // Timer, Shape, Line, Image, ...
    }
    if (entry->hwnd != nullptr) {
        SetPropW(entry->hwnd, kIdProperty,
                 reinterpret_cast<HANDLE>(static_cast<UINT_PTR>(entry->id)));
        if (kind.rfind("ActiveX:", 0) != 0) {
            SetWindowSubclass(entry->hwnd, Win32Support::mouse_proc, 1,
                              reinterpret_cast<DWORD_PTR>(this));
        }
        if (!entry->is_form && font_ != nullptr) {
            SendMessageW(entry->hwnd, WM_SETFONT,
                         reinterpret_cast<WPARAM>(font_), TRUE);
        }
        if (entry->check_list) {
            Win32Support::fit_check_items(*entry, font_);
        }
    }
    const WindowId id = entry->id;
    const bool menu = entry->is_menu;
    windows_.emplace(id, std::move(entry));
    if (menu) {
        // A menu belongs to the nearest form above it.
        WindowId form = parent;
        while (const auto* up = find(form)) {
            if (up->is_form) {
                break;
            }
            form = up->parent;
        }
        refresh_menu_bar(form);
    }
    return id;
}

bool Win32Host::fill_menu(HMENU__* const menu, const WindowId owner,
                          HMENU__** const window_list) {
    // Each item keeps the id of its menu; what Windows adds (the MDI
    // children, the buttons of a maximized one) has none, or a handle.
    const auto id_at = [&](const int at) {
        MENUITEMINFOW info{};
        info.cbSize = sizeof(info);
        info.fMask = MIIM_DATA;
        return GetMenuItemInfoW(menu, static_cast<UINT>(at), TRUE, &info) !=
                           0 &&
                       info.dwItemData < static_cast<ULONG_PTR>(next_id_)
                   ? static_cast<WindowId>(info.dwItemData)
                   : kNoWindow;
    };
    bool changed = false;
    for (int at = GetMenuItemCount(menu); at-- > 0;) {
        if (const WindowId id = id_at(at); id != kNoWindow) {
            const auto* entry = find(id);
            if (entry == nullptr || !entry->visible || entry->parent != owner) {
                DeleteMenu(menu, static_cast<UINT>(at), MF_BYPOSITION);
                changed = true;
            }
        }
    }
    int at = 0;
    if (const auto* form = find(owner); form != nullptr && form->is_form) {
        // The icon of a maximized MDI child comes first on the bar.
        while (at < GetMenuItemCount(menu) && id_at(at) == kNoWindow) {
            ++at;
        }
    }
    for (const auto& [id, entry] : windows_) {
        if (!entry->is_menu || entry->parent != owner || !entry->visible) {
            continue;
        }
        const bool separator = entry->caption == "-";
        const bool popup =
            !separator &&
            (entry->window_list ||
             std::any_of(windows_.begin(), windows_.end(),
                         [parent = id](const auto& other) {
                             return other.second->is_menu &&
                                    other.second->parent == parent;
                         }));
        auto text = widen(entry->caption);
        if (!popup) {
            // The Shortcut shows after a tab; Caption does not have it.
            const std::string key =
                menu_shortcut_text(entry->shortcut_code, entry->shortcut_shift);
            if (!key.empty()) {
                text += L'\t' + widen(key);
            }
        }
        UINT state = (entry->enabled ? 0U : MFS_GRAYED) |
                     (entry->checked ? MFS_CHECKED : 0U);
        MENUITEMINFOW info{};
        info.cbSize = sizeof(info);
        info.fMask = MIIM_FTYPE | MIIM_STATE | MIIM_SUBMENU | MIIM_STRING;
        bool present = id_at(at) == id;
        if (present) {
            std::wstring shown(1024, L'\0');
            info.dwTypeData = shown.data();
            info.cch = static_cast<UINT>(shown.size());
            GetMenuItemInfoW(menu, static_cast<UINT>(at), TRUE, &info);
            shown.resize(info.cch);
            if (((info.fType & MFT_SEPARATOR) != 0) != separator ||
                (info.hSubMenu != nullptr) != popup) {
                DeleteMenu(menu, static_cast<UINT>(at), MF_BYPOSITION);
                present = false;
            } else if (!separator) {
                constexpr UINT kOurs = MFS_GRAYED | MFS_CHECKED;
                if (id == opening_) {
                    // Windows would not open it: disabled a moment later.
                    state &= ~static_cast<UINT>(MFS_GRAYED);
                }
                if ((info.fState & kOurs) != state) {
                    EnableMenuItem(menu, static_cast<UINT>(at),
                                   MF_BYPOSITION | (state & MFS_GRAYED));
                    CheckMenuItem(menu, static_cast<UINT>(at),
                                  MF_BYPOSITION | (state & MFS_CHECKED));
                    changed = true;
                }
                if (shown != text) {
                    info.fMask = MIIM_STRING;
                    info.dwTypeData = text.data();
                    SetMenuItemInfoW(menu, static_cast<UINT>(at), TRUE, &info);
                    changed = true;
                }
            }
        }
        HMENU inner = present ? info.hSubMenu : nullptr;
        if (!present) {
            changed = true;
            UINT_PTR command = static_cast<UINT_PTR>(entry->command);
            UINT flags = MF_BYPOSITION | state;
            if (separator) {
                flags = MF_BYPOSITION | MF_SEPARATOR;
                command = 0;
            } else if (popup) {
                inner = CreatePopupMenu();
                MENUINFO of{};
                of.cbSize = sizeof(of);
                of.fMask = MIM_MENUDATA;
                of.dwMenuData = id;  // for menu_opening
                SetMenuInfo(inner, &of);
                flags |= MF_POPUP;
                command = reinterpret_cast<UINT_PTR>(inner);
            }
            InsertMenuW(menu, static_cast<UINT>(at), flags, command,
                        separator ? nullptr : text.c_str());
            MENUITEMINFOW mark{};
            mark.cbSize = sizeof(mark);
            mark.fMask = MIIM_DATA;
            mark.dwItemData = id;
            SetMenuItemInfoW(menu, static_cast<UINT>(at), TRUE, &mark);
        }
        if (inner != nullptr) {
            if (entry->window_list && window_list != nullptr &&
                *window_list == nullptr) {
                *window_list = inner;  // the MDI client lists the children
            }
            fill_menu(inner, id, window_list);
        }
        ++at;
    }
    return changed;
}

std::optional<WindowId> Win32Host::popup_menu(const PopupMenuRequest& request) {
    const auto* surface = find(request.owner);
    const auto* form = surface;
    while (form != nullptr && !form->is_form) {
        form = find(form->parent);
    }
    if (popup_ != nullptr || form == nullptr || form->hwnd == nullptr ||
        surface->hwnd == nullptr || find(request.menu) == nullptr) {
        return std::nullopt;
    }
    POINT at{};
    GetCursorPos(&at);
    POINT given{
        static_cast<LONG>(std::lround(request.x.value_or(0.0) *
                                      static_cast<double>(dpi_x_) / 1440.0)),
        static_cast<LONG>(std::lround(request.y.value_or(0.0) *
                                      static_cast<double>(dpi_y_) / 1440.0))};
    ClientToScreen(surface->hwnd, &given);
    if (request.x) {
        at.x = given.x;
    }
    if (request.y) {
        at.y = given.y;
    }
    HMENU menu = CreatePopupMenu();
    fill_menu(menu, request.menu, nullptr);
    if (const auto* item = find(request.default_item)) {
        SetMenuDefaultItem(menu, static_cast<UINT>(item->command), FALSE);
    }
    // What was queued before (the Click after the MouseUp that opens the
    // menu) comes after it, as in VB6; the menu takes the mouse.
    std::deque<UiEvent> before;
    before.swap(queue_);
    press_target_ = kNoWindow;
    popup_ = &request;
    popup_shown_ = menu;
    menu_failed_ = false;
    // The alignment and the button; the chosen command is returned.
    const UINT flags =
        (static_cast<UINT>(request.flags) & 0x3FU) | TPM_RETURNCMD;
    const int command =
        TrackPopupMenu(menu, flags, at.x, at.y, 0, form->hwnd, nullptr);
    popup_ = nullptr;
    DestroyMenu(menu);
    queue_.insert(queue_.begin(), std::make_move_iterator(before.begin()),
                  std::make_move_iterator(before.end()));
    if (command != 0 && !menu_failed_) {
        for (const auto& [id, entry] : windows_) {
            if (entry->is_menu && entry->command == command) {
                return id;
            }
        }
    }
    return std::nullopt;
}

void Win32Host::menu_loop(const WindowId window, const bool begins) {
    if (begins) {
        bar_open_ = window;
        menu_failed_ = false;
    } else if (bar_open_ == window) {
        bar_open_ = kNoWindow;
        if (std::exchange(opening_, kNoWindow) != kNoWindow) {
            bar_stale_ = window;
        }
    }
}

void Win32Host::menu_failed() {
    menu_failed_ = true;
    if (popup_ == nullptr) {
        // PopupMenu reports it; for the bar, the program's loop does.
        queue_.push_front(UiEvent{kNoWindow, "WfcMenu", {}});
    }
    EndMenu();
}

bool Win32Host::run_in_menu() {
    while (!queue_.empty()) {
        const UiEvent event = std::move(queue_.front());
        queue_.pop_front();
        if (!raise_in_menu(event)) {
            return false;
        }
    }
    return true;
}

void Win32Host::menu_opening(HMENU__* const menu) {
    MENUINFO info{};
    info.cbSize = sizeof(info);
    info.fMask = MIM_MENUDATA;
    if (menu_failed_ || GetMenuInfo(menu, &info) == 0 || info.dwMenuData == 0) {
        return;  // PopupMenu's menu itself: its Click has run
    }
    const auto id = static_cast<WindowId>(info.dwMenuData);
    // What happened before comes before the Click.
    opening_ = id;
    if (!run_in_menu() || !raise_in_menu(UiEvent{id, "Click", {}})) {
        menu_failed();
    }
}

void Win32Host::menu_idle() {
    if (menu_busy_ || menu_failed_) {
        return;
    }
    menu_busy_ = true;
    if (std::exchange(opening_, kNoWindow) != kNoWindow) {
        refresh_menu_bar(bar_open_);  // the menu is open now
    }
    const bool ok =
        run_in_menu() && raise_in_menu(UiEvent{kNoWindow, "WfcWake", {}});
    menu_busy_ = false;
    if (!ok) {
        menu_failed();
    }
}

void Win32Host::refresh_menu_bar(WindowId form) {
    if (popup_ != nullptr) {
        // PopupMenu shows a menu of its own, which follows the changes.
        fill_menu(popup_shown_, popup_->menu, nullptr);
    }
    auto* form_entry = find(form);
    if (form_entry != nullptr && form_entry->mdi_child) {
        // A child's menus show on its MDI form's bar.
        form = form_entry->parent;
        form_entry = find(form);
    }
    if (form_entry == nullptr || form_entry->hwnd == nullptr) {
        return;
    }
    // An MDI form shows the menus of its active child, when that child has
    // any (all hidden: an empty bar), as VB6 does (REQ-0110).
    WindowId source = form;
    if (form_entry->client != nullptr) {
        const auto active = reinterpret_cast<HWND>(
            SendMessageW(form_entry->client, WM_MDIGETACTIVE, 0, 0));
        for (const auto& [id, entry] : windows_) {
            if (entry->hwnd != active || active == nullptr || !entry->visible) {
                continue;
            }
            for (const auto& [other_id, other] : windows_) {
                if (other->is_menu && other->parent == id) {
                    source = id;
                    break;
                }
            }
            break;
        }
    }
    HMENU window_menu = nullptr;
    HMENU previous = GetMenu(form_entry->hwnd);
    if (bar_open_ == form && previous != nullptr) {
        // Its menus are in use: they change in place, as in VB6. Those of
        // another MDI child wait until the user is done.
        MENUINFO info{};
        info.cbSize = sizeof(info);
        info.fMask = MIM_MENUDATA;
        if (GetMenuInfo(previous, &info) == 0 || info.dwMenuData != source) {
            bar_stale_ = form;
        } else if (fill_menu(previous, source, nullptr)) {
            DrawMenuBar(form_entry->hwnd);
        }
        return;
    }
    HMENU bar = CreateMenu();
    MENUINFO data{};
    data.cbSize = sizeof(data);
    data.fMask = MIM_MENUDATA;
    data.dwMenuData = source;
    SetMenuInfo(bar, &data);
    fill_menu(bar, source, &window_menu);
    if (form_entry->client != nullptr) {
        // WindowList: the MDI client appends its children to that menu.
        SendMessageW(form_entry->client, WM_MDISETMENU,
                     reinterpret_cast<WPARAM>(bar),
                     reinterpret_cast<LPARAM>(window_menu));
        SendMessageW(form_entry->client, WM_MDIREFRESHMENU, 0, 0);
    } else {
        SetMenu(form_entry->hwnd, bar);
    }
    if (previous != nullptr && previous != bar) {
        DestroyMenu(previous);
    }
    DrawMenuBar(form_entry->hwnd);
}

void Win32Host::destroy_window(const WindowId window) {
    auto* entry = find(window);
    if (entry == nullptr) {
        return;
    }
    if (bar_open_ == window) {
        bar_open_ = kNoWindow;
    }
    // A form that goes away is not repainted for each child that leaves it,
    // and its menu bar is not rebuilt for each menu item.
    const bool redraw_off =
        teardown_ == 0 && entry->is_form && entry->hwnd != nullptr &&
        (GetWindowLongPtrW(entry->hwnd, GWL_STYLE) & WS_VISIBLE) != 0;
    if (redraw_off) {
        SendMessageW(entry->hwnd, WM_SETREDRAW, FALSE, 0);
    }
    struct Depth {
        int& value;
        explicit Depth(int& counter) : value(counter) { ++value; }
        ~Depth() { --value; }
    } depth{teardown_};
    std::vector<WindowId> children;
    for (const auto& [id, child] : windows_) {
        if (child->parent == window) {
            children.push_back(id);
        }
    }
    for (const WindowId child : children) {
        destroy_window(child);
    }
    entry = find(window);
    if (entry == nullptr) {
        return;
    }
    std::erase_if(queue_, [window](const UiEvent& event) {
        return event.window == window;
    });
    const bool menu = entry->is_menu;
    const bool was_mdi_child = entry->mdi_child;
    WindowId form = entry->parent;
    HWND handle = entry->hwnd;
    HWND mdi_client = nullptr;
    if (was_mdi_child) {
        if (const auto* frame = find(form)) {
            mdi_client = frame->client;
        }
    }
    if (entry->surface_dc != nullptr) {
        DeleteDC(entry->surface_dc);
        DeleteObject(entry->surface_bitmap);
    }
    if (entry->exposed != nullptr) {
        DeleteObject(entry->exposed);
    }
    const bool named_by_tip = entry->named_by_tip;
    HFONT own_font = entry->font;
    const HICON own_icon = entry->icon;
    const HBITMAP own_images[] = {entry->button_image.owned,
                                  entry->button_down.owned};
    windows_.erase(window);
    if (named_by_tip) {
        annotate(handle, {}, 0);
    }
    if (handle != nullptr) {
        refuse_ole_drops(handle);
    }
    if (redraw_off) {
        // Without redrawing a window counts as hidden, and what lies under a
        // hidden window is not repainted when it goes: its picture would stay
        // on a desktop that is not composed (Windows Vista and 7 Basic).
        SendMessageW(handle, WM_SETREDRAW, TRUE, 0);
    }
    if (handle != nullptr && mdi_client != nullptr) {
        // DestroyWindow would leave the child in the MDI client's list, and
        // its WindowList menu empty from then on.
        SendMessageW(mdi_client, WM_MDIDESTROY,
                     reinterpret_cast<WPARAM>(handle), 0);
    } else if (handle != nullptr) {
        DestroyWindow(handle);
    }
    if (own_font != nullptr) {
        DeleteObject(own_font);
    }
    if (own_icon != nullptr) {
        DestroyIcon(own_icon);
    }
    for (const HBITMAP own_image : own_images) {
        if (own_image != nullptr) {
            DeleteObject(own_image);
        }
    }
    if (menu && teardown_ == 1) {
        while (const auto* up = find(form)) {
            if (up->is_form) {
                break;
            }
            form = up->parent;
        }
        refresh_menu_bar(form);
    }
    if (was_mdi_child && teardown_ == 1) {
        refresh_menu_bar(form);  // its MDI form shows its own menus again
    }
}

void Win32Host::set_menu_shortcut(const WindowId menu, const long code,
                                  const long shift) {
    auto* entry = find(menu);
    if (entry == nullptr || !entry->is_menu ||
        (entry->shortcut_code == code && entry->shortcut_shift == shift)) {
        return;
    }
    entry->shortcut_code = code;
    entry->shortcut_shift = shift;
    WindowId form = entry->parent;
    while (const auto* up = find(form)) {
        if (up->is_form) {
            break;
        }
        form = up->parent;
    }
    refresh_menu_bar(form);
}

bool Win32Host::is_menu_shortcut(HWND__* const target, const long code,
                                 const long shift) const {
    if (target == nullptr || code == 0) {
        return false;
    }
    for (const auto& [id, entry] : windows_) {
        if (!entry->is_menu || entry->shortcut_code != code ||
            entry->shortcut_shift != shift || !entry->enabled ||
            !entry->visible) {
            continue;
        }
        // Its form, and the menus above it, which must be shown too.
        const Entry* form = nullptr;
        bool shown = true;
        for (const auto* up = find(entry->parent); up != nullptr;
             up = find(up->parent)) {
            if (up->is_form) {
                form = up;
                break;
            }
            shown = shown && up->visible && up->enabled;
        }
        if (!shown || form == nullptr || form->hwnd == nullptr) {
            continue;
        }
        if (form->hwnd == target || IsChild(form->hwnd, target) != FALSE ||
            GetAncestor(target, GA_ROOT) == form->hwnd) {
            return true;
        }
    }
    return false;
}

void Win32Host::set_form_icon(const WindowId form, const long picture) {
    auto* entry = find(form);
    if (entry == nullptr || !entry->is_form || entry->hwnd == nullptr) {
        return;
    }
    HICON shown = nullptr;
    if (const auto known = pictures_.find(picture); known != pictures_.end()) {
        auto* const source = static_cast<IPicture*>(known->second);
        SHORT type = 0;
        OLE_HANDLE handle = 0;
        if (SUCCEEDED(source->get_Type(&type)) && type == PICTYPE_ICON &&
            SUCCEEDED(source->get_Handle(&handle)) && handle != 0) {
            // A copy, so the window keeps it when the picture goes away.
            shown = CopyIcon(
                reinterpret_cast<HICON>(static_cast<UINT_PTR>(handle)));
        }
    }
    // VB sets the large icon; Windows makes the small one from it.
    SendMessageW(entry->hwnd, WM_SETICON, ICON_BIG,
                 reinterpret_cast<LPARAM>(shown));
    if (entry->icon != nullptr) {
        DestroyIcon(entry->icon);
    }
    entry->icon = shown;
}

void Win32Host::set_menu_window_list(const WindowId menu, const bool list) {
    auto* entry = find(menu);
    if (entry == nullptr || !entry->is_menu || entry->window_list == list) {
        return;
    }
    entry->window_list = list;
    WindowId form = entry->parent;
    while (const auto* up = find(form)) {
        if (up->is_form) {
            break;
        }
        form = up->parent;
    }
    refresh_menu_bar(form);
}

void Win32Host::set_parent(const WindowId window, const WindowId parent) {
    auto* entry = find(window);
    const auto* holder = find(parent);
    if (entry == nullptr || holder == nullptr) {
        return;
    }
    entry->parent = parent;
    if (entry->hwnd != nullptr && holder->hwnd != nullptr) {
        SetParent(entry->hwnd, holder->hwnd);
        // Above the controls already there.
        SetWindowPos(entry->hwnd, HWND_TOP, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
}

void Win32Host::set_bounds(const WindowId window, const Rect& bounds) {
    auto* entry = find(window);
    if (entry == nullptr) {
        return;
    }
    entry->bounds = bounds;
    if (entry->hwnd == nullptr) {
        return;
    }
    if (fit_ && entry->is_form && !entry->mdi_child) {
        place_fit_form(*entry);
        return;
    }
    const auto to_x = [&](const double twips) {
        return static_cast<int>(twips * static_cast<double>(dpi_x_) / 1440.0);
    };
    const auto to_y = [&](const double twips) {
        return static_cast<int>(twips * static_cast<double>(dpi_y_) / 1440.0);
    };
    int width = std::max(to_x(bounds.width), 1);
    int height = std::max(to_y(bounds.height), 1);
    int left = to_x(bounds.left);
    int top = to_y(bounds.top);
    if (fit_) {
        // A control placed directly in a form is shifted by the form's offset.
        if (const auto* parent = find(entry->parent);
            parent != nullptr && parent->is_form) {
            left += parent->off_x;
            top += parent->off_y;
        }
    }
    if (entry->is_form) {
        // A form's size is its client area; add the frame, title and menu.
        // (The program may ask for less than the frame.)
        const auto pixels = [](const double twips, const int dpi) {
            return static_cast<int>(
                std::lround(twips * static_cast<double>(dpi) / 1440.0));
        };
        left = pixels(bounds.left, dpi_x_);
        top = pixels(bounds.top, dpi_y_);
        width = pixels(bounds.width, dpi_x_);
        height = pixels(bounds.height, dpi_y_);
        RECT frame{0, 0, width, height};
        AdjustWindowRectEx(
            &frame,
            static_cast<DWORD>(GetWindowLongPtrW(entry->hwnd, GWL_STYLE)),
            GetMenu(entry->hwnd) != nullptr,
            static_cast<DWORD>(GetWindowLongPtrW(entry->hwnd, GWL_EXSTYLE)));
        width = std::max(static_cast<int>(frame.right - frame.left), 1);
        height = std::max(static_cast<int>(frame.bottom - frame.top), 1);
    }
    if (entry->kind == "ComboBox" || entry->kind == "DriveListBox") {
        // A combo box's window height is its closed field plus the list it
        // drops. VB6 ignores a Height too small for the list and still drops
        // eight rows (fewer when it has fewer items; more when the Height
        // leaves room): Height 315 must not open an empty list.
        const auto field = static_cast<int>(SendMessageW(
            entry->hwnd, CB_GETITEMHEIGHT, static_cast<WPARAM>(-1), 0));
        const auto row =
            static_cast<int>(SendMessageW(entry->hwnd, CB_GETITEMHEIGHT, 0, 0));
        if (field > 0 && row > 0) {
            height = std::max(height, field + 6 + 8 * row + 2);
        }
    }
    if (!entry->is_form && entry->is_placed && entry->placed[0] == left &&
        entry->placed[1] == top && entry->placed[2] == width &&
        entry->placed[3] == height) {
        integral_height(*entry);
        return;
    }
    entry->placed[0] = left;
    entry->placed[1] = top;
    entry->placed[2] = width;
    entry->placed[3] = height;
    entry->is_placed = true;
    // A ComboBoxEx window loses the selection of its edit field when it is
    // sized; the control of Visual Basic 6 keeps it.
    const auto selection = entry->kind == "ImageCombo"
                               ? edit_selection(window)
                               : std::optional<std::pair<long, long>>{};
    SetWindowPos(entry->hwnd, nullptr, left, top, width, height,
                 SWP_NOZORDER | SWP_NOACTIVATE);
    if (entry->kind == "Animation") {
        InvalidateRect(entry->hwnd, nullptr, TRUE);  // it draws only its frame
    }
    if (selection) {
        set_edit_selection(window, selection->first, selection->second);
    }
    integral_height(*entry);
}

void Win32Host::integral_height(Entry& entry) const {
    // A list box with IntegralHeight shrinks to whole items; its Height is
    // what it became.
    if (!list_box_kind(entry.kind) || entry.hwnd == nullptr ||
        (GetWindowLongPtrW(entry.hwnd, GWL_STYLE) & LBS_NOINTEGRALHEIGHT) !=
            0) {
        return;
    }
    RECT actual{};
    GetWindowRect(entry.hwnd, &actual);
    entry.bounds.height = static_cast<double>(actual.bottom - actual.top) *
                          1440.0 / static_cast<double>(dpi_y_);
}

void Win32Host::place_fit_form(Entry& form) {
    const auto to_x = [&](const double twips) {
        return static_cast<int>(twips * static_cast<double>(dpi_x_) / 1440.0);
    };
    const auto to_y = [&](const double twips) {
        return static_cast<int>(twips * static_cast<double>(dpi_y_) / 1440.0);
    };
    const int width = std::max(to_x(form.bounds.width), 1);
    const int height = std::max(to_y(form.bounds.height), 1);
    // The menu bar is the only frame a popup window can have.
    const bool menu = GetMenu(form.hwnd) != nullptr;
    RECT frame{0, 0, width, height};
    AdjustWindowRectEx(
        &frame, static_cast<DWORD>(GetWindowLongPtrW(form.hwnd, GWL_STYLE)),
        menu, static_cast<DWORD>(GetWindowLongPtrW(form.hwnd, GWL_EXSTYLE)));
    const int extra_x = (frame.right - frame.left) - width;
    const int extra_y = (frame.bottom - frame.top) - height;
    form.screen_form = form.bounds.width >= 0.6 * fit_width_ &&
                       form.bounds.height >= 0.6 * fit_height_;
    int window_x = 0;
    int window_y = 0;
    int window_width = 0;
    int window_height = 0;
    int new_off_x = 0;
    int new_off_y = 0;
    if (form.screen_form) {
        window_x = screen_x_;
        window_y = screen_y_;
        window_width = screen_width_;
        window_height = screen_height_;
        new_off_x = std::max(0, (screen_width_ - extra_x - width) / 2);
        new_off_y = std::max(0, (screen_height_ - extra_y - height) / 2);
    } else {
        window_width = width + extra_x;
        window_height = height + extra_y;
        window_x = screen_x_ + (screen_width_ - window_width) / 2;
        window_y = screen_y_ + (screen_height_ - window_height) / 2;
    }
    SetWindowPos(form.hwnd, nullptr, window_x, window_y, window_width,
                 window_height, SWP_NOZORDER | SWP_NOACTIVATE);
    if (new_off_x != form.off_x || new_off_y != form.off_y) {
        form.off_x = new_off_x;
        form.off_y = new_off_y;
        // Controls placed straight in the form move with its drawing area.
        for (const auto& [id, child] : windows_) {
            if (child->parent == form.id && !child->is_form &&
                child->hwnd != nullptr) {
                set_bounds(id, child->bounds);
            }
        }
    }
}

bool Win32Host::draw_item(const void* draw_item_struct) {
    const auto& item = *static_cast<const DRAWITEMSTRUCT*>(draw_item_struct);
    if (item.CtlType == ODT_LISTBOX) {
        const auto id = static_cast<WindowId>(reinterpret_cast<std::uintptr_t>(
            GetPropW(item.hwndItem, kIdProperty)));
        const auto* entry = find(id);
        return entry != nullptr && entry->check_list &&
               Win32Support::draw_check_item(*entry, item);
    }
    return draw_button(draw_item_struct);
}

void Win32Host::set_list_checks(const WindowId window,
                                const std::vector<bool>& checks) {
    auto* entry = find(window);
    if (entry == nullptr || !entry->check_list || entry->hwnd == nullptr) {
        return;
    }
    const std::vector<bool> before = std::exchange(entry->checks, checks);
    InvalidateRect(entry->hwnd, nullptr, TRUE);
    for (std::size_t i = 0; i < checks.size(); ++i) {
        if (i < before.size() && before[i] != checks[i]) {
            NotifyWinEvent(EVENT_OBJECT_STATECHANGE, entry->hwnd, OBJID_CLIENT,
                           static_cast<LONG>(i + 1));
        }
    }
}

bool Win32Host::draw_button(const void* draw_item_struct) {
    const auto& item = *static_cast<const DRAWITEMSTRUCT*>(draw_item_struct);
    if (item.CtlType != ODT_BUTTON) {
        return false;
    }
    const auto id = static_cast<WindowId>(
        reinterpret_cast<std::uintptr_t>(GetPropW(item.hwndItem, kIdProperty)));
    const auto* entry = find(id);
    if (entry == nullptr || entry->label_back < 0) {
        return false;
    }
    const auto lighten = [](const COLORREF color, const int percent) {
        const auto mix = [&](const int channel) {
            return std::clamp(channel + (255 - channel) * percent / 100, 0,
                              255);
        };
        const auto darken = [&](const int channel) {
            return std::clamp(channel * (100 + percent) / 100, 0, 255);
        };
        return percent >= 0
                   ? RGB(mix(GetRValue(color)), mix(GetGValue(color)),
                         mix(GetBValue(color)))
                   : RGB(darken(GetRValue(color)), darken(GetGValue(color)),
                         darken(GetBValue(color)));
    };
    const COLORREF back = static_cast<COLORREF>(entry->label_back);
    const bool pressed = (item.itemState & ODS_SELECTED) != 0;
    const bool disabled = (item.itemState & ODS_DISABLED) != 0;
    COLORREF fill = pressed ? lighten(back, 18) : back;
    // Without a text color, the one that reads best on the button.
    const int luminance = (299 * GetRValue(back) + 587 * GetGValue(back) +
                           114 * GetBValue(back)) /
                          1000;
    COLORREF text_color =
        entry->label_fore >= 0
            ? static_cast<COLORREF>(entry->label_fore)
            : (luminance > 140 ? RGB(18, 22, 34) : RGB(255, 255, 255));
    if (disabled) {
        fill = lighten(back, -35);
        text_color = lighten(text_color, -55);
    }
    RECT area = item.rcItem;
    // The parent's color first, so the rounded corners blend in.
    const HBRUSH corner = CreateSolidBrush(
        entry->label_back >= 0 ? lighten(back, -30) : RGB(0, 0, 0));
    FillRect(item.hDC, &area, corner);
    DeleteObject(corner);
    const HBRUSH brush = CreateSolidBrush(fill);
    const HPEN pen = CreatePen(PS_SOLID, 1, lighten(back, 20));
    const HGDIOBJ old_brush = SelectObject(item.hDC, brush);
    const HGDIOBJ old_pen = SelectObject(item.hDC, pen);
    const int radius =
        std::max(6, static_cast<int>(area.bottom - area.top) / 4);
    RoundRect(item.hDC, area.left, area.top, area.right, area.bottom, radius,
              radius);
    SelectObject(item.hDC, old_pen);
    SelectObject(item.hDC, old_brush);
    DeleteObject(pen);
    DeleteObject(brush);
    wchar_t caption[256]{};
    GetWindowTextW(item.hwndItem, caption, 256);
    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC, text_color);
    HFONT button_font = entry->font != nullptr ? entry->font : font_;
    const HGDIOBJ old_font =
        button_font != nullptr ? SelectObject(item.hDC, button_font) : nullptr;
    RECT text_area = area;
    InflateRect(&text_area, -4, -2);
    RECT measured = text_area;
    DrawTextW(item.hDC, caption, -1, &measured,
              DT_CALCRECT | DT_WORDBREAK | DT_CENTER);
    const int spare =
        (text_area.bottom - text_area.top) - (measured.bottom - measured.top);
    if (spare > 0) {
        text_area.top += spare / 2;
    }
    DrawTextW(item.hDC, caption, -1, &text_area,
              DT_WORDBREAK | DT_CENTER | DT_HIDEPREFIX);
    if (old_font != nullptr) {
        SelectObject(item.hDC, old_font);
    }
    return true;
}

WindowId Win32Host::lightweight_at(const WindowId owner, const double x,
                                   const double y, double& origin_x,
                                   double& origin_y) const {
    origin_x = 0.0;
    origin_y = 0.0;
    if (find(owner) == nullptr) {
        return kNoWindow;
    }
    WindowId best = kNoWindow;
    for (const auto& [id, entry] : windows_) {
        if (!entry->lightweight || entry->kind != "Image" || !entry->visible) {
            continue;
        }
        // The Image's corner, measured from the surface it is drawn on.
        double left = entry->bounds.left;
        double top = entry->bounds.top;
        bool on_surface = false;
        bool hidden = false;
        WindowId up = entry->parent;
        while (true) {
            if (up == owner) {
                on_surface = true;
                break;
            }
            const auto* holder = find(up);
            if (holder == nullptr || holder->is_form ||
                holder->kind == "PictureBox") {
                break;
            }
            if (!holder->visible) {
                hidden = true;
                break;
            }
            left += holder->bounds.left;
            top += holder->bounds.top;
            up = holder->parent;
        }
        if (!on_surface || hidden) {
            continue;
        }
        if (x >= left && x < left + entry->bounds.width && y >= top &&
            y < top + entry->bounds.height) {
            best = id;  // later controls are on top
            origin_x = left;
            origin_y = top;
        }
    }
    return best;
}

bool Win32Host::takes_click(const WindowId window) const {
    const auto* entry = find(window);
    if (entry == nullptr) {
        return false;
    }
    const auto& kind = entry->kind;
    return kind == "Form" || kind == "MDIForm" || kind == "PictureBox" ||
           kind == "UserControl" || kind == "OLE" || kind == "Label" ||
           kind == "Image" || kind == "MonthView" || kind == "Animation";
}

void Win32Host::close_all_forms() {
    for (const auto& [id, entry] : windows_) {
        if (entry->is_form && !entry->mdi_child) {
            queue(UiEvent{id, "Close", {}});
        }
    }
}

// The corner button that closes a full-screen program: always on top, never
// the active window, and big enough for a finger.
struct FitSupport {
    static LRESULT CALLBACK close_proc(HWND hwnd, UINT message, WPARAM wparam,
                                       LPARAM lparam) {
        auto* const host = reinterpret_cast<Win32Host*>(
            GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        switch (message) {
            case WM_NCCREATE:
                SetWindowLongPtrW(
                    hwnd, GWLP_USERDATA,
                    reinterpret_cast<LONG_PTR>(
                        reinterpret_cast<const CREATESTRUCTW*>(lparam)
                            ->lpCreateParams));
                break;
            case WM_MOUSEACTIVATE:
                return MA_NOACTIVATE;
            case WM_GETOBJECT:
                if (GetPropW(hwnd, kRoleGiven) == nullptr) {
                    SetPropW(hwnd, kRoleGiven, hwnd);  // once
                    annotate(hwnd, {}, ROLE_SYSTEM_PUSHBUTTON);
                }
                break;
            case WM_LBUTTONUP:
                if (host != nullptr) {
                    host->close_all_forms();
                }
                return 0;
            case WM_PAINT: {
                PAINTSTRUCT paint;
                const HDC dc = BeginPaint(hwnd, &paint);
                RECT area;
                GetClientRect(hwnd, &area);
                const HBRUSH back = CreateSolidBrush(RGB(32, 36, 48));
                FillRect(dc, &area, back);
                DeleteObject(back);
                const HPEN pen = CreatePen(PS_SOLID, 3, RGB(235, 238, 245));
                const HGDIOBJ old = SelectObject(dc, pen);
                const int margin = (area.right - area.left) / 3;
                MoveToEx(dc, margin, margin, nullptr);
                LineTo(dc, area.right - margin, area.bottom - margin);
                MoveToEx(dc, area.right - margin, margin, nullptr);
                LineTo(dc, margin, area.bottom - margin);
                SelectObject(dc, old);
                DeleteObject(pen);
                EndPaint(hwnd, &paint);
                return 0;
            }
            default:
                break;
        }
        return DefWindowProcW(hwnd, message, wparam, lparam);
    }
};

void Win32Host::set_fit(const double reference_width,
                        const double reference_height,
                        const std::string& screen) {
    if (!usable_) {
        return;
    }
    fit_ = true;
    fit_width_ = std::max(reference_width, 1.0);
    fit_height_ = std::max(reference_height, 1.0);
    screen_x_ = 0;
    screen_y_ = 0;
    screen_width_ = 0;
    screen_height_ = 0;
    const auto cross = screen.find('x');
    const int wanted_width =
        cross == std::string::npos ? 0 : std::atoi(screen.c_str());
    const int wanted_height =
        cross == std::string::npos ? 0 : std::atoi(screen.c_str() + cross + 1);
    if (wanted_width > 0 && wanted_height > 0) {
        screen_width_ = wanted_width;
        screen_height_ = wanted_height;
    } else {
        const POINT origin{0, 0};
        MONITORINFO monitor{};
        monitor.cbSize = sizeof(monitor);
        if (GetMonitorInfoW(MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY),
                            &monitor) != FALSE) {
            screen_x_ = monitor.rcMonitor.left;
            screen_y_ = monitor.rcMonitor.top;
            screen_width_ = monitor.rcMonitor.right - monitor.rcMonitor.left;
            screen_height_ = monitor.rcMonitor.bottom - monitor.rcMonitor.top;
        }
    }
    if (screen_width_ <= 0 || screen_height_ <= 0) {
        fit_ = false;
        return;
    }
    // One scale for every window: the reference form just fits the screen.
    const double natural_width = fit_width_ * base_dpi_x_ / 1440.0;
    const double natural_height = fit_height_ * base_dpi_y_ / 1440.0;
    const double scale = std::min(screen_width_ / natural_width,
                                  screen_height_ / natural_height);
    dpi_x_ =
        std::max(1L, std::lround(static_cast<double>(base_dpi_x_) * scale));
    dpi_y_ =
        std::max(1L, std::lround(static_cast<double>(base_dpi_y_) * scale));
    if (font_ != nullptr) {
        DeleteObject(font_);
    }
    font_ = CreateFontW(
        -MulDiv(8, static_cast<int>(dpi_y_), 72), 0, 0, 0, FW_NORMAL, FALSE,
        FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, L"MS Shell Dlg");
    // The close button, in the top right corner of the screen.
    WNDCLASSEXW window_class{};
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = FitSupport::close_proc;
    window_class.hInstance = own_module();
    window_class.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32649));
    window_class.lpszClassName = kCloseClass;
    RegisterClassExW(&window_class);
    const int side = std::max(48, std::min(screen_width_, screen_height_) / 14);
    close_button_ = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_LAYERED,
        kCloseClass, L"Close", WS_POPUP, screen_x_ + screen_width_ - side,
        screen_y_, side, side, nullptr, nullptr, own_module(), this);
    if (close_button_ != nullptr) {
        SetLayeredWindowAttributes(close_button_, 0, 170, LWA_ALPHA);
        ShowWindow(close_button_, SW_SHOWNOACTIVATE);
    }
}

Rect Win32Host::bounds(const WindowId window) const {
    const auto* entry = find(window);
    return entry != nullptr ? entry->bounds : Rect{};
}

void Win32Host::set_visible(const WindowId window, const bool visible) {
    auto* entry = find(window);
    if (entry == nullptr) {
        return;
    }
    entry->visible = visible;
    if (entry->is_menu) {
        WindowId form = entry->parent;
        while (const auto* up = find(form)) {
            if (up->is_form) {
                break;
            }
            form = up->parent;
        }
        refresh_menu_bar(form);
        return;
    }
    if (entry->hwnd != nullptr) {
        // A form shows in its WindowState.
        const int shown = !entry->is_form || entry->mdi_child ? SW_SHOW
                          : entry->window_state == 1          ? SW_SHOWMINIMIZED
                          : entry->window_state == 2          ? SW_SHOWMAXIMIZED
                                                              : SW_SHOW;
        ShowWindow(entry->hwnd, visible ? shown : SW_HIDE);
        if (visible && entry->is_form && !IsWindowVisible(entry->hwnd)) {
            // A process started with a hidden-window request (a build tool
            // starting it) has its first ShowWindow call taken for that
            // request; the second call shows the window.
            ShowWindow(entry->hwnd, shown);
        }
        if (entry->mdi_child) {
            // A hidden child's menus leave the bar, though it stays active.
            refresh_menu_bar(entry->parent);
        }
    }
}

bool Win32Host::visible(const WindowId window) const {
    const auto* entry = find(window);
    return entry != nullptr && entry->visible;
}

void Win32Host::set_border(const WindowId window, const Edge edge) {
    const auto it = windows_.find(window);
    if (it == windows_.end() || it->second->hwnd == nullptr) {
        return;
    }
    const HWND hwnd = it->second->hwnd;
    if (it->second->kind == "Frame") {
        const bool plain = edge == Edge::none;
        if (std::exchange(it->second->plain_frame, plain) != plain) {
            InvalidateRect(hwnd, nullptr, TRUE);
        }
        return;
    }
    const auto put = [hwnd](const int index, const LONG_PTR bit,
                            const bool on) {
        const auto before =
            static_cast<LONG_PTR>(GetWindowLongPtrW(hwnd, index));
        const LONG_PTR style = on ? (before | bit) : (before & ~bit);
        if (style != before) {
            SetWindowLongPtrW(hwnd, index, style);
        }
        return style != before;
    };
    const bool sunken =
        put(GWL_EXSTYLE, WS_EX_CLIENTEDGE, edge == Edge::sunken);
    const bool line = put(GWL_STYLE, WS_BORDER, edge == Edge::line);
    if (!sunken && !line) {
        return;
    }
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE |
                     SWP_FRAMECHANGED);
}

std::string Win32Host::surface_image(const WindowId window) {
    const auto it = windows_.find(window);
    if (it == windows_.end() || it->second->hwnd == nullptr) {
        return {};
    }
    const Entry* entry = ensure_surface(window);
    if (entry == nullptr || entry->surface_dc == nullptr) {
        return {};
    }
    RECT client{};
    GetClientRect(entry->hwnd, &client);
    const int width = std::max(static_cast<int>(client.right), 1);
    const int height = std::max(static_cast<int>(client.bottom), 1);
    // A copy of the client area: a bitmap in use cannot be read directly.
    HDC copy_dc = CreateCompatibleDC(entry->surface_dc);
    HBITMAP copy = CreateCompatibleBitmap(entry->surface_dc, width, height);
    HGDIOBJ old = SelectObject(copy_dc, copy);
    BitBlt(copy_dc, 0, 0, width, height, entry->surface_dc, 0, 0, SRCCOPY);
    SelectObject(copy_dc, old);
    BITMAPINFOHEADER header{};
    header.biSize = sizeof(header);
    header.biWidth = width;
    header.biHeight = height;
    header.biPlanes = 1;
    header.biBitCount = 24;
    header.biCompression = BI_RGB;
    const int stride = ((width * 3) + 3) & ~3;
    std::string pixels(static_cast<std::size_t>(stride) * height, '\0');
    GetDIBits(copy_dc, copy, 0, static_cast<UINT>(height), pixels.data(),
              reinterpret_cast<BITMAPINFO*>(&header), DIB_RGB_COLORS);
    DeleteObject(copy);
    DeleteDC(copy_dc);
    // The resolution of the window, so the picture keeps its size in twips
    // when the program is scaled to the screen.
    header.biXPelsPerMeter =
        static_cast<LONG>(std::lround(dpi_x_ * 10000.0 / 254.0));
    header.biYPelsPerMeter =
        static_cast<LONG>(std::lround(dpi_y_ * 10000.0 / 254.0));
    header.biClrImportant = 0x57464321U;  // "WFC!": the resolution is real
    BITMAPFILEHEADER file{};
    file.bfType = 0x4D42;
    file.bfOffBits = sizeof(file) + sizeof(header);
    file.bfSize = static_cast<DWORD>(file.bfOffBits + pixels.size());
    std::string bytes(reinterpret_cast<const char*>(&file), sizeof(file));
    bytes.append(reinterpret_cast<const char*>(&header), sizeof(header));
    bytes += pixels;
    return bytes;
}

void Win32Host::set_form_style(const WindowId window, const int style) {
    FormFrame frame;
    frame.border_style = style;
    frame.max_button = style == 2;  // as the old fixed frames had it
    set_form_frame(window, frame);
}

void Win32Host::set_form_frame(const WindowId window, const FormFrame& frame) {
    const auto it = windows_.find(window);
    if (it == windows_.end() || it->second->hwnd == nullptr ||
        !it->second->is_form || it->second->mdi_child) {
        return;
    }
    it->second->moveable = frame.moveable;
    if (fit_) {
        return;  // full-screen forms never have a frame
    }
    const HWND hwnd = it->second->hwnd;
    const auto current = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_STYLE));
    DWORD flags =
        WS_CLIPCHILDREN |
        (current & (WS_VISIBLE | WS_MINIMIZE | WS_MAXIMIZE | WS_DISABLED));
    DWORD extended = static_cast<DWORD>(GetWindowLongPtrW(hwnd, GWL_EXSTYLE)) &
                     ~static_cast<DWORD>(WS_EX_TOOLWINDOW |
                                         WS_EX_DLGMODALFRAME | WS_EX_APPWINDOW);
    // The minimize and maximize boxes need the control box.
    const DWORD system = frame.control_box ? WS_SYSMENU : 0U;
    const DWORD boxes =
        frame.control_box
            ? (frame.min_button ? static_cast<DWORD>(WS_MINIMIZEBOX) : 0U) |
                  (frame.max_button ? static_cast<DWORD>(WS_MAXIMIZEBOX) : 0U)
            : 0U;
    // Without a control box and a caption there is no title bar.
    const DWORD title = frame.caption
                            ? static_cast<DWORD>(WS_CAPTION)
                            : static_cast<DWORD>(WS_POPUP | WS_BORDER);
    switch (frame.border_style) {
        case 0:
            flags |= WS_POPUP;
            break;
        case 1:
            flags |= title | system | boxes;
            break;
        case 3:
            flags |= title | system;
            extended |= WS_EX_DLGMODALFRAME;
            break;
        case 4:
            flags |= title | system;
            extended |= WS_EX_TOOLWINDOW;
            break;
        case 5:
            flags |= title | WS_THICKFRAME | system;
            extended |= WS_EX_TOOLWINDOW;
            break;
        default:
            flags |= title | WS_THICKFRAME | system | boxes;
            break;
    }
    // ShowInTaskbar: a window with an owner has no taskbar button unless
    // it asks for one.
    HWND owner = nullptr;
    if (frame.show_in_taskbar) {
        extended |= WS_EX_APPWINDOW;
    } else {
        if (taskbar_owner_ == nullptr) {
            taskbar_owner_ =
                CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 0, 0,
                                nullptr, nullptr, own_module(), nullptr);
        }
        owner = taskbar_owner_;
    }
    SetWindowLongPtrW(hwnd, GWLP_HWNDPARENT, reinterpret_cast<LONG_PTR>(owner));
    SetWindowLongPtrW(hwnd, GWL_STYLE, static_cast<LONG_PTR>(flags));
    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, static_cast<LONG_PTR>(extended));
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE |
                     SWP_FRAMECHANGED);
}

void Win32Host::set_window_state(const WindowId window, const int state) {
    auto* entry = find(window);
    if (entry == nullptr || !entry->is_form || entry->hwnd == nullptr) {
        return;
    }
    entry->window_state = state;
    WINDOWPLACEMENT placement{};
    placement.length = sizeof(placement);
    if (entry->visible && state == 0 && IsIconic(entry->hwnd) != FALSE &&
        GetWindowPlacement(entry->hwnd, &placement) != FALSE) {
        // Minimized from maximized, the system would maximize it again.
        placement.flags &= ~static_cast<UINT>(WPF_RESTORETOMAXIMIZED);
        placement.showCmd = SW_SHOWNORMAL;
        SetWindowPlacement(entry->hwnd, &placement);
        return;
    }
    if (entry->visible) {
        ShowWindow(entry->hwnd, state == 1   ? SW_MINIMIZE
                                : state == 2 ? SW_MAXIMIZE
                                             : SW_RESTORE);
    }
}

void Win32Host::set_edit_options(const WindowId window,
                                 const EditOptions& options) {
    auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr ||
        entry->kind.rfind("TextBox", 0) != 0) {
        return;
    }
    HWND hwnd = entry->hwnd;
    const std::wstring password = widen(options.password_char);
    // A multi-line edit has no password character, as in Visual Basic.
    if (entry->kind == "TextBox") {
        SendMessageW(hwnd, EM_SETPASSWORDCHAR,
                     password.empty() ? 0 : static_cast<WPARAM>(password[0]),
                     0);
    }
    SendMessageW(hwnd, EM_SETLIMITTEXT,
                 static_cast<WPARAM>(std::max(0L, options.max_length)), 0);
    SendMessageW(hwnd, EM_SETREADONLY, options.locked ? TRUE : FALSE, 0);
    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    style = options.hide_selection
                ? style & ~static_cast<LONG_PTR>(ES_NOHIDESEL)
                : style | ES_NOHIDESEL;
    SetWindowLongPtrW(hwnd, GWL_STYLE, style);
    InvalidateRect(hwnd, nullptr, TRUE);
}

namespace {
// The edit control of a text box or a combo box, if it has one.
HWND edit_window(const HWND hwnd, const std::string& kind) {
    if (hwnd == nullptr || kind.rfind("TextBox", 0) == 0) {
        return hwnd;
    }
    if (kind == "ImageCombo") {
        return reinterpret_cast<HWND>(
            SendMessageW(hwnd, CBEM_GETEDITCONTROL, 0, 0));
    }
    return kind.rfind("ComboBox", 0) == 0
               ? FindWindowExW(hwnd, nullptr, L"Edit", nullptr)
               : nullptr;
}
}  // namespace

void Win32Host::set_edit_selection(const WindowId window, const long start,
                                   const long length) {
    const auto* entry = find(window);
    const HWND edit =
        entry != nullptr ? edit_window(entry->hwnd, entry->kind) : nullptr;
    if (edit == nullptr) {
        return;
    }
    SendMessageW(edit, EM_SETSEL, static_cast<WPARAM>(start),
                 static_cast<LPARAM>(start + length));
    SendMessageW(edit, EM_SCROLLCARET, 0, 0);
}

std::optional<std::pair<long, long>> Win32Host::edit_selection(
    const WindowId window) const {
    const auto* entry = find(window);
    const HWND edit =
        entry != nullptr ? edit_window(entry->hwnd, entry->kind) : nullptr;
    if (edit == nullptr) {
        return std::nullopt;
    }
    DWORD first = 0;
    DWORD last = 0;
    SendMessageW(edit, EM_GETSEL, reinterpret_cast<WPARAM>(&first),
                 reinterpret_cast<LPARAM>(&last));
    return std::pair<long, long>{static_cast<long>(first),
                                 static_cast<long>(last - first)};
}

void Win32Host::set_tooltip(const WindowId window, const std::string& text) {
    auto* entry = find(window);
    if (entry == nullptr) {
        return;
    }
    entry->tip = text;
    if (entry->hwnd == nullptr) {
        return;
    }
    if (entry->asked) {
        name_by_tip(*entry);
    }
    if (tooltip_ == nullptr && (text.empty() || !make_tooltip())) {
        return;
    }
    std::wstring wide = widen(text);
    TTTOOLINFOW tool{};
    tool.cbSize = TTTOOLINFOW_V2_SIZE;
    tool.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    tool.hwnd = entry->is_form ? entry->hwnd : GetParent(entry->hwnd);
    tool.uId = reinterpret_cast<UINT_PTR>(entry->hwnd);
    tool.lpszText = wide.data();
    SendMessageW(tooltip_, TTM_DELTOOLW, 0, reinterpret_cast<LPARAM>(&tool));
    if (!text.empty()) {
        SendMessageW(tooltip_, TTM_ADDTOOLW, 0,
                     reinterpret_cast<LPARAM>(&tool));
    }
}

bool Win32Host::make_tooltip() {
    if (tooltip_ == nullptr) {
        tooltip_ = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr,
                                   WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                                   CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                                   CW_USEDEFAULT, nullptr, nullptr,
                                   own_module(), nullptr);
    }
    return tooltip_ != nullptr;
}

void Win32Host::set_mouse_pointer(const WindowId window, const long pointer,
                                  const long picture) {
    auto* entry = find(window);
    if (entry == nullptr) {
        return;
    }
    entry->mouse_pointer = pointer;
    entry->mouse_icon = picture;
}

bool Win32Host::apply_cursor(HWND__* hwnd) {
    const auto id = static_cast<WindowId>(
        reinterpret_cast<std::uintptr_t>(GetPropW(hwnd, kIdProperty)));
    const auto* entry = find(id);
    if (entry == nullptr) {
        return false;
    }
    // Screen.MousePointer, while not 0, is shown over every window.
    const long pointer =
        screen_pointer_ != 0 ? screen_pointer_ : entry->mouse_pointer;
    if (pointer == 0) {
        return false;
    }
    if (pointer == 99) {
        const auto found = pictures_.find(entry->mouse_icon);
        if (found == pictures_.end()) {
            return false;
        }
        auto* picture = static_cast<IPicture*>(found->second);
        SHORT type = PICTYPE_NONE;
        OLE_HANDLE handle = 0;
        if (FAILED(picture->get_Type(&type)) || type != PICTYPE_ICON ||
            FAILED(picture->get_Handle(&handle))) {
            return false;
        }
        SetCursor(reinterpret_cast<HCURSOR>(static_cast<UINT_PTR>(handle)));
        return true;
    }
    // MousePointerConstants 1 to 15, in order: the IDC_ resource numbers
    // (arrow, cross, I-beam, icon, size, size NE-SW, N-S, NW-SE, W-E, up
    // arrow, hourglass, no drop, arrow and hourglass, help, size all).
    static constexpr WORD kCursors[] = {32512, 32515, 32513, 32641, 32646,
                                        32643, 32645, 32642, 32644, 32516,
                                        32514, 32648, 32650, 32651, 32646};
    if (pointer < 1 || pointer > 15) {
        return false;
    }
    SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(kCursors[pointer - 1])));
    return true;
}

void Win32Host::set_right_to_left(const WindowId window,
                                  const bool right_to_left) {
    const auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr) {
        return;
    }
    // The styles a bidirectional Windows gives VB6's controls; positions
    // are not mirrored, as in VB6 (REQ-0112).
    constexpr LONG_PTR kBidi =
        WS_EX_RTLREADING | WS_EX_RIGHT | WS_EX_LEFTSCROLLBAR;
    const LONG_PTR before = GetWindowLongPtrW(entry->hwnd, GWL_EXSTYLE);
    const LONG_PTR after = right_to_left ? (before | kBidi) : (before & ~kBidi);
    if (after == before) {
        return;
    }
    SetWindowLongPtrW(entry->hwnd, GWL_EXSTYLE, after);
    SetWindowPos(entry->hwnd, nullptr, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE |
                     SWP_FRAMECHANGED);
    InvalidateRect(entry->hwnd, nullptr, TRUE);
}

void Win32Host::set_screen_pointer(const long pointer) {
    if (screen_pointer_ == pointer) {
        return;
    }
    screen_pointer_ = pointer;
    // At once, as in VB6: a program shows the hourglass and then works
    // without waiting for input, so no WM_SETCURSOR would come.
    POINT at{};
    GetCursorPos(&at);
    const HWND under = WindowFromPoint(at);
    if (under == nullptr ||
        GetWindowThreadProcessId(under, nullptr) != GetCurrentThreadId()) {
        return;
    }
    const auto hit = static_cast<WORD>(
        SendMessageW(under, WM_NCHITTEST, 0, MAKELPARAM(at.x, at.y)));
    SendMessageW(under, WM_SETCURSOR, reinterpret_cast<WPARAM>(under),
                 MAKELPARAM(hit, WM_MOUSEMOVE));
}

void Win32Host::set_z_order(const WindowId window, const bool front) {
    const auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr) {
        return;
    }
    SetWindowPos(entry->hwnd, front ? HWND_TOP : HWND_BOTTOM, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

void Win32Host::set_mnemonic(const WindowId window, const bool mnemonic) {
    const auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr || entry->kind != "Label") {
        return;
    }
    LONG_PTR style = GetWindowLongPtrW(entry->hwnd, GWL_STYLE);
    style = mnemonic ? style & ~static_cast<LONG_PTR>(SS_NOPREFIX)
                     : style | SS_NOPREFIX;
    SetWindowLongPtrW(entry->hwnd, GWL_STYLE, style);
    InvalidateRect(entry->hwnd, nullptr, TRUE);
}

std::optional<FormPlace> Win32Host::form_place(const WindowId window) const {
    const auto* entry = find(window);
    if (entry == nullptr || !entry->is_form || entry->hwnd == nullptr) {
        return std::nullopt;
    }
    if (fit_ && !entry->mdi_child) {
        // Scaled to the screen, a form has no frame and the size it asks for.
        FormPlace place;
        place.window = entry->bounds;
        place.client_width = entry->bounds.width;
        place.client_height = entry->bounds.height;
        place.state = entry->window_state;
        return place;
    }
    RECT outer{};
    RECT inner{};
    GetWindowRect(entry->hwnd, &outer);
    GetClientRect(entry->hwnd, &inner);
    if (entry->mdi_child) {
        MapWindowPoints(nullptr, GetParent(entry->hwnd),
                        reinterpret_cast<POINT*>(&outer), 2);
    }
    const auto x = [this](const LONG pixels) {
        return static_cast<double>(pixels) * 1440.0 /
               static_cast<double>(dpi_x_);
    };
    const auto y = [this](const LONG pixels) {
        return static_cast<double>(pixels) * 1440.0 /
               static_cast<double>(dpi_y_);
    };
    FormPlace place;
    place.window =
        Rect{x(outer.left), y(outer.top), x(outer.right - outer.left),
             y(outer.bottom - outer.top)};
    place.client_width = x(inner.right);
    place.client_height = y(inner.bottom);
    RECT frame{0, 0, 1000, 1000};
    AdjustWindowRectEx(
        &frame, static_cast<DWORD>(GetWindowLongPtrW(entry->hwnd, GWL_STYLE)),
        GetMenu(entry->hwnd) != nullptr,
        static_cast<DWORD>(GetWindowLongPtrW(entry->hwnd, GWL_EXSTYLE)));
    place.frame_width = x(frame.right - frame.left - 1000);
    place.frame_height = y(frame.bottom - frame.top - 1000);
    place.state = IsIconic(entry->hwnd) != FALSE   ? 1
                  : IsZoomed(entry->hwnd) != FALSE ? 2
                                                   : 0;
    return place;
}

void Win32Host::set_mdi_client(const WindowId window, const Rect& area) {
    auto* entry = find(window);
    if (entry == nullptr || entry->client == nullptr) {
        return;
    }
    const auto to_x = [this](const double twips) {
        return static_cast<LONG>(
            std::lround(twips * static_cast<double>(dpi_x_) / 1440.0));
    };
    const auto to_y = [this](const double twips) {
        return static_cast<LONG>(
            std::lround(twips * static_cast<double>(dpi_y_) / 1440.0));
    };
    RECT whole{};
    GetClientRect(entry->hwnd, &whole);
    const LONG left = to_x(area.left);
    const LONG top = to_y(area.top);
    const LONG width = to_x(area.width);
    const LONG height = to_y(area.height);
    entry->client_edges =
        RECT{left, top, std::max<LONG>(whole.right - left - width, 0L),
             std::max<LONG>(whole.bottom - top - height, 0L)};
    MoveWindow(entry->client, left, top, width, height, TRUE);
}

std::optional<std::pair<double, double>> Win32Host::center_form(
    const WindowId window, const int position) {
    auto* entry = find(window);
    if (entry == nullptr || !entry->is_form || entry->mdi_child ||
        entry->hwnd == nullptr || fit_ || (position != 1 && position != 2)) {
        return std::nullopt;
    }
    RECT own{};
    GetWindowRect(entry->hwnd, &own);
    RECT area{};
    const HWND owner = GetWindow(entry->hwnd, GW_OWNER);
    if (position == 1 && owner != nullptr && owner != taskbar_owner_ &&
        IsWindowVisible(owner) != FALSE) {
        GetWindowRect(owner, &area);
    } else {
        MONITORINFO monitor{};
        monitor.cbSize = sizeof(monitor);
        GetMonitorInfoW(
            MonitorFromWindow(entry->hwnd, MONITOR_DEFAULTTOPRIMARY), &monitor);
        area = monitor.rcWork;
    }
    const int width = own.right - own.left;
    const int height = own.bottom - own.top;
    const int left = area.left + ((area.right - area.left) - width) / 2;
    const int top = area.top + ((area.bottom - area.top) - height) / 2;
    SetWindowPos(entry->hwnd, nullptr, left, top, 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    entry->placed[0] = left;
    entry->placed[1] = top;
    const double x =
        static_cast<double>(left) * 1440.0 / static_cast<double>(dpi_x_);
    const double y =
        static_cast<double>(top) * 1440.0 / static_cast<double>(dpi_y_);
    entry->bounds.left = x;
    entry->bounds.top = y;
    return std::pair{x, y};
}

bool Win32Host::screen_metric(const long index, long& value) const {
    if (!fit_) {
        return false;
    }
    switch (index) {
        case 0:
            value = screen_width_;
            return true;
        case 1:
            value = screen_height_;
            return true;
        case 2:
            value = dpi_x_;
            return true;
        case 3:
            value = dpi_y_;
            return true;
        default:
            return false;
    }
}

void Win32Host::set_alignment(const WindowId window, const int alignment) {
    const auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr || entry->kind != "Label") {
        return;
    }
    auto style =
        static_cast<LONG_PTR>(GetWindowLongPtrW(entry->hwnd, GWL_STYLE));
    const LONG_PTR mode = alignment == 2   ? SS_CENTER
                          : alignment == 1 ? SS_RIGHT
                                           : SS_LEFT;
    const auto changed = (style & ~static_cast<LONG_PTR>(SS_TYPEMASK)) | mode;
    if (changed == style) {
        return;
    }
    SetWindowLongPtrW(entry->hwnd, GWL_STYLE, changed);
    InvalidateRect(entry->hwnd, nullptr, TRUE);
}

void Win32Host::set_font(const WindowId window, const FontSpec& font) {
    auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr || entry->is_form) {
        return;
    }
    if (entry->font != nullptr && entry->font_dpi == dpi_y_ &&
        entry->font_spec.name == font.name &&
        entry->font_spec.size == font.size &&
        entry->font_spec.bold == font.bold &&
        entry->font_spec.italic == font.italic &&
        entry->font_spec.underline == font.underline &&
        entry->font_spec.strikethrough == font.strikethrough) {
        return;
    }
    HFONT created = CreateFontW(
        -static_cast<int>(
            std::lround(font.size * static_cast<double>(dpi_y_) / 72.0)),
        0, 0, 0, font.bold ? FW_BOLD : FW_NORMAL, font.italic ? TRUE : FALSE,
        font.underline ? TRUE : FALSE, font.strikethrough ? TRUE : FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, widen(font.name).c_str());
    if (created == nullptr) {
        return;
    }
    SendMessageW(entry->hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(created),
                 TRUE);
    if (entry->font != nullptr) {
        DeleteObject(entry->font);
    }
    entry->font = created;
    if (entry->check_list) {
        Win32Support::fit_check_items(*entry, created);
    }
    entry->font_spec = font;
    entry->font_dpi = dpi_y_;
    InvalidateRect(entry->hwnd, nullptr, TRUE);
}

void Win32Host::set_label_style(const WindowId window, const long fore,
                                const long back, const bool transparent) {
    const auto it = windows_.find(window);
    if (it == windows_.end() || it->second->hwnd == nullptr) {
        return;
    }
    Entry& entry = *it->second;
    const bool same = entry.label_fore == fore && entry.label_back == back &&
                      entry.label_transparent == transparent;
    entry.label_fore = fore;
    entry.label_back = back;
    entry.label_transparent = transparent;
    if (entry.kind == "CommandButton" && back >= 0) {
        // A colored button is drawn by the host (flat, in its colors).
        auto button_style =
            static_cast<LONG_PTR>(GetWindowLongPtrW(entry.hwnd, GWL_STYLE));
        button_style =
            (button_style & ~static_cast<LONG_PTR>(BS_TYPEMASK)) | BS_OWNERDRAW;
        SetWindowLongPtrW(entry.hwnd, GWL_STYLE, button_style);
    } else if (entry.kind == "Frame" || entry.kind == "CheckBox" ||
               entry.kind == "OptionButton") {
        // Visual styles ignore the text color.
        SetWindowTheme(entry.hwnd, L"", L"");
    }
    auto style =
        static_cast<LONG_PTR>(GetWindowLongPtrW(entry.hwnd, GWL_EXSTYLE));
    style = transparent ? (style | WS_EX_TRANSPARENT)
                        : (style & ~static_cast<LONG_PTR>(WS_EX_TRANSPARENT));
    SetWindowLongPtrW(entry.hwnd, GWL_EXSTYLE, style);
    if (HWND parent = GetParent(entry.hwnd)) {
        RECT area;
        GetWindowRect(entry.hwnd, &area);
        MapWindowPoints(nullptr, parent, reinterpret_cast<POINT*>(&area), 2);
        const auto* surface = find(own_id(parent));
        if (surface == nullptr || !surface->paints) {
            InvalidateRect(parent, &area, TRUE);
        } else if (!same || transparent) {
            // Its Paint is not raised for the text or the colors of a label.
            show_surface(*surface, &area);
        }
    }
    InvalidateRect(entry.hwnd, nullptr, TRUE);
}

HBRUSH Win32Host::label_brush(HWND label, HDC dc) {
    auto id = static_cast<WindowId>(
        reinterpret_cast<std::uintptr_t>(GetPropW(label, kIdProperty)));
    if (id == kNoWindow) {
        // The edit or list inside a combo box answers for the combo box.
        id = static_cast<WindowId>(reinterpret_cast<std::uintptr_t>(
            GetPropW(GetParent(label), kIdProperty)));
    }
    const auto* entry = find(id);
    if (entry == nullptr || entry->is_form) {
        return nullptr;
    }
    if (entry->label_fore >= 0) {
        SetTextColor(dc, static_cast<COLORREF>(entry->label_fore));
    }
    if (entry->label_transparent && entry->kind != "TextBox" &&
        entry->kind != "Animation" &&  // it shows its BackColor
        entry->kind.rfind("TextBox:", 0) != 0) {
        SetBkMode(dc, TRANSPARENT);
        return static_cast<HBRUSH>(GetStockObject(NULL_BRUSH));
    }
    if (entry->label_back < 0) {
        if (entry->label_fore < 0) {
            return nullptr;
        }
        // A text color alone: the control keeps its system background, or
        // Windows would draw the text in its own color again.
        const bool input = entry->kind.rfind("TextBox", 0) == 0 ||
                           entry->kind == "ListBox" ||
                           entry->kind == "ComboBox";
        const int system_color = input ? COLOR_WINDOW : COLOR_BTNFACE;
        SetBkColor(dc, GetSysColor(system_color));
        return GetSysColorBrush(system_color);
    }
    SetBkColor(dc, static_cast<COLORREF>(entry->label_back));
    auto& brush = label_brushes_[entry->label_back];
    if (brush == nullptr) {
        brush = CreateSolidBrush(static_cast<COLORREF>(entry->label_back));
    }
    return brush;
}

void Win32Host::set_enabled(const WindowId window, const bool enabled) {
    auto* entry = find(window);
    if (entry == nullptr) {
        return;
    }
    // (Every change of a menu makes the whole bar again.)
    const bool same = entry->enabled == enabled;
    entry->enabled = enabled;
    if (entry->is_menu && same) {
        return;
    }
    if (entry->is_menu) {
        WindowId form = entry->parent;
        while (const auto* up = find(form)) {
            if (up->is_form) {
                break;
            }
            form = up->parent;
        }
        refresh_menu_bar(form);
    } else if (entry->hwnd != nullptr) {
        EnableWindow(entry->hwnd, enabled ? TRUE : FALSE);
    }
}

bool Win32Host::enabled(const WindowId window) const {
    const auto* entry = find(window);
    return entry != nullptr && entry->enabled;
}

void Win32Host::set_text(const WindowId window, const std::string& text) {
    auto* entry = find(window);
    if (entry == nullptr) {
        return;
    }
    const bool same = entry->caption == text;
    entry->caption = text;
    if (entry->is_menu && same) {
        return;
    }
    if (entry->is_menu) {
        WindowId form = entry->parent;
        while (const auto* up = find(form)) {
            if (up->is_form) {
                break;
            }
            form = up->parent;
        }
        refresh_menu_bar(form);
    } else if (entry->hwnd != nullptr) {
        SetWindowTextW(entry->hwnd, widen(text).c_str());
        if (entry->asked) {
            name_by_tip(*entry);
        }
    }
}

std::string Win32Host::text(const WindowId window) const {
    const auto* entry = find(window);
    if (entry == nullptr) {
        return {};
    }
    if (entry->hwnd == nullptr) {
        return entry->caption;
    }
    const int length = GetWindowTextLengthW(entry->hwnd);
    std::wstring buffer(static_cast<std::size_t>(length) + 1U, L'\0');
    const int copied = GetWindowTextW(entry->hwnd, buffer.data(), length + 1);
    buffer.resize(static_cast<std::size_t>(std::max(copied, 0)));
    return narrow(buffer);
}

void Win32Host::set_items(const WindowId window,
                          const std::vector<std::string>& items) {
    const auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr) {
        return;
    }
    const bool list = list_box_kind(entry->kind);
    // Filling the list again keeps its scroll position (TopIndex).
    const long top = top_index(window).value_or(0);
    SendMessageW(entry->hwnd, list ? LB_RESETCONTENT : CB_RESETCONTENT, 0, 0);
    for (const auto& item : items) {
        SendMessageW(entry->hwnd, list ? LB_ADDSTRING : CB_ADDSTRING, 0,
                     reinterpret_cast<LPARAM>(widen(item).c_str()));
    }
    if (top > 0) {
        set_top_index(window, top);
    }
}

std::optional<long> Win32Host::top_index(const WindowId window) const {
    const auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr) {
        return std::nullopt;
    }
    return static_cast<long>(SendMessageW(
        entry->hwnd,
        list_box_kind(entry->kind) ? LB_GETTOPINDEX : CB_GETTOPINDEX, 0, 0));
}

void Win32Host::set_top_index(const WindowId window, const long index) {
    const auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr) {
        return;
    }
    SendMessageW(entry->hwnd,
                 list_box_kind(entry->kind) ? LB_SETTOPINDEX : CB_SETTOPINDEX,
                 static_cast<WPARAM>(index), 0);
}

void Win32Host::set_selection(const WindowId window, const long index) {
    const auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr) {
        return;
    }
    SendMessageW(entry->hwnd,
                 list_box_kind(entry->kind) ? LB_SETCURSEL : CB_SETCURSEL,
                 static_cast<WPARAM>(index), 0);
}

long Win32Host::selection(const WindowId window) const {
    const auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr) {
        return -1;
    }
    return static_cast<long>(SendMessageW(
        entry->hwnd, list_box_kind(entry->kind) ? LB_GETCURSEL : CB_GETCURSEL,
        0, 0));
}

void Win32Host::set_value(const WindowId window, const long value) {
    auto* entry = find(window);
    if (entry == nullptr) {
        return;
    }
    const bool same = entry->checked == (value != 0);
    entry->checked = value != 0;
    if (entry->is_menu && same) {
        return;
    }
    if (entry->is_menu) {
        WindowId form = entry->parent;
        while (const auto* up = find(form)) {
            if (up->is_form) {
                break;
            }
            form = up->parent;
        }
        refresh_menu_bar(form);
    } else if (entry->hwnd != nullptr) {
        SendMessageW(entry->hwnd, BM_SETCHECK,
                     value != 0 ? BST_CHECKED : BST_UNCHECKED, 0);
    }
}

void Win32Host::set_scroll(const WindowId window, const long minimum,
                           const long maximum, const long value,
                           const long small_change, const long large_change) {
    static_cast<void>(small_change);
    const auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr) {
        return;
    }
    SCROLLINFO info{};
    info.cbSize = sizeof(info);
    info.fMask = SIF_ALL;
    info.nMin = static_cast<int>(std::min(minimum, maximum));
    const int page = static_cast<int>(std::max(large_change, 1L));
    info.nPage = static_cast<UINT>(page);
    // A scroll bar's largest position is nMax - nPage + 1.
    info.nMax = static_cast<int>(std::max(minimum, maximum)) + page - 1;
    info.nPos = static_cast<int>(value);
    SetScrollInfo(entry->hwnd, SB_CTL, &info, TRUE);
}

void Win32Host::set_flat_bar(const WindowId window, const bool horizontal,
                             const long appearance, const long arrows) {
    if (const auto* entry = find(window); entry != nullptr &&
                                          entry->hwnd != nullptr &&
                                          entry->kind.rfind("Flat", 0) == 0) {
        SendMessageW(entry->hwnd, kFlatBarLook, MAKEWPARAM(appearance, arrows),
                     horizontal ? 1 : 0);
    }
}

namespace {

[[nodiscard]] COLORREF to_colorref(const long color) {
    // 0x00BBGGRR is already a COLORREF.
    return static_cast<COLORREF>(color & 0xFFFFFFL);
}

}  // namespace

Win32Host::Entry* Win32Host::ensure_surface(const WindowId window) {
    auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr) {
        return nullptr;
    }
    RECT client{};
    GetClientRect(entry->hwnd, &client);
    const int width = std::max(static_cast<int>(client.right), 1);
    const int height = std::max(static_cast<int>(client.bottom), 1);
    if (entry->surface_dc != nullptr && entry->surface_width >= width &&
        entry->surface_height >= height) {
        return entry;
    }
    // (Re)create at least as large as the client area, keeping the contents.
    const int new_width = std::max(width, entry->surface_width);
    const int new_height = std::max(height, entry->surface_height);
    HDC screen = GetDC(entry->hwnd);
    HDC memory = CreateCompatibleDC(screen);
    HBITMAP bitmap = CreateCompatibleBitmap(screen, new_width, new_height);
    ReleaseDC(entry->hwnd, screen);
    HGDIOBJ previous = SelectObject(memory, bitmap);
    static_cast<void>(previous);
    HBRUSH background =
        CreateSolidBrush(to_colorref(entry->surface_background));
    RECT whole{0, 0, new_width, new_height};
    FillRect(memory, &whole, background);
    DeleteObject(background);
    if (entry->surface_dc != nullptr) {
        BitBlt(memory, 0, 0, entry->surface_width, entry->surface_height,
               entry->surface_dc, 0, 0, SRCCOPY);
        DeleteDC(entry->surface_dc);
        DeleteObject(entry->surface_bitmap);
    }
    entry->surface_dc = memory;
    entry->surface_bitmap = bitmap;
    entry->surface_width = new_width;
    entry->surface_height = new_height;
    return entry;
}

bool Win32Host::paint_surface(HWND__* hwnd, HDC__* target,
                              const tagRECT* area) {
    const WindowId window = Win32Support::id_of(hwnd);
    auto* entry = find(window);
    if (entry == nullptr) {
        return false;
    }
    RECT client{};
    GetClientRect(hwnd, &client);
    if (entry->surface_dc == nullptr) {
        if (entry->is_form) {
            return false;  // the window class has a background
        }
        HBRUSH background =
            CreateSolidBrush(to_colorref(entry->surface_background));
        FillRect(target, area != nullptr ? area : &client, background);
        DeleteObject(background);
        return true;
    }
    if (client.right > entry->surface_width ||
        client.bottom > entry->surface_height) {
        // The window grew since the last drawing: the new part is empty.
        HBRUSH background =
            CreateSolidBrush(to_colorref(entry->surface_background));
        const RECT right{entry->surface_width, 0, client.right, client.bottom};
        const RECT below{0, entry->surface_height, client.right, client.bottom};
        for (const RECT& added : {right, below}) {
            if (IsRectEmpty(&added) == FALSE) {
                FillRect(target, &added, background);
            }
        }
        DeleteObject(background);
    }
    client.right = std::min<LONG>(client.right, entry->surface_width);
    client.bottom = std::min<LONG>(client.bottom, entry->surface_height);
    RECT copy = client;
    if (area != nullptr && IntersectRect(&copy, &client, area) == FALSE) {
        return true;  // nothing of the surface needs painting
    }
    BitBlt(target, copy.left, copy.top, copy.right - copy.left,
           copy.bottom - copy.top, entry->surface_dc, copy.left, copy.top,
           SRCCOPY);
    return true;
}

const Win32Host::Entry* Win32Host::surface_around(const Entry& control) const {
    const auto* around = find(control.parent);
    while (around != nullptr && !around->is_form &&
           around->kind != "PictureBox" && around->kind != "UserControl") {
        around = find(around->parent);
    }
    return around;
}

void Win32Host::paint_frame(const Entry& frame, HDC__* target) {
    RECT client{};
    GetClientRect(frame.hwnd, &client);
    const COLORREF back = frame.label_back >= 0
                              ? static_cast<COLORREF>(frame.label_back)
                              : GetSysColor(COLOR_BTNFACE);
    HBRUSH background = CreateSolidBrush(back);
    FillRect(target, &client, background);
    DeleteObject(background);
    const auto* surface = surface_around(frame);
    if (surface == nullptr || surface->surface_dc == nullptr) {
        return;
    }
    POINT origin{0, 0};
    MapWindowPoints(frame.hwnd, surface->hwnd, &origin, 1);
    for (const auto& [id, inside] : windows_) {
        if (!inside->lightweight || inside->parent != frame.id ||
            inside->kind == "Timer") {
            continue;
        }
        RECT area = client;  // (a Line may be thicker than its bounds)
        if (inside->kind != "Line" && inside->bounds.width > 0.0 &&
            inside->bounds.height > 0.0) {
            const auto pixels = [](const double twips, const int dpi) {
                return static_cast<LONG>(
                    std::lround(twips * static_cast<double>(dpi) / 1440.0));
            };
            const Rect& bounds = inside->bounds;
            area = RECT{pixels(bounds.left, dpi_x_), pixels(bounds.top, dpi_y_),
                        pixels(bounds.left + bounds.width, dpi_x_),
                        pixels(bounds.top + bounds.height, dpi_y_)};
            InflateRect(&area, 2, 2);  // half of a border lies outside
        }
        const RECT held{-origin.x, -origin.y, surface->surface_width - origin.x,
                        surface->surface_height - origin.y};
        RECT shown{};
        if (IntersectRect(&shown, &area, &client) == FALSE ||
            IntersectRect(&shown, &shown, &held) == FALSE) {
            continue;
        }
        const int width = shown.right - shown.left;
        const int height = shown.bottom - shown.top;
        // The surface's own background is not part of the control.
        GdiTransparentBlt(target, shown.left, shown.top, width, height,
                          surface->surface_dc, shown.left + origin.x,
                          shown.top + origin.y, width, height,
                          to_colorref(surface->surface_background));
    }
}

void Win32Host::invalidate_frames(const Entry& surface, const RECT& area) {
    for (const auto& [id, inside] : windows_) {
        if (!inside->lightweight || inside->kind == "Timer") {
            continue;
        }
        const auto* frame = find(inside->parent);
        if (frame == nullptr || frame->kind != "Frame" ||
            frame->hwnd == nullptr || surface_around(*frame) != &surface) {
            continue;
        }
        RECT touched = area;
        MapWindowPoints(surface.hwnd, frame->hwnd,
                        reinterpret_cast<POINT*>(&touched), 2);
        InvalidateRect(frame->hwnd, &touched, TRUE);
    }
}

std::optional<long> Win32Host::message_box(const WindowId owner,
                                           const std::string& text,
                                           const std::string& title,
                                           const long style) {
    const auto* entry = find(owner);
    HWND parent = entry != nullptr ? entry->hwnd : nullptr;
    // VB's button, icon, default-button and modality bits are MB_* values.
    const int result =
        MessageBoxW(parent, widen(text).c_str(), widen(title).c_str(),
                    static_cast<UINT>(style) | MB_SETFOREGROUND);
    return static_cast<long>(result);
}

namespace {

struct InputDialog {
    std::wstring prompt;
    std::wstring initial;
    std::wstring result;
    bool accepted{false};
    bool done{false};
    HWND edit{nullptr};
};

constexpr int kEditId = 101;

LRESULT CALLBACK input_proc(HWND hwnd, UINT message, WPARAM wparam,
                            LPARAM lparam) {
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lparam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                          reinterpret_cast<LONG_PTR>(create->lpCreateParams));
    }
    auto* dialog =
        reinterpret_cast<InputDialog*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (dialog == nullptr) {
        return DefWindowProcW(hwnd, message, wparam, lparam);
    }
    if (message == WM_COMMAND) {
        const int id = LOWORD(wparam);
        if (id == IDOK || id == IDCANCEL) {
            if (id == IDOK) {
                const int length = GetWindowTextLengthW(dialog->edit);
                std::wstring text(static_cast<std::size_t>(length) + 1U, L'\0');
                GetWindowTextW(dialog->edit, text.data(), length + 1);
                text.resize(static_cast<std::size_t>(length));
                dialog->result = text;
                dialog->accepted = true;
            }
            dialog->done = true;
            return 0;
        }
    } else if (message == WM_CLOSE) {
        dialog->done = true;
        return 0;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

}  // namespace

std::optional<std::string> Win32Host::input_box(const WindowId owner,
                                                const std::string& prompt,
                                                const std::string& title,
                                                const std::string& initial,
                                                bool& supported) {
    supported = true;
    static const bool registered = [] {
        WNDCLASSEXW window_class{};
        window_class.cbSize = sizeof(window_class);
        window_class.lpfnWndProc = input_proc;
        window_class.hInstance = own_module();
        window_class.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
        window_class.hbrBackground =
            reinterpret_cast<HBRUSH>(static_cast<INT_PTR>(COLOR_BTNFACE + 1));
        window_class.lpszClassName = kInputClass;
        return RegisterClassExW(&window_class) != 0;
    }();
    if (!registered) {
        supported = false;
        return std::nullopt;
    }
    InputDialog dialog;
    dialog.prompt = widen(prompt);
    dialog.initial = widen(initial);
    const auto* entry = find(owner);
    HWND parent = entry != nullptr ? entry->hwnd : nullptr;
    const HINSTANCE instance = own_module();
    const int width = 420;
    const int height = 190;
    const int x = (GetSystemMetrics(SM_CXSCREEN) - width) / 2;
    const int y = (GetSystemMetrics(SM_CYSCREEN) - height) / 2;
    HWND window = CreateWindowExW(
        WS_EX_DLGMODALFRAME | WS_EX_TOPMOST, kInputClass, widen(title).c_str(),
        WS_POPUP | WS_CAPTION | WS_SYSMENU, x, y, width, height, parent,
        nullptr, instance, &dialog);
    if (window == nullptr) {
        supported = false;
        return std::nullopt;
    }
    const auto child = [&](const wchar_t* cls, const wchar_t* text, DWORD style,
                           const int cx, const int cy, const int cw,
                           const int ch, const int id) {
        HWND control = CreateWindowExW(
            0, cls, text, style | WS_CHILD | WS_VISIBLE, cx, cy, cw, ch, window,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance,
            nullptr);
        if (font_ != nullptr) {
            SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font_),
                         TRUE);
        }
        return control;
    };
    child(L"STATIC", dialog.prompt.c_str(), SS_LEFT, 12, 10, 390, 60, 100);
    dialog.edit = child(L"EDIT", dialog.initial.c_str(),
                        ES_AUTOHSCROLL | WS_TABSTOP | WS_BORDER, 12, 80, 390,
                        24, kEditId);
    child(L"BUTTON", L"OK", BS_DEFPUSHBUTTON | WS_TABSTOP, 220, 118, 85, 26,
          IDOK);
    child(L"BUTTON", L"Cancel", BS_PUSHBUTTON | WS_TABSTOP, 317, 118, 85, 26,
          IDCANCEL);
    ShowWindow(window, SW_SHOW);
    SetForegroundWindow(window);
    SetFocus(dialog.edit);
    SendMessageW(dialog.edit, EM_SETSEL, 0, -1);
    if (parent != nullptr) {
        EnableWindow(parent, FALSE);
    }
    MSG message;
    while (!dialog.done && GetMessageW(&message, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(window, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    if (parent != nullptr) {
        EnableWindow(parent, TRUE);
    }
    DestroyWindow(window);
    if (!dialog.accepted) {
        return std::nullopt;
    }
    return narrow(dialog.result);
}

bool Win32Host::send_key(const long code, const long shift, const long ascii) {
    std::vector<INPUT> inputs;
    const auto key = [&](const WORD virtual_key, const bool down) {
        INPUT input{};
        input.type = INPUT_KEYBOARD;
        input.ki.wVk = virtual_key;
        input.ki.dwFlags = down ? 0U : KEYEVENTF_KEYUP;
        inputs.push_back(input);
    };
    if ((shift & 1) != 0) {
        key(VK_SHIFT, true);
    }
    if ((shift & 2) != 0) {
        key(VK_CONTROL, true);
    }
    if ((shift & 4) != 0) {
        key(VK_MENU, true);
    }
    key(static_cast<WORD>(code), true);
    key(static_cast<WORD>(code), false);
    if ((shift & 4) != 0) {
        key(VK_MENU, false);
    }
    if ((shift & 2) != 0) {
        key(VK_CONTROL, false);
    }
    if ((shift & 1) != 0) {
        key(VK_SHIFT, false);
    }
    static_cast<void>(ascii);
    const UINT sent = SendInput(static_cast<UINT>(inputs.size()), inputs.data(),
                                sizeof(INPUT));
    pump();
    return sent == inputs.size();
}

void* Win32Host::activex_object(const WindowId window) {
    const auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr ||
        Win32Support::atl_get_control == nullptr) {
        return nullptr;
    }
    IUnknown* object = nullptr;
    if (FAILED(Win32Support::atl_get_control(entry->hwnd, &object))) {
        return nullptr;
    }
    return object;  // AtlAxGetControl added the reference
}

void Win32Host::begin_drag(const WindowId window) {
    // A control without a window of its own is dragged by the window it is
    // drawn on.
    const auto* entry = find(window);
    while (entry != nullptr && entry->hwnd == nullptr) {
        entry = find(entry->parent);
    }
    if (entry != nullptr) {
        drag_source_ = window;
        SetCapture(entry->hwnd);
    }
}

void Win32Host::set_button_image(const WindowId window, const long picture,
                                 const long down, const long mask) {
    auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr) {
        return;
    }
    const COLORREF back = entry->label_back >= 0
                              ? static_cast<COLORREF>(entry->label_back)
                              : GetSysColor(COLOR_BTNFACE);
    // One picture as the button shows it; false when it has none.
    const auto prepare = [&](const long id, Entry::ButtonImage& image) {
        if (image.owned != nullptr) {
            DeleteObject(image.owned);
        }
        image = Entry::ButtonImage{};
        const auto known = pictures_.find(id);
        if (known == pictures_.end()) {
            return false;
        }
        auto* const source = static_cast<IPicture*>(known->second);
        SHORT type = 0;
        OLE_HANDLE handle = 0;
        if (FAILED(source->get_Type(&type)) ||
            FAILED(source->get_Handle(&handle))) {
            return false;
        }
        image.icon = type == PICTYPE_ICON;
        image.shown = reinterpret_cast<HANDLE>(static_cast<UINT_PTR>(handle));
        if (!image.icon && mask >= 0) {
            image.owned =
                Win32Support::masked_copy(static_cast<HBITMAP>(image.shown),
                                          static_cast<COLORREF>(mask), back);
            if (image.owned != nullptr) {
                image.shown = image.owned;
            }
        }
        return true;
    };
    static_cast<void>(prepare(down, entry->button_down));
    if (prepare(picture, entry->button_image)) {
        Win32Support::show_button_image(*entry, false);
    }
}

void Win32Host::arrange(const WindowId mdi_form, const long mode) {
    const auto* entry = find(mdi_form);
    if (entry == nullptr || entry->client == nullptr) {
        return;
    }
    if (mode == 0) {
        SendMessageW(entry->client, WM_MDICASCADE, 0, 0);
    } else if (mode == 1 || mode == 2) {
        SendMessageW(entry->client, WM_MDITILE,
                     mode == 1 ? MDITILE_HORIZONTAL : MDITILE_VERTICAL, 0);
    } else {
        SendMessageW(entry->client, WM_MDIICONARRANGE, 0, 0);
    }
}

void Win32Host::repaint() {
    // Only the paint messages: the windows paint from their persistent
    // surfaces and the controls draw themselves; clicks and keys wait.
    MSG message;
    while (PeekMessageW(&message, nullptr, WM_PAINT, WM_PAINT, PM_REMOVE)) {
        DispatchMessageW(&message);
    }
}

void Win32Host::pump() {
    MSG message;
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        bool handled = false;
        for (const auto& [id, window] : windows_) {
            if (window->client != nullptr &&
                TranslateMDISysAccel(window->client, &message)) {
                handled = true;
                break;
            }
        }
        if (handled) {
            continue;
        }
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
}

bool Win32Host::capture(const WindowId window, const std::string& path) {
    const auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr) {
        return false;
    }
    pump();
    Sleep(60);  // let the window manager show a window created a moment ago
    pump();
    // A form shown from inside a handler has not painted yet. (The program
    // is not asked to paint for a picture.)
    capturing_ = true;
    RedrawWindow(entry->hwnd, nullptr, nullptr,
                 RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
    capturing_ = false;
    RECT area{};
    GetWindowRect(entry->hwnd, &area);
    const int width = area.right - area.left;
    const int height = area.bottom - area.top;
    if (width <= 0 || height <= 0) {
        return false;
    }
    HDC screen = GetDC(nullptr);
    HDC memory = CreateCompatibleDC(screen);
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;  // top-down
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void* pixels = nullptr;
    HBITMAP bitmap =
        CreateDIBSection(screen, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    ReleaseDC(nullptr, screen);
    if (bitmap == nullptr) {
        DeleteDC(memory);
        return false;
    }
    HGDIOBJ previous = SelectObject(memory, bitmap);
    // PW_RENDERFULLCONTENT (2) also renders layered and child windows.
    bool printed = false;
    // A window the system has not drawn yet prints black (the machine may be
    // busy): wait for it for up to three seconds.
    for (int attempt = 0; attempt < 30; ++attempt) {
        // Wine's PrintWindow leaves the window grey: copy the window DC, which
        // is what the X display shows.
        if (running_under_wine()) {
            HDC window_dc = GetWindowDC(entry->hwnd);
            printed = window_dc != nullptr &&
                      BitBlt(memory, 0, 0, width, height, window_dc, 0, 0,
                             SRCCOPY) != FALSE;
            if (window_dc != nullptr) {
                ReleaseDC(entry->hwnd, window_dc);
            }
        } else {
            printed = PrintWindow(entry->hwnd, memory, 2U) != FALSE;
        }
        if (!printed) {
            break;
        }
        const auto* data = static_cast<const std::uint32_t*>(pixels);
        const std::size_t count =
            static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
        bool blank = true;
        for (std::size_t i = 0; blank && i < count; ++i) {
            blank = (data[i] & 0x00FFFFFFU) == 0U;
        }
        if (!blank) {
            break;
        }
        pump();
        Sleep(100);
        RedrawWindow(
            entry->hwnd, nullptr, nullptr,
            RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
    }
    if (printed && entry->client != nullptr) {
        // PrintWindow leaves the MDI children out; composite them.
        for (HWND child = GetWindow(entry->client, GW_CHILD); child != nullptr;
             child = GetWindow(child, GW_HWNDNEXT)) {
            RECT bounds;
            if (!IsWindowVisible(child) || IsIconic(child) ||
                !GetWindowRect(child, &bounds)) {
                continue;
            }
            HDC child_dc = CreateCompatibleDC(memory);
            HBITMAP child_bitmap = CreateCompatibleBitmap(
                memory, bounds.right - bounds.left, bounds.bottom - bounds.top);
            const HGDIOBJ old = SelectObject(child_dc, child_bitmap);
            if (PrintWindow(child, child_dc, 2U) != FALSE) {
                BitBlt(memory, bounds.left - area.left, bounds.top - area.top,
                       bounds.right - bounds.left, bounds.bottom - bounds.top,
                       child_dc, 0, 0, SRCCOPY);
            }
            SelectObject(child_dc, old);
            DeleteObject(child_bitmap);
            DeleteDC(child_dc);
        }
    }
    SelectObject(memory, previous);
    bool saved = false;
    if (printed) {
        IWICImagingFactory* factory = nullptr;
        if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr,
                                       CLSCTX_INPROC_SERVER,
                                       IID_PPV_ARGS(&factory))) &&
            factory != nullptr) {
            IWICBitmapEncoder* encoder = nullptr;
            IWICStream* stream = nullptr;
            IWICBitmapFrameEncode* frame = nullptr;
            IPropertyBag2* options = nullptr;
            const auto wide = widen(path);
            if (SUCCEEDED(factory->CreateStream(&stream)) &&
                SUCCEEDED(stream->InitializeFromFilename(wide.c_str(),
                                                         GENERIC_WRITE)) &&
                SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng,
                                                 nullptr, &encoder)) &&
                SUCCEEDED(
                    encoder->Initialize(stream, WICBitmapEncoderNoCache)) &&
                SUCCEEDED(encoder->CreateNewFrame(&frame, &options)) &&
                SUCCEEDED(frame->Initialize(options)) &&
                SUCCEEDED(frame->SetSize(static_cast<UINT>(width),
                                         static_cast<UINT>(height)))) {
                WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;
                frame->SetPixelFormat(&format);
                // The window is opaque: force the alpha channel to 255.
                auto* data = static_cast<std::uint8_t*>(pixels);
                for (std::size_t i = 3;
                     i < static_cast<std::size_t>(width) *
                             static_cast<std::size_t>(height) * 4U;
                     i += 4U) {
                    data[i] = 0xFF;
                }
                if (SUCCEEDED(frame->WritePixels(static_cast<UINT>(height),
                                                 static_cast<UINT>(width) * 4U,
                                                 static_cast<UINT>(width) *
                                                     static_cast<UINT>(height) *
                                                     4U,
                                                 static_cast<BYTE*>(pixels))) &&
                    SUCCEEDED(frame->Commit()) &&
                    SUCCEEDED(encoder->Commit())) {
                    saved = true;
                }
            }
            if (options != nullptr) {
                options->Release();
            }
            if (frame != nullptr) {
                frame->Release();
            }
            if (encoder != nullptr) {
                encoder->Release();
            }
            if (stream != nullptr) {
                stream->Release();
            }
            factory->Release();
        }
    }
    DeleteObject(bitmap);
    DeleteDC(memory);
    return saved;
}

namespace {}  // namespace

long Win32Host::load_picture(const std::string& bytes) {
    // Small images (icons, sprites) are often loaded again and again: one
    // decoded copy serves them all.
    constexpr std::size_t kCachedSize = 1U << 20U;
    const bool cacheable = bytes.size() <= kCachedSize;
    if (cacheable) {
        if (const auto known = picture_ids_.find(bytes);
            known != picture_ids_.end()) {
            ++picture_uses_[known->second].loads;
            return known->second;
        }
    }
    IPicture* picture = gdi_load_picture(bytes);
    if (picture == nullptr) {
        return 0;
    }
    const long id = next_picture_id_++;
    pictures_.emplace(id, picture);
    PictureUse& use = picture_uses_[id];
    use.loads = 1;
    if (cacheable) {
        use.key = bytes;
        use.cached = true;
        picture_ids_.emplace(bytes, id);
    }
    return id;
}

void Win32Host::release_picture(const long id) {
    const auto use = picture_uses_.find(id);
    if (use == picture_uses_.end() || --use->second.loads > 0) {
        return;
    }
    if (use->second.cached) {
        picture_ids_.erase(use->second.key);
    }
    picture_uses_.erase(use);
    if (const auto found = pictures_.find(id); found != pictures_.end()) {
        static_cast<IPicture*>(found->second)->Release();
        pictures_.erase(found);
    }
}

std::optional<long> Win32Host::pixel(const WindowId window, const double x,
                                     const double y) const {
    const auto* entry = find(window);
    if (entry == nullptr || entry->surface_dc == nullptr) {
        return std::nullopt;
    }
    const int px =
        static_cast<int>(std::floor(x * static_cast<double>(dpi_x_) / 1440.0)) +
        entry->off_x;
    const int py =
        static_cast<int>(std::floor(y * static_cast<double>(dpi_y_) / 1440.0)) +
        entry->off_y;
    if (px < 0 || py < 0 || px >= entry->surface_width ||
        py >= entry->surface_height) {
        return std::nullopt;
    }
    const COLORREF color = GetPixel(entry->surface_dc, px, py);
    if (color == CLR_INVALID) {
        return std::nullopt;
    }
    return static_cast<long>(color);
}

void Win32Host::draw(const WindowId window, const DrawOp& operation) {
    Entry* entry = ensure_surface(window);
    if (entry == nullptr) {
        return;
    }
    HDC dc = entry->surface_dc;
    // GDI collects the area the operation touches, so only that part of the
    // window is repainted.
    SetBoundsRect(dc, nullptr, DCB_RESET | DCB_ENABLE);
    // A full-screen form draws inside its own area, in the middle of the
    // window.
    if (entry->off_x != 0 || entry->off_y != 0) {
        SetViewportOrgEx(dc, entry->off_x, entry->off_y, nullptr);
    }
    struct ViewportReset {
        HDC dc;
        ~ViewportReset() { SetViewportOrgEx(dc, 0, 0, nullptr); }
    } viewport_reset{dc};
    if (operation.kind == "cls") {
        SetViewportOrgEx(dc, 0, 0, nullptr);
        HBRUSH brush = CreateSolidBrush(to_colorref(operation.color));
        RECT whole{0, 0, entry->surface_width, entry->surface_height};
        FillRect(dc, &whole, brush);
        DeleteObject(brush);
        entry->surface_background = operation.color;
    } else {
        IPicture* picture = nullptr;
        if (operation.kind == "picture") {
            const auto found = pictures_.find(operation.picture);
            if (found == pictures_.end()) {
                return;
            }
            picture = static_cast<IPicture*>(found->second);
        }
        gdi_draw(dc, operation, dpi_x_, dpi_y_, picture);
    }
    RECT touched{};
    const UINT bounds = GetBoundsRect(dc, &touched, DCB_RESET);
    SetBoundsRect(dc, nullptr, DCB_DISABLE);
    if ((bounds & DCB_SET) != DCB_SET || IsRectEmpty(&touched) != FALSE) {
        // Not reported: the whole surface may have changed.
        touched = RECT{0, 0, entry->surface_width, entry->surface_height};
    } else {
        // The bounds are in logical units, before the viewport offset; a
        // pixel of margin covers antialiased and wide pens.
        LPtoDP(dc, reinterpret_cast<POINT*>(&touched), 2);
        InflateRect(&touched, 2, 2);
    }
    if (entry->hwnd == nullptr) {
        return;
    }
    if (entry->paints) {
        // To the screen at once: a part made invalid would raise a Paint. A
        // hidden window is painted when it shows. Inside Paint the picture
        // and the controls come with the rest (end_paint).
        if (operation.immediate || entry->painting == 0) {
            show_surface(*entry, &touched);
        }
        return;
    }
    if (operation.immediate && IsWindowVisible(entry->hwnd) != FALSE) {
        // AutoRedraw False: the drawing goes to the screen now, as in VB6.
        if (HDC screen = GetDC(entry->hwnd)) {
            BitBlt(screen, touched.left, touched.top,
                   touched.right - touched.left, touched.bottom - touched.top,
                   entry->surface_dc, touched.left, touched.top, SRCCOPY);
            ReleaseDC(entry->hwnd, screen);
            return;
        }
    }
    InvalidateRect(entry->hwnd, &touched, FALSE);
    invalidate_frames(*entry, touched);
}

TextMetrics Win32Host::measure_text(const WindowId window,
                                    const std::string& text,
                                    const FontSpec& font) const {
    const auto* entry = find(window);
    HWND owner = entry != nullptr ? entry->hwnd : nullptr;
    HDC dc = GetDC(owner);
    // A Label is measured in the very font it draws with.
    HFONT own_font = nullptr;
    if (owner != nullptr && entry->kind == "Label") {
        own_font =
            reinterpret_cast<HFONT>(SendMessageW(owner, WM_GETFONT, 0, 0));
    }
    HFONT handle = own_font != nullptr ? own_font : gdi_font(font, dpi_y_);
    HGDIOBJ old_font = SelectObject(dc, handle);
    double widest = 0.0;
    double total_height = 0.0;
    std::size_t start = 0;
    while (start <= text.size()) {
        auto end = text.find('\n', start);
        if (end == std::string::npos) {
            end = text.size();
        }
        const auto line = widen(text.substr(start, end - start));
        SIZE extent{};
        GetTextExtentPoint32W(dc, line.c_str(), static_cast<int>(line.size()),
                              &extent);
        widest = std::max(widest, static_cast<double>(extent.cx));
        total_height += static_cast<double>(extent.cy);
        if (end == text.size()) {
            break;
        }
        start = end + 1U;
    }
    SelectObject(dc, old_font);
    if (own_font == nullptr) {
        DeleteObject(handle);
    }
    ReleaseDC(owner, dc);
    return TextMetrics{widest * 1440.0 / static_cast<double>(dpi_x_),
                       total_height * 1440.0 / static_cast<double>(dpi_y_)};
}

void Win32Host::set_focus(const WindowId window) {
    const auto* entry = find(window);
    if (entry != nullptr && entry->hwnd != nullptr) {
        SetFocus(entry->hwnd);
    }
}

WindowId Win32Host::focus() const {
    return own_id(GetFocus());
}

void Win32Host::set_timer(const WindowId window, const long interval_ms) {
    auto* entry = find(window);
    if (entry == nullptr) {
        return;
    }
    // Timer events go to the owning form's window procedure.
    const auto* owner = find(entry->parent);
    if (owner == nullptr || owner->hwnd == nullptr || interval_ms <= 0) {
        return;
    }
    entry->timer_interval = interval_ms;
    SetTimer(owner->hwnd, static_cast<UINT_PTR>(window),
             static_cast<UINT>(interval_ms), nullptr);
}

void Win32Host::kill_timer(const WindowId window) {
    auto* entry = find(window);
    if (entry == nullptr) {
        return;
    }
    const auto* owner = find(entry->parent);
    if (owner != nullptr && owner->hwnd != nullptr) {
        KillTimer(owner->hwnd, static_cast<UINT_PTR>(window));
    }
    entry->timer_interval = 0;
}

std::intptr_t Win32Host::surface_dc(const WindowId window) {
    const auto* entry = ensure_surface(window);
    return entry != nullptr ? reinterpret_cast<std::intptr_t>(entry->surface_dc)
                            : 0;
}

void Win32Host::refresh_surfaces() {
    for (const auto& [id, window] : windows_) {
        if (window->surface_dc != nullptr && window->hwnd != nullptr) {
            if (window->paints) {
                show_surface(*window);
            } else {
                InvalidateRect(window->hwnd, nullptr, FALSE);
            }
        }
    }
}

void Win32Host::refresh_window(const WindowId window) {
    auto* entry = find(window);
    if (entry != nullptr && entry->hwnd != nullptr) {
        if (!entry->callback_format.empty()) {
            ask_callbacks(window, entry->callback_format,
                          entry->callback_asked);
        }
        // (The edge of a label is its frame.)
        RedrawWindow(entry->hwnd, nullptr, nullptr,
                     RDW_INVALIDATE | RDW_FRAME | RDW_UPDATENOW);
    }
}

// The surface went over the transparent labels on it: they show again, at once.
// A message to paint comes only when the program waits, and until then they
// would be gone.
void Win32Host::show_clear_labels(const Entry& entry, const tagRECT& part) {
    for (const auto& [id, label] : windows_) {
        if (label->kind != "Label" || !label->label_transparent ||
            label->hwnd == nullptr || IsWindowVisible(label->hwnd) == FALSE ||
            GetParent(label->hwnd) != entry.hwnd) {
            continue;
        }
        RECT touched = part;
        MapWindowPoints(entry.hwnd, label->hwnd,
                        reinterpret_cast<POINT*>(&touched), 2);
        if (const HDC screen = GetDC(label->hwnd)) {
            IntersectClipRect(screen, touched.left, touched.top, touched.right,
                              touched.bottom);
            SendMessageW(label->hwnd, WM_PAINT,
                         reinterpret_cast<WPARAM>(screen), 0);
            ReleaseDC(label->hwnd, screen);
            // (Smoothed text that is drawn twice gets heavier.)
            ValidateRect(label->hwnd, &touched);
        }
    }
}

void Win32Host::show_surface(const Entry& entry, const tagRECT* const area) {
    if (entry.surface_dc == nullptr || entry.hwnd == nullptr ||
        IsWindowVisible(entry.hwnd) == FALSE) {
        return;
    }
    const RECT whole{0, 0, entry.surface_width, entry.surface_height};
    const RECT& part = area != nullptr ? *area : whole;
    if (const HDC screen = GetDC(entry.hwnd)) {
        // (The clip box of a ClipControls = False surface does not matter.)
        BitBlt(screen, part.left, part.top, part.right - part.left,
               part.bottom - part.top, entry.surface_dc, part.left, part.top,
               SRCCOPY);
        ReleaseDC(entry.hwnd, screen);
    }
    show_clear_labels(entry, part);
    invalidate_frames(entry, part);
}

void Win32Host::set_paints(const WindowId window, const bool paints) {
    auto* entry = find(window);
    if (entry == nullptr || entry->paints == paints) {
        return;
    }
    entry->paints = paints;
    if (!paints && entry->exposed != nullptr) {
        DeleteObject(entry->exposed);
        entry->exposed = nullptr;
    }
}

// Once, however much waits.
void Win32Host::queue_paint(const WindowId window) {
    ++paints_raised_;
    if (std::none_of(queue_.begin(), queue_.end(),
                     [window](const UiEvent& event) {
                         return event.window == window && event.name == "Paint";
                     })) {
        queue(UiEvent{window, "Paint", {}});
    }
}

void Win32Host::expose(const WindowId window, const std::optional<Rect>& area,
                       const bool at_once) {
    auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr) {
        return;
    }
    if (area.has_value()) {
        const auto low = [](const double twips, const long dpi) {
            return static_cast<LONG>(
                std::floor(twips * static_cast<double>(dpi) / 1440.0 + 0.01));
        };
        const auto high = [](const double twips, const long dpi) {
            return static_cast<LONG>(
                std::ceil(twips * static_cast<double>(dpi) / 1440.0 - 0.01));
        };
        RECT part{low(area->left, dpi_x_), low(area->top, dpi_y_),
                  high(area->left + area->width, dpi_x_),
                  high(area->top + area->height, dpi_y_)};
        OffsetRect(&part, entry->off_x, entry->off_y);
        InvalidateRect(entry->hwnd, &part, FALSE);
    } else {
        InvalidateRect(entry->hwnd, nullptr, FALSE);
    }
    if (at_once) {
        UpdateWindow(entry->hwnd);
    }
}

WindowId Win32Host::take_paint(const WindowId window) {
    const auto found = std::find_if(
        queue_.begin(), queue_.end(), [window](const UiEvent& event) {
            return event.name == "Paint" &&
                   (window == kNoWindow || event.window == window);
        });
    if (found == queue_.end()) {
        return kNoWindow;
    }
    const WindowId taken = found->window;
    queue_.erase(found);
    return taken;
}

std::optional<Rect> Win32Host::begin_paint(const WindowId window,
                                           const long background,
                                           const bool whole) {
    Entry* entry = ensure_surface(window);
    if (entry == nullptr || (!whole && entry->exposed == nullptr)) {
        return std::nullopt;
    }
    RECT client{};
    GetClientRect(entry->hwnd, &client);
    const HRGN part = CreateRectRgnIndirect(&client);
    if (!whole) {
        CombineRgn(part, part, entry->exposed, RGN_AND);
    }
    if (entry->exposed != nullptr) {
        DeleteObject(entry->exposed);
        entry->exposed = nullptr;
    }
    RECT box{};
    if (GetRgnBox(part, &box) <= NULLREGION) {
        DeleteObject(part);
        return std::nullopt;
    }
    ++entry->painting;
    entry->surface_background = background;
    const HBRUSH brush = CreateSolidBrush(to_colorref(background));
    FillRgn(entry->surface_dc, part, brush);
    DeleteObject(brush);
    SelectClipRgn(entry->surface_dc, part);
    DeleteObject(part);
    const auto twips = [](const LONG pixels, const long dpi) {
        return static_cast<double>(pixels) * 1440.0 / static_cast<double>(dpi);
    };
    return Rect{twips(box.left - entry->off_x, dpi_x_),
                twips(box.top - entry->off_y, dpi_y_),
                twips(box.right - box.left, dpi_x_),
                twips(box.bottom - box.top, dpi_y_)};
}

void Win32Host::unlimit_paint(const WindowId window) {
    if (const auto* entry = find(window);
        entry != nullptr && entry->surface_dc != nullptr) {
        // The surface may be larger than the window is now.
        RECT client{};
        GetClientRect(entry->hwnd, &client);
        const HRGN all = CreateRectRgnIndirect(&client);
        SelectClipRgn(entry->surface_dc, all);
        DeleteObject(all);
    }
}

void Win32Host::end_paint(const WindowId window) {
    auto* entry = find(window);
    if (entry == nullptr) {
        return;  // the handler unloaded its form
    }
    entry->painting = std::max(0, entry->painting - 1);
    if (entry->surface_dc != nullptr) {
        SelectClipRgn(entry->surface_dc, nullptr);
    }
    show_surface(*entry);
}

void Win32Host::wake() {
    // One is enough: the program looks at all its sockets.
    if (std::none_of(queue_.begin(), queue_.end(), [](const UiEvent& event) {
            return event.name == "WfcWake";
        })) {
        queue(UiEvent{kNoWindow, "WfcWake", {}});
    }
}

void Win32Host::wake_timer(const int slot, const long interval_ms) {
    if (slot < 0 || slot > 1) {
        return;
    }
    UINT_PTR& id = wake_timers_[slot];
    if (interval_ms <= 0) {
        if (id != 0) {
            KillTimer(guest_window_, id);
            id = 0;
        }
        return;
    }
    if (guest_window_ != nullptr) {
        id = SetTimer(guest_window_, static_cast<UINT_PTR>(slot) + 1U,
                      static_cast<UINT>(interval_ms), nullptr);
        return;
    }
    // With no window the system chooses the id; passing it back replaces it.
    id = SetTimer(nullptr, id, static_cast<UINT>(interval_ms), nullptr);
}

// KeyDown, KeyUp or KeyPress of the window; gives back the Shift argument.
// The control gets the character of a KeyPress from `type_char`.
long Win32Host::queue_key(HWND__* const window, const unsigned int message,
                          const std::uintptr_t key,
                          const std::intptr_t details) {
    const WindowId target = key_target(window);
    const long shift = (GetKeyState(VK_SHIFT) < 0 ? 1L : 0L) |
                       (GetKeyState(VK_CONTROL) < 0 ? 2L : 0L) |
                       (GetKeyState(VK_MENU) < 0 ? 4L : 0L);
    if (message == WM_CHAR) {
        const std::uint64_t id = ++last_held_;
        held_chars_.push_back(HeldChar{id, window, key, details});
        queue(UiEvent{target, "KeyPress", {static_cast<long>(key)}, id});
    } else {
        queue(UiEvent{target,
                      message == WM_KEYDOWN ? "KeyDown" : "KeyUp",
                      {static_cast<long>(key), shift}});
    }
    return shift;
}

void Win32Host::type_char(const std::uint64_t held, const long code) {
    const auto found =
        std::find_if(held_chars_.begin(), held_chars_.end(),
                     [held](const HeldChar& one) { return one.id == held; });
    if (found == held_chars_.end()) {
        return;
    }
    const HeldChar one = *found;
    held_chars_.erase(found);
    if (code == 0 || IsWindow(one.window) == FALSE) {
        return;
    }
    WPARAM key = one.key;
    if (static_cast<long>(one.key) != code) {
        // KeyAscii is a character of the ANSI code page.
        key = static_cast<WPARAM>(code & 0xFF);
        const char narrow = static_cast<char>(code & 0xFF);
        wchar_t wide = 0;
        if (key > 127U &&
            MultiByteToWideChar(CP_ACP, 0, &narrow, 1, &wide, 1) == 1) {
            key = static_cast<WPARAM>(wide);
        }
    }
    const bool before = std::exchange(typing_, true);
    SendMessageW(one.window, WM_CHAR, key, static_cast<LPARAM>(one.details));
    typing_ = before;
}

std::optional<UiEvent> Win32Host::next_event(const bool wait) {
    struct Accepting {
        int& count;
        explicit Accepting(int& counter) : count(counter) { ++count; }
        ~Accepting() { --count; }
    } accepting{accepting_};
    while (true) {
        if (bar_stale_ != kNoWindow && bar_open_ == kNoWindow) {
            refresh_menu_bar(std::exchange(bar_stale_, kNoWindow));
        }
        if (!queue_.empty()) {
            UiEvent event = std::move(queue_.front());
            queue_.pop_front();
            return event;
        }
        MSG message;
        if (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message == WM_TIMER && message.hwnd == nullptr) {
                for (int slot = 0; slot < 2; ++slot) {
                    if (wake_timers_[slot] != 0 &&
                        message.wParam == wake_timers_[slot]) {
                        queue(UiEvent{
                            kNoWindow, slot == 0 ? "WfcWake" : "WfcExit", {}});
                    }
                }
                continue;
            }
            if (message.message == WM_KEYDOWN || message.message == WM_KEYUP ||
                message.message == WM_CHAR) {
                const WindowId target = key_target(message.hwnd);
                // (The windows of a guest see to their keys themselves.)
                if (target != kNoWindow && guest_window_ == nullptr) {
                    const long shift =
                        queue_key(message.hwnd, message.message,
                                  static_cast<std::uintptr_t>(message.wParam),
                                  static_cast<std::intptr_t>(message.lParam));
                    if (message.message == WM_CHAR) {
                        continue;  // the control gets it from type_char
                    }
                    // A menu's shortcut belongs to the menu (VB translates
                    // it as an accelerator): the control does not see the
                    // key, so Ctrl+V does not paste before Edit > Paste.
                    if (message.message == WM_KEYDOWN &&
                        is_menu_shortcut(message.hwnd,
                                         static_cast<long>(message.wParam),
                                         shift)) {
                        continue;
                    }
                }
            }
            TranslateMessage(&message);
            DispatchMessageW(&message);
            continue;
        }
        if (!wait || exhausted()) {
            return std::nullopt;
        }
        WaitMessage();
    }
}

void Win32Host::post_event(UiEvent event) {
    if (find(event.window) != nullptr) {
        if (event.name == "MouseDown") {
            script_holds_ = true;
        } else if (event.name == "MouseUp" || event.name == "DropOn") {
            script_holds_ = false;
        }
        queue(std::move(event));
    }
}

bool Win32Host::exhausted() const {
    if (!queue_.empty()) {
        return false;
    }
    for (const auto& [id, entry] : windows_) {
        if (entry->is_form) {
            return false;
        }
    }
    return true;
}

#include "win32_comctl.inc"
#include "win32_dialogs.inc"
#include "win32_ole.inc"

}  // namespace wfc::ui

#endif
