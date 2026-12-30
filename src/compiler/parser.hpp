#pragma once

#include <cstdint>
#include <set>
#include <string>
#include <string_view>

#include "ast.hpp"

namespace wfc::compiler {

struct ParseOptions final {
    std::set<std::string> class_names;   // lower-case names of the classes
    std::set<std::string> enum_names;    // lower-case names of the enums
    bool is_class{};                     // the source is a class module
    bool is_form{};                      // ... of a form
    std::set<std::string> form_names;    // lower-case names of the forms
    std::set<std::string> type_names;    // lower-case names of the Types
    std::set<std::string> module_names;  // lower-case names of the modules
    // What the class or one of its procedures declares, or a procedure of a
    // standard module, and the text also uses as `Module.name`.
    std::set<std::string> own_names;
    // The Subs and Functions of the standard modules.
    std::set<std::string> procedure_names;
    std::string name;  // the module or class name
    std::string display_name;
    // Compilation supplies the local year for date literals without a year.
    // A standalone parse uses a deterministic reference year.
    std::int64_t reference_year{2000};  // the name as written
};

// Parses one module. On a syntax error, or on a construct the compiler does
// not support yet, `error` is set and says which.
[[nodiscard]] ParseResult parse_module(std::string_view source,
                                       const ParseOptions& options = {});

}  // namespace wfc::compiler
