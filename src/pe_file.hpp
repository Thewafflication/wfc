#pragma once

// What `wfc build` reads from a Windows program or DLL it puts into a
// program it writes: the machine the file is made for, and the DLLs it
// imports (a cross-compiled program carries the runtime of its own
// architecture, which may load the control libraries as DLLs).

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace wfc::pe {

struct FileInfo final {
    bool ok{};                         // a PE file whose headers could be read
    std::uint16_t machine{};           // IMAGE_FILE_MACHINE_*
    std::vector<std::string> imports;  // lower case, delay-loaded ones too
};

// Reads the headers and the import tables of `file`.
[[nodiscard]] FileInfo read(const std::filesystem::path& file);

// "x86", "x64" or "arm64" for the machine of a PE file; empty for another.
[[nodiscard]] std::string machine_name(std::uint16_t machine);

}  // namespace wfc::pe
