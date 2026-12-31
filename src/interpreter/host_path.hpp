#pragma once

#include <string>

namespace wfc::detail {

// The path of a file as this system writes it, from the path of a VB program.
#ifdef _WIN32
[[nodiscard]] inline const std::string& host_path(const std::string& path) {
    return path;
}
#else
// `\` separates folders as `/` does. A name that does not exist as written
// stands for the one that differs from it in case only; what does not exist
// at all keeps its spelling (a file to be created, a mask with `*`).
[[nodiscard]] std::string host_path(const std::string& path);

// The environment variables Windows programs ask for and Linux spells another
// way (TEMP, USERNAME, USERPROFILE...); names without regard to case. Empty
// when there is none.
[[nodiscard]] std::string host_environment(const std::string& name);
#endif

}  // namespace wfc::detail
