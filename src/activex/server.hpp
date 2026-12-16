// The in-process COM server of an ActiveX DLL (ADR-0015): what the DLL's
// exported functions do. It works from the type library in the DLL and calls
// the members of the program by name. One runtime library can serve several
// DLLs, each known by its module handle. Windows only.
#pragma once

#define NOMINMAX
#include <windows.h>
// The order matters: windows.h comes first.
#include <objbase.h>

#include <memory>
#include <string>

#include "../compiler/native_library.hpp"

namespace wfc::activex {

// Loads the program a DLL carries; null with `problem` when it cannot.
using LoadProgram = std::unique_ptr<wfc::compiler::NativeLibrary> (*)(
    const std::wstring& file, std::string& problem);

[[nodiscard]] HRESULT get_class_object(HMODULE module, LoadProgram load,
                                       REFCLSID clsid, REFIID iid,
                                       void** result) noexcept;
// S_OK when no object of the DLL is in use.
[[nodiscard]] HRESULT can_unload_now(HMODULE module) noexcept;
// Writes or removes the registry entries of the creatable classes and of the
// type library, for the whole machine or for this user alone.
[[nodiscard]] HRESULT register_server(HMODULE module, bool add,
                                      bool for_user) noexcept;
// The DLL goes away: the program ends (its module-level objects too).
void unload(HMODULE module) noexcept;

}  // namespace wfc::activex
