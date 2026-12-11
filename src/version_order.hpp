#pragma once

// The order of the version folders of an installation
// (`lib\<name>\<version>`): number by number, so 0.9.10 is above 0.9.9.

#include <cstddef>
#include <string_view>

namespace wfc {

// Whether the dotted version `left` is below `right`. A missing part counts as
// 0; anything that is not a digit ends the number of its part.
template <typename Char>
[[nodiscard]] constexpr bool version_less(std::basic_string_view<Char> left,
                                          std::basic_string_view<Char> right) {
    const auto next = [](std::basic_string_view<Char>& text) {
        const auto dot = text.find(static_cast<Char>('.'));
        const auto part = text.substr(0, dot);
        text = dot == std::basic_string_view<Char>::npos
                   ? std::basic_string_view<Char>{}
                   : text.substr(dot + 1U);
        unsigned long long number = 0;
        for (const Char digit : part) {
            if (digit < static_cast<Char>('0') ||
                digit > static_cast<Char>('9')) {
                break;
            }
            number = number * 10U + static_cast<unsigned long long>(
                                        digit - static_cast<Char>('0'));
        }
        return number;
    };
    while (!left.empty() || !right.empty()) {
        const auto left_number = next(left);
        const auto right_number = next(right);
        if (left_number != right_number) {
            return left_number < right_number;
        }
    }
    return false;
}

static_assert(version_less<char>("0.9.9", "0.9.10"));
static_assert(!version_less<char>("0.9.10", "0.9.9"));
static_assert(version_less<char>("0.9.10", "0.10.0"));
static_assert(version_less<char>("0.9.10", "1.0"));
static_assert(!version_less<char>("1.0", "1.0.0"));
static_assert(version_less<wchar_t>(L"", L"0.9.9"));

}  // namespace wfc
