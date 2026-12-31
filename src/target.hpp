#pragma once

// What a program is built for (ADR-0016): a system and an architecture.
// `x86`, `x64` and `arm64` alone are Windows, as they always were;
// `linux-x64` and `linux-arm64` are native Linux programs. The names are
// those of `--target`, of `WfcTarget=` in a project and of the folders that
// hold the runtime of a target.

#include <string>
#include <string_view>

#include "compiler/native_image.hpp"

namespace wfc {

enum class System { windows, elf_linux };  // (`linux` is a macro of GCC)

struct Target final {
    System system{System::windows};
    compiler::Architecture architecture{compiler::Architecture::x64};

    friend bool operator==(const Target&, const Target&) = default;
};

// The target this wfc is a program of. A Winelib wfc counts as Windows: its
// programs are what they are only through Wine.
[[nodiscard]] constexpr Target host_target() {
#ifdef _WIN32
    return {System::windows, compiler::host_architecture()};
#else
    return {System::elf_linux, compiler::host_architecture()};
#endif
}

[[nodiscard]] inline std::string target_name(const Target& target) {
    return std::string(target.system == System::elf_linux ? "linux-" : "") +
           compiler::architecture_name(target.architecture);
}

// The file of the runtime that a static program of the target is a copy of.
[[nodiscard]] inline const char* runtime_program(const Target& target) {
    return target.system == System::elf_linux ? "wfc" : "wfc.exe";
}

inline constexpr std::string_view kTargetNames[] = {"x86", "x64", "arm64",
                                                    "linux-x64", "linux-arm64"};

// False when the text names no target. There is no 32-bit Linux runtime.
[[nodiscard]] inline bool parse_target(const std::string& text,
                                       Target& target) {
    constexpr std::string_view kLinux = "linux-";
    Target found;
    std::string architecture = text;
    if (text.rfind(kLinux, 0) == 0) {
        found.system = System::elf_linux;
        architecture = text.substr(kLinux.size());
    }
    if (!compiler::parse_architecture(architecture, found.architecture) ||
        (found.system == System::elf_linux &&
         found.architecture == compiler::Architecture::x86)) {
        return false;
    }
    target = found;
    return true;
}

}  // namespace wfc
