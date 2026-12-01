#pragma once

// A PDB for the code DLL of a built program (ADR-0013, phase 2): the MSF
// container with the streams Windows debuggers read, one module whose symbols
// are the generated procedures and whose C13 line tables map their code to
// the source files. Written by WFC itself; no Microsoft toolchain is needed.

#include <array>
#include <cstdint>
#include <functional>
#include <string>

#include "code_dll.hpp"
#include "native_image.hpp"

namespace wfc::compiler {

// Where a line of a module's text is: the source file (absolute path) and
// its 1-based line there. An empty file leaves the line out.
struct SourcePlace final {
    std::string file;
    std::uint32_t line{};
};

// `place(module, line)` maps a line of the compiled text of `module` (empty:
// the standard modules) to its file.
using PlaceOfLine =
    std::function<SourcePlace(const std::string& module, std::uint32_t line)>;

// The PDB's bytes for `image` laid out by `write_code_dll` with `identity`
// (whose GUID and age the PDB carries).
[[nodiscard]] std::string write_pdb(const NativeImage& image,
                                    const PdbIdentity& identity,
                                    const PlaceOfLine& place);

// A fresh identity for a PDB at `path` (a random GUID, age 1).
[[nodiscard]] PdbIdentity new_pdb_identity(const std::string& path);

}  // namespace wfc::compiler
