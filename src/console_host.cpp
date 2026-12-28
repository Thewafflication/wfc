// Runs a shell in a Windows pseudo console for WFC Editor's console tabs
// (REQ-0324). A process of its own holds the console, so that a Visual Basic
// program needs only two pipes, and closing them ends the shell.

#include "console_host.hpp"

#include <iostream>

// (Winelib has neither pseudo consoles nor the editor.)
#if defined(_WIN32) && defined(_MSC_VER)

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <optional>
#include <sstream>
#include <string_view>
#include <thread>

namespace wfc {

namespace {

// Looked up at run time: wfc still starts on a Windows without them.
using ConsoleHandle = void*;
using CreateConsole = HRESULT(WINAPI*)(COORD, HANDLE, HANDLE, DWORD,
                                       ConsoleHandle*);
using ResizeConsole = HRESULT(WINAPI*)(ConsoleHandle, COORD);
using CloseConsole = void(WINAPI*)(ConsoleHandle);

constexpr DWORD_PTR kPseudoConsoleAttribute = 0x00020016;

template <typename Function>
[[nodiscard]] Function kernel_function(const char* const name) {
    return reinterpret_cast<Function>(reinterpret_cast<void*>(
        GetProcAddress(GetModuleHandleW(L"kernel32.dll"), name)));
}

[[nodiscard]] std::wstring widen(const std::string& text) {
    // The program's arguments are in the ANSI code page.
    const int size = MultiByteToWideChar(
        CP_ACP, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring wide(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_ACP, 0, text.data(), static_cast<int>(text.size()),
                        wide.data(), size);
    return wide;
}

[[nodiscard]] std::optional<COORD> size_of(const int columns, const int rows) {
    if (columns < 2 || rows < 1 || columns > 1000 || rows > 1000) {
        return std::nullopt;
    }
    return COORD{static_cast<SHORT>(columns), static_cast<SHORT>(rows)};
}

[[nodiscard]] bool write_all(const HANDLE file, const char* data,
                             std::size_t size) {
    while (size > 0) {
        DWORD written = 0;
        if (WriteFile(file, data, static_cast<DWORD>(size), &written,
                      nullptr) == FALSE ||
            written == 0) {
            return false;
        }
        data += written;
        size -= written;
    }
    return true;
}

[[nodiscard]] std::string from_hex(const std::string_view text) {
    std::string bytes;
    for (std::size_t i = 0; i + 1U < text.size(); i += 2U) {
        unsigned value = 0;
        const char* const at = text.data() + i;
        if (std::from_chars(at, at + 2, value, 16).ptr != at + 2) {
            break;
        }
        bytes.push_back(static_cast<char>(value));
    }
    return bytes;
}

// Hands the lines of the editor to the console until the pipe closes.
void take_input(const HANDLE from, const HANDLE keys, const ConsoleHandle shown,
                const ResizeConsole resize) {
    std::string held;
    std::array<char, 4096> buffer{};
    DWORD count = 0;
    while (ReadFile(from, buffer.data(), static_cast<DWORD>(buffer.size()),
                    &count, nullptr) != FALSE &&
           count > 0) {
        held.append(buffer.data(), count);
        for (auto end = held.find('\n'); end != std::string::npos;
             end = held.find('\n')) {
            const std::string line = held.substr(0, end);
            held.erase(0, end + 1U);
            if (line.starts_with("i ")) {
                const std::string bytes =
                    from_hex(std::string_view(line).substr(2));
                if (!write_all(keys, bytes.data(), bytes.size())) {
                    return;
                }
            } else if (line.starts_with("r ")) {
                std::istringstream words(line.substr(2));
                int columns = 0;
                int rows = 0;
                words >> columns >> rows;
                if (const auto size = size_of(columns, rows)) {
                    resize(shown, *size);
                }
            }
        }
    }
}

[[nodiscard]] int fail(const char* const what) {
    std::cerr << "wfc console-host: " << what << " (Windows error "
              << GetLastError() << ")\n";
    return 3;
}

// Ends every process of the shell when its handle closes, also when this
// process is killed.
[[nodiscard]] HANDLE job_that_ends_all() {
    const HANDLE job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags =
        JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (job != nullptr &&
        SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits,
                                sizeof limits) == FALSE) {
        CloseHandle(job);
        return nullptr;
    }
    return job;
}

}  // namespace

int run_console_host(const std::vector<std::string>& arguments) {
    std::string in_name;
    std::string out_name;
    std::string folder;
    std::string command;
    std::optional<COORD> size;
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        if (i + 1U == arguments.size()) {
            break;
        }
        const std::string& value = arguments[i + 1U];
        if (arguments[i] == "--in") {
            in_name = value;
        } else if (arguments[i] == "--out") {
            out_name = value;
        } else if (arguments[i] == "--folder") {
            folder = value;
        } else if (arguments[i] == "--command") {
            command = value;
        } else if (arguments[i] == "--size") {
            std::istringstream words(value);
            int columns = 0;
            int rows = 0;
            char by = ' ';
            words >> columns >> by >> rows;
            size = size_of(columns, rows);
        }
        ++i;
    }
    if (in_name.empty() || out_name.empty() || command.empty() ||
        !size.has_value()) {
        std::cerr << "usage: wfc console-host --in <pipe> --out <pipe> --size "
                     "<columns>x<rows> [--folder <folder>] "
                     "--command <command line>\n";
        return 2;
    }
    const auto create = kernel_function<CreateConsole>("CreatePseudoConsole");
    const auto resize = kernel_function<ResizeConsole>("ResizePseudoConsole");
    const auto close = kernel_function<CloseConsole>("ClosePseudoConsole");
    if (create == nullptr || resize == nullptr || close == nullptr) {
        std::cerr << "wfc console-host: this Windows has no pseudo consoles\n";
        return 3;
    }

