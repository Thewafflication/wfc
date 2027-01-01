#include "system_routines.hpp"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <ctime>
#include <map>
#include <string_view>
#include <thread>

#if defined(_WIN32) && !defined(__WINE__)
#include <process.h>
#else
#include <unistd.h>
#endif

#include "vb_text.hpp"

namespace wfc::detail {
namespace {

using Word = std::intptr_t;
using Words = RoutineWords;

[[nodiscard]] char* bytes_at(const Word address) {
    return reinterpret_cast<char*>(address);
}

// A Long: the low 32 bits of the argument, whatever is above them.
[[nodiscard]] std::int32_t long_of(const Word word) {
    return static_cast<std::int32_t>(word);
}

[[nodiscard]] std::size_t count_of(const Word word) {
    return static_cast<std::uint32_t>(word);
}

[[nodiscard]] Word milliseconds() {
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    return static_cast<Word>(static_cast<std::uint32_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(now).count()));
}

// kernel32

Word move_memory(const Words& w) {
    if (count_of(w[2]) != 0U) {
        std::memmove(bytes_at(w[0]), bytes_at(w[1]), count_of(w[2]));
    }
    return 0;
}

Word fill_memory(const Words& w) {
    if (count_of(w[1]) != 0U) {
        std::memset(bytes_at(w[0]), static_cast<int>(w[2] & 0xFF),
                    count_of(w[1]));
    }
    return 0;
}

Word zero_memory(const Words& w) {
    if (count_of(w[1]) != 0U) {
        std::memset(bytes_at(w[0]), 0, count_of(w[1]));
    }
    return 0;
}

// a * b / c, rounded away from zero at a half; -1 when there is no answer.
Word mul_div(const Words& w) {
    const std::int64_t divisor = long_of(w[2]);
    if (divisor == 0) {
        return -1;
    }
    const std::int64_t product =
        static_cast<std::int64_t>(long_of(w[0])) * long_of(w[1]);
    const std::int64_t top = product < 0 ? -product : product;
    const std::int64_t bottom = divisor < 0 ? -divisor : divisor;
    const std::int64_t size = (top + bottom / 2) / bottom;
    if (size > INT32_MAX) {
        return -1;
    }
    return static_cast<Word>((product < 0) != (divisor < 0) ? -size : size);
}

Word text_length(const Words& w) {
    return w[0] == 0 ? 0 : static_cast<Word>(std::strlen(bytes_at(w[0])));
}

Word text_copy(const Words& w) {
    if (w[0] == 0 || w[1] == 0) {
        return 0;
    }
    std::memmove(bytes_at(w[0]), bytes_at(w[1]),
                 std::strlen(bytes_at(w[1])) + 1U);
    return w[0];
}

Word text_append(const Words& w) {
    if (w[0] == 0 || w[1] == 0) {
        return 0;
    }
    char* const end = bytes_at(w[0]) + std::strlen(bytes_at(w[0]));
    std::memmove(end, bytes_at(w[1]), std::strlen(bytes_at(w[1])) + 1U);
    return w[0];
}

Word tick_count(const Words& /*w*/) {
    return milliseconds();
}

Word sleep_for(const Words& w) {
    std::this_thread::sleep_for(
        std::chrono::milliseconds(static_cast<std::uint32_t>(w[0])));
    return 0;
}

Word process_id(const Words& /*w*/) {
#if defined(_WIN32) && !defined(__WINE__)
    return _getpid();
#else
    return ::getpid();
#endif
}

// A Currency or a record of two Longs: 100 ns units, ten million a second.
Word counter(const Words& w) {
    if (w[0] == 0) {
        return 0;
    }
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    const std::int64_t units =
        std::chrono::duration_cast<std::chrono::nanoseconds>(now).count() / 100;
    std::memcpy(bytes_at(w[0]), &units, sizeof(units));
    return 1;
}

Word counter_frequency(const Words& w) {
    if (w[0] == 0) {
        return 0;
    }
    const std::int64_t units = 10'000'000;
    std::memcpy(bytes_at(w[0]), &units, sizeof(units));
    return 1;
}

// SYSTEMTIME: eight Integers.
Word fill_time(const Word address, const bool local) {
    if (address == 0) {
        return 0;
    }
    const auto now = std::chrono::system_clock::now();
    const std::time_t seconds = std::chrono::system_clock::to_time_t(now);
    const auto rest = std::chrono::duration_cast<std::chrono::milliseconds>(
                          now.time_since_epoch())
                          .count() %
                      1000;
    std::tm parts{};
#if defined(_WIN32) && !defined(__WINE__)
    static_cast<void>(local ? localtime_s(&parts, &seconds)
                            : gmtime_s(&parts, &seconds));
#else
    static_cast<void>(local ? ::localtime_r(&seconds, &parts)
                            : ::gmtime_r(&seconds, &parts));
#endif
    const auto part = [](const long long value) {
        return static_cast<std::uint16_t>(value);
    };
    const std::array<std::uint16_t, 8> fields{
        part(parts.tm_year + 1900), part(parts.tm_mon + 1),
        part(parts.tm_wday),        part(parts.tm_mday),
        part(parts.tm_hour),        part(parts.tm_min),
        part(parts.tm_sec),         part(rest)};
    std::memcpy(bytes_at(address), fields.data(), sizeof(fields));
    return 0;
}

Word local_time(const Words& w) {
    return fill_time(w[0], true);
}
Word system_time(const Words& w) {
    return fill_time(w[0], false);
}

// user32: rectangles

struct Rect {
    std::int32_t left{};
    std::int32_t top{};
    std::int32_t right{};
    std::int32_t bottom{};

