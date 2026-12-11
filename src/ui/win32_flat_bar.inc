// The window of a FlatScrollBar, drawn as MSCOMCT2.OCX draws it. The flat
// scroll bars of the common controls belong to a window's frame and do not
// take every size; this one fills its window. It answers the SBM_ messages of
// a scroll bar control and sends WM_HSCROLL or WM_VSCROLL to its parent.
// Included by win32_host.cpp.

constexpr wchar_t kFlatBarClass[] = L"WfcFlatScrollBar";
// wParam: the Appearance in the low word, the Arrows in the high word; lParam:
// not 0 for a horizontal bar.
constexpr UINT kFlatBarLook = WM_USER + 1;

class FlatBar final {
public:
    static LRESULT CALLBACK proc(const HWND hwnd, const UINT message,
                                 const WPARAM wparam, const LPARAM lparam) {
        auto* bar =
            reinterpret_cast<FlatBar*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (message == WM_NCCREATE) {
            SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                              reinterpret_cast<LONG_PTR>(new FlatBar(hwnd)));
        } else if (message == WM_NCDESTROY) {
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            delete bar;
        } else if (bar != nullptr) {
            LRESULT result = 0;
            if (bar->handle(message, wparam, lparam, result)) {
                return result;
            }
        }
        return DefWindowProcW(hwnd, message, wparam, lparam);
    }

