// The calendar controls (MSComCtl2) of the drawn host: MonthView, and the
// DTPicker with the calendar it drops down.

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>

#include "drawn_host.hpp"
#include "drawn_look.hpp"

namespace wfc::ui {

using namespace drawn;

namespace {

namespace dates = std::chrono;

constexpr std::array<const char*, 12> kMonths{
    "January", "February", "March",     "April",   "May",      "June",
    "July",    "August",   "September", "October", "November", "December"};
constexpr std::array<const char*, 7> kDays{"Sunday",    "Monday",   "Tuesday",
                                           "Wednesday", "Thursday", "Friday",
                                           "Saturday"};

// Days since 1899-12-30, as in a Date of Visual Basic.
constexpr dates::sys_days kEpoch{dates::year{1899} / 12 / 30};

struct Parts {
    int year{1899};
    int month{12};
    int day{30};
    int hour{0};
    int minute{0};
    int second{0};
};

[[nodiscard]] Parts parts_of(const double serial) {
    const double whole = std::trunc(serial);
    const long seconds =
        std::min(std::lround(std::abs(serial - whole) * 86400.0), 86399L);
    const dates::year_month_day date{kEpoch +
                                     dates::days{static_cast<int>(whole)}};
    return Parts{static_cast<int>(date.year()),
                 static_cast<int>(static_cast<unsigned>(date.month())),
                 static_cast<int>(static_cast<unsigned>(date.day())),
                 static_cast<int>(seconds / 3600),
                 static_cast<int>(seconds / 60 % 60),
                 static_cast<int>(seconds % 60)};
}

[[nodiscard]] long serial_of(const int year, const int month, const int day) {
    const dates::sys_days date{dates::year{year} /
                               dates::month{static_cast<unsigned>(month)} /
                               dates::day{static_cast<unsigned>(day)}};
    return (date - kEpoch).count();
}

[[nodiscard]] int month_length(const int year, const int month) {
    const dates::year_month_day_last last{
        dates::year{year} / dates::month{static_cast<unsigned>(month)} /
        dates::last};
    return static_cast<int>(static_cast<unsigned>(last.day()));
}

// The first of the month `months` after that of `serial`.
[[nodiscard]] long first_of(const long serial, const long months = 0) {
    const Parts at = parts_of(static_cast<double>(serial));
    const long count = at.year * 12L + at.month - 1 + months;
    return serial_of(static_cast<int>(count / 12),
                     static_cast<int>(count % 12) + 1, 1);
}

[[nodiscard]] int weekday_of(const long serial) {  // 0 is Sunday
    return static_cast<int>(((serial - 1) % 7 + 7) % 7);
}

[[nodiscard]] long today() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_r(&now, &local);
    return serial_of(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
}

[[nodiscard]] std::string date_text(const long serial) {
    const Parts at = parts_of(static_cast<double>(serial));
    char text[48];
    std::snprintf(text, sizeof(text), "%04d-%02d-%02d", at.year, at.month,
                  at.day);
    return text;
}

[[nodiscard]] std::string moment_text(const Parts& at) {
    char text[96];
    std::snprintf(text, sizeof(text), "%04d-%02d-%02d %02d:%02d:%02d", at.year,
                  at.month, at.day, at.hour, at.minute, at.second);
    return text;
}

// A color of a calendar; a system color is one of today's Windows.
[[nodiscard]] std::uint32_t calendar_color(const CommonSnapshot& data,
                                           const int index,
                                           const std::uint32_t other) {
    for (const auto& [which, color] : data.calendar_colors) {
        if (which != index) {
            continue;
        }
        const auto value = static_cast<std::uint32_t>(color);
        if ((value & 0x80000000U) == 0) {
            return rgb(color);
        }
        switch (value & 0xFFU) {
            case 5:
            case 9:
            case 14:
            case 20:
            case 22:
                return kField;
            case 6:
            case 7:
            case 8:
            case 18:
            case 23:
                return kText;
            case 2:
            case 13:
                return kChosen;
            case 12:
            case 16:
                return kShade;
            case 17:
                return kGray;
            case 15:
                return kFace;
            default:
                return other;
        }
    }
    return other;
}

// Where the parts of a calendar are.
struct Calendar {
    Box area;
    int columns{1};
    int rows{1};
    int width{0};  // of a month
    int height{0};
    int line{0};  // of a week, the title and the names of the days
    int day{0};   // the breadth of a day
    int side{0};  // of the week numbers
    long first{0};
    long months{1};
    int first_day{0};
    bool shows_today{true};

