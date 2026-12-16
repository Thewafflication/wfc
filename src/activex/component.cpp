// The entry points of an ActiveX DLL inside the runtime library (ADR-0015): a
// DLL that `wfc build` links statically is a copy of wfcrt.dll with its
// program, and a dynamic one forwards its calls to the wfcrt.dll it loads.

#include "server.hpp"
// The order matters: windows.h comes first.
#include "../ui/win32_host.hpp"
#include "component_entry.hpp"
#include "component_program.hpp"

using namespace wfc::activex;

namespace {

HMODULE g_module = nullptr;

}  // namespace

extern "C" {

__declspec(dllexport) HRESULT wfc_component_class(const HMODULE module,
                                                  REFCLSID clsid, REFIID iid,
                                                  void** const result) {
    return get_class_object(module, &load_component, clsid, iid, result);
}

__declspec(dllexport) HRESULT wfc_component_can_unload(const HMODULE module) {
    return can_unload_now(module);
}

__declspec(dllexport) HRESULT wfc_component_register(const HMODULE module,
                                                     const int add,
                                                     const int for_user) {
    return register_server(module, add != 0, for_user != 0);
}

__declspec(dllexport) void wfc_component_unload(const HMODULE module) {
    unload(module);
}

STDAPI DllGetClassObject(REFCLSID clsid, REFIID iid, LPVOID* const result) {
    return wfc_component_class(g_module, clsid, iid, result);
}

STDAPI DllCanUnloadNow() {
    return wfc_component_can_unload(g_module);
}

STDAPI DllRegisterServer() {
    return wfc_component_register(g_module, 1, 0);
}

STDAPI DllUnregisterServer() {
    return wfc_component_register(g_module, 0, 0);
}

// `regsvr32 /n /i:user Shop.dll` registers the DLL for this user alone.
STDAPI DllInstall(const BOOL install, const LPCWSTR command) {
    const bool for_user =
        command != nullptr &&
        CompareStringOrdinal(command, -1, L"user", -1, TRUE) == CSTR_EQUAL;
    return wfc_component_register(g_module, install != FALSE ? 1 : 0,
                                  for_user ? 1 : 0);
}

BOOL WINAPI DllMain(const HINSTANCE module, const DWORD reason,
                    void* const process_ends) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
    } else if (reason == DLL_PROCESS_DETACH && process_ends == nullptr) {
        // FreeLibrary: the module-level objects end now, as in Visual Basic.
        // When the process ends instead, the system frees everything.
        unload(module);
        wfc::ui::unregister_window_classes();
    }
    return TRUE;
}

}  // extern "C"
