// What `wfc build` adds to a program to make it an ActiveX DLL (ADR-0015).
#pragma once

#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "wfc/project.hpp"

namespace wfc::activex {

struct ComponentProject final {
    const wfc::LoadedProject& project;
    std::filesystem::path file;  // the .vbp
    std::string description;
    std::string compatible_mode;  // `CompatibleMode=`: 0, 1 or 2
    std::string compatible_file;  // `CompatibleEXE32=`
    // Of the compiled program (`CompileResult`).
    const std::map<std::string, std::int64_t>& constants;
    const std::vector<std::string>& class_texts;
    const std::set<std::string>& callable;
    bool is_64_bit{};
    bool is_control{};  // `Type=Control`: its UserControls can be public
};

// The type library of the DLL: its bytes, or empty with `problem`
// ("file:line: what is wrong").
[[nodiscard]] std::string component_type_library(
    const ComponentProject& request, std::string& problem);

// The assembly manifest of a finished DLL: a program that names it in its own
// manifest makes the DLL's objects without any registration.
[[nodiscard]] std::string component_manifest(const std::filesystem::path& dll,
                                             std::string_view architecture,
                                             std::string& problem);

}  // namespace wfc::activex
