// Win32 rendering of the MSComctlLib controls (MP-0006): each control is a
// system common control rebuilt from a snapshot of the model, and user input
// becomes "ComctlInput" events (an action word and its argument) that the
// interpreter runs like the scripted `ui` actions. Included by win32_host.cpp
// inside namespace wfc::ui. Internal to the WFC runtime.

namespace {

[[nodiscard]] std::wstring wide_text(const std::string& text) {
    return widen(text);
}

// Hands `fresh` to the control (replacing and destroying `old`); returns the
// list now in use.
// The callback fields of a date picker's custom format: each run of X that is
// not in quotes.
[[nodiscard]] std::vector<std::string> callback_fields(
    const std::string& format) {
    std::vector<std::string> fields;
    bool quoted = false;
    for (std::size_t at = 0; at < format.size(); ++at) {
        if (format[at] == '\'') {
            quoted = !quoted;
        } else if (format[at] == 'X' && !quoted) {
            const std::size_t end =
                std::min(format.find_first_not_of('X', at), format.size());
            fields.push_back(format.substr(at, end - at));
            at = end - 1;
        }
    }
    return fields;
}

[[nodiscard]] void* replace_images(HWND hwnd, const UINT message,
                                   const WPARAM kind, void* old, void* fresh) {
    const LRESULT previous =
        SendMessageW(hwnd, message, kind, reinterpret_cast<LPARAM>(fresh));
    if (previous != 0 && reinterpret_cast<void*>(previous) != fresh) {
        ImageList_Destroy(reinterpret_cast<HIMAGELIST>(previous));
    }
    static_cast<void>(old);
    return fresh;
}

}  // namespace

void* Win32Host::build_image_list(const std::vector<long>& ids,
                                  const long width, const long height) {
    if (ids.empty() || width <= 0 || height <= 0) {
        return nullptr;
    }
    HIMAGELIST list = ImageList_Create(
        static_cast<int>(width), static_cast<int>(height),
        ILC_COLOR32 | ILC_MASK, static_cast<int>(ids.size()), 0);
    if (list == nullptr) {
        return nullptr;
    }
    HDC screen = GetDC(nullptr);
    for (const long id : ids) {
        HDC memory = CreateCompatibleDC(screen);
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(info.bmiHeader);
        info.bmiHeader.biWidth = static_cast<LONG>(width);
        info.bmiHeader.biHeight = -static_cast<LONG>(height);
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        HBITMAP bitmap =
            CreateDIBSection(screen, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (bitmap != nullptr) {
            const HGDIOBJ previous = SelectObject(memory, bitmap);
            RECT whole{0, 0, static_cast<LONG>(width),
                       static_cast<LONG>(height)};
            FillRect(memory, &whole,
                     static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
            const auto known = pictures_.find(id);
            if (known != pictures_.end()) {
                auto* const picture = static_cast<IPicture*>(known->second);
                OLE_XSIZE_HIMETRIC picture_width = 0;
                OLE_YSIZE_HIMETRIC picture_height = 0;
                picture->get_Width(&picture_width);
                picture->get_Height(&picture_height);
                picture->Render(memory, 0, 0, static_cast<LONG>(width),
                                static_cast<LONG>(height), 0, picture_height,
                                picture_width, -picture_height, nullptr);
            }
            SelectObject(memory, previous);
            ImageList_Add(list, bitmap, nullptr);
            DeleteObject(bitmap);
        }
        DeleteDC(memory);
    }
    ReleaseDC(nullptr, screen);
    return list;
}

static void month_day_states(const std::vector<double>& bold,
                             const SYSTEMTIME& first, int months,
                             MONTHDAYSTATE* states);
static std::string date_text(const SYSTEMTIME& time);
static void month_selection(HWND hwnd, SYSTEMTIME* selected);
static void select_days(HWND hwnd, double start, double end);
static void set_calendar_colors(
    HWND hwnd, UINT message, const std::vector<std::pair<int, long>>& colors);

// Sets the colours of a calendar (MCM_SETCOLOR and DTM_SETMCCOLOR share the
// MCSC_* indexes); an OLE colour with the high bit is a system colour.
static void set_calendar_colors(
    HWND const hwnd, const UINT message,
    const std::vector<std::pair<int, long>>& colors) {
    for (const auto& [index, color] : colors) {
        const auto value = static_cast<unsigned long>(color);
        const COLORREF reference =
            (value & 0x80000000UL) != 0
                ? GetSysColor(static_cast<int>(value & 0xFFUL))
                : static_cast<COLORREF>(value & 0xFFFFFFUL);
        SendMessageW(hwnd, message, static_cast<WPARAM>(index),
                     static_cast<LPARAM>(reference));
    }
}

// The button goes down in a calendar: on a title button the dates follow the
// scrolling; on anything else they are a click.
void Win32Host::month_pressed(Entry& entry, const int x, const int y,
                              const bool again) {
    MCHITTESTINFO info{};
    info.cbSize = offsetof(MCHITTESTINFO, rc);
    info.pt = POINT{x, y};
    SendMessageW(entry.hwnd, MCM_HITTEST, 0, reinterpret_cast<LPARAM>(&info));
    const bool scroll =
        info.uHit == MCHT_TITLEBTNNEXT || info.uHit == MCHT_TITLEBTNPREV;
    const bool day = (info.uHit & 0xFFFFFFU) == MCHT_CALENDARDATE;
    entry.month_press = scroll ? 2 : 1;
    entry.month_scroll.clear();
    entry.month_day = day;
    entry.month_again = again && day;
    SYSTEMTIME selected[2] = {};
    month_selection(entry.hwnd, selected);
    entry.month_start = date_text(selected[0]);
    if (entry.month_again) {
        queue(UiEvent{
            entry.id, "ComctlInput", {"datedblclick", date_text(info.st)}});
    }
}

void Win32Host::month_released(Entry& entry) {
    if (entry.month_again && entry.hwnd != nullptr) {
        // The second release of a double click clicks again, and without
        // MultiSelect selects again, as in Visual Basic 6; the system calendar
        // tells nothing of it.
        SYSTEMTIME selected[2] = {};
        month_selection(entry.hwnd, selected);
        const std::string start = date_text(selected[0]);
        if ((GetWindowLongPtrW(entry.hwnd, GWL_STYLE) & MCS_MULTISELECT) == 0) {
            queue(UiEvent{entry.id,
                          "ComctlInput",
                          {"selchange", start + " " + start + " click"}});
        }
        queue(UiEvent{entry.id, "ComctlInput", {"dateclick", start}});
    }
    entry.month_press = 0;
    entry.month_again = false;
}

// Windows broke off the press on a calendar, as when the window of another
// program comes to the front. The system calendar posts itself a release of the
// button then, which is none for the program: as in Visual Basic 6 there is no
// MouseUp and no Click, only the DateClick of a range.
void Win32Host::month_broken_off(Entry& entry) {
    const long held = std::exchange(entry.month_buttons, 0);
    if (held == 0) {
        return;
    }
    press_target_ = kNoWindow;
    swallow_click_ = false;
    if ((held & 1) != 0 && entry.month_press == 1 && entry.month_day &&
        (GetWindowLongPtrW(entry.hwnd, GWL_STYLE) & MCS_MULTISELECT) != 0) {
        SYSTEMTIME selected[2] = {};
        month_selection(entry.hwnd, selected);
        queue(UiEvent{
            entry.id, "ComctlInput", {"dateclick", date_text(selected[0])}});
    }
    entry.month_press = 0;
    entry.month_again = false;
}

bool Win32Host::month_hit(const WindowId window, const double x, const double y,
                          long& area, double& date) {
    const auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr) {
        return false;
    }
    MCHITTESTINFO info{};
    // The first four members: the version of the control may predate rc.
    info.cbSize = offsetof(MCHITTESTINFO, rc);
    info.pt = POINT{
        static_cast<LONG>(std::floor(x * static_cast<double>(dpi_x_) / 1440.0)),
        static_cast<LONG>(
            std::floor(y * static_cast<double>(dpi_y_) / 1440.0))};
    SendMessageW(entry->hwnd, MCM_HITTEST, 0, reinterpret_cast<LPARAM>(&info));
    // The values of MonthViewHitTestAreas (mvwCalendarBack is 0).
    switch (info.uHit) {
        case MCHT_CALENDARBK:
            area = 0;
            break;
        case MCHT_CALENDARDATE:
            area = 1;
            break;
        case MCHT_CALENDARDATENEXT:
            area = 2;
            break;
        case MCHT_CALENDARDATEPREV:
            area = 3;
            break;
        case MCHT_CALENDARDAY:
            area = 4;
            break;
        case MCHT_CALENDARWEEKNUM:
            area = 5;
            break;
        case MCHT_TITLEBK:
            area = 7;
            break;
        case MCHT_TITLEBTNNEXT:
            area = 8;
            break;
        case MCHT_TITLEBTNPREV:
            area = 9;
            break;
        case MCHT_TITLEMONTH:
            area = 10;
            break;
        case MCHT_TITLEYEAR:
            area = 11;
            break;
        case MCHT_TODAYLINK:
            area = 12;
            break;
        default:
            area = 6;  // mvwNoWhere
            break;
    }
    double serial = 0;
    if (SystemTimeToVariantTime(&info.st, &serial) != 0) {
        date = serial;
    }
    return true;
}

bool Win32Host::month_size(const WindowId window, const long rows,
                           const long columns, double& width, double& height) {
    const auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr) {
        return false;
    }
    RECT one{};
    if (SendMessageW(entry->hwnd, MCM_GETMINREQRECT, 0,
                     reinterpret_cast<LPARAM>(&one)) == 0) {
        return false;
    }
    // The months stand two pixels apart and share the line of today.
    const auto across = static_cast<double>(std::max(1L, columns));
    const auto down = static_cast<double>(std::max(1L, rows));
    constexpr double kGap = 2.0;
    constexpr double kToday = 15.0;
    width = (static_cast<double>(one.right - one.left) * across +
             kGap * (across - 1.0)) *
            1440.0 / static_cast<double>(dpi_x_);
    height = (static_cast<double>(one.bottom - one.top) * down -
              kToday * (down - 1.0)) *
             1440.0 / static_cast<double>(dpi_y_);
    return true;
}

