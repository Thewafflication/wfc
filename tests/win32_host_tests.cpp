// Integration tests for the Win32 UiHost. They create real windows, so they
// report "skipped" (exit code 77) when the process has no usable desktop.

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
// After windows.h, which it needs.
#include <commctrl.h>
#include <objbase.h>
#include <oleacc.h>
#undef small  // a macro of rpcndr.h

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>
#include <variant>
#include <vector>

#include "../src/old_windows.hpp"
#include "win32_host.hpp"

namespace {

int failures = 0;

void expect(const bool condition, const std::string& what) {
    if (!condition) {
        std::cerr << "FAILED: " << what << '\n';
        ++failures;
    }
}

// The next event with the given name, pumping messages for up to two
// seconds.
bool wait_for(wfc::ui::Win32Host& host, const std::string& name,
              wfc::ui::UiEvent& found) {
    const DWORD deadline = GetTickCount() + 2000U;
    while (GetTickCount() < deadline) {
        if (const auto event = host.next_event(false)) {
            if (event->name == name) {
                found = *event;
                return true;
            }
            continue;
        }
        Sleep(10);
    }
    return false;
}

int dpi() {
    const HDC screen = GetDC(nullptr);
    const int value = GetDeviceCaps(screen, LOGPIXELSX);
    ReleaseDC(nullptr, screen);
    return value;
}

// What a screen reader is told (REQ-0322): one line for each object below a
// window, with its role, name, value and state; only in this test's own
// windows. The libraries are loaded as a screen reader loads them.
struct Told {
    long role{0};
    std::wstring name;
    std::wstring value;
    long state{0};
    RECT place{};
    bool drawn{false};  // a child that has no object of its own
};

std::wstring taken(const BSTR text) {
    std::wstring out = text != nullptr ? text : L"";
    SysFreeString(text);
    return out;
}

Told told_of(IAccessible* object, const long child) {
    Told out;
    VARIANT self{};
    self.vt = VT_I4;
    self.lVal = child;
    BSTR text = nullptr;
    object->get_accName(self, &text);
    out.name = taken(text);
    text = nullptr;
    object->get_accValue(self, &text);
    out.value = taken(text);
    VARIANT number{};
    object->get_accRole(self, &number);
    out.role = number.vt == VT_I4 ? number.lVal : 0;
    number = VARIANT{};
    object->get_accState(self, &number);
    out.state = number.vt == VT_I4 ? number.lVal : 0;
    LONG width = 0;
    LONG height = 0;
    object->accLocation(&out.place.left, &out.place.top, &width, &height, self);
    out.place.right = out.place.left + width;
    out.place.bottom = out.place.top + height;
    out.drawn = child != 0;
    return out;
}

// The object of a window's client area, as a screen reader asks for it; the
// caller releases it. Null without oleacc.dll.
IAccessible* object_of(const HWND window) {
    using FromWindow = HRESULT(WINAPI*)(HWND, DWORD, REFIID, void**);
    static const auto from_window = reinterpret_cast<FromWindow>(GetProcAddress(
        LoadLibraryW(L"oleacc.dll"), "AccessibleObjectFromWindow"));
    constexpr GUID kAccessible{
        0x618736E0,
        0x3C3D,
        0x11CF,
        {0x81, 0x0C, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71}};
    void* object = nullptr;
    if (from_window == nullptr ||
        FAILED(from_window(window, static_cast<DWORD>(OBJID_CLIENT),
                           kAccessible, &object))) {
        return nullptr;
    }
    return static_cast<IAccessible*>(object);
}

Told told_of(const HWND window) {
    Told out;
    if (IAccessible* object = object_of(window)) {
        out = told_of(object, 0);
        object->Release();
    }
    return out;
}

// The children of a window that have no window of their own.
std::vector<Told> drawn_children(const HWND window) {
    std::vector<Told> out;
    IAccessible* object = object_of(window);
    if (object == nullptr) {
        return out;
    }
    void* list = nullptr;
    if (SUCCEEDED(object->QueryInterface(IID_IEnumVARIANT, &list))) {
        auto* children = static_cast<IEnumVARIANT*>(list);
        children->Reset();
        VARIANT child{};
        ULONG got = 0;
        while (children->Next(1, &child, &got) == S_OK && got == 1) {
            if (child.vt == VT_I4) {
                out.push_back(told_of(object, child.lVal));
            }
            VariantClear(&child);
        }
        children->Release();
    }
    object->Release();
    return out;
}

// Counts how often a window is taken off the screen: only then does the system
// repaint what lies under it.
LRESULT CALLBACK count_hiding(HWND window, UINT message, WPARAM wparam,
                              LPARAM lparam, UINT_PTR /*id*/,
                              DWORD_PTR counter) {
    if (message == WM_WINDOWPOSCHANGED &&
        (reinterpret_cast<const WINDOWPOS*>(lparam)->flags & SWP_HIDEWINDOW) !=
            0U) {
        ++*reinterpret_cast<int*>(counter);
    }
    return DefSubclassProc(window, message, wparam, lparam);
}

int hidings_when_destroyed(wfc::ui::Win32Host& host, const bool visible) {
    const auto form = host.create_window("Form", wfc::ui::kNoWindow);
    static_cast<void>(host.create_window("CommandButton", form));
    host.set_bounds(form, wfc::ui::Rect{0, 0, 3000, 2000});
    host.set_visible(form, visible);
    int hidings = 0;
    SetWindowSubclass(host.handle_of(form), count_hiding, 1,
                      reinterpret_cast<DWORD_PTR>(&hidings));
    host.destroy_window(form);
    return hidings;
}

}  // namespace

