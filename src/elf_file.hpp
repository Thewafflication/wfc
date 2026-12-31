#pragma once

// What `wfc build` reads from a Linux runtime it puts into a program
// (ADR-0016): the machine of the ELF file and the version of WFC it is. A
// Linux program has no version resource, so the runtime carries a marker.

#include <filesystem>
#include <string>

namespace wfc::elf {

struct FileInfo final {
    bool ok{};            // a 64-bit little-endian ELF file
    std::string machine;  // "x64" or "arm64"; empty for another
    std::string version;  // of WFC; empty for a file that is not wfc
};

[[nodiscard]] FileInfo read(const std::filesystem::path& file);

// Keeps the marker in this program (called by its `main`).
void keep_version_marker();

}  // namespace wfc::elf
