#include "protocol.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>

namespace wfc::remote {

void map_sources(debugger::Json& message,
                 const std::function<std::string(const std::string&)>& change) {
    for (auto& [name, value] : message.members()) {
        if (name == "source" &&
            value["path"].kind() == debugger::Json::Kind::string) {
            value.set("path", change(value["path"].as_string()));
        } else {
            map_sources(value, change);
        }
    }
    for (auto& item : message.items()) {
        map_sources(item, change);
    }
}

bool read_token(const std::string& file, std::string& token,
                std::string& problem) {
    constexpr const char* kVariable = "WFC_DEBUG_TOKEN";
    if (file.empty()) {
#if defined(_WIN32) && !defined(__WINE__)
        char* value = nullptr;
        std::size_t length = 0;
        if (_dupenv_s(&value, &length, kVariable) == 0 && value != nullptr) {
            token = value;
            std::free(value);
        }
        static_cast<void>(_putenv_s(kVariable, ""));
#else
        if (const char* const value = std::getenv(kVariable)) {
            token = value;
        }
        ::unsetenv(kVariable);
#endif
    } else {
        std::ifstream stream(file);
        if (!std::getline(stream, token)) {
            problem = "cannot read a token from '" + file + "'";
            return false;
        }
        while (!token.empty() &&
               (token.back() == '\r' || token.back() == ' ')) {
            token.pop_back();
        }
    }
    if (!token.empty() || !file.empty()) {
        if (token.size() < kTokenLength) {
            problem = "the token is too short: use " +
                      std::to_string(kTokenLength) + " characters or more";
            return false;
        }
    }
    return true;
}

bool same_token(const std::string& a, const std::string& b) {
    unsigned difference = a.size() == b.size() ? 0U : 1U;
    for (std::size_t i = 0; i < std::max(a.size(), b.size()); ++i) {
        const auto left = static_cast<unsigned char>(i < a.size() ? a[i] : 0);
        const auto right = static_cast<unsigned char>(i < b.size() ? b[i] : 0);
        difference |= static_cast<unsigned>(left ^ right);
    }
    return difference == 0U;
}

}  // namespace wfc::remote
