#ifndef WFC_INTERPRETER_REGEX_PATTERN_HPP
#define WFC_INTERPRETER_REGEX_PATTERN_HPP

// Patterns of the RegExp object (VBScript.RegExp) for std::regex.

#include <string>
#include <string_view>

namespace wfc::detail {

struct RegexPattern {
    std::string text;  // the same pattern in the ECMAScript of std::regex
    // The error of a bad pattern, 0 for none: 5017 syntax, 5018 a quantifier
    // without something to repeat, 5019 and 5020 a missing `]` or `)`, 5021 a
    // range in the wrong order.
    int error{0};
};

// The rules are measured (evidence/reference/call-by-name-probe).
[[nodiscard]] RegexPattern regex_pattern(std::string_view pattern);

}  // namespace wfc::detail

#endif  // WFC_INTERPRETER_REGEX_PATTERN_HPP