int main() {
    using namespace wfc::ui;
    Win32Host host;
    if (!host.usable()) {
        std::cout << "no usable desktop; skipped\n";
        return 77;
    }
    const WindowId form = host.create_window("Form", kNoWindow);
    const WindowId button = host.create_window("CommandButton", form);
    const WindowId edit = host.create_window("TextBox", form);
    const WindowId list = host.create_window("ListBox", form);
    const WindowId check = host.create_window("CheckBox", form);
    if (host.handle_of(form) == nullptr || host.handle_of(button) == nullptr) {
        std::cout << "cannot create windows; skipped\n";
        return 77;
    }
    host.set_bounds(form, Rect{0, 0, 6000, 4000});
    host.set_bounds(button, Rect{100, 100, 1200, 400});
    host.set_bounds(edit, Rect{100, 600, 2000, 300});
    host.set_bounds(list, Rect{100, 1000, 2000, 1000});
    host.set_bounds(check, Rect{100, 2200, 1500, 300});
    host.set_text(button, "Go");
    host.set_visible(form, true);
    host.set_visible(button, true);
    host.set_visible(edit, true);
    host.set_visible(list, true);
    host.set_visible(check, true);
    expect(host.text(button) == "Go", "caption round trip");
    expect(host.bounds(button).width == 1200, "bounds round trip");

    // repaint (ADR-0013) paints and leaves input waiting: a key posted to the
    // form is still in the queue afterwards.
    InvalidateRect(host.handle_of(form), nullptr, TRUE);
    PostMessageW(host.handle_of(form), WM_KEYDOWN, VK_SPACE, 0);
    host.repaint();
    MSG waiting;
    expect(PeekMessageW(&waiting, host.handle_of(form), WM_KEYDOWN, WM_KEYDOWN,
                        PM_NOREMOVE) != FALSE,
           "repaint leaves input queued");
    expect(GetUpdateRect(host.handle_of(form), nullptr, FALSE) == FALSE,
           "repaint paints the invalid form");
    host.pump();

    UiEvent event;
    {
        // The character of a KeyPress waits for what the program makes of it
        // (REQ-0289).
        HWND const field = host.handle_of(edit);
        const auto press = [&](const wchar_t key, const long code) {
            PostMessageW(field, WM_CHAR, key, 1);
            expect(wait_for(host, "KeyPress", event) && event.held != 0U,
                   "a character is held for its KeyPress");
            expect(GetWindowTextLengthW(field) ==
                       static_cast<int>(host.text(edit).size()),
                   "the control has not got it yet");
            host.type_char(event.held, code);
            host.type_char(event.held, code);  // only once
        };
        press(L'a', 'B');
        press(L'x', 0);
        press(L'c', 'c');
        expect(host.text(edit) == "Bc", "changed, dropped and kept character");
        host.set_text(edit, "");

        // Paint (REQ-0290): for a part made invalid, not for drawing.
        host.set_paints(form, true);
        RECT part{10, 20, 30, 50};
        InvalidateRect(host.handle_of(form), &part, FALSE);
        expect(wait_for(host, "Paint", event) && event.window == form,
               "an invalid part raises Paint");
        const auto box = host.begin_paint(form, 0xFFFFFF, false);
        expect(box.has_value() && box->width > 0.0 && box->height > 0.0,
               "the part is known");
        host.end_paint(form);
        expect(!host.begin_paint(form, 0xFFFFFF, false).has_value(),
               "nothing is left to paint");
        wfc::ui::DrawOp dot;
        dot.kind = "pset";
        host.draw(form, dot);
        host.pump();
        expect(host.take_paint(form) == kNoWindow, "drawing raises no Paint");
        host.expose(form, std::nullopt, true);
        expect(host.take_paint(form) == form, "Refresh raises it at once");
        host.set_paints(form, false);
    }
    SendMessageW(host.handle_of(button), BM_CLICK, 0, 0);
    expect(wait_for(host, "Click", event) && event.window == button,
           "button click becomes a Click event");

    {
        const WindowId frame = host.create_window("Frame", form);
        const WindowId frame_check = host.create_window("CheckBox", frame);
        const WindowId frame_option = host.create_window("OptionButton", frame);
        const WindowId frame_edit = host.create_window("TextBox", frame);
        const WindowId frame_tabs = host.create_window("TabStrip", frame);
        const WindowId frame_scroll = host.create_window("HScrollBar", frame);
        host.set_bounds(frame, Rect{2800, 100, 3000, 3500});
        host.set_bounds(frame_check, Rect{100, 100, 1600, 300});
        host.set_bounds(frame_option, Rect{100, 500, 1600, 300});
        host.set_bounds(frame_edit, Rect{100, 900, 1800, 300});
        host.set_bounds(frame_tabs, Rect{100, 1300, 1800, 600});
        host.set_bounds(frame_scroll, Rect{100, 2100, 1800, 300});
        for (const WindowId window : {frame, frame_check, frame_option,
                                      frame_edit, frame_tabs, frame_scroll}) {
            host.set_visible(window, true);
        }

        SendMessageW(host.handle_of(frame_check), BM_CLICK, 0, 0);
        expect(wait_for(host, "Click", event) && event.window == frame_check,
               "a check box in a frame raises Click for itself");
        SendMessageW(host.handle_of(frame_option), BM_CLICK, 0, 0);
        expect(wait_for(host, "Click", event) && event.window == frame_option,
               "an option button in a frame raises Click for itself");

        host.set_text(frame_edit, "inside frame");
        expect(wait_for(host, "Change", event) && event.window == frame_edit,
               "an edit in a frame raises Change for itself");

        TCITEMW first{};
        first.mask = TCIF_TEXT;
        wchar_t first_text[] = L"First";
        first.pszText = first_text;
        SendMessageW(host.handle_of(frame_tabs), TCM_INSERTITEMW, 0,
                     reinterpret_cast<LPARAM>(&first));
        TCITEMW second{};
        second.mask = TCIF_TEXT;
        wchar_t second_text[] = L"Second";
        second.pszText = second_text;
        SendMessageW(host.handle_of(frame_tabs), TCM_INSERTITEMW, 1,
                     reinterpret_cast<LPARAM>(&second));
        SendMessageW(host.handle_of(frame_tabs), TCM_SETCURSEL, 1, 0);
        NMHDR changed{};
        changed.hwndFrom = host.handle_of(frame_tabs);
        changed.idFrom = static_cast<UINT_PTR>(frame_tabs);
        changed.code = TCN_SELCHANGE;
        SendMessageW(host.handle_of(frame), WM_NOTIFY, changed.idFrom,
                     reinterpret_cast<LPARAM>(&changed));
        expect(wait_for(host, "ComctlInput", event) &&
                   event.window == frame_tabs &&
                   std::get<std::string>(event.arguments[0]) == "select" &&
                   std::get<std::string>(event.arguments[1]) == "2",
               "a common control in a frame forwards its notification");

        SendMessageW(host.handle_of(frame), WM_HSCROLL,
                     MAKEWPARAM(SB_LINERIGHT, 0),
                     reinterpret_cast<LPARAM>(host.handle_of(frame_scroll)));
        expect(wait_for(host, "UserScrollBy", event) &&
                   event.window == frame_scroll,
               "a scroll bar in a frame raises its scroll event");

        for (const WindowId window : {frame_scroll, frame_tabs, frame_edit,
                                      frame_option, frame_check, frame}) {
            host.destroy_window(window);
        }
    }

    host.set_text(edit, "hello");
    expect(host.text(edit) == "hello", "edit text round trip");
    expect(wait_for(host, "Change", event) && event.window == edit,
           "edit change becomes a Change event");

    {
        // A TextBox's options and selection (REQ-0118) reach the edit.
        HWND__* const edit_handle = host.handle_of(edit);
        EditOptions options;
        options.password_char = "*";
        options.max_length = 8;
        options.locked = true;
        options.hide_selection = false;
        host.set_edit_options(edit, options);
        expect(SendMessageW(edit_handle, EM_GETPASSWORDCHAR, 0, 0) == L'*',
               "PasswordChar reaches the edit");
        expect(SendMessageW(edit_handle, EM_GETLIMITTEXT, 0, 0) == 8,
               "MaxLength limits the edit");
        expect((GetWindowLongPtrW(edit_handle, GWL_STYLE) & ES_READONLY) != 0,
               "Locked makes the edit read-only");
        expect((GetWindowLongPtrW(edit_handle, GWL_STYLE) & ES_NOHIDESEL) != 0,
               "HideSelection False keeps the selection shown");
        host.set_edit_options(edit, EditOptions{});
        expect(
            SendMessageW(edit_handle, EM_GETPASSWORDCHAR, 0, 0) == 0 &&
                (GetWindowLongPtrW(edit_handle, GWL_STYLE) & ES_READONLY) == 0,
            "the default options clear them again");
        host.set_edit_selection(edit, 1, 3);
        const auto selected = host.edit_selection(edit);
        expect(selected && selected->first == 1 && selected->second == 3,
               "selection round trip");
    }

    {
        // ToolTipText, MousePointer and UseMnemonic (REQ-0112, REQ-0117).
        HWND__* const button_handle = host.handle_of(button);
        host.set_tooltip(button, "Press it");
        HWND tips = nullptr;
        EnumThreadWindows(
            GetCurrentThreadId(),
            [](HWND candidate, LPARAM found) -> BOOL {
                wchar_t name[32]{};
                GetClassNameW(candidate, name, 32);
                if (std::wstring(name) == TOOLTIPS_CLASSW) {
                    *reinterpret_cast<HWND*>(found) = candidate;
                    return FALSE;
                }
                return TRUE;
            },
            reinterpret_cast<LPARAM>(&tips));
        wchar_t tip_text[64]{};
        TTTOOLINFOW tool{};
        tool.cbSize = TTTOOLINFOW_V2_SIZE;
        tool.hwnd = host.handle_of(form);
        tool.uId = reinterpret_cast<UINT_PTR>(button_handle);
        tool.lpszText = tip_text;
        if (tips != nullptr) {
            SendMessageW(tips, TTM_GETTEXTW, 64,
                         reinterpret_cast<LPARAM>(&tool));
        }
        expect(tips != nullptr && std::wstring(tip_text) == L"Press it",
               "ToolTipText becomes a tool of the tooltip window");
        host.set_tooltip(button, "");
        expect(
            tips != nullptr && SendMessageW(tips, TTM_GETTOOLCOUNT, 0, 0) == 0,
            "an empty ToolTipText removes the tool");

        host.set_mouse_pointer(button, 11, 0);
        const LRESULT handled =
            SendMessageW(button_handle, WM_SETCURSOR,
                         reinterpret_cast<WPARAM>(button_handle),
                         MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
        expect(handled == TRUE &&
                   GetCursor() == LoadCursorW(nullptr, MAKEINTRESOURCEW(32514)),
               "MousePointer 11 shows the hourglass over the control");
        host.set_mouse_pointer(button, 0, 0);
        host.set_screen_pointer(13);
        SendMessageW(button_handle, WM_SETCURSOR,
                     reinterpret_cast<WPARAM>(button_handle),
                     MAKELPARAM(HTCLIENT, WM_MOUSEMOVE));
        expect(GetCursor() == LoadCursorW(nullptr, MAKEINTRESOURCEW(32650)),
               "Screen.MousePointer 13 shows over a control without one");
        host.set_screen_pointer(0);
        host.set_right_to_left(button, true);
        constexpr LONG_PTR bidi =
            WS_EX_RTLREADING | WS_EX_RIGHT | WS_EX_LEFTSCROLLBAR;
        expect((GetWindowLongPtrW(button_handle, GWL_EXSTYLE) & bidi) == bidi,
               "RightToLeft True gives the bidirectional styles");
        host.set_right_to_left(button, false);
        expect((GetWindowLongPtrW(button_handle, GWL_EXSTYLE) & bidi) == 0,
               "RightToLeft False takes them away");

        const WindowId label = host.create_window("Label", form);
        host.set_mnemonic(label, false);
        expect((GetWindowLongPtrW(host.handle_of(label), GWL_STYLE) &
                SS_NOPREFIX) != 0,
               "UseMnemonic False shows the ampersand");
        host.set_mnemonic(label, true);
        expect((GetWindowLongPtrW(host.handle_of(label), GWL_STYLE) &
                SS_NOPREFIX) == 0,
               "UseMnemonic True underlines the access key");
        host.destroy_window(label);
    }

    {
        const WindowId pane = host.create_window("PictureBox", form);
        const WindowId toolbar = host.create_window("Toolbar", pane);
        SendMessageW(host.handle_of(pane), WM_COMMAND, MAKEWPARAM(2, 0),
                     reinterpret_cast<LPARAM>(host.handle_of(toolbar)));
        expect(wait_for(host, "ComctlInput", event) &&
                   event.window == toolbar &&
                   std::get<std::string>(event.arguments[0]) == "button" &&
                   std::get<std::string>(event.arguments[1]) == "2",
               "a toolbar dispatches button commands inside a PictureBox");
        const WindowId members = host.create_window("ListBox", pane);
        host.set_items(members, {"Form1.frm", "Module1.bas"});
        SendMessageW(host.handle_of(members), LB_SETCURSEL, 1, 0);
        SendMessageW(host.handle_of(pane), WM_COMMAND,
                     MAKEWPARAM(0, LBN_SELCHANGE),
                     reinterpret_cast<LPARAM>(host.handle_of(members)));
        expect(wait_for(host, "UserSelect", event) && event.window == members &&
                   std::get<long>(event.arguments[0]) == 1,
               "a docked list forwards selection changes to its form");
        host.destroy_window(members);
        host.destroy_window(toolbar);
        host.destroy_window(pane);
    }

    {
        HWND handle = host.handle_of(form);
        POINT menu_position{20, -5};
        ClientToScreen(handle, &menu_position);
        SendMessageW(handle, WM_NCRBUTTONUP, HTMENU,
                     MAKELPARAM(menu_position.x, menu_position.y));
        expect(wait_for(host, "MouseUp", event) && event.window == form &&
                   std::get<long>(event.arguments[0]) == 2 &&
                   std::get<double>(event.arguments[3]) < 0.0,
               "a menu-bar right click is delivered above the form client");
    }

    {
        // MaskColor (REQ-0120): with a mask color, the bitmap's pixels of
        // that color show the button's background. A 2x1 24-bit bitmap:
        // red, then blue.
        const unsigned char bmp[] = {
            'B', 'M', 62, 0, 0, 0, 0, 0, 0,   0,   54, 0, 0, 0,  // file header
            40,  0,   0,  0, 2, 0, 0, 0, 1,   0,   0,  0, 1, 0, 24, 0, 0,
            0,   0,   0,  8, 0, 0, 0, 0, 0,   0,   0,  0, 0, 0, 0,  0, 0,
            0,   0,   0,  0, 0, 0, 0, 0, 255, 255, 0,  0, 0, 0};  // BGR red,
                                                                  // BGR blue,
                                                                  // padding
        const long picture = host.load_picture(
            std::string(reinterpret_cast<const char*>(bmp), sizeof(bmp)));
        const WindowId graphic = host.create_window("CommandButton", form);
        host.set_button_image(graphic, picture, 0, RGB(255, 0, 0));
        const auto shown = reinterpret_cast<HBITMAP>(SendMessageW(
            host.handle_of(graphic), BM_GETIMAGE, IMAGE_BITMAP, 0));
        HDC memory = CreateCompatibleDC(nullptr);
        COLORREF masked_pixel = CLR_INVALID;
        COLORREF kept_pixel = CLR_INVALID;
        if (shown != nullptr && memory != nullptr) {
            const HGDIOBJ old = SelectObject(memory, shown);
            masked_pixel = GetPixel(memory, 0, 0);
            kept_pixel = GetPixel(memory, 1, 0);
            SelectObject(memory, old);
        }
        DeleteDC(memory);
        expect(picture != 0 && masked_pixel == GetSysColor(COLOR_BTNFACE) &&
                   kept_pixel == RGB(0, 0, 255),
               "MaskColor pixels show the button's background");
        // DownPicture shows while the left button holds the button.
        const unsigned char
            other[] = {'B', 'M', 62, 0,   0, 0, 0,   0, 0, 0, 54, 0, 0,
                       0,   40,  0,  0,   0, 2, 0,   0, 0, 1, 0,  0, 0,
                       1,   0,   24, 0,   0, 0, 0,   0, 8, 0, 0,  0, 0,
                       0,   0,   0,  0,   0, 0, 0,   0, 0, 0, 0,  0, 0,
                       0,   0,   0,  255, 0, 0, 255, 0, 0, 0};  // green, green,
                                                                // padding
        const long down = host.load_picture(
            std::string(reinterpret_cast<const char*>(other), sizeof(other)));
        host.set_button_image(graphic, picture, down, -1);
        HWND__* const graphic_handle = host.handle_of(graphic);
        const auto image_now = [&] {
            return SendMessageW(graphic_handle, BM_GETIMAGE, IMAGE_BITMAP, 0);
        };
        const LRESULT normal_image = image_now();
        SendMessageW(graphic_handle, WM_LBUTTONDOWN, MK_LBUTTON,
                     MAKELPARAM(1, 1));
        const LRESULT held_image = image_now();
        SendMessageW(graphic_handle, WM_LBUTTONUP, 0, MAKELPARAM(1, 1));
        expect(down != 0 && held_image != normal_image &&
                   image_now() == normal_image,
               "DownPicture shows only while the button is held");
        host.destroy_window(graphic);
        host.release_picture(down);
        host.release_picture(picture);
    }

    {
        // A ListBox with check boxes (REQ-0122): a press on an item's box,
        // or on the current item, toggles it ("UserCheck"); a press on the
        // text of another item only selects it. IntegralHeight False keeps
        // the height.
        const WindowId checks = host.create_window("ListBox:c", form);
        const WindowId loose = host.create_window("ListBox:n", form);
        host.set_bounds(checks, Rect{3000, 100, 2000, 1500});
        host.set_bounds(loose, Rect{3000, 1700, 2000, 1003});
        host.set_visible(checks, true);
        host.set_items(checks, {"zero", "one", "two"});
        host.set_list_checks(checks, {false, true, false});
        HWND__* const checks_handle = host.handle_of(checks);
        const auto item_height = static_cast<int>(
            SendMessageW(checks_handle, LB_GETITEMHEIGHT, 0, 0));
        expect(item_height > 0 && (GetWindowLongPtrW(checks_handle, GWL_STYLE) &
                                   LBS_OWNERDRAWFIXED) != 0,
               "a check-box list is drawn by the host");
        expect((GetWindowLongPtrW(host.handle_of(loose), GWL_STYLE) &
                LBS_NOINTEGRALHEIGHT) != 0 &&
                   std::abs(host.bounds(loose).height - 1003.0) < 1.0,
               "IntegralHeight False keeps the height");
        expect(host.bounds(checks).height <= 1500.0,
               "IntegralHeight shrinks the list to whole items");
        while (host.next_event(false)) {
        }
        const auto press = [&](const int x, const int item) {
            const LPARAM at = MAKELPARAM(x, item * item_height + 2);
            SendMessageW(checks_handle, WM_LBUTTONDOWN, MK_LBUTTON, at);
            SendMessageW(checks_handle, WM_LBUTTONUP, 0, at);
        };
        press(3, 0);
        expect(wait_for(host, "UserCheck", event) && event.window == checks &&
                   std::get<long>(event.arguments[0]) == 0,
               "a press on the box toggles the item");
        while (host.next_event(false)) {
        }
        SendMessageW(checks_handle, LB_SETCURSEL, 0, 0);
        press(item_height * 4, 2);
        bool toggled = false;
        while (const auto next = host.next_event(false)) {
            toggled = toggled || next->name == "UserCheck";
        }
        expect(!toggled, "a press on another item's text only selects it");
        press(item_height * 4, 2);
        expect(wait_for(host, "UserCheck", event) &&
                   std::get<long>(event.arguments[0]) == 2,
               "a press on the current item's text toggles it");
        host.destroy_window(loose);
        host.destroy_window(checks);
    }

    {
        // z-order (REQ-0111): as in VB6, the control made first is in
        // front, and ZOrder moves a window to the front or the back.
        const WindowId first = host.create_window("CommandButton", form);
        const WindowId second = host.create_window("CommandButton", form);
        host.set_bounds(first, Rect{100, 3000, 1200, 600});
        host.set_bounds(second, Rect{600, 3300, 1200, 600});
        host.set_visible(first, true);
        host.set_visible(second, true);
        const int per_inch = GetDeviceCaps(GetDC(nullptr), LOGPIXELSX);
        const POINT overlap{800 * per_inch / 1440, 3500 * per_inch / 1440};
        const auto front_one = [&] {
            return ChildWindowFromPointEx(host.handle_of(form), overlap,
                                          CWP_SKIPINVISIBLE);
        };
        expect(front_one() == host.handle_of(first),
               "the control made first is in front");
        host.set_z_order(first, false);
        expect(front_one() == host.handle_of(second),
               "ZOrder 1 sends a control to the back");
        host.set_z_order(first, true);
        expect(front_one() == host.handle_of(first),
               "ZOrder 0 brings a control to the front");
        host.destroy_window(second);
        host.destroy_window(first);
    }

    host.set_items(list, {"a", "b", "c"});
    host.set_selection(list, 1);
    expect(host.selection(list) == 1, "list selection round trip");

    host.set_value(check, 1);
    expect(
        SendMessageW(host.handle_of(check), BM_GETCHECK, 0, 0) == BST_CHECKED,
        "check state is pushed to the control");

    host.set_timer(button, 20);
    host.kill_timer(button);

    const WindowId timer = host.create_window("Timer", form);
    host.set_timer(timer, 30);
    expect(wait_for(host, "Timer", event) && event.window == timer,
           "timer fires");
    host.kill_timer(timer);

    const WindowId file = host.create_window("Menu", form);
    const WindowId item = host.create_window("Menu", file);
    host.set_text(file, "&File");
    host.set_text(item, "&Open");
    host.set_visible(file, true);
    host.set_visible(item, true);
    expect(GetMenu(host.handle_of(form)) != nullptr, "menu bar exists");

    // Drawing operations reach the persistent surface without error.
    const WindowId picture = host.create_window("PictureBox", form);
    host.set_bounds(picture, Rect{3000, 100, 2000, 1500});
    host.set_visible(picture, true);
    for (const char* kind : {"cls", "pset", "line", "circle", "text"}) {
        DrawOp operation;
        operation.kind = kind;
        operation.x1 = 100;
        operation.y1 = 100;
        operation.x2 = 900;
        operation.y2 = 700;
        operation.radius = 300;
        operation.text = "hello";
        operation.box = true;
        operation.filled = true;
        host.draw(picture, operation);
        host.draw(form, operation);
    }
    {
        // What is drawn shows once the program waits for input, and at once
        // after Refresh, as in VB6 (it used to show only when something else
        // repainted the window).
        const WindowId board = host.create_window("PictureBox", form);
        host.set_bounds(board, Rect{100, 2600, 1500, 900});
        host.set_visible(board, true);
        const HWND board_window = host.handle_of(board);
        const auto drain = [&] {
            UpdateWindow(host.handle_of(form));
            while (host.next_event(false)) {
            }
        };
        const auto fill = [&](const long color) {
            DrawOp operation;
            operation.kind = "line";
            operation.x2 = 1500;
            operation.y2 = 900;
            operation.box = true;
            operation.filled = true;
            operation.color = color;
            host.draw(board, operation);
        };
        const auto shown = [&] {
            const HDC dc = GetDC(board_window);
            const COLORREF color = GetPixel(dc, 20, 20);
            ReleaseDC(board_window, dc);
            return color;
        };
        drain();
        fill(0x0000FF);  // VB colors are &HBBGGRR, as COLORREF
        drain();
        expect(shown() == RGB(255, 0, 0),
               "a drawing shows when the program waits for input");
        fill(0x00FF00);
        host.refresh_window(board);
        expect(shown() == RGB(0, 255, 0), "Refresh shows a drawing at once");
        {
            // AutoRedraw False: the drawing is on the screen before the
            // program waits for input.
            DrawOp operation;
            operation.kind = "line";
            operation.x2 = 1500;
            operation.y2 = 900;
            operation.box = true;
            operation.filled = true;
            operation.color = 0xFF0000;
            operation.immediate = true;
            host.draw(board, operation);
            expect(shown() == RGB(0, 0, 255),
                   "an AutoRedraw False drawing shows at once");
        }
        {
            // A plain bitmap (what Image makes) draws as it is; small images
            // share one decoded copy, freed with the last use.
            const auto bitmap = [](const int width, const int height,
                                   const unsigned char blue,
                                   const unsigned char green,
                                   const unsigned char red) {
                const int stride = ((width * 3) + 3) & ~3;
                BITMAPFILEHEADER file{};
                BITMAPINFOHEADER info{};
                info.biSize = sizeof(info);
                info.biWidth = width;
                info.biHeight = height;
                info.biPlanes = 1;
                info.biBitCount = 24;
                info.biCompression = BI_RGB;
                file.bfType = 0x4D42;
                file.bfOffBits = sizeof(file) + sizeof(info);
                std::string pixels(static_cast<std::size_t>(stride) * height,
                                   '\0');
                for (int y = 0; y < height; ++y) {
                    for (int x = 0; x < width; ++x) {
                        const auto at = static_cast<std::size_t>(y) * stride +
                                        static_cast<std::size_t>(x) * 3U;
                        pixels[at] = static_cast<char>(blue);
                        pixels[at + 1U] = static_cast<char>(green);
                        pixels[at + 2U] = static_cast<char>(red);
                    }
                }
                file.bfSize =
                    static_cast<DWORD>(file.bfOffBits + pixels.size());
                std::string bytes(reinterpret_cast<const char*>(&file),
                                  sizeof(file));
                bytes.append(reinterpret_cast<const char*>(&info),
                             sizeof(info));
                return bytes + pixels;
            };
            const std::string small = bitmap(40, 30, 0, 200, 100);
            const long first = host.load_picture(small);
            const long again = host.load_picture(small);
            expect(first != 0 && first == again,
                   "the same small image is decoded once");
            DrawOp operation;
            operation.kind = "picture";
            operation.picture = first;
            operation.x2 = 1500;
            operation.y2 = 900;
            operation.immediate = true;
            host.draw(board, operation);
            expect(shown() == RGB(100, 200, 0), "a bitmap draws its pixels");
            host.release_picture(first);
            expect(host.load_picture(small) == first,
                   "an image in use keeps its id");
            host.release_picture(first);
            host.release_picture(first);
            const long renewed = host.load_picture(small);
            expect(renewed != 0 && renewed != first,
                   "an image is freed with its last use");
            host.release_picture(renewed);
            const std::string large = bitmap(800, 500, 1, 2, 3);
            const long one = host.load_picture(large);
            const long two = host.load_picture(large);
            expect(one != 0 && two != 0 && one != two,
                   "a large image is decoded for each load");
            host.release_picture(one);
            host.release_picture(two);
        }
        host.destroy_window(board);
    }
    const auto metrics = host.measure_text(form, "hello", FontSpec{});
    expect(metrics.width > 0 && metrics.height > 0, "text is measurable");

    // Dialogs: a helper thread plays the user.
    {
        std::thread user([] {
            for (int i = 0; i < 100; ++i) {
                Sleep(30);
                const HWND box = FindWindowW(L"#32770", L"WfcBox");
                if (box != nullptr) {
                    SendMessageW(box, WM_COMMAND, IDYES, 0);
                    return;
                }
            }
        });
        const auto answer = host.message_box(form, "Sure?", "WfcBox",
                                             MB_YESNO | MB_ICONQUESTION);
        user.join();
        expect(answer.has_value() && *answer == IDYES,
               "message box returns the chosen button");
    }
    {
        std::thread user([] {
            for (int i = 0; i < 100; ++i) {
                Sleep(30);
                const HWND box = FindWindowW(L"WfcInputBox", L"WfcInput");
                // The window exists before its edit box: wait until the
                // dialog is shown, or the answer is set on nothing.
                if (box != nullptr && IsWindowVisible(box) &&
                    GetDlgItem(box, 101) != nullptr) {
                    SetWindowTextW(GetDlgItem(box, 101), L"typed answer");
                    SendMessageW(box, WM_COMMAND, IDOK, 0);
                    return;
                }
            }
        });
        bool supported = false;
        const auto text =
            host.input_box(form, "Name?", "WfcInput", "default", supported);
        user.join();
        expect(supported && text.has_value() && *text == "typed answer",
               "input box returns the typed text");
    }
    {
        std::thread user([] {
            for (int i = 0; i < 100; ++i) {
                Sleep(30);
                const HWND box = FindWindowW(L"WfcInputBox", L"WfcInput2");
                if (box != nullptr && IsWindowVisible(box)) {
                    SendMessageW(box, WM_COMMAND, IDCANCEL, 0);
                    return;
                }
            }
        });
        bool supported = false;
        const auto text =
            host.input_box(form, "Name?", "WfcInput2", "default", supported);
        user.join();
        expect(supported && !text.has_value(), "cancelling returns nothing");
    }

    {
        // Mouse input becomes events in twips, and a drag ends in a DropOn.
        const WindowId source = host.create_window("PictureBox", form);
        const WindowId target = host.create_window("PictureBox", form);
        host.set_bounds(source, Rect{100, 3000, 900, 600});
        host.set_bounds(target, Rect{3000, 3000, 900, 600});
        host.set_visible(source, true);
        host.set_visible(target, true);
        const int dpi = GetDeviceCaps(GetDC(nullptr), LOGPIXELSX);
        const int pixel_x = 10;
        PostMessageW(host.handle_of(source), WM_LBUTTONDOWN, MK_LBUTTON,
                     MAKELPARAM(pixel_x, 5));
        expect(wait_for(host, "MouseDown", event) && event.window == source &&
                   event.arguments.size() == 4U &&
                   std::get<long>(event.arguments[0]) == 1 &&
                   std::abs(std::get<double>(event.arguments[2]) -
                            pixel_x * 1440.0 / dpi) < 1.0,
               "a button press becomes a MouseDown event in twips");
        host.begin_drag(source);
        PostMessageW(host.handle_of(source), WM_LBUTTONUP, 0, MAKELPARAM(2, 2));
        // The release lands on whichever window is under the pointer, which
        // the synthetic message cannot move, so the source is the target.
        expect(
            wait_for(host, "DropOn", event) && event.window != kNoWindow &&
                std::get<long>(event.arguments[0]) == static_cast<long>(source),
            "releasing a drag becomes a DropOn event");
        host.destroy_window(target);
        host.destroy_window(source);
    }

    {
        // The form frame (REQ-0110): the box flags, ShowInTaskbar, Moveable,
        // WindowState and StartUpPosition reach the window.
        const WindowId framed = host.create_window("Form", kNoWindow);
        HWND__* const frame_handle = host.handle_of(framed);
        host.set_bounds(framed, Rect{0, 0, 3000, 2000});
        FormFrame frame;
        frame.max_button = false;
        frame.show_in_taskbar = false;
        host.set_form_frame(framed, frame);
        LONG_PTR style = GetWindowLongPtrW(frame_handle, GWL_STYLE);
        LONG_PTR ex_style = GetWindowLongPtrW(frame_handle, GWL_EXSTYLE);
        expect((style & WS_MAXIMIZEBOX) == 0 && (style & WS_MINIMIZEBOX) != 0,
               "MaxButton False removes only the maximize box");
        expect((ex_style & WS_EX_APPWINDOW) == 0 &&
                   GetWindow(frame_handle, GW_OWNER) != nullptr,
               "ShowInTaskbar False gives the form a hidden owner");
        frame.control_box = false;
        frame.show_in_taskbar = true;
        host.set_form_frame(framed, frame);
        style = GetWindowLongPtrW(frame_handle, GWL_STYLE);
        ex_style = GetWindowLongPtrW(frame_handle, GWL_EXSTYLE);
        expect((style & WS_SYSMENU) == 0 && (style & WS_MINIMIZEBOX) == 0,
               "ControlBox False removes the system menu and the boxes");
        expect((ex_style & WS_EX_APPWINDOW) != 0,
               "ShowInTaskbar True puts the form on the taskbar");
        const auto centred = host.center_form(framed, 2);
        RECT area{};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
        RECT placed{};
        GetWindowRect(frame_handle, &placed);
        expect(
            centred.has_value() && std::abs((placed.left + placed.right) / 2 -
                                            (area.left + area.right) / 2) <= 1,
            "StartUpPosition 2 centres the form on the screen");
        host.set_visible(framed, true);
        host.set_window_state(framed, 2);
        expect(IsZoomed(frame_handle) != FALSE,
               "WindowState 2 maximizes the form");
        host.set_window_state(framed, 0);
        expect(
            IsZoomed(frame_handle) == FALSE && IsIconic(frame_handle) == FALSE,
            "WindowState 0 restores the form");
        host.destroy_window(framed);
    }

    {
        // An MDI form shows the menus of its active child, and its own again
        // when no child with menus is active; a WindowList menu lists the
        // children (REQ-0110, REQ-0127).
        const WindowId frame = host.create_window("MDIForm", 0);
        const WindowId window_menu = host.create_window("Menu", frame);
        host.set_text(window_menu, "&Window");
        host.set_visible(window_menu, true);
        host.set_menu_window_list(window_menu, true);
        host.set_visible(frame, true);
        const HWND frame_handle = host.handle_of(frame);
        const auto first_title = [&] {
            wchar_t title[64]{};
            GetMenuStringW(GetMenu(frame_handle), 0, title, 64, MF_BYPOSITION);
            return std::wstring{title};
        };
        expect(first_title() == L"&Window", "the MDI form shows its menus");
        const WindowId child = host.create_window("Form", frame);
        const WindowId edit_menu = host.create_window("Menu", child);
        host.set_text(child, "Doc");
        host.set_text(edit_menu, "&Edit");
        host.set_visible(edit_menu, true);
        host.set_visible(child, true);
        expect(first_title() == L"&Edit",
               "the active child's menus replace the MDI form's");
        host.destroy_window(child);
        expect(first_title() == L"&Window",
               "the MDI form's menus return with no child");
        const WindowId plain = host.create_window("Form", frame);
        host.set_text(plain, "Plain");
        host.set_visible(plain, true);
        const HMENU children = GetSubMenu(GetMenu(frame_handle), 0);
        expect(children != nullptr && GetMenuItemCount(children) >= 1,
               "the WindowList menu lists the children");
        host.destroy_window(plain);
        host.destroy_window(frame);
    }

    {
        // A Frame and a picture box paint their own background, also where a
        // control was moved away and where the window grew.
        const COLORREF face = GetSysColor(COLOR_BTNFACE);
        const COLORREF garbage = RGB(255, 0, 255);
        const WindowId page = host.create_window("Form", kNoWindow);
        const WindowId frame = host.create_window("Frame", page);
        const WindowId inside = host.create_window("CommandButton", frame);
        const WindowId badge = host.create_window("Shape", frame);
        const WindowId pane = host.create_window("PictureBox", page);
        const WindowId mover = host.create_window("CommandButton", pane);
        host.set_bounds(page, Rect{0, 0, 6000, 4000});
        host.set_bounds(frame, Rect{150, 150, 2700, 2700});
        host.set_bounds(inside, Rect{300, 600, 900, 300});
        host.set_bounds(badge, Rect{1500, 600, 600, 600});
        host.set_bounds(pane, Rect{3000, 150, 1500, 1500});
        host.set_bounds(mover, Rect{300, 300, 600, 300});
        host.set_label_style(frame, -1, -1, false);
        for (const WindowId window : {page, frame, inside, pane, mover}) {
            host.set_visible(window, true);
        }
        const auto settle = [&] {
            UpdateWindow(host.handle_of(page));
            while (host.next_event(false)) {
            }
        };
        const auto pixel = [&](const WindowId window, const double left,
                               const double top) {
            const HWND handle = host.handle_of(window);
            const HDC dc = GetDC(handle);
            const COLORREF color =
                GetPixel(dc, MulDiv(static_cast<int>(left), dpi(), 1440),
                         MulDiv(static_cast<int>(top), dpi(), 1440));
            ReleaseDC(handle, dc);
            return color;
        };
        // Leaves something in the window that only its own painting removes.
        const auto spoil = [&](const WindowId window) {
            const HWND handle = host.handle_of(window);
            const HDC dc = GetDC(handle);
            const HBRUSH brush = CreateSolidBrush(garbage);
            RECT client{};
            GetClientRect(handle, &client);
            FillRect(dc, &client, brush);
            DeleteObject(brush);
            ReleaseDC(handle, dc);
        };
        const auto repaint = [&] {
            RedrawWindow(
                host.handle_of(page), nullptr, nullptr,
                RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
            settle();
        };
        settle();
        spoil(frame);
        spoil(pane);
        repaint();
        expect(pixel(frame, 1200, 2000) == face, "a Frame paints its inside");
        expect(pixel(pane, 1200, 1200) == face,
               "a picture box without a drawing paints its background");
        spoil(frame);
        repaint();
        host.set_bounds(inside, Rect{300, 1500, 900, 300});
        host.set_bounds(mover, Rect{300, 900, 600, 300});
        settle();
        expect(pixel(frame, 750, 750) == face,
               "a Frame paints where a control was");
        expect(pixel(pane, 600, 450) == face,
               "a picture box paints where a control was");

        // What is drawn for a Shape in the frame shows in the frame, on the
        // frame's own color.
        host.set_label_style(frame, -1, RGB(10, 120, 200), false);
        DrawOp shape;
        shape.kind = "line";
        shape.x1 = 150 + 1650;
        shape.y1 = 150 + 750;
        shape.x2 = 150 + 1950;
        shape.y2 = 150 + 1050;
        shape.box = true;
        shape.filled = true;
        shape.color = 0x00C000;
        host.draw(page, shape);
        settle();
        expect(pixel(frame, 1800, 900) == RGB(0, 192, 0),
               "a Shape in a Frame shows");
        expect(pixel(frame, 1200, 2000) == RGB(10, 120, 200),
               "a Frame has its BackColor");
        expect(pixel(frame, 1530, 1170) == RGB(10, 120, 200),
               "around a Shape too");

        // Both have a drawing surface now; the part a larger window adds is
        // painted as well.
        DrawOp clear;
        clear.kind = "cls";
        clear.color = 0x00FFFF;
        host.draw(pane, clear);
        settle();
        host.set_bounds(page, Rect{0, 0, 8000, 6000});
        host.set_bounds(pane, Rect{3000, 150, 3000, 3000});
        settle();
        spoil(page);
        spoil(pane);
        repaint();
        expect(pixel(pane, 2700, 2700) == RGB(255, 255, 0),
               "a picture box that grew paints all of itself");
        expect(pixel(page, 7500, 5500) == face,
               "a form that grew paints all of itself");
        host.destroy_window(page);
    }

    {
        // A FlatScrollBar answers the mouse as a scroll bar does.
        const WindowId bar = host.create_window("FlatHScrollBar", form);
        host.set_bounds(bar, Rect{100, 2600, 3000, 300});
        host.set_scroll(bar, 0, 100, 30, 1, 20);
        host.set_flat_bar(bar, true, 1, 1);
        HWND__* const window = host.handle_of(bar);
        RECT client{};
        GetClientRect(window, &client);
        const auto click = [&](const int x) {
            SendMessageW(window, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, 5));
            SendMessageW(window, WM_LBUTTONUP, 0, MAKELPARAM(x, 5));
        };
        const auto moved = [&](const double by) {
            return wait_for(host, "UserScrollBy", event) &&
                   event.window == bar && !event.arguments.empty() &&
                   std::get<double>(event.arguments[0]) == by;
        };
        click(3);
        expect(moved(-1.0), "the left arrow of a flat bar");
        click(client.right - 30);
        expect(moved(20.0), "the track of a flat bar");
        click(client.right - 3);
        bool answered = false;
        while (const auto other = host.next_event(false)) {
            answered = answered || other->name == "UserScrollBy";
        }
        expect(!answered, "Arrows 1 leaves the right arrow out");
        host.set_flat_bar(bar, true, 1, 0);
        click(client.right - 3);
        expect(moved(1.0), "the right arrow of a flat bar");
        // The thumb, dragged to the end.
        const int thumb = client.right * 3 / 10 + 20;
        SendMessageW(window, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(thumb, 5));
        SendMessageW(window, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(2000, 5));
        SendMessageW(window, WM_LBUTTONUP, 0, MAKELPARAM(2000, 5));
        expect(wait_for(host, "UserScroll", event) && event.window == bar &&
                   std::get<double>(event.arguments[0]) == 100.0,
               "the thumb of a flat bar");
        host.destroy_window(bar);
    }

    {
        // The ToolTipText of Toolbar buttons, tabs and panels (REQ-0112):
        // the tip window of the control asks for it, and the panels of a
        // StatusBar are tools of the form's tip window.
        const auto tip_of = [&](WindowId control, UINT_PTR tool) {
            HWND__* const handle = host.handle_of(control);
            const bool bar = host.handle_of(control) != nullptr &&
                             SendMessageW(handle, TB_BUTTONCOUNT, 0, 0) > 0;
            NMTTDISPINFOW info{};
            info.hdr.hwndFrom = reinterpret_cast<HWND>(SendMessageW(
                handle, bar ? TB_GETTOOLTIPS : TCM_GETTOOLTIPS, 0, 0));
            info.hdr.idFrom = tool;
            info.hdr.code = TTN_GETDISPINFOW;
            SendMessageW(GetParent(handle), WM_NOTIFY, 0,
                         reinterpret_cast<LPARAM>(&info));
            return info.hdr.hwndFrom != nullptr && info.lpszText != nullptr
                       ? std::wstring(info.lpszText)
                       : std::wstring(L"(none)");
        };
        CommonSnapshot buttons;
        buttons.kind = "toolbar";
        buttons.items.resize(2);
        buttons.items[0].text = "Open";
        buttons.items[0].tip = "Open a file";
        buttons.items[1].tip = "Save the file";
        const WindowId toolbar = host.create_window("Toolbar", form);
        host.sync_common(toolbar, buttons);
        expect(tip_of(toolbar, 1) == L"Open a file" &&
                   tip_of(toolbar, 2) == L"Save the file",
               "the tips of Toolbar buttons");
        std::wstring unnamed = L"(no object)";
        if (IAccessible* bar = object_of(host.handle_of(toolbar))) {
            unnamed = told_of(bar, 2).name;
            bar->Release();
        }
        expect(unnamed == L"Save the file",
               "a button with only a ToolTipText is named by it");
        buttons.show_tips = false;
        host.sync_common(toolbar, buttons);
        expect(tip_of(toolbar, 2).empty(), "ShowTips False hides them");

        CommonSnapshot tabs;
        tabs.kind = "tabstrip";
        tabs.items.resize(2);
        tabs.items[0].text = "One";
        tabs.items[1].text = "Two";
        tabs.items[1].tip = "The second tab";
        const WindowId strip = host.create_window("TabStrip", form);
        host.sync_common(strip, tabs);
        expect(
            tip_of(strip, 1) == L"The second tab" && tip_of(strip, 0).empty(),
            "the tips of tabs");

        CommonSnapshot panels;
        panels.kind = "statusbar";
        panels.items.resize(2);
        panels.items[0].text = "Ready";
        panels.items[1].text = "NUM";
        panels.items[1].tip = "Num Lock";
        const WindowId status = host.create_window("StatusBar", form);
        host.sync_common(status, panels);
        HWND tips = nullptr;
        EnumThreadWindows(
            GetCurrentThreadId(),
            [](HWND candidate, LPARAM found) -> BOOL {
                wchar_t name[32]{};
                GetClassNameW(candidate, name, 32);
                // The form's tip window has no owner; the controls' have.
                if (std::wstring(name) == TOOLTIPS_CLASSW &&
                    GetWindow(candidate, GW_OWNER) == nullptr) {
                    *reinterpret_cast<HWND*>(found) = candidate;
                    return FALSE;
                }
                return TRUE;
            },
            reinterpret_cast<LPARAM>(&tips));
        const auto panel_tip = [&](UINT_PTR panel) {
            wchar_t text[64]{};
            TTTOOLINFOW tool{};
            tool.cbSize = TTTOOLINFOW_V2_SIZE;
            tool.hwnd = host.handle_of(status);
            tool.uId = panel;
            tool.lpszText = text;
            if (tips != nullptr) {
                SendMessageW(tips, TTM_GETTEXTW, 64,
                             reinterpret_cast<LPARAM>(&tool));
            }
            return std::wstring(text);
        };
        expect(panel_tip(2) == L"Num Lock" && panel_tip(1).empty(),
               "the tips of StatusBar panels");
        panels.items[1].tip.clear();
        host.sync_common(status, panels);
        expect(panel_tip(2).empty(), "a panel without a tip loses its tool");
        host.destroy_window(status);
        host.destroy_window(strip);
        host.destroy_window(toolbar);
    }

    {
        // The extended styles of a ListView, in every view.
        const WindowId view = host.create_window("ListView", form);
        CommonSnapshot snapshot;
        snapshot.kind = "listview";
        snapshot.view = 0;
        snapshot.hover_selection = true;
        snapshot.hot_tracking = true;
        snapshot.column_reorder = true;
        snapshot.gridlines = true;
        snapshot.flat_bars = true;
        host.sync_common(view, snapshot);
        expect(SendMessageW(host.handle_of(view), LVM_GETEXTENDEDLISTVIEWSTYLE,
                            0, 0) == 0x4159 + 2,
               "extended styles of a ListView");
        host.destroy_window(view);
    }

    {
        // What a screen reader is told of controls the system knows nothing
        // of (REQ-0322).
        const WindowId frame = host.create_window("Frame", form);
        host.set_bounds(frame, Rect{3000, 100, 2400, 1500});
        host.set_visible(frame, true);
        const WindowId image = host.create_window("Image", form);
        const WindowId hidden = host.create_window("Image", form);
        const WindowId line = host.create_window("Line", form);
        const WindowId shape = host.create_window("Shape", frame);
        host.set_bounds(image, Rect{1500, 2700, 600, 300});
        host.set_tooltip(image, "Logo");
        host.set_bounds(line, Rect{1500, 3150, 900, 0});
        host.set_bounds(shape, Rect{300, 300, 300, 300});
        host.set_visible(image, true);
        host.set_visible(line, true);
        host.set_visible(shape, true);
        const HWND window = host.handle_of(form);
        auto drawn = drawn_children(window);
        expect(drawn.size() == 2 && drawn[0].role == ROLE_SYSTEM_GRAPHIC &&
                   drawn[0].name == L"Logo" &&
                   drawn[1].role == ROLE_SYSTEM_SEPARATOR,
               "a visible Image and a Line are children of their form");
        if (!drawn.empty()) {
            POINT corner{MulDiv(1500, dpi(), 1440), MulDiv(2700, dpi(), 1440)};
            ClientToScreen(window, &corner);
            expect(
                drawn[0].place.left == corner.x &&
                    drawn[0].place.top == corner.y &&
                    drawn[0].place.right - corner.x == MulDiv(600, dpi(), 1440),
                "the place of an Image on the screen");
            VARIANT hit{};
            IAccessible* object = object_of(window);
            expect(object != nullptr &&
                       object->accHitTest(corner.x + 3, corner.y + 3, &hit) ==
                           S_OK &&
                       hit.vt == VT_I4 && hit.lVal == static_cast<LONG>(image),
                   "the Image under the pointer");
            if (object != nullptr) {
                object->Release();
            }
        }
        host.set_visible(hidden, true);
        host.set_enabled(hidden, false);
        drawn = drawn_children(window);
        expect(drawn.size() == 3 && drawn[1].name.empty() &&
                   drawn[1].state == STATE_SYSTEM_UNAVAILABLE,
               "a disabled Image without a ToolTipText");
        drawn = drawn_children(host.handle_of(frame));
        expect(drawn.size() == 1 && drawn[0].role == ROLE_SYSTEM_GRAPHIC,
               "a Shape is a child of its Frame");

        const WindowId picture_button =
            host.create_window("CommandButton", form);
        host.set_tooltip(picture_button, "Save");
        const HWND face = host.handle_of(picture_button);
        Told told = told_of(face);
        expect(told.role == ROLE_SYSTEM_PUSHBUTTON && told.name == L"Save",
               "a button without a caption has its ToolTipText as name");
        host.set_text(picture_button, "Store");
        expect(told_of(face).name == L"Store", "a caption is the name");

        const WindowId checks = host.create_window("ListBox:c", form);
        host.set_items(checks, {"one", "two"});
        host.set_list_checks(checks, {false, true});
        if (IAccessible* object = object_of(host.handle_of(checks))) {
            const Told one = told_of(object, 1);
            const Told two = told_of(object, 2);
            expect(one.role == ROLE_SYSTEM_CHECKBUTTON && one.name == L"one" &&
                       (one.state & STATE_SYSTEM_CHECKED) == 0 &&
                       two.name == L"two" &&
                       (two.state & STATE_SYSTEM_CHECKED) != 0,
                   "the items of a list with check boxes");
            VARIANT first{};
            first.vt = VT_I4;
            first.lVal = 1;
            object->accDoDefaultAction(first);
            expect(wait_for(host, "UserCheck", event) && event.window == checks,
                   "a screen reader checks an item");
            // The object answers after its window is gone.
            host.destroy_window(checks);
            expect(told_of(object, 1).role != ROLE_SYSTEM_CHECKBUTTON,
                   "an object that outlives its window");
            object->Release();
        } else {
            expect(false, "the object of a list with check boxes");
        }

        const WindowId bar = host.create_window("FlatHScrollBar", form);
        host.set_scroll(bar, 0, 200, 50, 1, 1);
        told = told_of(host.handle_of(bar));
        expect(told.role == ROLE_SYSTEM_SCROLLBAR && told.value == L"25",
               "the role and value of a flat scroll bar");

        const WindowId picker = host.create_window("DTPicker:00", form);
        told = told_of(host.handle_of(picker));
        expect(told.role == ROLE_SYSTEM_COMBOBOX && !told.value.empty(),
               "the date of a DTPicker");
        const WindowId month = host.create_window("MonthView", form);
        expect(!told_of(host.handle_of(month)).value.empty(),
               "the date of a MonthView");
        for (const WindowId window_id :
             {month, picker, bar, picture_button, line, hidden, image, frame}) {
            host.destroy_window(window_id);
        }
    }

    // Windows Vista and 7 do not have the function that gives the stack.
    std::uintptr_t low = 0;
    std::uintptr_t high = 0;
    std::uintptr_t old_low = 0;
    std::uintptr_t old_high = 0;
    wfc::thread_stack_limits(low, high);
    wfc::thread_stack_limits_before_windows_8(old_low, old_high);
    expect(low != 0U && low == old_low && high == old_high,
           "the stack limits as Windows Vista and 7 find them");

    expect(hidings_when_destroyed(host, true) == 1,
           "a form that closes leaves nothing on the screen");
    expect(hidings_when_destroyed(host, false) == 0,
           "a hidden form that closes is not shown");

    PostMessageW(host.handle_of(form), WM_CLOSE, 0, 0);
    expect(wait_for(host, "Close", event) && event.window == form,
           "closing the window becomes a Close event");

    host.destroy_window(form);
    expect(host.exhausted(), "no windows left");
    if (failures != 0) {
        std::cerr << failures << " failure(s)\n";
        return EXIT_FAILURE;
    }
    std::cout << "win32 host tests passed\n";
    return EXIT_SUCCESS;
}

#else

int main() {
    return 77;
}

#endif
