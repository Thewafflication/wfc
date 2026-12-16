// wfccom.dll: what `wfc build --link dynamic` makes an ActiveX DLL from
// (ADR-0015). It carries the program and its type library, and forwards what
// COM asks to the runtime library wfcrt.dll, which it finds as the launcher
// of a program does.

#include "../runtime_library.hpp"
// The order matters: windows.h comes first.
#include <objbase.h>
#include <oleauto.h>

#include <string>

#include "component_entry.hpp"
#include "wfc/version.hpp"

using namespace wfc::activex;

namespace {

HMODULE g_module = nullptr;
// The runtime stays loaded once it is found: code that runs while this DLL
// goes away must not free another one.
HMODULE g_runtime = nullptr;

// Says why, for the one who asked for an object.
void explain(const std::wstring& text) {
    ICreateErrorInfo* made = nullptr;
    if (FAILED(CreateErrorInfo(&made))) {
        return;
    }
    std::wstring description = text;
    made->SetDescription(description.data());
    IErrorInfo* info = nullptr;
    if (SUCCEEDED(made->QueryInterface(IID_IErrorInfo,
                                       reinterpret_cast<void**>(&info)))) {
        SetErrorInfo(0, info);
        info->Release();
    }
    made->Release();
}

[[nodiscard]] HRESULT find_runtime() {
    static const HRESULT found = [] {
        namespace launch = wfc::launch;
        const auto file = launch::module_path(g_module);
        launch::fs::path path;
        const HMODULE runtime = launch::load_runtime(file.parent_path(), path);
        const std::string version(wfc::version);
        const std::wstring wanted(version.begin(), version.end());
        if (runtime == nullptr) {
            explain(file.filename().wstring() +
                    L" needs the WFC runtime library wfcrt.dll " + wanted +
                    L", which was not found beside it, in WFC_HOME or in an "
                    L"installation.");
            return HRESULT_FROM_WIN32(ERROR_MOD_NOT_FOUND);
        }
        const auto its_version = reinterpret_cast<launch::VersionFunction>(
            GetProcAddress(runtime, "wfc_runtime_version"));
        if (its_version == nullptr ||
            launch::series(its_version()) != launch::series(version) ||
            GetProcAddress(runtime, kComponentUnload) == nullptr) {
            explain(file.filename().wstring() +
                    L" was built for the WFC runtime " + wanted + L", but " +
                    path.wstring() + L" is another version.");
            return HRESULT_FROM_WIN32(ERROR_PRODUCT_VERSION);
        }
        g_runtime = runtime;
        return S_OK;
    }();
    return found;
}

template <typename Function>
[[nodiscard]] Function runtime_function(const char* const name) {
    return reinterpret_cast<Function>(
        reinterpret_cast<void*>(GetProcAddress(g_runtime, name)));
}

[[nodiscard]] HRESULT change_registration(const bool add,
                                          const bool for_user) noexcept {
    try {
        if (const HRESULT found = find_runtime(); FAILED(found)) {
            return found;
        }
        return runtime_function<ComponentRegister>(kComponentRegister)(
            g_module, add ? 1 : 0, for_user ? 1 : 0);
    } catch (...) {
        return E_UNEXPECTED;
    }
}

}  // namespace

extern "C" {

STDAPI DllGetClassObject(REFCLSID clsid, REFIID iid, LPVOID* const result) {
    if (result == nullptr) {
        return E_POINTER;
    }
    *result = nullptr;
    try {
        if (const HRESULT found = find_runtime(); FAILED(found)) {
            return found;
        }
        return runtime_function<ComponentClassObject>(kComponentClassObject)(
            g_module, clsid, iid, result);
    } catch (...) {
        return E_UNEXPECTED;
    }
}

STDAPI DllCanUnloadNow() {
    return g_runtime == nullptr ? S_OK
                                : runtime_function<ComponentCanUnload>(
                                      kComponentCanUnload)(g_module);
}

STDAPI DllRegisterServer() {
    return change_registration(true, false);
}

STDAPI DllUnregisterServer() {
    return change_registration(false, false);
}

STDAPI DllInstall(const BOOL install, const LPCWSTR command) {
    return change_registration(
        install != FALSE,
        command != nullptr &&
            CompareStringOrdinal(command, -1, L"user", -1, TRUE) == CSTR_EQUAL);
}

BOOL WINAPI DllMain(const HINSTANCE module, const DWORD reason,
                    void* const process_ends) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = module;
    } else if (reason == DLL_PROCESS_DETACH && process_ends == nullptr &&
               g_runtime != nullptr) {
        runtime_function<ComponentUnload>(kComponentUnload)(module);
    }
    return TRUE;
}

}  // extern "C"
