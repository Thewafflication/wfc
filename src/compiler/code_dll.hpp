#pragma once

// The machine code of a built program as a DLL of its own (ADR-0013): a PE
// image with one section holding the native image, the exception directory
// of its generated functions and, when a PDB is written, a debug directory
// that names it. Debuggers see a real module; the DLL is not built with
// Control Flow Guard, so the runtime (which is) may call into any of it.

#include <array>
#include <cstdint>
#include <string>

#include "native_image.hpp"

namespace wfc::compiler {

// Where the native image starts in the loaded DLL, from its base.
inline constexpr std::uint32_t kCodeDllImageRva = 0x1000;

// What the debug directory says about the PDB (a CodeView `RSDS` record).
struct PdbIdentity final {
    std::array<std::uint8_t, 16> guid{};
    std::uint32_t age{1};
    std::string path;  // as debuggers should look for it
};

// The DLL's bytes; empty when the image is not x64.
[[nodiscard]] std::string write_code_dll(const NativeImage& image,
                                         const PdbIdentity* pdb = nullptr);

}  // namespace wfc::compiler
