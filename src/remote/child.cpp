#include "child.hpp"

#include <mutex>
#include <thread>

#if defined(_WIN32) && !defined(__WINE__)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>
#endif

namespace wfc::remote {

namespace {

#if defined(_WIN32) && !defined(__WINE__)

class Pipe final : public Stream {
public:
    ~Pipe() override {
        close(input);
        close(output);
    }
    ReadStatus read(std::string& data, Clock::time_point) override {
        char piece[16384];
        DWORD count = 0;
        if (ReadFile(output, piece, sizeof piece, &count, nullptr) == 0 ||
            count == 0) {
            return ReadStatus::closed;
        }
        data.append(piece, count);
        return ReadStatus::data;
    }
    bool write(std::string_view data) override {
        const std::lock_guard lock(mutex);
        while (!data.empty()) {
            DWORD count = 0;
            if (input == nullptr ||
                WriteFile(input, data.data(), static_cast<DWORD>(data.size()),
                          &count, nullptr) == 0) {
                return false;
            }
            data.remove_prefix(count);
        }
        return true;
    }
    static void close(HANDLE& handle) {
        if (handle != nullptr) {
            CloseHandle(handle);
            handle = nullptr;
        }
    }

    HANDLE input{};   // written
    HANDLE output{};  // read
    std::mutex mutex;
};

// Quotes an argument the way the C runtime of the child takes it apart.
void append_argument(std::string& line, const std::string& argument) {
    if (!line.empty()) {
        line += ' ';
    }
    if (!argument.empty() &&
        argument.find_first_of(" \t\"") == std::string::npos) {
        line += argument;
        return;
    }
    line += '"';
    std::size_t slashes = 0;
    for (const char ch : argument) {
        if (ch == '\\') {
            ++slashes;
            continue;
        }
        line.append(ch == '"' ? slashes * 2U + 1U : slashes, '\\');
        slashes = 0;
        line += ch;
    }
    line.append(slashes * 2U, '\\');
    line += '"';
}

class Process final : public Child {
public:
    ~Process() override {
        kill();
        Pipe::close(process);
        Pipe::close(job);
    }
    Stream& stream() override { return pipe; }
    Stream& errors() override { return error_pipe; }
    void close_input() override {
        const std::lock_guard lock(pipe.mutex);
        Pipe::close(pipe.input);
    }
    std::optional<int> wait(const std::chrono::milliseconds time) override {
        DWORD code = 0;
        if (WaitForSingleObject(process, static_cast<DWORD>(time.count())) !=
                WAIT_OBJECT_0 ||
            GetExitCodeProcess(process, &code) == 0) {
            return std::nullopt;
        }
        return static_cast<int>(code);
    }
    void kill() override {
        if (process != nullptr) {
            TerminateProcess(process, 1);
            WaitForSingleObject(process, 5000);
        }
    }

    Pipe pipe;
    Pipe error_pipe;
    HANDLE process{};
    HANDLE job{};
};

// A pipe whose end `theirs` the child inherits.
bool make_pipe(HANDLE& ours, HANDLE& theirs, const bool child_reads) {
    SECURITY_ATTRIBUTES inherit{};
    inherit.nLength = sizeof inherit;
    inherit.bInheritHandle = TRUE;
    HANDLE read = nullptr;
    HANDLE write = nullptr;
    if (CreatePipe(&read, &write, &inherit, 0) == 0) {
        return false;
    }
    ours = child_reads ? write : read;
    theirs = child_reads ? read : write;
    return SetHandleInformation(ours, HANDLE_FLAG_INHERIT, 0) != 0;
}

#else

class Pipe final : public Stream {
public:
    ~Pipe() override {
        close(input);
        close(output);
    }
    ReadStatus read(std::string& data, Clock::time_point) override {
        char piece[16384];
        ssize_t count = 0;
        do {
            count = ::read(output, piece, sizeof piece);
        } while (count < 0 && errno == EINTR);
        if (count <= 0) {
            return ReadStatus::closed;
        }
        data.append(piece, static_cast<std::size_t>(count));
        return ReadStatus::data;
    }
    bool write(std::string_view data) override {
        const std::lock_guard lock(mutex);
        while (!data.empty()) {
            const auto count = ::write(input, data.data(), data.size());
            if (count > 0) {
                data.remove_prefix(static_cast<std::size_t>(count));
            } else if (errno != EINTR) {
                return false;
            }
        }
        return true;
    }
    static void close(int& handle) {
        if (handle >= 0) {
            ::close(handle);
            handle = -1;
        }
    }