bool Win32Host::animate(const WindowId window, const std::string& action,
                        const std::string& path, const long repeat,
                        const long first, const long last) {
    const auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr) {
        return true;
    }
    HWND const hwnd = entry->hwnd;
    if (action == "open") {
        const std::wstring file = wide_text(path);
        return SendMessageW(hwnd, ACM_OPENW, 0,
                            reinterpret_cast<LPARAM>(file.c_str())) != FALSE;
    } else if (action == "play") {
        SendMessageW(
            hwnd, ACM_PLAY, static_cast<WPARAM>(repeat),
            MAKELPARAM(static_cast<WORD>(first), static_cast<WORD>(last)));
    } else if (action == "stop") {
        SendMessageW(hwnd, ACM_STOP, 0, 0);
    } else if (action == "close") {
        SendMessageW(hwnd, ACM_OPENW, 0, 0);
        InvalidateRect(hwnd, nullptr, TRUE);  // its last frame goes away
    }
    return true;
}

// Whether two states of a list view differ in their rows only.
static bool same_list_frame(const CommonSnapshot& a, const CommonSnapshot& b) {
    const auto flags = [](const CommonSnapshot& s) {
        return std::tie(s.view, s.hide_headers, s.checkboxes, s.gridlines,
                        s.full_row, s.hover_selection, s.hot_tracking,
                        s.column_reorder, s.flat_bars, s.images, s.small_images,
                        s.image_width, s.image_height, s.small_width,
                        s.small_height);
    };
    return flags(a) == flags(b) &&
           std::equal(a.columns.begin(), a.columns.end(), b.columns.begin(),
                      b.columns.end(),
                      [](const CommonItem& x, const CommonItem& y) {
                          return x.text == y.text && x.width == y.width &&
                                 x.alignment == y.alignment;
                      });
}

// Puts a row in a list view: a new one, or what changed from `before`.
static void put_list_row(HWND const hwnd, const CommonSnapshot& snapshot,
                         const std::size_t at, const CommonItem* const before) {
    const CommonItem& item = snapshot.items[at];
    const auto picture = [&](const CommonItem& of) {
        const long shown = snapshot.view == 0 ? of.image : of.image2;
        return shown >= 0 ? static_cast<int>(shown) : I_IMAGENONE;
    };
    if (before == nullptr || before->text != item.text ||
        before->index != item.index || picture(*before) != picture(item)) {
        std::wstring text = wide_text(item.text);
        LVITEMW row{};
        row.mask = LVIF_TEXT | LVIF_PARAM | LVIF_IMAGE;
        row.iImage = picture(item);
        row.iItem = static_cast<int>(at);
        row.pszText = text.data();
        row.lParam = item.index;
        SendMessageW(hwnd, before == nullptr ? LVM_INSERTITEMW : LVM_SETITEMW,
                     0, reinterpret_cast<LPARAM>(&row));
    }
    const std::size_t old_cells = before == nullptr ? 0U : before->cells.size();
    for (std::size_t c = 0; c < std::max(item.cells.size(), old_cells); ++c) {
        const std::string text =
            c < item.cells.size() ? item.cells[c] : std::string{};
        if (c < old_cells && before->cells[c] == text) {
            continue;
        }
        std::wstring cell = wide_text(text);
        LVITEMW sub{};
        sub.iSubItem = static_cast<int>(c) + 1;
        sub.pszText = cell.data();
        SendMessageW(hwnd, LVM_SETITEMTEXTW, at,
                     reinterpret_cast<LPARAM>(&sub));
    }
    const bool was_checked = before != nullptr && before->checked;
    if (snapshot.checkboxes && item.checked != was_checked) {
        LVITEMW state{};
        state.stateMask = LVIS_STATEIMAGEMASK;
        state.state = INDEXTOSTATEIMAGEMASK(item.checked ? 2 : 1);
        SendMessageW(hwnd, LVM_SETITEMSTATE, at,
                     reinterpret_cast<LPARAM>(&state));
    }
}

// Changes the rows of a list view that differ from the ones it shows, and its
// selection. The window keeps its place and its keyboard focus.
static void update_list_rows(HWND const hwnd, const CommonSnapshot& before,
                             const CommonSnapshot& snapshot) {
    const std::size_t shared =
        std::min(before.items.size(), snapshot.items.size());
    for (std::size_t i = before.items.size(); i > shared; --i) {
        SendMessageW(hwnd, LVM_DELETEITEM, i - 1U, 0);
    }
    for (std::size_t i = 0; i < snapshot.items.size(); ++i) {
        put_list_row(hwnd, snapshot, i,
                     i < shared ? &before.items[i] : nullptr);
    }
    const auto next = [&](const LRESULT from) {
        return SendMessageW(hwnd, LVM_GETNEXTITEM, static_cast<WPARAM>(from),
                            LVNI_SELECTED);
    };
    const LRESULT first = next(-1);
    if (first == snapshot.selected && (first < 0 || next(first) < 0)) {
        return;
    }
    LVITEMW state{};
    state.stateMask = LVIS_SELECTED;
    SendMessageW(hwnd, LVM_SETITEMSTATE, static_cast<WPARAM>(-1),
                 reinterpret_cast<LPARAM>(&state));
    if (snapshot.selected >= 0) {
        state.state = LVIS_SELECTED;
        SendMessageW(hwnd, LVM_SETITEMSTATE,
                     static_cast<WPARAM>(snapshot.selected),
                     reinterpret_cast<LPARAM>(&state));
    }
}

