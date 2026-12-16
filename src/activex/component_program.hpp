// The program inside an ActiveX DLL (ADR-0015).
#pragma once

#include <memory>
#include <string>

#include "../compiler/native_library.hpp"

namespace wfc::activex {

// Loads the program that the file carries; null with `problem` when it
// cannot.
[[nodiscard]] std::unique_ptr<wfc::compiler::NativeLibrary> load_component(
    const std::wstring& file, std::string& problem);

}  // namespace wfc::activex
