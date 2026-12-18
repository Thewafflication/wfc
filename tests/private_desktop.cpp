// Runs a program on a desktop of its own and returns its exit code.
//
// Usage: wfc_private_desktop <program> [arguments]
//
// A probe that holds a mouse button needs this. When a window of another
// program comes to the front, Windows sends WM_CANCELMODE to the window that
// holds the mouse, which ends the press; another test or the user at the PC
// can do that at any time. The windows of one desktop never take the
// activation of those of another.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <iostream>
#include <string>

int wmain() {
    // The rest of the command line as it is: past the name of this program.
    const wchar_t* rest = GetCommandLineW();
    for (bool quoted = false;
         *rest != L'\0' && (quoted || (*rest != L' ' && *rest != L'\t'));
         ++rest) {
        quoted = quoted != (*rest == L'"');
    }
    while (*rest == L' ' || *rest == L'\t') {
        ++rest;
    }
    if (*rest == L'\0') {
        std::cerr << "usage: wfc_private_desktop <program> [arguments]\n";
        return 2;
    }
    std::wstring command = rest;
    std::wstring name = L"WfcTest-" + std::to_wstring(GetCurrentProcessId());
    const HDESK desktop =
        CreateDesktopW(name.c_str(), nullptr, nullptr, 0, GENERIC_ALL, nullptr);
    if (desktop == nullptr) {
        std::cerr << "cannot make a desktop: " << GetLastError() << '\n';
        return 2;
    }
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.lpDesktop = name.data();
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    PROCESS_INFORMATION process{};
    // CTest ends this process when a test takes too long; the job ends the
    // program with it.
    const HANDLE job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags =
        JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits,
                            sizeof(limits));
    DWORD code = 2;
    if (CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE,
                       CREATE_SUSPENDED, nullptr, nullptr, &startup,
                       &process)) {
        AssignProcessToJobObject(job, process.hProcess);
        ResumeThread(process.hThread);
        WaitForSingleObject(process.hProcess, INFINITE);
        GetExitCodeProcess(process.hProcess, &code);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    } else {
        std::cerr << "cannot start the program: " << GetLastError() << '\n';
    }
    CloseHandle(job);
    CloseDesktop(desktop);
    return static_cast<int>(code);
}
