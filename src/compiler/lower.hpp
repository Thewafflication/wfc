#pragma once

#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "ast.hpp"
#include "ir.hpp"

namespace wfc::compiler {

struct LowerResult final {
    ir::Program program;
    std::string error;  // empty on success
    Position error_at;
    // The whole-number constants and enum members by lower-case name
    // (`name`, `enum.member`, and `class:name` for those of a class).
    std::map<std::string, std::int64_t> constants;
};

// Resolves names and types of a parsed module and lowers it to IR. Constructs
// the compiler does not support yet are reported by name.
struct LowerOptions final {
    // Names of objects of the engine that code reaches by name (the forms).
    std::set<std::string> host_globals;
    // The names of the controls of each form (lower case).
    std::map<std::string, std::set<std::string>> form_controls;
    // Lookup for built-in form member names, supplied by the host.
    bool (*has_form_member)(std::string_view){};
    // The same for UserControl modules, and their names in lower case.
    bool (*has_user_control_member)(std::string_view){};
    std::set<std::string> user_controls;
    // The same for MDIForm modules.
    bool (*has_mdi_form_member)(std::string_view){};
    std::set<std::string> mdi_forms;
    bool trace_calls{};  // emit runtime trace instructions
    bool has_forms{};    // the program ends by running the forms
    // Lines (1-based, inclusive) of the modules with `Option Compare Text`.
    std::vector<std::pair<std::size_t, std::size_t>> text_compare_lines;
    // ... and of those with `Option Explicit`.
    std::vector<std::pair<std::size_t, std::size_t>> explicit_lines;
    std::string startup_form;
    // The classes and interfaces of the project's type libraries: `Set` to a
    // variable of one asks the object for its interface.
    std::set<std::string> library_classes;
    // An ActiveX DLL (ADR-0015): Sub Main is optional, no forms are run, and
    // the module-level variables live until the DLL is unloaded.
    bool library{};
};

[[nodiscard]] LowerResult lower_module(
    const Module& module, const std::vector<const Module*>& classes = {},
    const LowerOptions& options = {});

}  // namespace wfc::compiler
