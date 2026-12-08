#pragma once

#include <ctime>

#include "vb_date.hpp"

namespace wfc::detail {

// Obtain the year at the runtime boundary, not in the source parser.
[[nodiscard]] inline std::int64_t local_calendar_year() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    return local.tm_year + 1900;
}

[[nodiscard]] inline std::optional<double> parse_local_date_text(
    const std::string_view text) {
    return parse_date_text(text, local_calendar_year());
}

}  // namespace wfc::detail