private:
    enum class Part { none, up, page_up, thumb, page_down, down };

    // The places of the parts along the bar, in pixels.
    struct Layout {
        int length{0};
        int thickness{0};
        int arrow{0};
        int thumb_at{0};
        int thumb{0};  // 0: the bar cannot move
    };

    static constexpr UINT_PTR kRepeat = 1;

    HWND hwnd_;
    SCROLLINFO info_{};
    bool across_{true};
    int appearance_{1};
    int arrows_{0};
    Part pressed_{Part::none};
    Part hot_{Part::none};
    int grip_{0};  // where the pointer holds the thumb
    bool tracking_leave_{false};

    explicit FlatBar(const HWND hwnd) : hwnd_(hwnd) {
        info_.nMax = 100;
        info_.nPage = 1;
    }

    [[nodiscard]] int range() const {
        return std::max(
            info_.nMax - static_cast<int>(info_.nPage) + 1 - info_.nMin, 0);
    }

    [[nodiscard]] Layout layout() const {
        RECT client{};
        GetClientRect(hwnd_, &client);
        Layout out;
        out.length = across_ ? client.right : client.bottom;
        out.thickness = across_ ? client.bottom : client.right;
        out.arrow = std::min(GetSystemMetrics(across_ ? SM_CXHSCROLL  //
                                                      : SM_CYVSCROLL),
                             out.length / 2);
        const int track = out.length - 2 * out.arrow;
        const int wide = range();
        if (wide == 0 || track < 10 || IsWindowEnabled(hwnd_) == FALSE) {
            return out;
        }
        out.thumb = std::clamp(MulDiv(track, static_cast<int>(info_.nPage),  //
                                      wide + 1),
                               8, track - 2);
        const int position = pressed_ == Part::thumb ? info_.nTrackPos  //
                                                     : info_.nPos;
        out.thumb_at =
            out.arrow + MulDiv(track - out.thumb, position - info_.nMin, wide);
        return out;
    }

    [[nodiscard]] bool usable(const Part part) const {
        if (IsWindowEnabled(hwnd_) == FALSE || range() == 0) {
            return false;
        }
        return part == Part::up     ? arrows_ != 2
               : part == Part::down ? arrows_ != 1
                                    : part != Part::none;
    }

    [[nodiscard]] Part part_at(const LPARAM position) const {
        const Layout at = layout();
        const int x = static_cast<short>(LOWORD(position));
        const int y = static_cast<short>(HIWORD(position));
        const int along = across_ ? x : y;
        const int side = across_ ? y : x;
        if (side < 0 || side >= at.thickness || along < 0 ||
            along >= at.length) {
            return Part::none;
        }
        if (along < at.arrow) {
            return Part::up;
        }
        if (along >= at.length - at.arrow) {
            return Part::down;
        }
        if (at.thumb == 0) {
            return Part::none;
        }
        return along < at.thumb_at              ? Part::page_up
               : along < at.thumb_at + at.thumb ? Part::thumb
                                                : Part::page_down;
    }

    void send(const WPARAM request) const {
        SendMessageW(GetParent(hwnd_), across_ ? WM_HSCROLL : WM_VSCROLL,
                     request, reinterpret_cast<LPARAM>(hwnd_));
    }

    void send(const Part part) const {
        if (part == Part::up) {
            send(static_cast<WPARAM>(SB_LINEUP));
        } else if (part == Part::down) {
            send(static_cast<WPARAM>(SB_LINEDOWN));
        } else if (part == Part::page_up) {
            send(static_cast<WPARAM>(SB_PAGEUP));
        } else if (part == Part::page_down) {
            send(static_cast<WPARAM>(SB_PAGEDOWN));
        }
    }

    void redraw() const { InvalidateRect(hwnd_, nullptr, FALSE); }

    void drag(const LPARAM position) {
        const Layout at = layout();
        const int travel = at.length - 2 * at.arrow - at.thumb;
        const int along = across_ ? static_cast<short>(LOWORD(position))
                                  : static_cast<short>(HIWORD(position));
        const int wanted =
            travel <= 0
                ? info_.nPos
                : info_.nMin +
                      MulDiv(std::clamp(along - grip_ - at.arrow, 0, travel),
                             range(), travel);
        if (wanted != info_.nTrackPos) {
            info_.nTrackPos = wanted;
            redraw();
            send(MAKEWPARAM(SB_THUMBTRACK, wanted));
        }
    }

    void release(const bool done) {
        const Part was = pressed_;
        if (was == Part::none) {
            return;
        }
        pressed_ = Part::none;
        KillTimer(hwnd_, kRepeat);
        if (GetCapture() == hwnd_) {
            ReleaseCapture();
        }
        if (was == Part::thumb && done) {
            send(MAKEWPARAM(SB_THUMBPOSITION, info_.nTrackPos));
        }
        send(static_cast<WPARAM>(SB_ENDSCROLL));
        redraw();
    }

    void draw_box(const HDC dc, RECT box, const Part part,
                  const bool arrow) const {
        const bool enabled = usable(part);
        const bool hot = enabled && pressed_ == Part::none && hot_ == part;
        const bool down = enabled && pressed_ == part && arrow;
        const bool relief = appearance_ == 0 || (appearance_ == 2 && hot);
        const bool inverse = appearance_ == 1 && (hot || pressed_ == part);
        FillRect(dc, &box,
                 GetSysColorBrush(inverse ? COLOR_BTNSHADOW : COLOR_BTNFACE));
        if (down || !relief) {
            FrameRect(dc, &box,
                      GetSysColorBrush(enabled ? COLOR_BTNSHADOW
                                               : COLOR_BTNHIGHLIGHT));
        } else {
            DrawEdge(dc, &box, EDGE_RAISED,
                     arrow ? BF_RECT
                           : static_cast<UINT>(BF_RECT) |
                                 static_cast<UINT>(BF_SOFT));
        }
        if (!arrow) {
            return;
        }
        // The triangle: four lines, its point to the left or up.
        const bool forward = part == Part::down;
        const HBRUSH ink = GetSysColorBrush(inverse    ? COLOR_BTNHIGHLIGHT
                                            : !enabled ? COLOR_BTNSHADOW
                                                       : COLOR_BTNTEXT);
        const int shift = down ? 1 : 0;
        const int x = (box.left + box.right) / 2 + shift;
        const int y = (box.top + box.bottom) / 2 + shift;
        for (int line = 0; line < 4; ++line) {
            const int step = forward ? 3 - line : line;
            const RECT part_of =
                across_
                    ? RECT{x - 2 + line, y - step, x - 1 + line, y + step + 1}
                    : RECT{x - step, y - 2 + line, x + step + 1, y - 1 + line};
            FillRect(dc, &part_of, ink);
        }
    }

    void paint() const {
        PAINTSTRUCT painting{};
        const HDC window = BeginPaint(hwnd_, &painting);
        const Layout at = layout();
        const int width = across_ ? at.length : at.thickness;
        const int height = across_ ? at.thickness : at.length;
        const HDC dc = CreateCompatibleDC(window);
        const HBITMAP bitmap = CreateCompatibleBitmap(
            window, std::max(width, 1), std::max(height, 1));
        const HGDIOBJ old_bitmap = SelectObject(dc, bitmap);
        // The track: every other pixel in the highlight color.
        static constexpr WORD kDots[8] = {0x55, 0xAA, 0x55, 0xAA,
                                          0x55, 0xAA, 0x55, 0xAA};
        const HBITMAP dots = CreateBitmap(8, 8, 1, 1, kDots);
        const HBRUSH track = CreatePatternBrush(dots);
        SetTextColor(dc, GetSysColor(COLOR_BTNHIGHLIGHT));
        SetBkColor(dc, GetSysColor(COLOR_BTNFACE));
        const RECT whole{0, 0, width, height};
        FillRect(dc, &whole, track);
        const auto box = [&](const int from, const int size) {
            return across_ ? RECT{from, 0, from + size, at.thickness}
                           : RECT{0, from, at.thickness, from + size};
        };
        draw_box(dc, box(0, at.arrow), Part::up, true);
        draw_box(dc, box(at.length - at.arrow, at.arrow), Part::down, true);
        if (at.thumb != 0) {
            draw_box(dc, box(at.thumb_at, at.thumb), Part::thumb, false);
        }
        BitBlt(window, 0, 0, width, height, dc, 0, 0, SRCCOPY);
        SelectObject(dc, old_bitmap);
        DeleteObject(track);
        DeleteObject(dots);
        DeleteObject(bitmap);
        DeleteDC(dc);
        EndPaint(hwnd_, &painting);
    }

    void hover(const Part part) {
        if (part != hot_) {
            hot_ = part;
            redraw();
        }
        if (part != Part::none && !tracking_leave_) {
            TRACKMOUSEEVENT leave{};
            leave.cbSize = sizeof(leave);
            leave.dwFlags = TME_LEAVE;
            leave.hwndTrack = hwnd_;
            tracking_leave_ = TrackMouseEvent(&leave) != FALSE;
        }
    }

    void press(const LPARAM position) {
        if ((GetWindowLongPtrW(hwnd_, GWL_STYLE) & WS_TABSTOP) != 0) {
            SetFocus(hwnd_);
        }
        const Part part = part_at(position);
        if (!usable(part)) {
            return;
        }
        pressed_ = part;
        SetCapture(hwnd_);
        if (part == Part::thumb) {
            info_.nTrackPos = info_.nPos;
            grip_ = (across_ ? static_cast<short>(LOWORD(position))
                             : static_cast<short>(HIWORD(position))) -
                    layout().thumb_at;
        } else {
            SetTimer(hwnd_, kRepeat, 400, nullptr);
            send(part);
        }
        redraw();
    }

    [[nodiscard]] bool key(const WPARAM code) const {
        switch (code) {
            case VK_LEFT:
            case VK_UP:
                send(static_cast<WPARAM>(SB_LINEUP));
                return true;
            case VK_RIGHT:
            case VK_DOWN:
                send(static_cast<WPARAM>(SB_LINEDOWN));
                return true;
            case VK_PRIOR:
                send(static_cast<WPARAM>(SB_PAGEUP));
                return true;
            case VK_NEXT:
                send(static_cast<WPARAM>(SB_PAGEDOWN));
                return true;
            default:
                return false;
        }
    }

    void take(const SCROLLINFO& wanted) {
        if ((wanted.fMask & SIF_RANGE) != 0) {
            info_.nMin = wanted.nMin;
            info_.nMax = wanted.nMax;
        }
        if ((wanted.fMask & SIF_PAGE) != 0) {
            info_.nPage = std::max(wanted.nPage, 1U);
        }
        if ((wanted.fMask & SIF_POS) != 0) {
            const int before = info_.nPos;
            info_.nPos =
                std::clamp(wanted.nPos, info_.nMin, info_.nMin + range());
            if (info_.nPos != before) {
                NotifyWinEvent(EVENT_OBJECT_VALUECHANGE, hwnd_, OBJID_CLIENT,
                               CHILDID_SELF);
            }
        }
        redraw();
    }

    // True when the message needs no more handling.
    [[nodiscard]] bool handle(const UINT message, const WPARAM wparam,
                              const LPARAM lparam, LRESULT& result) {
        switch (message) {
            case SBM_SETSCROLLINFO:
                take(*reinterpret_cast<const SCROLLINFO*>(lparam));
                result = info_.nPos;
                return true;
            case SBM_GETSCROLLINFO: {
                auto* out = reinterpret_cast<SCROLLINFO*>(lparam);
                out->nMin = info_.nMin;
                out->nMax = info_.nMax;
                out->nPage = info_.nPage;
                out->nPos = info_.nPos;
                out->nTrackPos = info_.nTrackPos;
                result = TRUE;
                return true;
            }
            case kFlatBarLook:
                appearance_ = LOWORD(wparam);
                arrows_ = HIWORD(wparam);
                across_ = lparam != 0;
                redraw();
                return true;
            case WM_ERASEBKGND:
                result = TRUE;
                return true;
            case WM_PAINT:
                paint();
                return true;
            case WM_SIZE:
            case WM_ENABLE:
                redraw();
                return false;
            case WM_GETDLGCODE:
                result = DLGC_WANTARROWS;
                return true;
            case WM_KEYDOWN:
                return usable(Part::thumb) && key(wparam);
            case WM_LBUTTONDOWN:
            case WM_LBUTTONDBLCLK:
                press(lparam);
                return true;
            case WM_MOUSEMOVE:
                if (pressed_ == Part::thumb) {
                    drag(lparam);
                } else {
                    hover(part_at(lparam));
                }
                return false;
            case WM_MOUSELEAVE:
                tracking_leave_ = false;
                hover(Part::none);
                return false;
            case WM_LBUTTONUP:
                release(true);
                return false;
            case WM_CAPTURECHANGED:
                release(false);
                return false;
            case WM_TIMER:
                if (wparam == kRepeat) {
                    // Repeats while the pointer stays on the part.
                    POINT at{};
                    GetCursorPos(&at);
                    ScreenToClient(hwnd_, &at);
                    SetTimer(hwnd_, kRepeat, 50, nullptr);
                    if (part_at(MAKELPARAM(at.x, at.y)) == pressed_) {
                        send(pressed_);
                    }
                    return true;
                }
                return false;
            default:
                return false;
        }
    }
};