    [[nodiscard]] Box month(const long index) const {
        const int left = area.left + static_cast<int>(index % columns) * width;
        const int top = area.top + static_cast<int>(index / columns) * height;
        return Box{left, top, left + width, top + height};
    }
    // The day in the first square of a month.
    [[nodiscard]] long start(const long index) const {
        const long one = first_of(first, index);
        const int before = (weekday_of(one) - first_day + 7) % 7;
        // A month that starts a week shows the week before, when it is the
        // first one.
        return one - (before == 0 && index == 0 ? 7 : before);
    }
    [[nodiscard]] Box square(const long index, const int at) const {
        const Box whole = month(index);
        const int left = whole.left + side + 3 + at % 7 * day;
        const int top = whole.top + (2 + at / 7) * line;
        return Box{left, top, left + day, top + line};
    }
    [[nodiscard]] Box today_line() const {
        return Box{area.left, area.top + rows * height, area.right,
                   area.top + rows * height + line};
    }
    // Whether the day of a square belongs to its month, or stands before the
    // first or after the last one.
    [[nodiscard]] bool shown(const long index, const long date) const {
        return (index == 0 || date >= first_of(first, index)) &&
               (index == months - 1 || date < first_of(first, index + 1));
    }
};

[[nodiscard]] Calendar calendar_in(const CommonSnapshot& data, const Box& area,
                                   const long first, const long months) {
    Calendar made;
    made.area = area;
    made.first = first;
    made.months = std::max(months, 1L);
    made.first_day = static_cast<int>(std::clamp(data.first_day, 1L, 7L)) - 1;
    made.shows_today = data.show_today;
    // As many beside each other as keeps a month about as high as wide.
    double best = 1e9;
    for (int columns = 1; columns <= made.months; ++columns) {
        if (made.months % columns != 0) {
            continue;
        }
        const double rows = static_cast<double>(made.months) / columns;
        const double shape = (static_cast<double>(area.width()) / columns) /
                             std::max(area.height() / rows, 1.0);
        const double off = std::abs(std::log(std::max(shape, 0.01) / 1.1));
        if (off < best) {
            best = off;
            made.columns = columns;
            made.rows = static_cast<int>(rows);
        }
    }
    made.line = std::max(
        area.height() / (made.rows * 8 + (made.shows_today ? 1 : 0)), 8);
    made.width = area.width() / made.columns;
    made.height = made.line * 8;
    made.side = data.week_numbers ? made.width / 8 : 0;
    made.day = std::max((made.width - made.side - 6) / 7, 4);
    return made;
}

// The values of MonthViewHitTestAreas.
struct CalendarHit {
    long area{6};
    long date{0};
};

[[nodiscard]] CalendarHit calendar_hit(const Calendar& calendar, const int x,
                                       const int y) {
    if (!calendar.area.holds(x, y)) {
        return {};
    }
    if (calendar.shows_today && calendar.today_line().holds(x, y)) {
        return {12, today()};
    }
    for (long i = 0; i < calendar.months; ++i) {
        const Box whole = calendar.month(i);
        if (!whole.holds(x, y)) {
            continue;
        }
        const int line = (y - whole.top) / calendar.line;
        if (line == 0) {
            if (i == 0 && x < whole.left + 22) {
                return {9, 0};
            }
            if (i == calendar.columns - 1 && x >= whole.right - 22) {
                return {8, 0};
            }
            return {7, 0};
        }
        const int at = x - whole.left - calendar.side - 3;
        if (at < 0) {
            return {line == 1 || calendar.side == 0 ? 0L : 5L,
                    calendar.start(i) + (line - 2) * 7L};
        }
        if (at >= calendar.day * 7) {
            return {0, 0};
        }
        if (line == 1) {
            return {4, 0};
        }
        const long date =
            calendar.start(i) + (line - 2) * 7L + at / calendar.day;
        if (!calendar.shown(i, date)) {
            return {0, 0};
        }
        return {date < first_of(calendar.first, i)        ? 3L
                : date >= first_of(calendar.first, i + 1) ? 2L
                                                          : 1L,
                date};
    }
    return {0, 0};
}

void paint_calendar(Canvas& canvas, const CommonSnapshot& data,
                    const Calendar& calendar, const Font& font, const long from,
                    const long to) {
    const std::uint32_t ink = calendar_color(data, 1, kText);
    const std::uint32_t title = calendar_color(data, 2, kChosen);
    const std::uint32_t title_ink = calendar_color(data, 3, kField);
    const std::uint32_t trailing = calendar_color(data, 5, kGray);
    // The names of the days have the color of the title, unless it is too
    // light to read on the calendar (as the default one is).
    const std::uint32_t names = (title >> 8U & 0xFFU) > 0xC0U ? ink : title;
    const auto middle = [&](const Box& box, const std::string& text,
                            const Font& own, const std::uint32_t color) {
        const auto letters = decode_utf8(text);
        canvas.text((box.left + box.right - own.width(letters)) / 2,
                    (box.top + box.bottom - own.height()) / 2, letters, own,
                    color);
    };
    canvas.fill(calendar.area, calendar_color(data, 4, kField));
    const long now = today();
    Font bold = font;
    bold.bold = true;
    for (long i = 0; i < calendar.months; ++i) {
        const Box whole = calendar.month(i);
        const Box head{whole.left, whole.top, whole.right,
                       whole.top + calendar.line};
        canvas.fill(head, title);
        const Parts month =
            parts_of(static_cast<double>(first_of(calendar.first, i)));
        middle(head,
               std::string{kMonths[static_cast<std::size_t>(month.month - 1)]} +
                   ' ' + std::to_string(month.year),
               bold, title_ink);
        const auto arrow = [&](const int x, const bool left) {
            const int y = (head.top + head.bottom) / 2;
            for (int step = 0; step < 5; ++step) {
                const int at = left ? x + step : x - step;
                canvas.fill(Box{at, y - step, at + 1, y + step + 1}, title_ink);
            }
        };
        if (i == 0) {
            arrow(head.left + 8, true);
        }
        if (i == calendar.columns - 1) {
            arrow(head.right - 9, false);
        }
        for (int at = 0; at < 7; ++at) {
            const Box below = calendar.square(i, at);
            const std::string name =
                kDays[static_cast<std::size_t>((calendar.first_day + at) % 7)];
            const std::size_t letters =
                font.width(U"Wed") + 2 <= calendar.day ? 3U : 1U;
            middle(Box{below.left, below.top - calendar.line, below.right,
                       below.top},
                   name.substr(0, letters), font, names);
        }
        canvas.fill(Box{whole.left + calendar.side + 4,
                        whole.top + 2 * calendar.line - 1, whole.right - 4,
                        whole.top + 2 * calendar.line},
                    kShade);
        for (int at = 0; at < 42; ++at) {
            const long date = calendar.start(i) + at;
            const Box square = calendar.square(i, at);
            if (calendar.side > 0 && at % 7 == 0) {
                // A week has the number of the year its last day is in.
                const long last = date + 6;
                const long one =
                    serial_of(parts_of(static_cast<double>(last)).year, 1, 1);
                const long week = (last - one) / 7 + 1;
                middle(Box{square.left - calendar.side - 2, square.top,
                           square.left - 4, square.bottom},
                       std::to_string(week), font, names);
            }
            if (!calendar.shown(i, date)) {
                continue;
            }
            const bool own = date >= first_of(calendar.first, i) &&
                             date < first_of(calendar.first, i + 1);
            const bool chosen = date >= from && date <= to;
            if (chosen) {
                canvas.fill(square, title);
            }
            const bool heavy =
                std::find(data.bold_days.begin(), data.bold_days.end(),
                          static_cast<double>(date)) != data.bold_days.end();
            middle(square,
                   std::to_string(parts_of(static_cast<double>(date)).day),
                   heavy ? bold : font,
                   chosen ? title_ink
                   : own  ? ink
                          : trailing);
            if (date == now && calendar.shows_today) {
                canvas.rim(square, 0x0066CC, 0x0066CC);
            }
        }
    }
    if (calendar.shows_today) {
        const Parts at = parts_of(static_cast<double>(now));
        middle(calendar.today_line(),
               "Today: " + std::to_string(at.month) + '/' +
                   std::to_string(at.day) + '/' + std::to_string(at.year),
               bold, ink);
    }
}

// ----- The text of a DTPicker -----------------------------------------------

// One field of a format, or the text between two of them.
struct Field {
    char32_t code{0};  // d M y h H m s t X; 0 for text
    int count{0};
    std::string text;  // as it shows; the letters of a callback field
    std::string name;
};

[[nodiscard]] std::string format_of(const CommonSnapshot& data) {
    switch (data.style) {
        case 1:
            return "M/d/yyyy";
        case 2:
            return "h:mm:ss tt";
        case 3:
            return data.text.empty() ? "dddd, MMMM dd, yyyy" : data.text;
        default:
            return "dddd, MMMM dd, yyyy";
    }
}

[[nodiscard]] std::string padded(const int number, const int count) {
    std::string text = std::to_string(number);
    return count >= 2 && text.size() < 2U ? '0' + text : text;
}

[[nodiscard]] std::vector<Field> fields_of(const CommonSnapshot& data) {
    const std::string format = format_of(data);
    const Parts at = parts_of(data.date_value);
    std::vector<Field> fields;
    const auto literal = [&](const char letter) {
        if (fields.empty() || fields.back().code != 0) {
            fields.emplace_back();
        }
        fields.back().text += letter;
    };
    bool quoted = false;
    for (std::size_t i = 0; i < format.size(); ++i) {
        const char letter = format[i];
        if (letter == '\'') {
            quoted = !quoted;
            continue;
        }
        if (quoted ||
            std::string{"dMyhHmstX"}.find(letter) == std::string::npos) {
            literal(letter);
            continue;
        }
        const std::size_t end =
            std::min(format.find_first_not_of(letter, i), format.size());
        Field field;
        field.code = static_cast<char32_t>(letter);
        field.count = static_cast<int>(end - i);
        field.name = format.substr(i, end - i);
        const int hour = at.hour % 12 == 0 ? 12 : at.hour % 12;
        switch (letter) {
            case 'd': {
                const std::string name = kDays[static_cast<std::size_t>(
                    weekday_of(serial_of(at.year, at.month, at.day)))];
                field.text = field.count >= 4   ? name
                             : field.count == 3 ? name.substr(0, 3)
                                                : padded(at.day, field.count);
                break;
            }
            case 'M': {
                const std::string name =
                    kMonths[static_cast<std::size_t>(at.month - 1)];
                field.text = field.count >= 4   ? name
                             : field.count == 3 ? name.substr(0, 3)
                                                : padded(at.month, field.count);
                break;
            }
            case 'y':
                field.text = field.count >= 3
                                 ? std::to_string(at.year)
                                 : padded(at.year % 100, field.count);
                break;
            case 'h':
                field.text = padded(hour, field.count);
                break;
            case 'H':
                field.text = padded(at.hour, field.count);
                break;
            case 'm':
                field.text = padded(at.minute, field.count);
                break;
            case 's':
                field.text = padded(at.second, field.count);
                break;
            case 't':
                field.text = at.hour < 12 ? "AM" : "PM";
                field.text.resize(field.count == 1 ? 1U : 2U);
                break;
            default:
                for (const auto& item : data.items) {
                    if (item.text == field.name) {
                        field.text = item.key;
                    }
                }
                break;
        }
        fields.push_back(std::move(field));
        i = end - 1U;
    }
    return fields;
}

// A field the keys change: not the name of the day.
[[nodiscard]] bool editable(const Field& field) {
    return field.code != 0 && !(field.code == U'd' && field.count >= 3);
}

[[nodiscard]] long next_field(const std::vector<Field>& fields, long at,
                              const int step) {
    const long count = static_cast<long>(fields.size());
    for (long tries = 0; tries < count; ++tries) {
        at = ((at + step) % count + count) % count;
        if (editable(fields[static_cast<std::size_t>(at)])) {
            return at;
        }
    }
    return -1;
}

[[nodiscard]] Box picker_button(const Box& whole) {
    return Box{whole.right - 2 - kBar, whole.top + 2, whole.right - 2,
               whole.bottom - 2};
}

}  // namespace

// What the program is asked when a calendar or a picker shows other dates.
void DrawnHost::ask_calendar(const WindowId window, Window& entry) {
    const CommonSnapshot& data = *entry.common;
    if (data.kind == "monthview") {
        const std::string asked = date_text(std::lround(data.date_first)) +
                                  ' ' + std::to_string(data.months) +
                                  (data.multi_select ? " m" : " s");
        if (std::exchange(entry.asked, asked) != asked) {
            common_input(window, "getdaybold",
                         date_text(std::lround(data.date_shown)) + ' ' +
                             std::to_string(data.days_shown));
        }
        return;
    }
    if (data.kind != "dtpicker" || data.style != 3) {
        return;
    }
    const auto fields = fields_of(data);
    const std::string when = moment_text(parts_of(data.date_value));
    const bool fresh =
        std::exchange(entry.asked_format, data.text) != data.text;
    const bool other = std::exchange(entry.asked, when) != when;
    for (const Field& field : fields) {
        if (field.code == U'X' && fresh) {
            common_input(window, "formatsize", field.name);
        }
    }
    for (const Field& field : fields) {
        if (field.code == U'X' && (fresh || other)) {
            common_input(window, "format", field.name + ' ' + when);
        }
    }
}

bool DrawnHost::month_hit(const WindowId window, const double x, const double y,
                          long& area, double& date) {
    const Window* const entry = find(window);
    if (entry == nullptr || entry->common == nullptr ||
        entry->common->kind != "monthview") {
        return false;
    }
    const Box whole{0, 0, px(entry->bounds.width), px(entry->bounds.height)};
    const CommonSnapshot& data = *entry->common;
    const CalendarHit hit =
        calendar_hit(calendar_in(data, calendar_box(data, whole),
                                 std::lround(data.date_first), data.months),
                     static_cast<int>(std::floor(x / 15.0)),
                     static_cast<int>(std::floor(y / 15.0)));
    area = hit.area;
    date = static_cast<double>(hit.date);
    return true;
}

Box DrawnHost::calendar_box(const CommonSnapshot& data, const Box& whole) {
    const int edge = data.sunken ? 2 : data.border ? 1 : 0;
    return Box{whole.left + edge, whole.top + edge, whole.right - edge,
               whole.bottom - edge};
}

void DrawnHost::paint_month(Canvas& canvas, const Window& entry,
                            const Box& whole) const {
    const CommonSnapshot& data = *entry.common;
    const Box area = calendar_box(data, whole);
    if (data.sunken) {
        canvas.edge(whole, true);
    } else if (data.border) {
        canvas.rim(whole, kText, kText);
    }
    canvas.fill(area, calendar_color(data, 0, kField));
    const bool held = entry.month_from != 0;
    paint_calendar(
        canvas, data,
        calendar_in(data, area, std::lround(data.date_first), data.months),
        font_of(entry.font),
        held ? std::min(entry.month_from, entry.month_to)
             : static_cast<long>(data.date_start),
        held ? std::max(entry.month_from, entry.month_to)
             : static_cast<long>(data.date_end));
}

// The dates held while the button is down, no more than MaxSelCount.
void DrawnHost::month_drag(const WindowId window, Window& entry,
                           const Box& whole, const int x, const int y) {
    const CommonSnapshot& data = *entry.common;
    if (entry.month_from == 0) {
        return;
    }
    const CalendarHit hit =
        calendar_hit(calendar_in(data, calendar_box(data, whole),
                                 std::lround(data.date_first), data.months),
                     x, y);
    if (hit.area < 1 || hit.area > 3 ||
        static_cast<double>(hit.date) < std::floor(data.date_min) ||
        static_cast<double>(hit.date) > std::floor(data.date_max)) {
        return;
    }
    long to = hit.date;
    if (data.multi_select) {
        const long most = std::max(data.max_select, 1L) - 1;
        to = std::clamp(to, entry.month_from - most, entry.month_from + most);
    } else {
        entry.month_from = to;
    }
    if (std::exchange(entry.month_to, to) != to && data.multi_select) {
        common_input(window, "selchange",
                     date_text(std::min(entry.month_from, to)) + ' ' +
                         date_text(std::max(entry.month_from, to)));
    }
}

void DrawnHost::press_month(const Hit& hit, const DisplayEvent& event) {
    Window& entry = *find(hit.window);
    const CommonSnapshot& data = *entry.common;
    const Calendar calendar =
        calendar_in(data, calendar_box(data, hit.whole),
                    std::lround(data.date_first), data.months);
    const CalendarHit at = calendar_hit(calendar, event.x, event.y);
    entry.month_from = 0;
    if (at.area == 8 || at.area == 9) {
        const long step = data.scroll_rate > 0 ? data.scroll_rate : data.months;
        common_input(
            hit.window, "scroll",
            date_text(first_of(calendar.first, at.area == 8 ? step : -step)));
        return;
    }
    if ((at.area < 1 || at.area > 3) && at.area != 12) {
        return;
    }
    if (static_cast<double>(at.date) < std::floor(data.date_min) ||
        static_cast<double>(at.date) > std::floor(data.date_max)) {
        return;
    }
    entry.month_from = at.date;
    entry.month_to = at.date;
    if (double_click_) {
        common_input(hit.window, "datedblclick", date_text(at.date));
    } else if (data.multi_select) {
        common_input(hit.window, "selchange",
                     date_text(at.date) + ' ' + date_text(at.date));
    }
}

void DrawnHost::release_month(const WindowId window, Window& entry) {
    const CommonSnapshot& data = *entry.common;
    const long from = std::exchange(entry.month_from, 0L);
    if (from == 0) {
        return;
    }
    const std::string start = date_text(std::min(from, entry.month_to));
    if (!data.multi_select &&
        (double_click_ || from != static_cast<long>(data.date_start))) {
        common_input(window, "selchange", start + ' ' + start + " click");
    }
    common_input(window, "dateclick", start);
}

UiHost::KeyResult DrawnHost::month_key(const WindowId window,
                                       const Window& entry, const long code) {
    const CommonSnapshot& data = *entry.common;
    const long now = static_cast<long>(data.date_start);
    const long next = moved_date(now, code);
    if (next == now) {
        return KeyResult::ignored;
    }
    if (static_cast<double>(next) >= std::floor(data.date_min) &&
        static_cast<double>(next) <= std::floor(data.date_max)) {
        common_input(window, "selchange",
                     date_text(next) + ' ' + date_text(next));
    }
    return KeyResult::handled;
}

// The date a key goes to in a calendar.
long DrawnHost::moved_date(const long date, const long code) {
    const Parts at = parts_of(static_cast<double>(date));
    switch (code) {
        case 37:
            return date - 1;
        case 39:
            return date + 1;
        case 38:
            return date - 7;
        case 40:
            return date + 7;
        case 33:
        case 34: {
            const long first = first_of(date, code == 34 ? 1 : -1);
            const Parts to = parts_of(static_cast<double>(first));
            return first + std::min(at.day, month_length(to.year, to.month)) -
                   1;
        }
        case 36:
            return first_of(date);
        case 35:
            return first_of(date, 1) - 1;
        default:
            return date;
    }
}

// ----- DTPicker -------------------------------------------------------------

void DrawnHost::paint_picker(Canvas& canvas, const Window& entry,
                             const Hit& hit, const bool focused) const {
    const CommonSnapshot& data = *entry.common;
    const Box& whole = hit.whole;
    canvas.fill(whole, entry.enabled ? kField : kFace);
    canvas.edge(whole, true);
    const Box button = picker_button(whole);
    if (entry.up_down) {
        const int half = (button.top + button.bottom) / 2;
        draw_arrow(canvas, Box{button.left, button.top, button.right, half}, 0,
                   entry.enabled);
        draw_arrow(canvas, Box{button.left, half, button.right, button.bottom},
                   1, entry.enabled);
    } else {
        draw_arrow(canvas, button, 1, entry.enabled);
    }
    const Font font = font_of(entry.font);
    int x = whole.left + 4;
    if (data.checkboxes) {
        const int top = (whole.top + whole.bottom - 13) / 2;
        const Box box{x, top, x + 13, top + 13};
        canvas.edge(box, true);
        if (!data.select_range) {
            draw_check(canvas, x + 3, top + 2, kText);
        }
        if (focused && entry.field < 0) {
            canvas.rim(
                Box{box.left - 1, box.top - 1, box.right + 1, box.bottom + 1},
                kShade, kShade);
        }
        x += 17;
    }
    canvas.clip(
        common(hit.area, Box{x, whole.top + 2, button.left, whole.bottom - 2}));
    const int y = (whole.top + whole.bottom - font.height()) / 2;
    const auto fields = fields_of(data);
    const bool live = entry.enabled && !data.select_range;
    for (std::size_t i = 0; i < fields.size(); ++i) {
        std::string shown = fields[i].text;
        const bool chosen =
            focused && live && static_cast<long>(i) == entry.field;
        if (chosen && !entry.digits.empty()) {
            shown = entry.digits;
        }
        const auto text = decode_utf8(shown);
        const int width = font.width(text);
        if (chosen) {
            canvas.fill(Box{x, y, x + width, y + font.height()}, kChosen);
        }
        canvas.text(x, y, text, font, chosen ? kField : live ? kText : kGray);
        x += width;
    }
    canvas.clip(hit.area);
}

void DrawnHost::give_moment(const WindowId window, const std::string& moment) {
    common_input(window, "value", moment);
}

// The digits typed into a field become its number.
void DrawnHost::end_digits(const WindowId window, Window& entry) {
    const std::string digits = std::exchange(entry.digits, {});
    const auto fields = fields_of(*entry.common);
    if (digits.empty() || entry.field < 0 ||
        entry.field >= static_cast<long>(fields.size())) {
        return;
    }
    const Field& field = fields[static_cast<std::size_t>(entry.field)];
    const int number = std::atoi(digits.c_str());
    Parts at = parts_of(entry.common->date_value);
    const auto put = [&](int& part, const int low, const int high) {
        if (number < low || number > high) {
            return false;
        }
        part = number;
        return true;
    };
    bool good = false;
    switch (field.code) {
        case U'd':
            good = put(at.day, 1, month_length(at.year, at.month));
            break;
        case U'M':
            good = put(at.month, 1, 12);
            at.day = std::min(at.day, month_length(at.year, at.month));
            break;
        case U'y':
            if (digits.size() <= 2U) {
                // Two digits: 1930 to 2029.
                at.year = number + (number < 30 ? 2000 : 1900);
                good = true;
            } else {
                good = put(at.year, 1601, 9999);
            }
            at.day = std::min(at.day, month_length(at.year, at.month));
            break;
        case U'h':
            good = number >= 1 && number <= 12;
            if (good) {
                at.hour = number % 12 + (at.hour >= 12 ? 12 : 0);
            }
            break;
        case U'H':
            good = put(at.hour, 0, 23);
            break;
        case U'm':
            good = put(at.minute, 0, 59);
            break;
        case U's':
            good = put(at.second, 0, 59);
            break;
        default:
            break;
    }
    if (good) {
        give_moment(window, moment_text(at));
    }
}

void DrawnHost::step_field(const WindowId window, Window& entry,
                           const int step) {
    const CommonSnapshot& data = *entry.common;
    const auto fields = fields_of(data);
    if (entry.field < 0 || entry.field >= static_cast<long>(fields.size())) {
        entry.field = next_field(fields, -1, 1);
    }
    if (entry.field < 0 || data.select_range) {
        return;
    }
    const Field& field = fields[static_cast<std::size_t>(entry.field)];
    Parts at = parts_of(data.date_value);
    // Round within the field, as the control of Windows does.
    const auto turn = [&](int& part, const int low, const int high) {
        const int count = high - low + 1;
        part = low + ((part - low + step) % count + count) % count;
    };
    switch (field.code) {
        case U'd':
            turn(at.day, 1, month_length(at.year, at.month));
            break;
        case U'M':
            turn(at.month, 1, 12);
            break;
        case U'y':
            at.year = std::clamp(at.year + step, 1601, 9999);
            break;
        case U'h':
        case U'H':
            turn(at.hour, 0, 23);
            break;
        case U'm':
            turn(at.minute, 0, 59);
            break;
        case U's':
            turn(at.second, 0, 59);
            break;
        case U't':
            at.hour = (at.hour + 12) % 24;
            break;
        default:
            return;
    }
    at.day = std::min(at.day, month_length(at.year, at.month));
    give_moment(window, moment_text(at));
}

void DrawnHost::press_picker(const Hit& hit, const DisplayEvent& event) {
    Window& entry = *find(hit.window);
    const CommonSnapshot& data = *entry.common;
    end_digits(hit.window, entry);
    const Box button = picker_button(hit.whole);
    if (event.x >= button.left) {
        if (entry.up_down) {
            step_field(hit.window, entry,
                       event.y < (button.top + button.bottom) / 2 ? 1 : -1);
        } else {
            open_list(hit.window);
        }
        return;
    }
    int x = hit.whole.left + 4;
    if (data.checkboxes) {
        if (event.x < x + 15) {
            entry.field = -1;
            common_input(hit.window, "check", data.select_range ? "on" : "off");
            return;
        }
        x += 17;
    }
    const Font font = font_of(entry.font);
    const auto fields = fields_of(data);
    for (std::size_t i = 0; i < fields.size(); ++i) {
        const int width = font.width(decode_utf8(fields[i].text));
        if (event.x >= x && event.x < x + width && editable(fields[i])) {
            entry.field = static_cast<long>(i);
        }
        x += width;
    }
}

UiHost::KeyResult DrawnHost::picker_key(const WindowId window, Window& entry,
                                        const long code, const long shift,
                                        const long ascii) {
    const CommonSnapshot& data = *entry.common;
    const auto fields = fields_of(data);
    if (!data.checkboxes && entry.field < 0) {
        entry.field = next_field(fields, -1, 1);
    }
    if (ascii == 32 && data.checkboxes && entry.field < 0) {
        common_input(window, "check", data.select_range ? "on" : "off");
        return KeyResult::handled;
    }
    if (ascii == 0 && (code == 115 || (code == 40 && (shift & 4) != 0)) &&
        !entry.up_down) {
        end_digits(window, entry);
        open_list(window);
        return KeyResult::handled;
    }
    const Field* const field =
        entry.field >= 0 && entry.field < static_cast<long>(fields.size())
            ? &fields[static_cast<std::size_t>(entry.field)]
            : nullptr;
    if (field != nullptr && field->code == U'X' && !data.select_range &&
        (ascii != 0 || (code != 37 && code != 39))) {
        // A callback field: the program handles its keys.
        if (ascii == 0) {
            common_input(window, "keydown",
                         field->name + ' ' + std::to_string(code) + ' ' +
                             std::to_string(shift) + ' ' +
                             moment_text(parts_of(data.date_value)));
        }
        return KeyResult::handled;
    }
    if (ascii >= '0' && ascii <= '9' && field != nullptr &&
        !data.select_range) {
        if (field->code == U't') {
            return KeyResult::handled;
        }
        entry.digits += static_cast<char>(ascii);
        const std::size_t most =
            field->code == U'y' && field->count >= 3 ? 4U : 2U;
        changed(window);
        if (entry.digits.size() >= most) {
            end_digits(window, entry);
        }
        return KeyResult::handled;
    }
    if ((ascii == 'a' || ascii == 'A' || ascii == 'p' || ascii == 'P') &&
        field != nullptr && field->code == U't' && !data.select_range) {
        const bool afternoon = ascii == 'p' || ascii == 'P';
        if (afternoon != (parts_of(data.date_value).hour >= 12)) {
            step_field(window, entry, 1);
        }
        return KeyResult::handled;
    }
    if (ascii != 0) {
        return KeyResult::ignored;
    }
    switch (code) {
        case 37:
        case 39: {
            end_digits(window, entry);
            const int step = code == 39 ? 1 : -1;
            const long next = next_field(fields, entry.field, step);
            const bool round =
                step > 0 ? next <= entry.field : next >= entry.field;
            entry.field =
                data.checkboxes && entry.field >= 0 && round
                    ? -1
                    : (entry.field < 0 && step < 0 ? next_field(fields, 0, -1)
                                                   : next);
            changed(window);
            return KeyResult::handled;
        }
        case 38:
        case 107:
            entry.digits.clear();
            step_field(window, entry, 1);
            return KeyResult::handled;
        case 40:
        case 109:
            entry.digits.clear();
            step_field(window, entry, -1);
            return KeyResult::handled;
        default:
            return KeyResult::ignored;
    }
}

// ----- The calendar that drops down -----------------------------------------

void DrawnHost::open_calendar(Popup& popup) {
    Window& entry = *find(popup.source);
    const CommonSnapshot& data = *entry.common;
    popup.date =
        data.select_range ? today() : static_cast<long>(data.date_value);
    popup.month = first_of(popup.date);
}

void DrawnHost::fit_calendar(Popup& popup) const {
    const Font font = font_of(find(popup.source)->font);
    popup.row = font.height() + 3;
    popup.width = 7 * (font.width(U"Wed") + 4) + 8;
    popup.height = 9 * popup.row + 2;
}

void DrawnHost::paint_dropped(Canvas& canvas, const Popup& popup) const {
    const Window& entry = *find(popup.source);
    const Box whole = canvas.whole();
    canvas.rim(whole, kText, kText);
    paint_calendar(
        canvas, *entry.common,
        calendar_in(*entry.common, Box{1, 1, whole.right - 1, whole.bottom - 1},
                    popup.month, 1),
        font_of(entry.font), popup.date, popup.date);
}

// Takes the date with the time of day the picker has.
void DrawnHost::pick_date(const long date) {
    const WindowId window = popups_.back().source;
    const CommonSnapshot& data = *find(window)->common;
    if (static_cast<double>(date) >= std::floor(data.date_min) &&
        static_cast<double>(date) <= std::floor(data.date_max)) {
        Parts at = parts_of(static_cast<double>(date));
        const Parts time = parts_of(data.date_value);
        at.hour = time.hour;
        at.minute = time.minute;
        at.second = time.second;
        if (data.select_range || date != static_cast<long>(data.date_value)) {
            give_moment(window, moment_text(at));
        }
    }
    close_popups();
}

void DrawnHost::calendar_mouse(const DisplayEvent& event) {
    using Kind = DisplayEvent::Kind;
    Popup& popup = popups_.back();
    const CommonSnapshot& data = *find(popup.source)->common;
    if (event.kind == Kind::wheel) {
        popup.month = first_of(popup.month, -event.button);
        return;
    }
    const CalendarHit hit = calendar_hit(
        calendar_in(data, Box{1, 1, popup.width - 1, popup.height - 1},
                    popup.month, 1),
        event.x, event.y);
    const bool day = (hit.area >= 1 && hit.area <= 3) || hit.area == 12;
    if (event.kind == Kind::press && (hit.area == 8 || hit.area == 9)) {
        popup.month = first_of(popup.month, hit.area == 8 ? 1 : -1);
    } else if (event.kind == Kind::press && day) {
        popup.date = hit.date;
        popup.held = true;
    } else if (event.kind == Kind::release && popup.held) {
        popup.held = false;
        if (day) {
            pick_date(hit.date);
        }
    } else if (event.kind == Kind::move && popup.held && day) {
        popup.date = hit.date;
    }
}

bool DrawnHost::calendar_key(const long code) {
    Popup& popup = popups_.back();
    if (code == 13) {
        pick_date(popup.date);
    } else if (code == 27 || code == 115) {
        close_popups();
    } else {
        popup.date = moved_date(popup.date, code);
        popup.month = first_of(popup.date);
    }
    return true;
}

}  // namespace wfc::ui
