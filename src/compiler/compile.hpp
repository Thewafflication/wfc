#pragma once

#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "ast.hpp"
#include "native_image.hpp"

namespace wfc::compiler {

struct CompileResult final {
    NativeImage image;
    std::string error;  // empty on success
    Position error_at;
    // Of an ActiveX DLL: the constants of `LowerResult`, `enum name` for
    // every enumeration and `type name` for the types of standard modules.
    std::map<std::string, std::int64_t> constants;
    // ... and the classes as the compiler read them, after conditional
    // compilation.
    std::vector<std::string> class_texts;
    // ... and the members that can be called from outside: "class.get:name"
    // (or call:, let:, set:), in lower case.
    std::set<std::string> callable;
};

// Whether this machine's architecture has a back end yet.
[[nodiscard]] bool native_back_end_available();

// A class module of a project.
struct ClassSource final {
    std::string name;
    std::string source;
    bool is_form{};  // the code of a form (its design lives in the engine)
    std::vector<std::string> controls;  // lower-case names of its controls
    bool is_user_control{};             // a form that is a UserControl
    bool is_mdi_form{};                 // ... or an MDIForm
};

// What a project says about itself that the built-in classes use.
struct ProjectInfo final {
    std::string project_name;                           // its `Name`
    std::map<std::string, std::string> app_properties;  // the `App` object
    // The forms (lower case names) live in the engine; code reaches them by
    // name. A project with forms ends by running them.
    std::vector<std::string> form_names;
    std::vector<std::string> module_names;  // lower case
    // 1-based inclusive line ranges of the modules that have
    // `Option Compare Text` (the option belongs to one module).
    std::vector<std::pair<std::size_t, std::size_t>> text_compare_lines;
    // ... and of those with `Option Explicit`.
    std::vector<std::pair<std::size_t, std::size_t>> explicit_lines;
    std::string startup_form;
    // Constants of the type libraries the project refers to (name, value).
    std::vector<std::pair<std::string, std::string>> library_constants;
    // The classes and interfaces of the type libraries (lower case).
    std::set<std::string> library_classes;
    bool library{};  // an ActiveX DLL (ADR-0015)
};

// Parses, checks, lowers and generates code for a standard module and the
// class modules of its project.
[[nodiscard]] CompileResult compile_project(
    std::string_view source, const std::vector<ClassSource>& classes,
    Architecture architecture, const ProjectInfo& info = {});

// The same for a standard module alone.
[[nodiscard]] CompileResult compile_source(std::string_view source,
                                           Architecture architecture);

}  // namespace wfc::compiler
