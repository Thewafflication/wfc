// What the runtime keeps for each running program, reached through one
// pointer. A process runs one program, unless it loads ActiveX DLLs that
// share the runtime library with it (ADR-0015): every way into a program
// (a call of its objects, a window message, a routine handed out with
// AddressOf) then makes that program the current one for the time of the
// call (`ProgramScope`). Internal to the WFC runtime; not part of the public
// API.
#pragma once

#include <string>

namespace wfc::detail {

struct NativeHooks;

struct ProgramContext {
    ProgramContext() = default;
    ProgramContext(const ProgramContext&) = delete;
    ProgramContext& operator=(const ProgramContext&) = delete;

    // The compiled code behind the forms of the program; null when the
    // interpreter runs it.
    NativeHooks* hooks = nullptr;
    // The file of a built program, and its Command$.
    std::string image_path;
    std::string command_line;
    // Err.Source of a run-time error: the name of the project.
    std::string name = "Project1";
    // An ActiveX DLL: it lives in a process that is not its own.
    bool library = false;

protected:
    ~ProgramContext() = default;
};

// The program that runs (one thread: Visual Basic's apartment); null when the
// interpreter runs one by itself.
inline ProgramContext* g_program = nullptr;

// The program that runs, or a context that stands for the process.
[[nodiscard]] inline ProgramContext& current_program() {
    static struct Process final : ProgramContext {
    } process;
    return g_program != nullptr ? *g_program : process;
}

// Makes `program` the current one until the scope ends.
class ProgramScope final {
public:
    explicit ProgramScope(ProgramContext* const program) : saved_(g_program) {
        g_program = program;
    }
    ~ProgramScope() { g_program = saved_; }
    ProgramScope(const ProgramScope&) = delete;
    ProgramScope& operator=(const ProgramScope&) = delete;

private:
    ProgramContext* saved_;
};

}  // namespace wfc::detail
