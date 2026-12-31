#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace wfc {

// How a Linux program is asked for (ADR-0016).
struct LinuxRequest final {
    std::filesystem::path project;
    bool component{};  // an ActiveX DLL
    bool dynamic{};    // --link dynamic
    bool pdb{};        // --pdb
    bool windows{};    // its forms would be windows
};

// What a project needs that a Linux program cannot have: `refusal` when none
// can be made of it (empty: one can), and a warning for each thing that will
// raise an error when the program reaches it.
struct LinuxFindings final {
    std::string refusal;
    std::vector<std::string> warnings;
};

[[nodiscard]] LinuxFindings check_for_linux(const LinuxRequest& request);

}  // namespace wfc
