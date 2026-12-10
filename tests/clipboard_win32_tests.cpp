#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>

namespace {

bool run(const std::filesystem::path& image, const std::wstring& arguments,
         std::wstring desktop) {
    std::wstring command = L"\"" + image.wstring() + L"\" " + arguments;
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.lpDesktop = desktop.empty() ? nullptr : desktop.data();
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(image.c_str(), command.data(), nullptr, nullptr, FALSE,
                        CREATE_NO_WINDOW, nullptr, nullptr, &startup,
                        &process)) {
        std::cerr << "Cannot launch clipboard test process: " << GetLastError()
                  << '\n';
        return false;
    }
    const DWORD wait = WaitForSingleObject(process.hProcess, 15000);
    DWORD code = 1;
    if (wait == WAIT_OBJECT_0) {
        GetExitCodeProcess(process.hProcess, &code);
    } else {
        TerminateProcess(process.hProcess, 1);
        std::cerr << "Clipboard test process did not exit.\n";
    }
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return wait == WAIT_OBJECT_0 && code == 0;
}

bool seed(const HWND owner, const UINT format, const void* text,
          const std::size_t bytes) {
    HGLOBAL data = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (data == nullptr) {
        return false;
    }
    bool written = false;
    if (void* buffer = GlobalLock(data)) {
        std::memcpy(buffer, text, bytes);
        GlobalUnlock(data);
        if (OpenClipboard(owner)) {
            written =
                EmptyClipboard() && SetClipboardData(format, data) != nullptr;
            CloseClipboard();
        }
    }
    if (!written) {
        GlobalFree(data);
    }
    return written;
}

bool matches(const std::wstring_view expected) {
    if (!OpenClipboard(nullptr)) {
        return false;
    }
    bool equal = false;
    if (HANDLE data = GetClipboardData(CF_UNICODETEXT)) {
        const std::size_t needed = (expected.size() + 1) * sizeof(wchar_t);
        if (const auto* text = static_cast<const wchar_t*>(GlobalLock(data))) {
            equal = GlobalSize(data) >= needed && text[expected.size()] == 0 &&
                    std::wstring_view(text, expected.size()) == expected;
            GlobalUnlock(data);
        }
    }
    CloseClipboard();
    return equal;
}

bool exercise(const char* mode, const std::filesystem::path& image,
              const std::wstring& prefix, const std::wstring& desktop,
              const HWND owner) {
    const auto launch = [&](const wchar_t* action) {
        return run(image, prefix + action, desktop);
    };
    constexpr wchar_t external[] = L"Win32 \u4e2d\r\ntext";
    constexpr char ansi[] = "Win32 ANSI";
    bool okay = true;
    const auto check = [&](const bool passed, const char* message) {
        if (!passed) {
            std::cerr << mode << ": " << message << '\n';
            okay = false;
        }
    };
    if (!seed(owner, CF_UNICODETEXT, external, sizeof(external))) {
        std::cerr << "Could not seed the isolated Win32 clipboard.\n";
        return false;
    }
    const DWORD before = GetClipboardSequenceNumber();
    check(launch(L"write"), "WFC write and round trip failed");
    check(GetClipboardSequenceNumber() != before,
          "clipboard sequence did not change");
    check(matches(L"WFC \u03bb\U0001f680\r\ntext"),
          "Windows did not receive the WFC marker");
    check(seed(owner, CF_UNICODETEXT, external, sizeof(external)) &&
              launch(L"read"),
          "WFC did not read the independent Unicode marker");
    check(seed(owner, CF_TEXT, ansi, sizeof(ansi)) && launch(L"ansi"),
          "WFC did not read the independent ANSI marker");
    check(launch(L"empty") && matches(L""),
          "setting empty text did not publish it");
    check(launch(L"clear") && !IsClipboardFormatAvailable(CF_TEXT) &&
              !IsClipboardFormatAvailable(CF_UNICODETEXT),
          "clearing left clipboard text available");
    return okay;
}

}  // namespace

int wmain(const int argc, wchar_t* argv[]) {
    if (argc != 4) {
        return 1;
    }
    const auto station_name = L"WfcClipboardTest-" +
                              std::to_wstring(GetCurrentProcessId()) + L"-" +
                              std::to_wstring(GetTickCount());
    const HWINSTA original = GetProcessWindowStation();
    const HDESK original_desktop = GetThreadDesktop(GetCurrentThreadId());
    const HWINSTA station =
        CreateWindowStationW(station_name.c_str(), 0,
                             WINSTA_ACCESSCLIPBOARD | WINSTA_ACCESSGLOBALATOMS |
                                 WINSTA_CREATEDESKTOP | WINSTA_ENUMDESKTOPS |
                                 WINSTA_READATTRIBUTES | WINSTA_WRITEATTRIBUTES,
                             nullptr);
    HDESK desktop = nullptr;
    bool isolated = false;
    if (station != nullptr && SetProcessWindowStation(station)) {
        desktop = CreateDesktopW(L"Clipboard", nullptr, nullptr, 0, GENERIC_ALL,
                                 nullptr);
        isolated = desktop != nullptr && SetThreadDesktop(desktop) &&
                   GetProcessWindowStation() == station;
    }
    if (!isolated) {
        const DWORD error = GetLastError();
        if (GetProcessWindowStation() != original &&
            (!SetProcessWindowStation(original) ||
             !SetThreadDesktop(original_desktop))) {
            std::cerr << "Cannot restore the original test desktop.\n";
            return 1;
        }
        if (desktop != nullptr) {
            CloseDesktop(desktop);
        }
        if (station != nullptr) {
            CloseWindowStation(station);
        }
        wchar_t runner[32]{};
        // Hosted CI has a disposable clipboard. On a local desktop this
        // test must never fall back to the active station's clipboard.
        if (GetEnvironmentVariableW(L"RUNNER_ENVIRONMENT", runner, 32) != 13 ||
            std::wstring_view(runner) != L"github-hosted") {
            std::cerr << "Private window station unavailable (" << error
                      << "); clipboard test skipped.\n";
            return 77;
        }
        std::cout << "Using the hosted CI runner's clipboard.\n";
    }
    const HWND owner = CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 0, 0,
                                       nullptr, nullptr, nullptr, nullptr);
    if (owner == nullptr) {
        std::cerr << "Cannot create an isolated clipboard owner: "
                  << GetLastError() << '\n';
        return 1;
    }
    const std::filesystem::path compiler = argv[1];
    const std::filesystem::path project = argv[2];
    const std::filesystem::path work = argv[3];
    std::filesystem::create_directories(work);
    const auto app = std::filesystem::absolute(work / "ClipboardRepro.exe");
    const std::wstring desktop_path =
        isolated ? station_name + L"\\Clipboard" : L"";
    const auto quoted_project = L"\"" + project.wstring() + L"\"";
    const bool interpreted = exercise(
        "interpreted", compiler, L"run " + quoted_project + L" --interpret -- ",
        desktop_path, owner);
    const bool compiled = run(compiler,
                              L"build " + quoted_project + L" -o \"" +
                                  app.wstring() + L"\" --native",
                              desktop_path) &&
                          exercise("native", app, L"", desktop_path, owner);
    DestroyWindow(owner);
    if (isolated) {
        SetProcessWindowStation(original);
        SetThreadDesktop(original_desktop);
        CloseDesktop(desktop);
        CloseWindowStation(station);
    }
    return interpreted && compiled ? 0 : 1;
}
