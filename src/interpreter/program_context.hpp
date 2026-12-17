// What the runtime keeps for each running program, reached through one
// pointer. A process runs one program, unless it loads ActiveX DLLs that
// share the runtime library with it (ADR-0015): every way into a program
// (a call of its objects, a window message, a routine handed out with
// AddressOf) then makes that program the current one for the time of the
// call (`ProgramScope`). Internal to the WFC runtime; not part of the public
// API.
#pragma once

#include <memory>
#include <optional>
#include <string>

#include "vb_value.hpp"

namespace wfc::detail {

struct NativeHooks;
struct InstanceData;

// The COM server of an ActiveX DLL (ADR-0015), as the COM client of the
// runtime sees it: its objects cross to other programs and come back.
class ComBridge {
public:
    ComBridge() = default;
    ComBridge(const ComBridge&) = delete;
    ComBridge& operator=(const ComBridge&) = delete;
    // The IDispatch of an object of the program's own code (a new
    // reference), or null when other programs cannot use it.
    [[nodiscard]] virtual void* export_object(InstanceData& object) = 0;
    // The program's own object behind an IUnknown, or null when it is
    // another program's.
    [[nodiscard]] virtual std::shared_ptr<InstanceData> import_object(
        void* unknown) = 0;
    // A new record of a public type (its name in lower case).
    [[nodiscard]] virtual std::optional<Value> new_record(
        const std::string& type) = 0;
    // Writes a record, or an array of them, into the empty VARIANT `variant`;
    // false when the value is none, or of a type that is not public.
    [[nodiscard]] virtual bool export_record(const Value& value,
                                             void* variant) = 0;
    // The record or the array of records that a VARIANT holds; nothing when
    // its type is not one of the program's.
    [[nodiscard]] virtual std::optional<Value> import_record(
        const void* variant) = 0;

protected:
    ~ComBridge() = default;
};

struct ProgramContext {
    ProgramContext() = default;
    ProgramContext(const ProgramContext&) = delete;
    ProgramContext& operator=(const ProgramContext&) = delete;

    // The compiled code behind the forms of the program; null when the
    // interpreter runs it.
    NativeHooks* hooks = nullptr;
    // The file of a built program, and its Command$.
    std::string image_path;
    // The folder of a project that wfc runs (App.Path), which ChDir does not
    // change.
    std::string folder;
    std::string command_line;
    // Err.Source of a run-time error: the name of the project.
    std::string name = "Project1";
    // An ActiveX DLL: it lives in a process that is not its own.
    bool library = false;
    ComBridge* bridge = nullptr;
    // The table of the COM objects the program holds. It belongs to the
    // program, not to the thread: what a thread keeps is gone before a DLL
    // hears that it is unloaded.
    std::shared_ptr<void> com_wrappers;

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