void Win32Host::sync_common(const WindowId window,
                            const CommonSnapshot& snapshot) {
    auto* entry = find(window);
    if (entry == nullptr || entry->hwnd == nullptr) {
        return;
    }
    HWND hwnd = entry->hwnd;
    const std::string& kind = snapshot.kind;
    entry->applying = true;
    entry->item_tips.clear();
    if (snapshot.show_tips) {
        for (const auto& item : snapshot.items) {
            entry->item_tips.push_back(item.tip);
        }
    }
    if (kind == "progressbar") {
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        style = snapshot.smooth ? (style | PBS_SMOOTH) : (style & ~PBS_SMOOTH);
        style = snapshot.vertical ? (style | PBS_VERTICAL)
                                  : (style & ~PBS_VERTICAL);
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);
        SendMessageW(hwnd, PBM_SETRANGE32, snapshot.min, snapshot.max);
        SendMessageW(hwnd, PBM_SETPOS, snapshot.value, 0);
    } else if (kind == "slider") {
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        style &= ~static_cast<LONG_PTR>(TBS_VERT | TBS_NOTICKS | TBS_BOTH |
                                        TBS_TOP | TBS_ENABLESELRANGE);
        if (snapshot.vertical) {
            style |= TBS_VERT;
        }
        if (snapshot.tick_style == 3) {
            style |= TBS_NOTICKS;
        } else if (snapshot.tick_style == 2) {
            style |= TBS_BOTH;
        } else if (snapshot.tick_style == 1) {
            style |= TBS_TOP;
        }
        if (snapshot.select_range) {
            style |= TBS_ENABLESELRANGE;
        }
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);
        SendMessageW(hwnd, TBM_SETRANGEMIN, FALSE, snapshot.min);
        SendMessageW(hwnd, TBM_SETRANGEMAX, FALSE, snapshot.max);
        SendMessageW(hwnd, TBM_SETPOS, TRUE, snapshot.value);
        SendMessageW(hwnd, TBM_SETLINESIZE, 0,
                     std::max<long>(1, snapshot.small_change));
        SendMessageW(hwnd, TBM_SETPAGESIZE, 0,
                     std::max<long>(1, snapshot.large_change));
        SendMessageW(hwnd, TBM_SETTICFREQ,
                     std::max<long>(1, snapshot.tick_frequency), 0);
        if (snapshot.select_range) {
            SendMessageW(hwnd, TBM_SETSEL, TRUE,
                         MAKELPARAM(snapshot.sel_start,
                                    snapshot.sel_start + snapshot.sel_length));
        }
    } else if (kind == "animation") {
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        style &= ~static_cast<LONG_PTR>(ACS_CENTER | ACS_TRANSPARENT);
        if (snapshot.center) {
            style |= ACS_CENTER;
        }
        if (snapshot.transparent) {
            style |= ACS_TRANSPARENT;
        }
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);
    } else if (kind == "dtpicker") {
        // Another width needs the format set again, which loses the selected
        // field; another text only the date (below).
        bool widths_changed = entry->callbacks.size() != snapshot.items.size();
        bool texts_changed = false;
        for (std::size_t at = 0; !widths_changed && at < snapshot.items.size();
             ++at) {
            widths_changed =
                entry->callbacks[at].text != snapshot.items[at].text ||
                entry->callbacks[at].width != snapshot.items[at].width;
            texts_changed = texts_changed ||
                            entry->callbacks[at].key != snapshot.items[at].key;
        }
        entry->callbacks = snapshot.items;
        if (widths_changed) {
            SendMessageW(hwnd, DTM_SETFORMATW, 0,
                         reinterpret_cast<LPARAM>(L" "));
        }
        const auto to_system = [](const double serial) {
            SYSTEMTIME time{};
            VariantTimeToSystemTime(serial, &time);
            return time;
        };
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        style &= ~static_cast<LONG_PTR>(DTS_LONGDATEFORMAT |
                                        DTS_SHORTDATEFORMAT | DTS_TIMEFORMAT);
        // DTS_LONGDATEFORMAT and DTS_SHORTDATEFORMAT are separate bits.
        style |= snapshot.style == 1   ? DTS_SHORTDATEFORMAT
                 : snapshot.style == 2 ? DTS_TIMEFORMAT
                                       : DTS_LONGDATEFORMAT;
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);
        if (snapshot.style == 3) {
            // The program is asked how wide its callback fields are when the
            // format is new, and what they show for each date.
            const SYSTEMTIME now = to_system(snapshot.date_value);
            char when[64];
            std::snprintf(when, sizeof(when), "%04d-%02d-%02d %02d:%02d:%02d",
                          now.wYear, now.wMonth, now.wDay, now.wHour,
                          now.wMinute, now.wSecond);
            const bool fresh = entry->callback_format != snapshot.text;
            if (fresh) {
                entry->callback_format = snapshot.text;
                for (const auto& field : callback_fields(snapshot.text)) {
                    queue(
                        UiEvent{window, "ComctlInput", {"formatsize", field}});
                }
            }
            if (fresh || entry->callback_asked != when) {
                entry->callback_asked = when;
                ask_callbacks(window, snapshot.text, when);
            }
            if (fresh || widths_changed) {
                const std::wstring format = wide_text(snapshot.text);
                SendMessageW(hwnd, DTM_SETFORMATW, 0,
                             reinterpret_cast<LPARAM>(format.c_str()));
                if (GetFocus() == hwnd) {
                    // No field is selected now: the arrow takes the first.
                    SendMessageW(hwnd, WM_KEYDOWN, VK_RIGHT, 0);
                }
            }
        } else {
            entry->callback_format.clear();
            SendMessageW(hwnd, DTM_SETFORMATW, 0, 0);
        }
        SYSTEMTIME limits[2] = {to_system(snapshot.date_min),
                                to_system(snapshot.date_max)};
        SendMessageW(hwnd, DTM_SETRANGE, GDTR_MIN | GDTR_MAX,
                     reinterpret_cast<LPARAM>(limits));
        set_calendar_colors(hwnd, DTM_SETMCCOLOR, snapshot.calendar_colors);
        if (snapshot.select_range) {
            SendMessageW(hwnd, DTM_SETSYSTEMTIME, GDT_NONE, 0);
        } else {
            SYSTEMTIME current = to_system(snapshot.date_value);
            if (texts_changed) {
                // The same date would not be drawn again.
                SYSTEMTIME other =
                    to_system(snapshot.date_value < snapshot.date_max
                                  ? (std::min)(snapshot.date_value + 1.0,
                                               snapshot.date_max)
                                  : snapshot.date_min);
                SendMessageW(hwnd, DTM_SETSYSTEMTIME, GDT_VALID,
                             reinterpret_cast<LPARAM>(&other));
            }
            SendMessageW(hwnd, DTM_SETSYSTEMTIME, GDT_VALID,
                         reinterpret_cast<LPARAM>(&current));
        }
        if (widths_changed || texts_changed) {
            InvalidateRect(hwnd, nullptr, TRUE);
            UpdateWindow(hwnd);
        }
    } else if (kind == "monthview") {
        const auto to_system = [](const double serial) {
            SYSTEMTIME time{};
            VariantTimeToSystemTime(serial, &time);
            return time;
        };
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        if (((style & MCS_MULTISELECT) != 0) != snapshot.multi_select) {
            // Fixed when the window is made: another one takes its place.
            hwnd = replace_calendar(*entry, snapshot.multi_select);
            style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        }
        style &= ~static_cast<LONG_PTR>(MCS_NOTODAY | MCS_NOTODAYCIRCLE |
                                        MCS_WEEKNUMBERS | WS_BORDER);
        if (!snapshot.show_today) {
            style |= MCS_NOTODAY | MCS_NOTODAYCIRCLE;
        }
        if (snapshot.week_numbers) {
            style |= MCS_WEEKNUMBERS;
        }
        if (snapshot.border) {
            style |= WS_BORDER;
        }
        LONG_PTR extended = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        extended &= ~static_cast<LONG_PTR>(WS_EX_CLIENTEDGE);
        if (snapshot.sunken) {
            extended |= WS_EX_CLIENTEDGE;
        }
        if (style != GetWindowLongPtrW(hwnd, GWL_STYLE) ||
            extended != GetWindowLongPtrW(hwnd, GWL_EXSTYLE)) {
            SetWindowLongPtrW(hwnd, GWL_STYLE, style);
            SetWindowLongPtrW(hwnd, GWL_EXSTYLE, extended);
            SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER |
                             SWP_NOACTIVATE | SWP_FRAMECHANGED);
        }
        SYSTEMTIME limits[2] = {to_system(snapshot.date_min),
                                to_system(snapshot.date_max)};
        SendMessageW(hwnd, MCM_SETRANGE, GDTR_MIN | GDTR_MAX,
                     reinterpret_cast<LPARAM>(limits));
        SendMessageW(
            hwnd, MCM_SETMAXSELCOUNT,
            static_cast<WPARAM>(std::max<long>(1, snapshot.max_select)), 0);
        // MCM_SETFIRSTDAYOFWEEK counts from Monday (0) to Sunday (6).
        SendMessageW(hwnd, MCM_SETFIRSTDAYOFWEEK, 0,
                     (snapshot.first_day + 5) % 7);
        set_calendar_colors(hwnd, MCM_SETCOLOR, snapshot.calendar_colors);
        SendMessageW(
            hwnd, MCM_SETMONTHDELTA,
            static_cast<WPARAM>(snapshot.scroll_rate > 0 ? snapshot.scroll_rate
                                                         : snapshot.months),
            0);
        select_days(hwnd, snapshot.date_start, snapshot.date_end);
        SYSTEMTIME full[2] = {};
        const auto in_view = SendMessageW(hwnd, MCM_GETMONTHRANGE, GMR_VISIBLE,
                                          reinterpret_cast<LPARAM>(full));
        const SYSTEMTIME first = to_system(snapshot.date_first);
        if (in_view > 0 &&
            (full[0].wYear != first.wYear || full[0].wMonth != first.wMonth)) {
            // The calendar scrolls as far as a selected day needs: to the last
            // month wanted, then to the first.
            const double last =
                snapshot.date_first + 31.0 * static_cast<double>(in_view - 1);
            for (const double day : {last, snapshot.date_first}) {
                const double inside =
                    std::clamp(day, std::floor(snapshot.date_min),
                               std::floor(snapshot.date_max));
                select_days(hwnd, inside, inside);
            }
            select_days(hwnd, snapshot.date_start, snapshot.date_end);
        }
        entry->bold_days = snapshot.bold_days;
        SYSTEMTIME shown[2] = {};
        const int months =
            static_cast<int>(SendMessageW(hwnd, MCM_GETMONTHRANGE, GMR_DAYSTATE,
                                          reinterpret_cast<LPARAM>(shown)));
        if (months > 0 && months <= 12) {
            MONTHDAYSTATE states[12] = {};
            month_day_states(entry->bold_days, shown[0], months, states);
            SendMessageW(hwnd, MCM_SETDAYSTATE, static_cast<WPARAM>(months),
                         reinterpret_cast<LPARAM>(states));
        }
        // Ask the program (GetDayBold) once for the months shown, and again
        // when MultiSelect changes (as the original does).
        const std::string asked = date_text(first) + " " +
                                  std::to_string(snapshot.months) +
                                  (snapshot.multi_select ? " m" : " s");
        if (asked != entry->bold_asked) {
            entry->bold_asked = asked;
            queue(UiEvent{
                window,
                "ComctlInput",
                {"getdaybold", date_text(to_system(snapshot.date_shown)) + " " +
                                   std::to_string(snapshot.days_shown)}});
        }
    } else if (kind == "updown") {
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        style &= ~static_cast<LONG_PTR>(UDS_HORZ | UDS_WRAP);
        if (!snapshot.vertical) {
            style |= UDS_HORZ;
        }
        if (snapshot.wrap) {
            style |= UDS_WRAP;
        }
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);
        SendMessageW(hwnd, UDM_SETRANGE32, snapshot.min, snapshot.max);
        SendMessageW(hwnd, UDM_SETPOS32, 0, snapshot.value);
        UDACCEL step{};
        step.nSec = 0;
        step.nInc = static_cast<UINT>(std::max<long>(1, snapshot.small_change));
        SendMessageW(hwnd, UDM_SETACCEL, 1, reinterpret_cast<LPARAM>(&step));
    } else if (kind == "tabstrip") {
        SendMessageW(hwnd, TCM_DELETEALLITEMS, 0, 0);
        entry->images = replace_images(
            hwnd, TCM_SETIMAGELIST, 0, entry->images,
            build_image_list(snapshot.images, snapshot.image_width,
                             snapshot.image_height));
        long at = 0;
        for (const auto& item : snapshot.items) {
            std::wstring text = wide_text(item.text);
            TCITEMW tab{};
            tab.mask = TCIF_TEXT | TCIF_IMAGE;
            tab.iImage =
                item.image >= 0 ? static_cast<int>(item.image) : I_IMAGENONE;
            tab.pszText = text.data();
            SendMessageW(hwnd, TCM_INSERTITEMW, static_cast<WPARAM>(at),
                         reinterpret_cast<LPARAM>(&tab));
            ++at;
        }
        if (snapshot.selected >= 0) {
            SendMessageW(hwnd, TCM_SETCURSEL,
                         static_cast<WPARAM>(snapshot.selected), 0);
        }
    } else if (kind == "statusbar") {
        SendMessageW(hwnd, SB_SIMPLE, snapshot.style == 1 ? TRUE : FALSE, 0);
        if (snapshot.style == 1) {
            std::wstring text = wide_text(snapshot.simple_text);
            SendMessageW(hwnd, SB_SETTEXTW, SB_SIMPLEID,
                         reinterpret_cast<LPARAM>(text.c_str()));
        } else {
            std::vector<int> edges;
            int right = 0;
            RECT area;
            GetClientRect(hwnd, &area);
            for (std::size_t i = 0; i < snapshot.items.size(); ++i) {
                const long width = snapshot.items[i].width;
                // Every panel keeps its own width (1440 twips by default);
                // the last one does not stretch to the end of the bar.
                right += static_cast<int>((width > 0 ? width : 1440) * dpi_x_ /
                                          1440);
                edges.push_back(right);
            }
            if (edges.empty()) {
                edges.push_back(-1);
            }
            SendMessageW(hwnd, SB_SETPARTS, edges.size(),
                         reinterpret_cast<LPARAM>(edges.data()));
            for (std::size_t i = 0; i < snapshot.items.size(); ++i) {
                std::wstring text = wide_text(snapshot.items[i].text);
                SendMessageW(hwnd, SB_SETTEXTW, i,
                             reinterpret_cast<LPARAM>(text.c_str()));
            }
        }
        panel_tips(*entry, snapshot.style == 1 ? 0 : snapshot.items.size());
    } else if (kind == "toolbar") {
        while (SendMessageW(hwnd, TB_BUTTONCOUNT, 0, 0) > 0) {
            SendMessageW(hwnd, TB_DELETEBUTTON, 0, 0);
        }
        SendMessageW(hwnd, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
        {  // Style tbrFlat is flat; TextAlignment 1 puts the text at the right
            LONG_PTR bar = GetWindowLongPtrW(hwnd, GWL_STYLE);
            bar = snapshot.style == 1 ? (bar | TBSTYLE_FLAT)
                                      : (bar & ~TBSTYLE_FLAT);
            bar = snapshot.text_align == 1 ? (bar | TBSTYLE_LIST)
                                           : (bar & ~TBSTYLE_LIST);
            SetWindowLongPtrW(hwnd, GWL_STYLE, bar);
        }
        void* bar_images = build_image_list(
            snapshot.images, snapshot.image_width, snapshot.image_height);
        const bool reserved = bar_images == nullptr;
        if (reserved) {
            // VB6 reserves the room of a 16 by 15 picture for every button
            // even when there is none; a blank list does the same here.
            HIMAGELIST blank =
                ImageList_Create(16, 15, ILC_COLOR32 | ILC_MASK, 1, 0);
            if (blank != nullptr) {  // one white picture, all of it masked
                HDC screen = GetDC(nullptr);
                HDC memory = CreateCompatibleDC(screen);
                HBITMAP white = CreateCompatibleBitmap(screen, 16, 15);
                const HGDIOBJ previous = SelectObject(memory, white);
                RECT whole{0, 0, 16, 15};
                FillRect(memory, &whole,
                         static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
                SelectObject(memory, previous);
                ImageList_AddMasked(blank, white, RGB(255, 255, 255));
                DeleteObject(white);
                DeleteDC(memory);
                ReleaseDC(nullptr, screen);
            }
            bar_images = blank;
        }
        entry->images =
            replace_images(hwnd, TB_SETIMAGELIST, 0, entry->images, bar_images);
        long at = 0;
        for (const auto& item : snapshot.items) {
            std::wstring text = wide_text(item.text) + L'\0';
            const INT_PTR text_index = SendMessageW(
                hwnd, TB_ADDSTRINGW, 0, reinterpret_cast<LPARAM>(text.c_str()));
            TBBUTTON button{};
            button.idCommand = static_cast<int>(at) + 1;
            button.iBitmap = item.image >= 0 ? static_cast<int>(item.image)
                             : reserved      ? 0
                                             : I_IMAGENONE;
            button.iString = static_cast<INT_PTR>(text_index);
            button.fsState =
                static_cast<BYTE>((item.enabled ? TBSTATE_ENABLED : 0) |
                                  (item.value == 1 ? TBSTATE_CHECKED : 0) |
                                  (item.visible ? 0 : TBSTATE_HIDDEN));
            switch (item.style) {
                case 1:
                    button.fsStyle = BTNS_CHECK | BTNS_AUTOSIZE;
                    break;
                case 2:
                    button.fsStyle = BTNS_CHECKGROUP | BTNS_AUTOSIZE;
                    break;
                case 3:
                    button.fsStyle = BTNS_SEP;
                    break;
                case 4:
                    button.fsStyle = BTNS_SEP;
                    button.iBitmap =
                        std::max<long>(8, item.width * dpi_x_ / 1440);
                    break;
                case 5:
                    button.fsStyle = BTNS_DROPDOWN | BTNS_AUTOSIZE;
                    break;
                default:
                    button.fsStyle = BTNS_BUTTON | BTNS_AUTOSIZE;
                    break;
            }
            button.fsStyle = static_cast<BYTE>(button.fsStyle | BTNS_SHOWTEXT);
            SendMessageW(hwnd, TB_INSERTBUTTONW, static_cast<WPARAM>(at),
                         reinterpret_cast<LPARAM>(&button));
            ++at;
        }
        SendMessageW(hwnd, TB_SETEXTENDEDSTYLE, 0,
                     TBSTYLE_EX_DRAWDDARROWS | TBSTYLE_EX_MIXEDBUTTONS);
        if (snapshot.images.empty()) {  // VB6 still reserves the picture
            SendMessageW(hwnd, TB_SETBITMAPSIZE, 0, MAKELPARAM(16, 15));
            // The smallest button (36 by 38 pixels): Wine does not derive it
            // from the picture it never gets.
            SendMessageW(hwnd, TB_SETBUTTONSIZE, 0, MAKELPARAM(36, 38));
        }
        SendMessageW(hwnd, TB_AUTOSIZE, 0, 0);
    } else if (kind == "treeview") {
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        // Style: bit 1 is the +/- buttons, bit 2 the lines (tvwTextOnly, 0,
        // draws neither); the spacing of Visual Basic 6 is 38 pixels then.
        const long tree_style = snapshot.style;
        const bool has_buttons = (tree_style & 2) != 0;
        const bool has_lines = (tree_style & 4) != 0;
        style |= TVS_SHOWSELALWAYS;
        style = has_buttons ? (style | TVS_HASBUTTONS)
                            : (style & ~static_cast<LONG_PTR>(TVS_HASBUTTONS));
        style = has_lines ? (style | TVS_HASLINES | TVS_LINESATROOT)
                          : (style & ~static_cast<LONG_PTR>(TVS_HASLINES |
                                                            TVS_LINESATROOT));
        if (tree_style == 0) {
            SendMessageW(hwnd, TVM_SETINDENT, 38, 0);
        }
        style = snapshot.checkboxes ? (style | TVS_CHECKBOXES)
                                    : (style & ~TVS_CHECKBOXES);
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);
        SendMessageW(hwnd, TVM_DELETEITEM, 0,
                     reinterpret_cast<LPARAM>(TVI_ROOT));
        entry->images = replace_images(
            hwnd, TVM_SETIMAGELIST, TVSIL_NORMAL, entry->images,
            build_image_list(snapshot.images, snapshot.image_width,
                             snapshot.image_height));
        std::vector<HTREEITEM> handles;
        for (const auto& item : snapshot.items) {
            std::wstring text = wide_text(item.text);
            TVINSERTSTRUCTW insert{};
            insert.hParent =
                item.parent < 0
                    ? TVI_ROOT
                    : handles[static_cast<std::size_t>(item.parent)];
            insert.hInsertAfter = TVI_LAST;
            insert.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_STATE |
                               TVIF_IMAGE | TVIF_SELECTEDIMAGE;
            insert.item.iImage =
                item.image >= 0 ? static_cast<int>(item.image) : I_IMAGENONE;
            insert.item.iSelectedImage =
                item.image2 >= 0
                    ? static_cast<int>(item.image2)
                    : (item.image >= 0 ? static_cast<int>(item.image)
                                       : I_IMAGENONE);
            insert.item.pszText = text.data();
            insert.item.lParam = item.index;
            insert.item.stateMask = TVIS_BOLD;
            insert.item.state = item.bold ? TVIS_BOLD : 0;
            handles.push_back(reinterpret_cast<HTREEITEM>(SendMessageW(
                hwnd, TVM_INSERTITEMW, 0, reinterpret_cast<LPARAM>(&insert))));
        }
        for (std::size_t i = 0; i < snapshot.items.size(); ++i) {
            if (snapshot.items[i].checked && snapshot.checkboxes) {
                TVITEMW check{};
                check.mask = TVIF_STATE | TVIF_HANDLE;
                check.hItem = handles[i];
                check.stateMask = TVIS_STATEIMAGEMASK;
                check.state = INDEXTOSTATEIMAGEMASK(2);
                SendMessageW(hwnd, TVM_SETITEMW, 0,
                             reinterpret_cast<LPARAM>(&check));
            }
            if (snapshot.items[i].expanded) {
                SendMessageW(hwnd, TVM_EXPAND, TVE_EXPAND,
                             reinterpret_cast<LPARAM>(handles[i]));
            }
        }
        if (snapshot.selected >= 0) {
            SendMessageW(
                hwnd, TVM_SELECTITEM, TVGN_CARET,
                reinterpret_cast<LPARAM>(
                    handles[static_cast<std::size_t>(snapshot.selected)]));
        }
    } else if (kind == "listview" && snapshot.view == 3 &&
               entry->list_shown.has_value() &&
               same_list_frame(*entry->list_shown, snapshot)) {
        update_list_rows(hwnd, *entry->list_shown, snapshot);
        entry->list_shown = snapshot;
    } else if (kind == "listview") {
        LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
        style &= ~static_cast<LONG_PTR>(LVS_TYPEMASK);
        style |= snapshot.view == 0   ? LVS_ICON
                 : snapshot.view == 1 ? LVS_SMALLICON
                 : snapshot.view == 2 ? LVS_LIST
                                      : LVS_REPORT;
        style |= LVS_SHOWSELALWAYS;
        style = snapshot.hide_headers ? (style | LVS_NOCOLUMNHEADER)
                                      : (style & ~LVS_NOCOLUMNHEADER);
        SetWindowLongPtrW(hwnd, GWL_STYLE, style);
        DWORD extended = 0;
        extended |= snapshot.checkboxes ? LVS_EX_CHECKBOXES : 0;
        extended |= snapshot.gridlines ? LVS_EX_GRIDLINES : 0;
        extended |= snapshot.full_row ? LVS_EX_FULLROWSELECT : 0;
        extended |= snapshot.hover_selection ? LVS_EX_TRACKSELECT : 0;
        extended |= snapshot.hot_tracking ? LVS_EX_ONECLICKACTIVATE : 0;
        extended |= snapshot.column_reorder ? LVS_EX_HEADERDRAGDROP : 0;
        extended |= snapshot.flat_bars ? LVS_EX_FLATSB : 0;
        extended |= LVS_EX_SUBITEMIMAGES | LVS_EX_LABELTIP;
        // Only the bits whose property changed: a style the program gave the
        // window itself (LVS_EX_HEADERDRAGDROP through its hWnd) survives
        // the rebuild that adding a row makes, as in VB6.
        constexpr DWORD owned = LVS_EX_CHECKBOXES | LVS_EX_GRIDLINES |
                                LVS_EX_FULLROWSELECT | LVS_EX_TRACKSELECT |
                                LVS_EX_ONECLICKACTIVATE |
                                LVS_EX_HEADERDRAGDROP | LVS_EX_FLATSB |
                                LVS_EX_SUBITEMIMAGES | LVS_EX_LABELTIP;
        const DWORD changed =
            entry->list_styled
                ? (extended ^ static_cast<DWORD>(entry->list_extended))
                : owned;
        if (changed != 0U) {
            SendMessageW(hwnd, LVM_SETEXTENDEDLISTVIEWSTYLE, changed, extended);
        }
        entry->list_extended = extended;
        entry->list_styled = true;
        // The places the user dragged the columns to stay.
        const HWND header =
            reinterpret_cast<HWND>(SendMessageW(hwnd, LVM_GETHEADER, 0, 0));
        const auto columns = static_cast<std::size_t>(std::max<LRESULT>(
            header != nullptr ? SendMessageW(header, HDM_GETITEMCOUNT, 0, 0)
                              : 0,
            0));
        std::vector<int> places(columns);
        if (columns != 0U) {
            SendMessageW(hwnd, LVM_GETCOLUMNORDERARRAY, columns,
                         reinterpret_cast<LPARAM>(places.data()));
        }
        SendMessageW(hwnd, LVM_DELETEALLITEMS, 0, 0);
        while (SendMessageW(hwnd, LVM_DELETECOLUMN, 0, 0) != FALSE) {
        }
        entry->images = replace_images(
            hwnd, LVM_SETIMAGELIST, LVSIL_NORMAL, entry->images,
            build_image_list(snapshot.images, snapshot.image_width,
                             snapshot.image_height));
        entry->small_images = replace_images(
            hwnd, LVM_SETIMAGELIST, LVSIL_SMALL, entry->small_images,
            build_image_list(snapshot.small_images, snapshot.small_width,
                             snapshot.small_height));
        for (std::size_t i = 0; i < snapshot.columns.size(); ++i) {
            std::wstring text = wide_text(snapshot.columns[i].text);
            LVCOLUMNW column{};
            column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT | LVCF_SUBITEM;
            column.pszText = text.data();
            column.cx =
                static_cast<int>(snapshot.columns[i].width * dpi_x_ / 1440);
            column.fmt = snapshot.columns[i].alignment == 1   ? LVCFMT_RIGHT
                         : snapshot.columns[i].alignment == 2 ? LVCFMT_CENTER
                                                              : LVCFMT_LEFT;
            column.iSubItem = static_cast<int>(i);
            SendMessageW(hwnd, LVM_INSERTCOLUMNW, i,
                         reinterpret_cast<LPARAM>(&column));
        }
        if (columns != 0U && columns == snapshot.columns.size()) {
            SendMessageW(hwnd, LVM_SETCOLUMNORDERARRAY, columns,
                         reinterpret_cast<LPARAM>(places.data()));
        }
        for (std::size_t i = 0; i < snapshot.items.size(); ++i) {
            put_list_row(hwnd, snapshot, i, nullptr);
        }
        entry->list_shown = snapshot;
        if (snapshot.selected >= 0) {
            LVITEMW state{};
            state.stateMask = LVIS_SELECTED;
            state.state = LVIS_SELECTED;
            SendMessageW(hwnd, LVM_SETITEMSTATE,
                         static_cast<WPARAM>(snapshot.selected),
                         reinterpret_cast<LPARAM>(&state));
        }
    } else if (kind == "imagecombo") {
        SendMessageW(hwnd, CB_RESETCONTENT, 0, 0);
        entry->images = replace_images(
            hwnd, CBEM_SETIMAGELIST, 0, entry->images,
            build_image_list(snapshot.images, snapshot.image_width,
                             snapshot.image_height));
        for (std::size_t i = 0; i < snapshot.items.size(); ++i) {
            std::wstring text = wide_text(snapshot.items[i].text);
            COMBOBOXEXITEMW item{};
            item.mask =
                CBEIF_TEXT | CBEIF_INDENT | CBEIF_IMAGE | CBEIF_SELECTEDIMAGE;
            item.iImage = snapshot.items[i].image >= 0
                              ? static_cast<int>(snapshot.items[i].image)
                              : I_IMAGENONE;
            item.iSelectedImage =
                snapshot.items[i].image2 >= 0
                    ? static_cast<int>(snapshot.items[i].image2)
                    : (snapshot.items[i].image >= 0
                           ? static_cast<int>(snapshot.items[i].image)
                           : I_IMAGENONE);
            item.iItem = -1;
            item.pszText = text.data();
            item.iIndent = static_cast<int>(snapshot.items[i].indent);
            SendMessageW(hwnd, CBEM_INSERTITEMW, 0,
                         reinterpret_cast<LPARAM>(&item));
        }
        SendMessageW(hwnd, CB_SETCURSEL, static_cast<WPARAM>(snapshot.selected),
                     0);
        if (snapshot.selected < 0) {
            std::wstring text = wide_text(snapshot.text);
            SetWindowTextW(hwnd, text.c_str());
        }
        SendMessageW(hwnd, EM_SETREADONLY, snapshot.locked ? TRUE : FALSE, 0);
    }
    entry->applying = false;
}