    const HANDLE from = CreateFileW(widen(in_name).c_str(), GENERIC_READ, 0,
                                    nullptr, OPEN_EXISTING, 0, nullptr);
    if (from == INVALID_HANDLE_VALUE) {
        return fail("cannot open the input pipe");
    }
    const HANDLE to = CreateFileW(widen(out_name).c_str(), GENERIC_WRITE, 0,
                                  nullptr, OPEN_EXISTING, 0, nullptr);
    if (to == INVALID_HANDLE_VALUE) {
        return fail("cannot open the output pipe");
    }

    const HANDLE job = job_that_ends_all();
    if (job == nullptr) {
        return fail("cannot make a job for the shell");
    }
    HANDLE key_reader = nullptr;
    HANDLE key_writer = nullptr;
    HANDLE screen_reader = nullptr;
    HANDLE screen_writer = nullptr;
    ConsoleHandle shown = nullptr;
    if (CreatePipe(&key_reader, &key_writer, nullptr, 0) == FALSE ||
        CreatePipe(&screen_reader, &screen_writer, nullptr, 0) == FALSE ||
        FAILED(create(*size, key_reader, screen_writer, 0, &shown))) {
        return fail("cannot make a pseudo console");
    }
    CloseHandle(key_reader);
    CloseHandle(screen_writer);

    SIZE_T bytes = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &bytes);
    std::vector<unsigned char> storage(bytes);
    STARTUPINFOEXW start{};
    start.StartupInfo.cb = sizeof start;
    // Without this the shell would write to this process's own output.
    start.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    start.lpAttributeList =
        reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
    std::wstring line = widen(command);
    const std::wstring directory = widen(folder);
    PROCESS_INFORMATION shell{};
    // Suspended until it is in the job: nothing it starts can be outside.
    if (InitializeProcThreadAttributeList(start.lpAttributeList, 1, 0,
                                          &bytes) == FALSE ||
        UpdateProcThreadAttribute(start.lpAttributeList, 0,
                                  kPseudoConsoleAttribute, shown, sizeof shown,
                                  nullptr, nullptr) == FALSE ||
        CreateProcessW(nullptr, line.data(), nullptr, nullptr, FALSE,
                       EXTENDED_STARTUPINFO_PRESENT | CREATE_SUSPENDED, nullptr,
                       directory.empty() ? nullptr : directory.c_str(),
                       &start.StartupInfo, &shell) == FALSE) {
        return fail("cannot start the shell");
    }
    if (AssignProcessToJobObject(job, shell.hProcess) == FALSE) {
        const int code = fail("cannot put the shell into its job");
        TerminateProcess(shell.hProcess, 1);
        return code;
    }
    ResumeThread(shell.hThread);

    std::thread screen([screen_reader, to] {
        std::array<char, 16384> buffer{};
        DWORD count = 0;
        bool open = true;
        while (ReadFile(screen_reader, buffer.data(),
                        static_cast<DWORD>(buffer.size()), &count,
                        nullptr) != FALSE &&
               count > 0) {
            // Read on when nobody listens: closing the console waits for it.
            open = open && write_all(to, buffer.data(), count);
        }
    });
    std::thread input([from, key_writer, shown, resize, job] {
        take_input(from, key_writer, shown, resize);
        // The editor closed the tab, or is gone.
        TerminateJobObject(job, 1);
    });
    input.detach();

    WaitForSingleObject(shell.hProcess, INFINITE);
    DWORD code = 0;
    GetExitCodeProcess(shell.hProcess, &code);
    // What the shell left running in the background ends with its tab.
    TerminateJobObject(job, 1);
    close(shown);  // the last of the screen comes out, then the pipe ends
    screen.join();
    FlushFileBuffers(to);
    // The input thread may still wait for the editor: end without it.
    std::cerr.flush();
    ExitProcess(code);
}

}  // namespace wfc

#else

namespace wfc {

int run_console_host(const std::vector<std::string>& /*arguments*/) {
    std::cerr << "wfc console-host: needs Windows 10 version 1809 or later\n";
    return 3;
}

}  // namespace wfc

#endif
