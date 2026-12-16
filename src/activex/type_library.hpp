// Writes the type library of an ActiveX DLL (ADR-0015) and keeps the ids of
// an earlier build of it (`CompatibleMode` of the project).
#pragma once

#include <string>
#include <vector>

#include "interface_model.hpp"

namespace wfc::activex {

// The project's Version Compatibility: new ids, the ids of the classes of
// the earlier DLL (project), or its interfaces too (binary).
enum class Compatibility { none, project, binary };

struct TypeLibraryRequest final {
    bool is_64_bit{};
    std::string reference;  // the earlier DLL; empty: none
    Compatibility compatibility{Compatibility::none};
};

// The bytes of the type library; empty on failure (`problem` says why).
[[nodiscard]] std::string write_type_library(const LibraryInfo& library,
                                             const TypeLibraryRequest& request,
                                             std::string& problem);

}  // namespace wfc::activex
