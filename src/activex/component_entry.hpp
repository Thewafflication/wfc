// How the small DLL of `wfc build --link dynamic` reaches the runtime library
// (ADR-0015): wfcrt.dll exports these functions by name, and they work for
// the DLL whose module handle they get. Windows only; include it after
// <windows.h>.
#pragma once

namespace wfc::activex {

using ComponentClassObject = HRESULT(__cdecl*)(HMODULE, REFCLSID, REFIID,
                                               void**);
using ComponentCanUnload = HRESULT(__cdecl*)(HMODULE);
using ComponentRegister = HRESULT(__cdecl*)(HMODULE, int add, int for_user);
using ComponentUnload = void(__cdecl*)(HMODULE);

inline constexpr const char* kComponentClassObject = "wfc_component_class";
inline constexpr const char* kComponentCanUnload = "wfc_component_can_unload";
inline constexpr const char* kComponentRegister = "wfc_component_register";
inline constexpr const char* kComponentUnload = "wfc_component_unload";

}  // namespace wfc::activex