// A notification of a common control: becomes a ComctlInput event.
// Bit n of a month's state is day n + 1 of it; `first` is the month the
// calendar starts at (any day of it).
static void month_day_states(const std::vector<double>& bold,
                             const SYSTEMTIME& first, const int months,
                             MONTHDAYSTATE* states) {
    for (int at = 0; at < months; ++at) {
        states[at] = 0;
        SYSTEMTIME month = first;
        const int index = month.wMonth - 1 + at;
        month.wYear = static_cast<WORD>(month.wYear + index / 12);
        month.wMonth = static_cast<WORD>(index % 12 + 1);
        for (int day = 1; day <= 31; ++day) {
            month.wDay = static_cast<WORD>(day);
            double serial = 0;
            if (SystemTimeToVariantTime(&month, &serial) == 0) {
                break;
            }
            if (std::find(bold.begin(), bold.end(), std::floor(serial)) !=
                bold.end()) {
                states[at] |= 1U << (day - 1);
            }
        }
    }
}

// `yyyy-mm-dd`.
static std::string date_text(const SYSTEMTIME& time) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d", time.wYear,
                  time.wMonth, time.wDay);
    return buffer;
}

// The first and the last day selected in a calendar of either style.
static void month_selection(HWND const hwnd, SYSTEMTIME* const selected) {
    if (SendMessageW(hwnd, MCM_GETSELRANGE, 0,
                     reinterpret_cast<LPARAM>(selected)) == 0) {
        SendMessageW(hwnd, MCM_GETCURSEL, 0,
                     reinterpret_cast<LPARAM>(selected));
        selected[1] = selected[0];
    }
}

