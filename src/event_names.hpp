// The names an `Event` declaration gives an event and its parameters, as
// the source spells them (`ObjectEvent` reports them; REQ-0293).
#ifndef WFC_EVENT_NAMES_HPP
#define WFC_EVENT_NAMES_HPP

#include <cctype>
#include <string>
#include <string_view>
#include <vector>

namespace wfc {

// Per event of a class: its name, then those of its parameters.
[[nodiscard]] inline std::vector<std::vector<std::string>> declared_events(
    const std::string_view source) {
    const auto lower = [](std::string text) {
        for (auto& c : text) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        return text;
    };
    std::vector<std::vector<std::string>> events;
    std::size_t at = 0;
    const auto blanks = [&]() {
        while (at < source.size()) {
            if (source[at] == ' ' || source[at] == '\t') {
                ++at;
            } else if (source[at] == '_' && at + 1U < source.size() &&
                       (source[at + 1U] == '\n' || source[at + 1U] == '\r')) {
                at = source.find('\n', at);  // a continued line
                at = at == std::string_view::npos ? source.size() : at + 1U;
            } else {
                break;
            }
        }
    };
    const auto word = [&]() {
        blanks();
        const bool bracketed = at < source.size() && source[at] == '[';
        const std::size_t first = at + (bracketed ? 1U : 0U);
        std::size_t end = first;
        while (end < source.size() &&
               (bracketed ? source[end] != ']' && source[end] != '\n'
                          : std::isalnum(
                                static_cast<unsigned char>(source[end])) != 0 ||
                                source[end] == '_')) {
            ++end;
        }
        at = bracketed && end < source.size() ? end + 1U : end;
        return std::string(source.substr(first, end - first));
    };
    while (at < source.size()) {
        std::string first = lower(word());
        if (first == "public") {
            first = lower(word());
        }
        std::string name = first == "event" ? word() : std::string{};
        if (!name.empty()) {
            std::vector<std::string> names{std::move(name)};
            blanks();
            if (at < source.size() && source[at] == '(') {
                ++at;
                int depth = 1;
                bool wanted = true;  // a parameter starts here
                while (at < source.size() && depth > 0 && source[at] != '\n') {
                    if (wanted) {
                        std::string parameter = word();
                        const std::string key = lower(parameter);
                        if (key == "byval" || key == "byref" ||
                            key == "optional" || key == "paramarray") {
                            continue;
                        }
                        wanted = false;
                        if (!parameter.empty()) {
                            names.push_back(std::move(parameter));
                        }
                        continue;
                    }
                    const char c = source[at];
                    depth += c == '(' ? 1 : c == ')' ? -1 : 0;
                    wanted = c == ',' && depth == 1;
                    ++at;
                    blanks();
                }
            }
            events.push_back(std::move(names));
        }
        at = source.find('\n', at);
        at = at == std::string_view::npos ? source.size() : at + 1U;
    }
    return events;
}

}  // namespace wfc

#endif