    [[nodiscard]] bool empty() const { return left >= right || top >= bottom; }
    bool operator==(const Rect&) const = default;
};

[[nodiscard]] Rect read_rect(const Word address) {
    Rect rect;
    if (address != 0) {
        std::memcpy(&rect, bytes_at(address), sizeof(rect));
    }
    return rect;
}

[[nodiscard]] Word write_rect(const Word address, const Rect& rect) {
    if (address == 0) {
        return 0;
    }
    std::memcpy(bytes_at(address), &rect, sizeof(rect));
    return 1;
}

// Longs wrap around as in the DLL.
[[nodiscard]] std::int32_t plus(const std::int32_t a, const std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) +
                                     static_cast<std::uint32_t>(b));
}

[[nodiscard]] std::int32_t minus(const std::int32_t a, const std::int32_t b) {
    return static_cast<std::int32_t>(static_cast<std::uint32_t>(a) -
                                     static_cast<std::uint32_t>(b));
}

Word set_rect(const Words& w) {
    return write_rect(
        w[0], Rect{long_of(w[1]), long_of(w[2]), long_of(w[3]), long_of(w[4])});
}

Word set_rect_empty(const Words& w) {
    return write_rect(w[0], Rect{});
}

Word copy_rect(const Words& w) {
    return w[1] == 0 ? 0 : write_rect(w[0], read_rect(w[1]));
}

Word is_rect_empty(const Words& w) {
    return read_rect(w[0]).empty() ? 1 : 0;
}

Word equal_rect(const Words& w) {
    return w[0] != 0 && w[1] != 0 && read_rect(w[0]) == read_rect(w[1]) ? 1 : 0;
}

Word offset_rect(const Words& w) {
    if (w[0] == 0) {
        return 0;
    }
    const Rect r = read_rect(w[0]);
    const auto x = long_of(w[1]);
    const auto y = long_of(w[2]);
    return write_rect(w[0], Rect{plus(r.left, x), plus(r.top, y),
                                 plus(r.right, x), plus(r.bottom, y)});
}

