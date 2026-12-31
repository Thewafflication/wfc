#include "host_path.hpp"

#ifndef _WIN32

#include <unistd.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string_view>
#include <system_error>
#include <vector>

#include "vb_text.hpp"

namespace wfc::detail {
namespace {

namespace fs = std::filesystem;

// The one name in `folder` that differs from `name` in case only. Of several,
// the first in the order of their bytes: the same one every time.
[[nodiscard]] std::string other_case(const fs::path& folder,
                                     const std::string& name) {
    const std::string wanted = fold_case(name);
    std::string found;
    std::error_code ignored;
    for (fs::directory_iterator it(folder.empty() ? "." : folder, ignored), end;
         !ignored && it != end; it.increment(ignored)) {
        std::string entry = it->path().filename().string();
        if (fold_case(entry) == wanted && (found.empty() || entry < found)) {
            found = std::move(entry);
        }
    }
    return found;
}

[[nodiscard]] std::string variable(const char* name) {
    const char* found = std::getenv(name);
    return found != nullptr ? found : "";
}

[[nodiscard]] std::string under_home(const char* folder) {
    const std::string home = variable("HOME");
    return home.empty() ? home : home + folder;
}

}  // namespace

std::string host_path(const std::string& path) {
    std::string text = path;
    std::replace(text.begin(), text.end(), '\\', '/');
    std::error_code ignored;
    if (text.empty() || fs::exists(fs::symlink_status(text, ignored))) {
        return text;
    }
    fs::path result;
    bool known = true;
    for (const auto& part : fs::path(text)) {
        const std::string name = part.string();
        if (known && !name.empty() && name != "/" &&
            !fs::exists(fs::symlink_status(result / name, ignored))) {
            const std::string other = other_case(result, name);
            known = !other.empty();
            result /= known ? other : name;
        } else {
            result /= part;
        }
    }
    return result.string();
}

std::string host_environment(const std::string& name) {
    if (const char* found = std::getenv(name.c_str())) {
        return found;
    }
    const std::string wanted = fold_case(name);
    for (char** entry = ::environ; entry != nullptr && *entry != nullptr;
         ++entry) {
        const std::string_view text(*entry);
        const auto equals = text.find('=');
        if (equals != std::string_view::npos &&
            fold_case(std::string(text.substr(0, equals))) == wanted) {
            return std::string(text.substr(equals + 1U));
        }
    }
    if (wanted == "temp" || wanted == "tmp") {
        std::error_code ignored;
        std::string folder = fs::temp_directory_path(ignored).string();
        while (folder.size() > 1U && folder.back() == '/') {
            folder.pop_back();
        }
        return folder.empty() ? "/tmp" : folder;
    }
    if (wanted == "username") {
        return variable("USER");
    }
    if (wanted == "userprofile") {
        return variable("HOME");
    }
    if (wanted == "appdata") {
        const std::string folder = variable("XDG_CONFIG_HOME");
        return folder.empty() ? under_home("/.config") : folder;
    }
    if (wanted == "localappdata") {
        const std::string folder = variable("XDG_DATA_HOME");
        return folder.empty() ? under_home("/.local/share") : folder;
    }
    if (wanted == "computername") {
        std::array<char, 256> host{};
        return ::gethostname(host.data(), host.size() - 1U) == 0
                   ? std::string(host.data())
                   : std::string{};
    }
    return {};
}

}  // namespace wfc::detail

#endif
