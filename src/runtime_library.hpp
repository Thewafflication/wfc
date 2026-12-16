// Finds wfcrt.dll, the WFC runtime library, for the programs and ActiveX DLLs
// that are linked to it dynamically.
//
// It is looked for in this order: beside the program, in `%WFC_HOME%\bin`, in
// `%WFC_HOME%\lib\wfcrt\<version>\<arch>`, and in the installation roots
// (`%LOCALAPPDATA%\Programs\WFC` for one user, `Program Files\WFC` for all,
// then `C:\wfc` of WFC 0.8.23 and earlier). The library folders below `lib` of
// that root are added to the DLL search path so wfcrt.dll finds the libraries
// it uses (msvbvm60.dll and the OCX files).
#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "version_order.hpp"

namespace wfc::launch {

namespace fs = std::filesystem;

using VersionFunction = const char*(__cdecl*)();

#if defined(_M_ARM64)
constexpr const wchar_t* kArchitecture = L"arm64";
#elif defined(_M_X64)
constexpr const wchar_t* kArchitecture = L"x64";
#else
constexpr const wchar_t* kArchitecture = L"x86";
#endif

inline std::wstring environment(const wchar_t* const name) {
    wchar_t buffer[2048];
    const DWORD length = GetEnvironmentVariableW(name, buffer, 2048);
    return length > 0 && length < 2048 ? std::wstring(buffer, length)
                                       : std::wstring{};
}

// The file of the program (null) or of a DLL.
inline fs::path module_path(const HMODULE module) {
    std::wstring buffer(32768, L'\0');
    const DWORD length = GetModuleFileNameW(module, buffer.data(),
                                            static_cast<DWORD>(buffer.size()));
    buffer.resize(length);
    return fs::path(buffer);
}

inline std::string narrow(const std::wstring& text) {
    if (text.empty()) {
        return {};
    }
    const int size = WideCharToMultiByte(CP_UTF8, 0, text.data(),
                                         static_cast<int>(text.size()), nullptr,
                                         0, nullptr, nullptr);
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                        result.data(), size, nullptr, nullptr);
    return result;
}

// The installation roots, most specific first.
inline std::vector<fs::path> roots() {
    std::vector<fs::path> result;
    if (const auto home = environment(L"WFC_HOME"); !home.empty()) {
        // WFC_HOME names the installation to use; no other is searched.
        result.emplace_back(home);
        return result;
    }
    if (const auto local = environment(L"LOCALAPPDATA"); !local.empty()) {
        result.push_back(fs::path(local) / L"Programs" / L"WFC");
    }
    auto programs = environment(L"ProgramW6432");
    if (programs.empty()) {
        programs = environment(L"ProgramFiles");
    }
    if (!programs.empty()) {
        result.push_back(fs::path(programs) / L"WFC");
    }
    // Where WFC 0.8.23 and earlier installed.
    const auto user = environment(L"USERNAME");
    if (!user.empty()) {
        result.push_back(fs::path(L"C:\\wfc\\users") / user);
    }
    result.emplace_back(L"C:\\wfc");
    return result;
}

// The folder of the highest version of the library `name` for this
// architecture below `<root>\lib\<name>`, or empty.
inline fs::path library_folder(const fs::path& root, const std::wstring& name) {
    std::error_code error;
    fs::path best;
    std::wstring best_version;
    for (const auto& entry :
         fs::directory_iterator(root / L"lib" / name, error)) {
        const auto candidate = entry.path() / kArchitecture;
        const auto folder = entry.path().filename().wstring();
        if (entry.is_directory(error) && fs::is_directory(candidate, error) &&
            (best.empty() ||
             wfc::version_less<wchar_t>(best_version, folder))) {
            best_version = folder;
            best = candidate;
        }
    }
    return best;
}

// Makes the library folders of a root known to the DLL search path.
inline void add_library_folders(const fs::path& root) {
    std::error_code error;
    for (const auto& entry : fs::directory_iterator(root / L"lib", error)) {
        if (!entry.is_directory(error)) {
            continue;
        }
        const auto folder =
            library_folder(root, entry.path().filename().wstring());
        if (!folder.empty()) {
            AddDllDirectory(folder.c_str());
        }
    }
}

// Loads wfcrt.dll from the first place that has it; `beside` is the folder
// of the program or DLL that needs it.
inline HMODULE load_runtime(const fs::path& beside, fs::path& found) {
    std::vector<fs::path> candidates;
    candidates.push_back(beside / L"wfcrt.dll");
    for (const auto& root : roots()) {
        candidates.push_back(root / L"bin" / L"wfcrt.dll");
        const auto folder = library_folder(root, L"wfcrt");
        if (!folder.empty()) {
            candidates.push_back(folder / L"wfcrt.dll");
        }
    }
    std::error_code error;
    for (const auto& root : roots()) {
        add_library_folders(root);
    }
    for (const auto& candidate : candidates) {
        if (!fs::exists(candidate, error)) {
            continue;
        }
        if (const HMODULE module =
                LoadLibraryExW(candidate.c_str(), nullptr,
                               LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR |
                                   LOAD_LIBRARY_SEARCH_DEFAULT_DIRS |
                                   LOAD_LIBRARY_SEARCH_USER_DIRS)) {
            found = candidate;
            return module;
        }
    }
    return nullptr;
}

// "major.minor" of a version.
inline std::string series(const std::string& version) {
    const auto first = version.find('.');
    const auto second =
        first == std::string::npos ? first : version.find('.', first + 1U);
    return version.substr(0, second);
}

}  // namespace wfc::launch