    int input{-1};   // written
    int output{-1};  // read
    std::mutex mutex;
};

class Process final : public Child {
public:
    ~Process() override { kill(); }
    Stream& stream() override { return pipe; }
    Stream& errors() override { return error_pipe; }
    void close_input() override {
        const std::lock_guard lock(pipe.mutex);
        Pipe::close(pipe.input);
    }
    std::optional<int> wait(const std::chrono::milliseconds time) override {
        const auto deadline = Clock::now() + time;
        while (!code.has_value()) {
            int status = 0;
            const auto ended = ::waitpid(process, &status, WNOHANG);
            if (ended == process) {
                code = WIFEXITED(status) ? WEXITSTATUS(status)
                                         : 128 + WTERMSIG(status);
            } else if (ended < 0 && errno != EINTR) {
                code = -1;
            } else if (Clock::now() >= deadline) {
                return std::nullopt;
            } else {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }
        return code;
    }
    void kill() override {
        if (process > 0 && !code.has_value()) {
            ::kill(process, SIGKILL);
            static_cast<void>(wait(std::chrono::seconds(5)));
        }
    }

    Pipe pipe;
    Pipe error_pipe;
    pid_t process{-1};
    std::optional<int> code;
};

bool make_pipe(int& ours, int& theirs, const bool child_reads) {
    int ends[2] = {-1, -1};
    if (::pipe(ends) != 0) {
        return false;
    }
    ::fcntl(ends[0], F_SETFD, FD_CLOEXEC);
    ::fcntl(ends[1], F_SETFD, FD_CLOEXEC);
    ours = ends[child_reads ? 1 : 0];
    theirs = ends[child_reads ? 0 : 1];
    return true;
}

#endif

}  // namespace

#if defined(_WIN32) && !defined(__WINE__)

std::unique_ptr<Child> start_child(const std::vector<std::string>& command,
                                   std::string& problem) {
    auto child = std::make_unique<Process>();
    HANDLE theirs[3] = {};
    bool ok = make_pipe(child->pipe.input, theirs[0], true) &&
              make_pipe(child->pipe.output, theirs[1], false) &&
              make_pipe(child->error_pipe.output, theirs[2], false);

    // The child inherits these three handles and nothing else.
    SIZE_T size = 0;
    InitializeProcThreadAttributeList(nullptr, 1, 0, &size);
    std::vector<char> room(size);
    auto* const list =
        reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(room.data());
    const bool listed =
        ok && InitializeProcThreadAttributeList(list, 1, 0, &size) != 0;
    ok = listed && UpdateProcThreadAttribute(
                       list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, theirs,
                       sizeof theirs, nullptr, nullptr) != 0;

    STARTUPINFOEXA start{};
    start.StartupInfo.cb = sizeof start;
    start.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    start.StartupInfo.hStdInput = theirs[0];
    start.StartupInfo.hStdOutput = theirs[1];
    start.StartupInfo.hStdError = theirs[2];
    start.lpAttributeList = list;
    std::string line;
    for (const auto& argument : command) {
        append_argument(line, argument);
    }
    PROCESS_INFORMATION made{};
    // It starts suspended, so that it is in the job before it does anything.
    ok = ok && CreateProcessA(nullptr, line.data(), nullptr, nullptr, TRUE,
                              EXTENDED_STARTUPINFO_PRESENT | CREATE_SUSPENDED,
                              nullptr, nullptr, &start.StartupInfo, &made) != 0;
    const DWORD error = GetLastError();
    if (listed) {
        DeleteProcThreadAttributeList(list);
    }
    for (auto& handle : theirs) {
        Pipe::close(handle);
    }
    if (!ok) {
        problem = "cannot start " + command.front() + " (error " +
                  std::to_string(error) + ")";
        return nullptr;
    }
    child->process = made.hProcess;
    // The program ends with this process, however that ends. Programs it
    // starts itself (Shell) are not in the job.
    child->job = CreateJobObjectW(nullptr, nullptr);
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
    limits.BasicLimitInformation.LimitFlags =
        JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE |
        JOB_OBJECT_LIMIT_SILENT_BREAKAWAY_OK;
    if (child->job != nullptr) {
        SetInformationJobObject(child->job, JobObjectExtendedLimitInformation,
                                &limits, sizeof limits);
        AssignProcessToJobObject(child->job, made.hProcess);
    }
    ResumeThread(made.hThread);
    CloseHandle(made.hThread);
    return child;
}

#else

std::unique_ptr<Child> start_child(const std::vector<std::string>& command,
                                   std::string& problem) {
    auto child = std::make_unique<Process>();
    int theirs[3] = {-1, -1, -1};
    const bool ok = make_pipe(child->pipe.input, theirs[0], true) &&
                    make_pipe(child->pipe.output, theirs[1], false) &&
                    make_pipe(child->error_pipe.output, theirs[2], false);
    std::vector<char*> arguments;
    for (const auto& argument : command) {
        arguments.push_back(const_cast<char*>(argument.c_str()));
    }
    arguments.push_back(nullptr);
    // A write to a program that has ended is an error, not a signal.
    ::signal(SIGPIPE, SIG_IGN);
    child->process = ok ? ::fork() : -1;
    if (child->process == 0) {
        for (int i = 0; i < 3; ++i) {
            ::dup2(theirs[i], i);
        }
        ::signal(SIGPIPE, SIG_DFL);
        ::execvp(arguments.front(), arguments.data());
        ::_exit(127);
    }
    const int error = errno;
    for (auto& handle : theirs) {
        Pipe::close(handle);
    }
    if (child->process < 0) {
        problem =
            "cannot start " + command.front() + ": " + std::strerror(error);
        return nullptr;
    }
    return child;
}

#endif

}  // namespace wfc::remote