Word inflate_rect(const Words& w) {
    if (w[0] == 0) {
        return 0;
    }
    const Rect r = read_rect(w[0]);
    const auto x = long_of(w[1]);
    const auto y = long_of(w[2]);
    return write_rect(w[0], Rect{minus(r.left, x), minus(r.top, y),
                                 plus(r.right, x), plus(r.bottom, y)});
}

Word intersect_rect(const Words& w) {
    const Rect a = read_rect(w[1]);
    const Rect b = read_rect(w[2]);
    Rect both{std::max(a.left, b.left), std::max(a.top, b.top),
              std::min(a.right, b.right), std::min(a.bottom, b.bottom)};
    const bool any = !a.empty() && !b.empty() && !both.empty();
    if (!any) {
        both = Rect{};
    }
    return write_rect(w[0], both) != 0 && any ? 1 : 0;
}

Word union_rect(const Words& w) {
    const Rect a = read_rect(w[1]);
    const Rect b = read_rect(w[2]);
    Rect all;
    if (a.empty()) {
        all = b.empty() ? Rect{} : b;
    } else if (b.empty()) {
        all = a;
    } else {
        all = Rect{std::min(a.left, b.left), std::min(a.top, b.top),
                   std::max(a.right, b.right), std::max(a.bottom, b.bottom)};
    }
    return write_rect(w[0], all) != 0 && !all.empty() ? 1 : 0;
}

// The point comes by value: two Longs.
Word pt_in_rect(const Words& w) {
    const Rect r = read_rect(w[0]);
    const auto x = long_of(w[1]);
    const auto y = long_of(w[2]);
    return !r.empty() && x >= r.left && x < r.right && y >= r.top &&
                   y < r.bottom
               ? 1
               : 0;
}

using Table = std::map<std::string_view, SystemRoutine>;

[[nodiscard]] const Table* table_of(const std::string_view library) {
    static const Table kernel32{
        {"RtlMoveMemory", &move_memory},
        {"RtlCopyMemory", &move_memory},
        {"RtlFillMemory", &fill_memory},
        {"RtlZeroMemory", &zero_memory},
        {"MulDiv", &mul_div},
        {"lstrlenA", &text_length},
        {"lstrcpyA", &text_copy},
        {"lstrcatA", &text_append},
        {"GetTickCount", &tick_count},
        {"Sleep", &sleep_for},
        {"GetCurrentProcessId", &process_id},
        {"QueryPerformanceCounter", &counter},
        {"QueryPerformanceFrequency", &counter_frequency},
        {"GetLocalTime", &local_time},
        {"GetSystemTime", &system_time},
    };
    static const Table user32{
        {"SetRect", &set_rect},         {"SetRectEmpty", &set_rect_empty},
        {"CopyRect", &copy_rect},       {"IsRectEmpty", &is_rect_empty},
        {"EqualRect", &equal_rect},     {"OffsetRect", &offset_rect},
        {"InflateRect", &inflate_rect}, {"IntersectRect", &intersect_rect},
        {"UnionRect", &union_rect},     {"PtInRect", &pt_in_rect},
    };
    static const Table winmm{{"timeGetTime", &tick_count}};
    if (library == "kernel32") {
        return &kernel32;
    }
    if (library == "user32") {
        return &user32;
    }
    return library == "winmm" ? &winmm : nullptr;
}

}  // namespace

SystemRoutine find_system_routine(const std::string& library,
                                  const std::string& name) {
    std::string file = fold_case(library);
    if (file.size() > 4U && file.ends_with(".dll")) {
        file.resize(file.size() - 4U);
    }
    const Table* const table = table_of(file);
    if (table == nullptr) {
        return nullptr;
    }
    auto found = table->find(name);
    if (found == table->end()) {
        const std::string ansi = name + "A";
        found = table->find(ansi);
    }
    return found != table->end() ? found->second : nullptr;
}

}  // namespace wfc::detail