static void select_days(HWND const hwnd, const double start, const double end) {
    SYSTEMTIME days[2] = {};
    VariantTimeToSystemTime(start, &days[0]);
    VariantTimeToSystemTime(end, &days[1]);
    const bool range = (GetWindowLongPtrW(hwnd, GWL_STYLE) & MCS_MULTISELECT);
    SendMessageW(hwnd, range ? MCM_SETSELRANGE : MCM_SETCURSEL, 0,
                 reinterpret_cast<LPARAM>(days));
}

// Puts a calendar of the other selection style in the place of this one.
HWND__* Win32Host::replace_calendar(Entry& entry, const bool multi_select) {
    HWND const old = entry.hwnd;
    HWND const parent = GetParent(old);
    RECT place{};
    GetWindowRect(old, &place);
    MapWindowPoints(nullptr, parent, reinterpret_cast<POINT*>(&place), 2);
    LONG_PTR style = GetWindowLongPtrW(old, GWL_STYLE);
    style = multi_select ? style | MCS_MULTISELECT
                         : style & ~static_cast<LONG_PTR>(MCS_MULTISELECT);
    HWND const made = CreateWindowExW(
        static_cast<DWORD>(GetWindowLongPtrW(old, GWL_EXSTYLE)),
        L"SysMonthCal32", L"", static_cast<DWORD>(style), place.left, place.top,
        place.right - place.left, place.bottom - place.top, parent,
        reinterpret_cast<HMENU>(static_cast<UINT_PTR>(entry.id)), own_module(),
        nullptr);
    if (made == nullptr) {
        return old;
    }
    SetWindowTheme(made, L"", L"");
    SetPropW(made, kIdProperty,
             reinterpret_cast<HANDLE>(static_cast<UINT_PTR>(entry.id)));
    SetWindowSubclass(made, Win32Support::mouse_proc, 1,
                      reinterpret_cast<DWORD_PTR>(this));
    SendMessageW(made, WM_SETFONT,
                 static_cast<WPARAM>(SendMessageW(old, WM_GETFONT, 0, 0)), 0);
    SetWindowPos(made, old, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    const bool focused = GetFocus() == old;
    entry.hwnd = made;
    entry.month_press = 0;
    entry.month_again = false;
    entry.month_buttons = 0;
    entry.month_scroll.clear();
    if (focused) {
        SetFocus(made);
    }
    refuse_ole_drops(old);
    DestroyWindow(old);
    return made;
}

bool Win32Host::item_tip(const void* raw_header, const std::intptr_t lparam) {
    const NMHDR& header = *static_cast<const NMHDR*>(raw_header);
    if (header.code != TTN_GETDISPINFOW) {
        return false;
    }
    // The tip window belongs to a Toolbar (the tool is the command of a
    // button, its index + 1) or to a TabStrip (the index of the tab).
    for (const auto& [id, entry] : windows_) {
        if (entry->hwnd == nullptr) {
            continue;
        }
        std::size_t index = 0;
        if (entry->kind == "Toolbar" &&
            reinterpret_cast<HWND>(SendMessageW(entry->hwnd, TB_GETTOOLTIPS, 0,
                                                0)) == header.hwndFrom) {
            if (header.idFrom == 0) {
                return false;
            }
            index = header.idFrom - 1;
        } else if (entry->kind == "TabStrip" &&
                   reinterpret_cast<HWND>(
                       SendMessageW(entry->hwnd, TCM_GETTOOLTIPS, 0, 0)) ==
                       header.hwndFrom) {
            index = header.idFrom;
        } else {
            continue;
        }
        auto* info = reinterpret_cast<NMTTDISPINFOW*>(lparam);
        item_tip_text_ = index < entry->item_tips.size()
                             ? widen(entry->item_tips[index])
                             : std::wstring{};
        info->lpszText = item_tip_text_.data();
        info->szText[0] = L'\0';
        info->hinst = nullptr;
        return true;
    }
    return false;
}

// The panels of a StatusBar show their ToolTipText wherever the pointer
// rests, as in VB6 (the bar's own tips show only for a cut text).
void Win32Host::panel_tips(Entry& entry, const std::size_t panels) {
    const auto shown = std::min(panels, entry.item_tips.size());
    const bool any =
        std::any_of(entry.item_tips.begin(), entry.item_tips.begin() + shown,
                    [](const std::string& tip) { return !tip.empty(); });
    if (tooltip_ == nullptr && (!any || !make_tooltip())) {
        return;
    }
    TTTOOLINFOW tool{};
    tool.cbSize = TTTOOLINFOW_V2_SIZE;
    tool.hwnd = entry.hwnd;
    for (std::size_t i = 0; i < entry.panel_tools; ++i) {
        tool.uId = i + 1;
        SendMessageW(tooltip_, TTM_DELTOOLW, 0,
                     reinterpret_cast<LPARAM>(&tool));
    }
    entry.panel_tools = shown;
    for (std::size_t i = 0; i < shown; ++i) {
        if (entry.item_tips[i].empty()) {
            continue;
        }
        std::wstring text = widen(entry.item_tips[i]);
        tool.uFlags = TTF_SUBCLASS;
        tool.uId = i + 1;
        SendMessageW(entry.hwnd, SB_GETRECT, i,
                     reinterpret_cast<LPARAM>(&tool.rect));
        tool.rect.top = 0;  // the bar may grow taller later
        tool.rect.bottom = 0x7FFF;
        tool.lpszText = text.data();
        SendMessageW(tooltip_, TTM_ADDTOOLW, 0,
                     reinterpret_cast<LPARAM>(&tool));
    }
}

// Asks the program for the text of each callback field at a date.
void Win32Host::ask_callbacks(const WindowId window, const std::string& format,
                              const std::string& when) {
    for (const auto& field : callback_fields(format)) {
        queue(UiEvent{window, "ComctlInput", {"format", field + " " + when}});
    }
}

bool Win32Host::common_notify(const void* raw_header,
                              const std::intptr_t lparam) {
    const NMHDR& header = *static_cast<const NMHDR*>(raw_header);
    if (item_tip(raw_header, lparam)) {
        return true;
    }
    const WindowId control = Win32Support::id_of(header.hwndFrom);
    auto* entry = find(control);
    // The callback fields of a date picker are answered while a snapshot is
    // applied too: the control formats then.
    const bool callback_code =
        header.code == DTN_FORMATW || header.code == DTN_FORMATQUERYW;
    if (entry == nullptr || (entry->applying && !callback_code)) {
        return false;
    }
    const auto post = [&](const std::string& action, const std::string& rest) {
        if (entry->applying) {
            return;
        }
        queue(UiEvent{control, "ComctlInput", {action, rest}});
    };
    const std::string& kind = entry->kind;
    if (kind == "UpDown" && header.code == UDN_DELTAPOS) {
        // An arrow, also at the end of the range. The program's position
        // comes back with the next snapshot. While the button is down the
        // first step is the one press_arrow told; without it this is a key.
        const auto* step = reinterpret_cast<const NMUPDOWN*>(lparam);
        int low = 0;
        int high = 0;
        SendMessageW(entry->hwnd, UDM_GETRANGE32,
                     reinterpret_cast<WPARAM>(&low),
                     reinterpret_cast<LPARAM>(&high));
        const bool up = (step->iDelta > 0) == (high >= low);
        if (entry->arrow == 0) {
            post(up ? "up" : "down", "");
        } else if (entry->arrow != 3 &&
                   !std::exchange(entry->arrow_told, false)) {
            post("step", up ? "up" : "down");
        }
        return true;
    }
    if (kind.rfind("DTPicker", 0) == 0) {
        const auto text = [](const SYSTEMTIME& time) {
            char buffer[48];
            std::snprintf(buffer, sizeof(buffer),
                          "%04d-%02d-%02d %02d:%02d:%02d", time.wYear,
                          time.wMonth, time.wDay, time.wHour, time.wMinute,
                          time.wSecond);
            return std::string(buffer);
        };
        const auto callback = [&](const std::wstring& field) {
            for (const auto& item : entry->callbacks) {
                if (item.text == narrow(field)) {
                    return &item;
                }
            }
            return static_cast<const CommonItem*>(nullptr);
        };
        if (header.code == DTN_FORMATW) {
            // A callback field (a run of X in the custom format): the
            // program's Format event gives its text.
            auto* format = reinterpret_cast<NMDATETIMEFORMATW*>(lparam);
            if (const auto* item = callback(format->pszFormat)) {
                const std::wstring shown = wide_text(item->key);
                wcsncpy_s(format->szDisplay, shown.c_str(), _TRUNCATE);
            }
            format->pszDisplay = format->szDisplay;
            return true;
        }
        if (header.code == DTN_FORMATQUERYW) {
            auto* query = reinterpret_cast<NMDATETIMEFORMATQUERYW*>(lparam);
            if (const auto* item = callback(query->pszFormat)) {
                query->szMax.cx = item->width;
            }
            return true;
        }
        if (header.code == DTN_WMKEYDOWNW) {
            auto* key = reinterpret_cast<NMDATETIMEWMKEYDOWNW*>(lparam);
            const int shift = (GetKeyState(VK_SHIFT) < 0 ? 1 : 0) |
                              (GetKeyState(VK_CONTROL) < 0 ? 2 : 0) |
                              (GetKeyState(VK_MENU) < 0 ? 4 : 0);
            post("keydown", narrow(key->pszFormat) + " " +
                                std::to_string(key->nVirtKey) + " " +
                                std::to_string(shift) + " " + text(key->st));
            return true;
        }
        if (header.code == DTN_DATETIMECHANGE) {
            const auto* change =
                reinterpret_cast<const NMDATETIMECHANGE*>(lparam);
            if (change->dwFlags == GDT_NONE) {
                post("check", "off");
            } else {
                post("value", text(change->st));
                const std::string when = text(change->st);
                if (!entry->callback_format.empty() &&
                    entry->callback_asked != when) {
                    entry->callback_asked = when;
                    ask_callbacks(control, entry->callback_format, when);
                }
            }
            return true;
        }
        if (header.code == DTN_DROPDOWN) {
            post("dropdown", "");
            return true;
        }
        if (header.code == DTN_CLOSEUP) {
            post("closeup", "");
            return true;
        }
    }
    if (kind == "MonthView" && header.code == MCN_GETDAYSTATE) {
        // The calendar asks which days are bold: answer from the last
        // snapshot, and let the program's GetDayBold event refresh it.
        auto* request = reinterpret_cast<NMDAYSTATE*>(lparam);
        month_day_states(entry->bold_days, request->stStart, request->cDayState,
                         request->prgDayState);
        // The user scrolled. Some days of the month before always come first.
        // The dates that go with it are told before it.
        SYSTEMTIME first = request->stStart;
        first.wDay = 1;
        first.wYear = static_cast<WORD>(first.wYear + first.wMonth / 12);
        first.wMonth = static_cast<WORD>(first.wMonth % 12 + 1);
        entry->month_scroll = date_text(first);
        return true;
    }
    if (kind == "MonthView" &&
        (header.code == MCN_SELCHANGE || header.code == MCN_SELECT)) {
        // The user chose a date or a range. A title button moves the dates to
        // the new months, which the program does as Visual Basic 6 does it.
        const auto* chosen = reinterpret_cast<const NMSELCHANGE*>(lparam);
        const bool range =
            (GetWindowLongPtrW(entry->hwnd, GWL_STYLE) & MCS_MULTISELECT) != 0;
        const std::string start = date_text(chosen->stSelStart);
        const std::string dates =
            start + " " + (range ? date_text(chosen->stSelEnd) : start);
        if (header.code == MCN_SELCHANGE) {
            // Without MultiSelect the release of the button selects.
            if (entry->month_press == 0 || (range && entry->month_press == 1)) {
                post("selchange", dates);
            } else if (entry->month_press == 1) {
                return true;
            }
        } else if (entry->month_press == 1) {
            if (!range && start != entry->month_start) {
                post("selchange", dates + " click");
            }
            post("dateclick", start);
        }
        if (!entry->month_scroll.empty()) {
            post("scroll", std::exchange(entry->month_scroll, {}));
        }
        return true;
    }
    if (kind == "TabStrip" && header.code == TCN_SELCHANGE) {
        post("select",
             std::to_string(SendMessageW(header.hwndFrom, TCM_GETCURSEL, 0, 0) +
                            1));
        return true;
    }
    if (kind == "TreeView") {
        const auto* tree = reinterpret_cast<const NMTREEVIEWW*>(lparam);
        if (header.code == TVN_SELCHANGEDW) {
            post("click", std::to_string(tree->itemNew.lParam));
            return true;
        }
        if (header.code == TVN_ITEMEXPANDEDW) {
            post((tree->action & TVE_EXPAND) != 0 ? "expand" : "collapse",
                 std::to_string(tree->itemNew.lParam));
            return true;
        }
        if (header.code == NM_CLICK) {
            TVHITTESTINFO hit{};
            DWORD position = GetMessagePos();
            hit.pt = {static_cast<short>(LOWORD(position)),
                      static_cast<short>(HIWORD(position))};
            ScreenToClient(header.hwndFrom, &hit.pt);
            if (HTREEITEM item = reinterpret_cast<HTREEITEM>(
                    SendMessageW(header.hwndFrom, TVM_HITTEST, 0,
                                 reinterpret_cast<LPARAM>(&hit)));
                item != nullptr && (hit.flags & TVHT_ONITEMSTATEICON) != 0) {
                TVITEMW data{};
                data.mask = TVIF_PARAM | TVIF_HANDLE;
                data.hItem = item;
                SendMessageW(header.hwndFrom, TVM_GETITEMW, 0,
                             reinterpret_cast<LPARAM>(&data));
                post("check", std::to_string(data.lParam));
                return true;
            }
        }
    }
    if (kind == "ListView") {
        const auto* list = reinterpret_cast<const NMLISTVIEW*>(lparam);
        if (header.code == LVN_ITEMCHANGED &&
            (list->uChanged & LVIF_STATE) != 0 &&
            (list->uNewState & LVIS_SELECTED) != 0 &&
            (list->uOldState & LVIS_SELECTED) == 0) {
            post("click", std::to_string(list->lParam));
            return true;
        }
        if (header.code == LVN_ITEMCHANGED &&
            (list->uChanged & LVIF_STATE) != 0 &&
            ((list->uNewState ^ list->uOldState) & LVIS_STATEIMAGEMASK) != 0 &&
            list->uOldState != 0) {
            entry->list_shown.reset();
            post("check", std::to_string(list->lParam));
            return true;
        }
        if (header.code == LVN_COLUMNCLICK) {
            post("columnclick", std::to_string(list->iSubItem + 1));
            return true;
        }
    }
    if (kind == "StatusBar" &&
        (header.code == NM_CLICK || header.code == NM_DBLCLK)) {
        const auto* mouse = reinterpret_cast<const NMMOUSE*>(lparam);
        post(header.code == NM_CLICK ? "panel" : "paneldbl",
             std::to_string(mouse->dwItemSpec + 1));
        return true;
    }
    if (kind == "Toolbar" && header.code == TBN_DROPDOWN) {
        const auto* drop = reinterpret_cast<const NMTOOLBARW*>(lparam);
        post("dropdown", std::to_string(drop->iItem));
        return true;
    }
    return false;
}
