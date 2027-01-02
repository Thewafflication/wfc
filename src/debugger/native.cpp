#include "native.hpp"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <type_traits>

#include "../interpreter/interpreter.hpp"

#ifdef _WIN32
#include <windows.h>
#else
#include <linux/membarrier.h>
#include <signal.h>
#include <sys/syscall.h>
#include <ucontext.h>
#include <unistd.h>
#include <unwind.h>

#include "../interpreter/pds_screen.hpp"

// The unwinder's table of frames described at run time (libgcc).
extern "C" void __register_frame(void* table);
extern "C" void __deregister_frame(void* table);
#endif

namespace wfc::debugger {

namespace {

// The debugger of the program that runs (one program per process).
NativeDebugger* g_active = nullptr;

std::string lowered(std::string_view text) {
    std::string result(text);
    for (auto& ch : result) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return result;
}

// The runtime's string block and Variant box (src/compiler/native_host.cpp),
// as this build lays them out.
struct StringBlock final {
    std::int32_t refs;
    std::int32_t length;
    char data[1];
};

struct VariantBox final {
    std::int32_t refs;
    detail::Value value;
};

struct ArrayBound final {
    std::int32_t lower;
    std::int32_t upper;
};

struct ArrayBlock final {
    std::int32_t kind;
    std::int32_t dims;
    std::int32_t fixed;
    std::int32_t count;
    ArrayBound bounds[3];
    std::int32_t size;  // bytes per element
    std::int32_t pad;
    const std::int32_t* strings;
};

// An element's index as VB writes it: `(3)` or `(1, 2)`.
std::string index_label(const ArrayBlock& array, std::int64_t flat) {
    const auto dims = (std::max)(1, (std::min)(array.dims, 3));
    std::vector<std::int64_t> index(static_cast<std::size_t>(dims));
    for (int d = dims - 1; d >= 0; --d) {
        const auto& bound = array.bounds[d];
        const auto extent =
            (std::max<std::int64_t>)(1, bound.upper - bound.lower + 1);
        index[static_cast<std::size_t>(d)] = bound.lower + flat % extent;
        flat /= extent;
    }
    std::string label = "(";
    for (std::size_t d = 0; d < index.size(); ++d) {
        label += (d == 0 ? "" : ", ") + std::to_string(index[d]);
    }
    return label + ")";
}

std::string quoted(const std::string& text) {
    std::string result = "\"";
    for (const char ch : text) {
        result.push_back(ch);
        if (ch == '"') {
            result.push_back('"');
        }
    }
    return result + "\"";
}

// ARM64 code, with MSVC or (Winelib) gcc.
#if defined(_M_ARM64) || defined(__aarch64__)
#define WFC_ARM64_CODE 1
#endif

#if defined(WFC_ARM64_CODE)
// brk #0xF000: the system reports it as a breakpoint, with the PC on it.
constexpr std::size_t kBreakSize = 4;
constexpr std::uint32_t kBreakCode = 0xD43E0000U;
#else
constexpr std::size_t kBreakSize = 1;
constexpr std::uint32_t kBreakCode = 0xCCU;  // int3
#endif

template <class T>
T read(const std::uint8_t* address) {
    T value{};
    std::memcpy(&value, address, sizeof(value));
    return value;
}

const std::uint8_t* pointer_at(const std::uint8_t* address) {
    return read<const std::uint8_t*>(address);
}

// The registers of the program at a breakpoint.
#ifdef _WIN32
using MachineContext = CONTEXT;
#else
using MachineContext = ucontext_t;
#endif

void set_program_counter(MachineContext& context, const std::uint8_t* address) {
#if defined(_M_X64)
    context.Rip = reinterpret_cast<DWORD64>(address);
#elif defined(_WIN32) && defined(WFC_ARM64_CODE)
    context.Pc = reinterpret_cast<DWORD64>(address);
#elif defined(_M_IX86)
    context.Eip = reinterpret_cast<DWORD>(address);
#elif defined(WFC_ARM64_CODE)
    context.uc_mcontext.pc = reinterpret_cast<std::uintptr_t>(address);
#elif defined(__x86_64__) && !defined(_WIN32)
    context.uc_mcontext.gregs[REG_RIP] = reinterpret_cast<greg_t>(address);
#else
    static_cast<void>(context);
    static_cast<void>(address);
#endif
}

#if !defined(WFC_ARM64_CODE)
// The trap flag: the processor stops again after one instruction.
void set_single_step(MachineContext& context, const bool on) {
#if defined(_WIN32)
    auto& flags = context.EFlags;
#elif defined(__x86_64__)
    auto& flags = context.uc_mcontext.gregs[REG_EFL];
#else
    unsigned flags = 0;
    static_cast<void>(context);
#endif
    constexpr std::remove_reference_t<decltype(flags)> kTrap = 0x100;
    flags = on ? flags | kTrap : flags & ~kTrap;
}
#endif

// `quit`: the program ends here, without its own clean-up.
[[noreturn]] void end_process() {
    std::cout.flush();
#ifdef _WIN32
    ExitProcess(0);
#else
    // A text program has the terminal: it is given back.
    static_cast<void>(detail::pds::finish());
    std::_Exit(0);
#endif
}

#ifndef _WIN32
struct sigaction g_previous_trap{};

// Call frame information (DWARF) for the whole image. The debugger looks at
// generated code only where the frame is made: the frame pointer is saved at
// its own address, and the return address above it, on x64 and ARM64 alike.
// The image's unwind data is that of Windows, which libgcc does not read.
std::vector<std::uint8_t> frame_table(const std::uint8_t* const base,
                                      const std::size_t size) {
#if defined(WFC_ARM64_CODE)
    constexpr std::uint8_t kFrame = 29;
    constexpr std::uint8_t kReturn = 30;
#else
    constexpr std::uint8_t kFrame = 6;  // rbp
    constexpr std::uint8_t kReturn = 16;
#endif
    std::vector<std::uint8_t> table;
    const auto append = [&table](const std::uint64_t value, const int bytes) {
        for (int i = 0; i < bytes; ++i) {
            table.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
        }
    };
    // The common entry: 20 bytes after its length, padded with DW_CFA_nop.
    append(20, 4);
    append(0, 4);
    append(1, 1);     // version 1
    append(0, 1);     // no augmentation
    append(1, 1);     // code in bytes
    append(0x78, 1);  // data in units of -8 bytes (LEB128)
    append(kReturn, 1);
    append(0x0C, 1);  // DW_CFA_def_cfa: the frame ends 16 bytes above
    append(kFrame, 1);
    append(16, 1);
    append(0x80U | kFrame, 1);  // DW_CFA_offset: saved 2 units below that
    append(2, 1);
    append(0x80U | kReturn, 1);
    append(1, 1);
    append(0, 4);
    // The entry of the image: how far back the common entry is, the code.
    append(20, 4);
    append(28, 4);
    append(reinterpret_cast<std::uintptr_t>(base), 8);
    append(size, 8);
    append(0, 4);  // the end of the table
    return table;
}

#if defined(WFC_ARM64_CODE)
void code_barrier(const int command) {
    static_cast<void>(::syscall(__NR_membarrier, command, 0, 0));
}
#endif
#endif

}  // namespace

#ifdef _WIN32
long native_debug_exception(void* pointers) {
    return g_active != nullptr ? g_active->on_exception(pointers)
                               : EXCEPTION_CONTINUE_SEARCH;
}

namespace {
LONG CALLBACK vectored(EXCEPTION_POINTERS* pointers) {
    return native_debug_exception(pointers);
}
}  // namespace
#else
// SIGTRAP, on the thread of the program. Breakpoints lie in generated code
// only, which holds no lock and is inside no function of the C library: the
// session can run in the handler, as in the exception handler of Windows.
void native_debug_signal(const int number, siginfo_t* const info,
                         void* const raw) {
    const int kept = errno;
    auto& context = *static_cast<ucontext_t*>(raw);
    bool ours = false;
    if (g_active != nullptr) {
#if defined(WFC_ARM64_CODE)
        static_cast<void>(info);
        auto* const address =
            reinterpret_cast<std::uint8_t*>(context.uc_mcontext.pc);
        ours = g_active->on_trap(false, address, &context);
#elif defined(__x86_64__)
        // Past the int3, unlike on Windows.
        auto* const address = reinterpret_cast<std::uint8_t*>(
            context.uc_mcontext.gregs[REG_RIP] - 1);
        ours =
            g_active->on_trap(info->si_code == TRAP_TRACE, address, &context);
#else
        static_cast<void>(info);
#endif
    }
    if (!ours) {
        // Another trap: what it would have done without the debugger.
        static_cast<void>(::sigaction(number, &g_previous_trap, nullptr));
        static_cast<void>(::raise(number));
    }
    errno = kept;
}
#endif

NativeDebugger::NativeDebugger(Session& session,
                               const compiler::NativeImage& image,
                               compiler::PlaceOfLine place)
    : session_(session), image_(image), place_(std::move(place)) {}

NativeDebugger::~NativeDebugger() {
    unloaded();
}

void NativeDebugger::loaded(std::uint8_t* const base) {
    base_ = base;
    helper_ = std::make_unique<detail::Interpreter>(std::string_view{});
    helper_->debug_strict();
    for (std::size_t f = 0; f < image_.functions.size(); ++f) {
        const auto& function = image_.functions[f];
        bool first = true;
        for (const auto& entry : function.lines) {
            if (entry.offset == 0) {
                continue;  // the header: the frame is not made yet
            }
            const auto where = place_(function.module, entry.line);
            if (where.file.empty() || where.line == 0) {
                continue;
            }
            Site site;
            site.offset = function.start + entry.offset;
            site.function = static_cast<int>(f);
            site.where = Location{where.file, where.line};
            site.entry = first;
            first = false;
            site_at_[site.offset] = sites_.size();
            sites_.push_back(std::move(site));
        }
    }
    g_active = this;
#ifdef _WIN32
    handler_ = AddVectoredExceptionHandler(1, vectored);
#else
    frame_table_ = frame_table(base, image_.bytes.size());
    __register_frame(frame_table_.data());
#if defined(WFC_ARM64_CODE)
    code_barrier(MEMBARRIER_CMD_REGISTER_PRIVATE_EXPEDITED_SYNC_CORE);
#endif
    struct sigaction action{};
    action.sa_sigaction = &native_debug_signal;
    action.sa_flags = SA_SIGINFO | SA_NODEFER;
    sigemptyset(&action.sa_mask);
    static_cast<void>(::sigaction(SIGTRAP, &action, &g_previous_trap));
#endif
    arm();
}

void NativeDebugger::unloaded() {
#ifdef _WIN32
    if (handler_ != nullptr) {
        RemoveVectoredExceptionHandler(handler_);
        handler_ = nullptr;
    }
#else
    if (!frame_table_.empty()) {
        static_cast<void>(::sigaction(SIGTRAP, &g_previous_trap, nullptr));
        __deregister_frame(frame_table_.data());
        frame_table_.clear();
    }
#endif
    for (const auto& [offset, saved] : armed_) {
        write_code(offset, saved);
    }
    armed_.clear();
    if (g_active == this) {
        g_active = nullptr;
    }
}

void NativeDebugger::interrupt() {
    std::unique_lock guard(lock_, std::try_to_lock);
    if (!guard.owns_lock() || base_ == nullptr) {
        return;  // stopped: the session reads the request itself
    }
    for (const auto& site : sites_) {
        if (site.offset != rearm_ && !armed_.contains(site.offset)) {
            arm_site(site.offset);
        }
    }
#if !defined(_WIN32) && defined(WFC_ARM64_CODE)
    // The processor the program runs on fetches the changed code.
    code_barrier(MEMBARRIER_CMD_PRIVATE_EXPEDITED_SYNC_CORE);
#endif
}

// The calls on the stack of this thread, from inside a runtime service.
std::vector<Frame> NativeDebugger::walk_from_here() {
#ifdef _WIN32
    CONTEXT context{};
    RtlCaptureContext(&context);
    return walk(&context);
#else
    return walk(nullptr);
#endif
}

// A run-time error: breaks where it happened when the session's `catch
// error` says so (an error is handled when a procedure on the stack has
// `On Error`).
void NativeDebugger::error_raised(const std::int32_t number,
                                  const std::string& description) {
    const std::lock_guard guard(lock_);
    auto frames = walk_from_here();
    if (frames.empty()) {
        return;
    }
    bool handled = false;
    for (const auto& frame : frames) {
        handled =
            handled ||
            image_.functions[static_cast<std::size_t>(frame.native_function)]
                .handles_errors;
    }
    if (!session_.breaks_on_error(handled)) {
        return;
    }
    if (!session_.on_native_break(*this, std::move(frames),
                                  detail::DebugBreak::error,
                                  "Run-time error '" + std::to_string(number) +
                                      "': " + description)) {
        quit_ = true;
        end_process();
    }
    arm();
}

void NativeDebugger::statement_break(const bool assertion) {
    const std::lock_guard guard(lock_);
    auto frames = walk_from_here();
    if (!session_.on_native_break(*this, std::move(frames),
                                  assertion
                                      ? detail::DebugBreak::assertion
                                      : detail::DebugBreak::stop_statement,
                                  {})) {
        quit_ = true;
        end_process();
    }
    arm();
}

void NativeDebugger::write_code(const std::size_t offset,
                                const std::uint32_t value) {
    std::memcpy(base_ + offset, &value, kBreakSize);
#ifdef _WIN32
    FlushInstructionCache(GetCurrentProcess(), base_ + offset, kBreakSize);
#else
    auto* const code = reinterpret_cast<char*>(base_ + offset);
    __builtin___clear_cache(code, code + kBreakSize);
#endif
}

void NativeDebugger::arm_site(const std::size_t offset) {
    std::uint32_t saved = 0;
    std::memcpy(&saved, base_ + offset, kBreakSize);
    armed_[offset] = saved;
    write_code(offset, kBreakCode);
}

int NativeDebugger::function_at(const std::size_t offset) const {
    for (std::size_t f = 0; f < image_.functions.size(); ++f) {
        const auto& function = image_.functions[f];
        if (offset >= function.start && offset < function.end) {
            return static_cast<int>(f);
        }
    }
    return -1;
}

// The int3 bytes wanted now: the line breakpoints, the first lines of the
// procedures with a breakpoint, and every line while the session steps or
// watches.
void NativeDebugger::arm() {
#if defined(WFC_ARM64_CODE)
    if (rearm_ != static_cast<std::size_t>(-1)) {
        arm_site(rearm_);  // the program has moved past it
        rearm_ = static_cast<std::size_t>(-1);
    }
#endif
    std::set<std::size_t> wanted;
    const bool every = session_.wants_every_line();
    for (std::size_t i = 0; i < sites_.size(); ++i) {
        const auto& site = sites_[i];
        bool want = every;
        for (const auto& breakpoint : session_.breakpoints()) {
            if (!breakpoint.enabled) {
                continue;
            }
            if (breakpoint.function.empty()
                    ? breakpoint.line == site.where.line &&
                          breakpoint.file == site.where.file
                    : site.entry && session_.names_procedure(
                                        breakpoint.function,
                                        frame_name(static_cast<std::size_t>(
                                            site.function)))) {
                want = true;
            }
        }
        if (want) {
            wanted.insert(site.offset);
        }
    }
    for (auto item = armed_.begin(); item != armed_.end();) {
        if (!wanted.contains(item->first)) {
            write_code(item->first, item->second);
            item = armed_.erase(item);
        } else {
            ++item;
        }
    }
    for (const auto offset : wanted) {
        if (offset == rearm_ || armed_.contains(offset)) {
            continue;
        }
        arm_site(offset);
    }
}

std::string NativeDebugger::frame_name(const std::size_t function) const {
    const auto& item = image_.functions[function];
    std::string file;
    for (const auto& entry : item.lines) {
        file = place_(item.module, entry.line).file;
        if (!file.empty()) {
            break;
        }
    }
    return session_.procedure_name(
        item.module, item.spelling.empty() ? item.name : item.spelling, file);
}

#ifdef _WIN32
long NativeDebugger::on_exception(void* pointers) {
    const std::lock_guard guard(lock_);
    auto* const info = static_cast<EXCEPTION_POINTERS*>(pointers);
    const auto code = info->ExceptionRecord->ExceptionCode;
    if (code != EXCEPTION_SINGLE_STEP && code != EXCEPTION_BREAKPOINT) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    return on_trap(code == EXCEPTION_SINGLE_STEP,
                   static_cast<std::uint8_t*>(
                       info->ExceptionRecord->ExceptionAddress),
                   info->ContextRecord)
               ? EXCEPTION_CONTINUE_EXECUTION
               : EXCEPTION_CONTINUE_SEARCH;
}
#endif

// A breakpoint instruction at `address`, or one instruction done (`stepped`).
// False when it is not the debugger's.
bool NativeDebugger::on_trap(const bool stepped, std::uint8_t* const address,
                             void* const registers) {
    const std::lock_guard guard(lock_);
    auto& context = *static_cast<MachineContext*>(registers);
    if (stepped) {
        if (rearm_ == static_cast<std::size_t>(-1)) {
            return false;
        }
        // Past the instruction the breakpoint stood on: back in place.
        arm_site(rearm_);
        rearm_ = static_cast<std::size_t>(-1);
#if !defined(WFC_ARM64_CODE)
        set_single_step(context, false);
#endif
        return true;
    }
    if (address < base_ || address >= base_ + image_.bytes.size()) {
        return false;
    }
    const auto offset = static_cast<std::size_t>(address - base_);
    const auto armed = armed_.find(offset);
    if (armed == armed_.end()) {
        return false;
    }
    write_code(offset, armed->second);
    armed_.erase(armed);
    set_program_counter(context, address);
    const auto& site = sites_[site_at_.at(offset)];
    auto frames = walk(&context);
    if (!session_.on_native_line(*this, std::move(frames), site.entry)) {
        quit_ = true;
        end_process();
    }
    arm();
    // The breakpoint stays: step past its instruction, then put it back.
    if (armed_.contains(offset)) {
        write_code(offset, armed_[offset]);
        armed_.erase(offset);
    }
    bool keep = session_.wants_every_line();
    for (const auto& breakpoint : session_.breakpoints()) {
        keep = keep || (breakpoint.enabled && breakpoint.function.empty() &&
                        breakpoint.line == site.where.line &&
                        breakpoint.file == site.where.file);
    }
    if (keep) {
        rearm_ = offset;
#if defined(WFC_ARM64_CODE)
        // No trap flag: every other line start is armed, and the first one
        // the program reaches puts this breakpoint back (`arm`).
        for (const auto& other : sites_) {
            if (other.offset != offset && !armed_.contains(other.offset)) {
                arm_site(other.offset);
            }
        }
#else
        set_single_step(context, true);
#endif
    }
    return true;
}

// The calls on the stack, outermost first: each generated frame with its
// procedure, its place and its frame pointer.
std::vector<Frame> NativeDebugger::walk(const void* start) {
    std::vector<Frame> frames;
    const auto base = reinterpret_cast<std::uintptr_t>(base_);
    // A frame of generated code at `pc` with frame pointer `fp`. A return
    // address follows its call: its line is the one before it.
    const auto record = [&](const std::uintptr_t pc, const std::uintptr_t fp,
                            const bool innermost) {
        if (pc < base || pc >= base + image_.bytes.size()) {
            return false;
        }
        const auto at = static_cast<std::size_t>(pc - base);
        const int f = function_at(at);
        if (f < 0) {
            return false;
        }
        const auto& function = image_.functions[static_cast<std::size_t>(f)];
        const auto inside = at - function.start - (innermost ? 0 : 1);
        std::uint32_t line = 0;
        for (const auto& entry : function.lines) {
            if (entry.offset <= inside) {
                line = entry.line;
            }
        }
        const auto where = place_(function.module, line);
        Frame frame;
        frame.name = frame_name(static_cast<std::size_t>(f));
        frame.place = Location{where.file, where.line};
        frame.started = true;
        frame.serial = static_cast<std::size_t>(fp);
        frame.native_frame = fp;
        frame.native_function = f;
        frames.push_back(std::move(frame));
        return true;
    };
    static_cast<void>(record);
#if !defined(_WIN32)
    // The unwinder of libgcc goes from here through the signal frame, the
    // runtime (its .eh_frame) and the generated code (`frame_table`).
    static_cast<void>(start);
    struct Walk final {
        const decltype(record)& add;
        int depth;
    } state{record, 0};
    _Unwind_Backtrace(
        [](_Unwind_Context* const context, void* const raw) {
            auto& walk = *static_cast<Walk*>(raw);
#if defined(WFC_ARM64_CODE)
            constexpr int kFrame = 29;
#else
            constexpr int kFrame = 6;  // rbp
#endif
            int interrupted = 0;  // stopped here: no call to step back to
            const auto pc = _Unwind_GetIPInfo(context, &interrupted);
            if (pc == 0) {
                return _URC_END_OF_STACK;
            }
            walk.add(pc, _Unwind_GetGR(context, kFrame), interrupted != 0);
            return ++walk.depth < 512 ? _URC_NO_REASON : _URC_END_OF_STACK;
        },
        &state);
#elif defined(_M_X64) || defined(_M_ARM64)
    // Generated code has unwind data (x64 UNWIND_INFO, ARM64 .xdata), so
    // the system unwinds through it and through the runtime alike.
    CONTEXT context = *static_cast<const CONTEXT*>(start);
#if defined(_M_X64)
    auto& pc = context.Rip;
    auto& fp = context.Rbp;
#else
    auto& pc = context.Pc;
    auto& fp = context.Fp;
#endif
    bool innermost = true;
    for (int depth = 0; depth < 512 && pc != 0; ++depth) {
        record(static_cast<std::uintptr_t>(pc), static_cast<std::uintptr_t>(fp),
               innermost);
        innermost = false;
        DWORD64 image_base = 0;
        auto* const entry = RtlLookupFunctionEntry(pc, &image_base, nullptr);
        if (entry == nullptr) {
            // A leaf: the return address is at the top of the stack (x64)
            // or in the link register (ARM64).
#if defined(_M_X64)
            pc = read<DWORD64>(
                reinterpret_cast<const std::uint8_t*>(context.Rsp));
            context.Rsp += 8;
#else
            if (pc == context.Lr) {
                break;
            }
            pc = context.Lr;
#endif
            continue;
        }
        void* handler_data = nullptr;
        DWORD64 establisher = 0;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER, image_base, pc, entry, &context,
                         &handler_data, &establisher, nullptr);
    }
#elif defined(_M_IX86)
    // x86 has no unwind data. Generated code keeps an EBP chain
    // (`push ebp; mov ebp, esp; sub esp, frame`); the runtime may not. Past
    // runtime code the walk finds the next return address into generated
    // code on the stack, and that frame's EBP from the call's `add esp,
    // pushed` and the prologue's frame size.
    const auto* const context = static_cast<const CONTEXT*>(start);
    const auto stack_top = reinterpret_cast<std::uintptr_t>(
        reinterpret_cast<const NT_TIB*>(NtCurrentTeb())->StackBase);
    const auto* const code = base_;
    const auto size = image_.bytes.size();
    const auto frame_size = [&](const int f) -> std::int64_t {
        auto at = image_.functions[static_cast<std::size_t>(f)].start;
        if (at + 3U > size || code[at] != 0x55 || code[at + 1U] != 0x8B ||
            code[at + 2U] != 0xEC) {
            return -1;
        }
        at += 3U;
        while (at + 7U <= size && code[at] == 0x85 && code[at + 1U] == 0x84 &&
               code[at + 2U] == 0x24) {
            at += 7U;  // test [esp - n], eax: a stack probe
        }
        if (at + 6U > size || code[at] != 0x81 || code[at + 1U] != 0xEC) {
            return -1;
        }
        return read<std::uint32_t>(code + at + 2U);
    };
    // Whether `value` is the address after a call in generated code.
    const auto returns_into = [&](const std::uintptr_t value) {
        if (value < base + 6U || value >= base + size) {
            return false;
        }
        const auto at = static_cast<std::size_t>(value - base);
        return function_at(at) >= 0 &&
               (code[at - 5U] == 0xE8 ||
                (code[at - 6U] == 0xFF && code[at - 5U] == 0x93));
    };
    // Whether a frame of generated code lies at `fp`. The stack holds old
    // return addresses too (an earlier walk leaves some), and the frame
    // computed from one of those has no return address where one must be.
    const auto is_frame = [&](const std::uintptr_t frame) {
        if (frame + 8U > stack_top) {
            return false;
        }
        const auto back = read<std::uint32_t>(
            reinterpret_cast<const std::uint8_t*>(frame + 4U));
        if (back >= base && back < base + size) {
            const auto at = static_cast<std::size_t>(back - base);
            return at >= 6U &&
                   (code[at - 5U] == 0xE8 ||
                    (code[at - 6U] == 0xFF && code[at - 5U] == 0x93));
        }
        // Called by the runtime (the program itself, a method, an event).
        constexpr DWORD executable = PAGE_EXECUTE | PAGE_EXECUTE_READ |
                                     PAGE_EXECUTE_READWRITE |
                                     PAGE_EXECUTE_WRITECOPY;
        MEMORY_BASIC_INFORMATION info{};
        return VirtualQuery(reinterpret_cast<const void*>(
                                static_cast<std::uintptr_t>(back)),
                            &info, sizeof(info)) != 0 &&
               info.State == MEM_COMMIT && (info.Protect & executable) != 0U;
    };
    std::uintptr_t pc = context->Eip;
    std::uintptr_t fp = context->Ebp;
    std::uintptr_t sp = context->Esp;
    bool innermost = true;
    for (int depth = 0; depth < 512 && pc != 0; ++depth) {
        if (fp >= sp && fp + 8U <= stack_top && record(pc, fp, innermost)) {
            innermost = false;
            const auto* const frame = reinterpret_cast<const std::uint8_t*>(fp);
            sp = fp + 8U;
            pc = read<std::uint32_t>(frame + 4);
            fp = read<std::uint32_t>(frame);
            continue;
        }
        innermost = false;
        bool found = false;
        for (auto slot = (sp + 3U) & ~std::uintptr_t{3}; slot + 4U <= stack_top;
             slot += 4U) {
            const auto value = read<std::uint32_t>(
                reinterpret_cast<const std::uint8_t*>(slot));
            if (!returns_into(value)) {
                continue;
            }
            const auto at = static_cast<std::size_t>(value - base);
            const auto frame = frame_size(function_at(at));
            if (frame < 0) {
                continue;
            }
            std::uint32_t pushed = 0;
            if (at + 6U <= size && code[at] == 0x81 && code[at + 1U] == 0xC4) {
                pushed = read<std::uint32_t>(code + at + 2U);  // add esp, n
            } else if (at + 3U <= size && code[at] == 0x83 &&
                       code[at + 1U] == 0xC4) {
                pushed = code[at + 2U];
            }
            const auto place =
                slot + 4U + pushed + static_cast<std::uintptr_t>(frame);
            if (!is_frame(place)) {
                continue;
            }
            pc = value;
            sp = slot + 4U;
            fp = place;
            found = true;
            break;
        }
        if (!found) {
            break;
        }
    }
#else
    static_cast<void>(start);  // no stack walk for this target (Winelib)
#endif
    std::reverse(frames.begin(), frames.end());
    return frames;
}

// ----------------------------------------------------------------- values

std::vector<NativeDebugger::Slot> NativeDebugger::slots_of(
    const Frame* frame) const {
    std::vector<Slot> slots;
    if (frame != nullptr && frame->native_function >= 0) {
        const auto& function =
            image_.functions[static_cast<std::size_t>(frame->native_function)];
        for (const auto& local : function.locals) {
            const auto* address = reinterpret_cast<const std::uint8_t*>(
                frame->native_frame +
                static_cast<std::intptr_t>(local.frame_offset));
            if (local.by_reference) {
                address = pointer_at(address);
            }
            slots.push_back({local.name, address, local.type});
        }
        // In a method, the object's fields are names too.
        for (const auto& slot : std::vector<Slot>(slots)) {
            if (slot.name != "Me" || slot.type.object_class < 0 ||
                static_cast<std::size_t>(slot.type.object_class) >=
                    image_.object_types.size()) {
                continue;
            }
            const auto* object = pointer_at(slot.address);
            if (object == nullptr) {
                continue;
            }
            for (const auto& field : image_
                                         .object_types[static_cast<std::size_t>(
                                             slot.type.object_class)]
                                         .fields) {
                slots.push_back(
                    {field.name, object + field.offset, field.type});
            }
        }
    }
    for (const auto& global : image_.globals) {
        slots.push_back({global.name, base_ + global.offset, global.type});
    }
    return slots;
}

const NativeDebugger::Slot* NativeDebugger::find_slot(
    const std::vector<Slot>& slots, const std::string_view name) const {
    const auto wanted = lowered(name);
    for (const auto& slot : slots) {
        if (lowered(slot.name) == wanted) {
            return &slot;
        }
    }
    return nullptr;
}

std::string NativeDebugger::type_name(const ir::DebugType& type,
                                      const std::uint8_t* address) const {
    std::string name;
    if (type.string) {
        name = type.fixed_length > 0
                   ? "String * " + std::to_string(type.fixed_length)
                   : "String";
    } else if (type.variant) {
        name = "Variant";
    } else if (type.record >= 0 &&
               static_cast<std::size_t>(type.record) < image_.records.size()) {
        name = image_.records[static_cast<std::size_t>(type.record)].name;
    } else if (type.object_class >= 0 &&
               static_cast<std::size_t>(type.object_class) <
                   image_.object_types.size()) {
        name = image_.object_types[static_cast<std::size_t>(type.object_class)]
                   .name;
    } else {
        switch (type.builtin) {
            case 0x0011:
                name = "Integer";
                break;
            case 0x0020:
                name = "Byte";
                break;
            case 0x0074:
                name = "Long";
                break;
            case 0x0041:
                name = "Double";
                break;
            default:
                name = "Object";
                break;
        }
    }
    if (type.array) {
        const auto* array =
            address == nullptr
                ? nullptr
                : reinterpret_cast<const ArrayBlock*>(pointer_at(address));
        if (array == nullptr || array->dims < 1) {
            return name + "()";
        }
        name += "(";
        for (std::int32_t d = 0; d < (std::min)(array->dims, 3); ++d) {
            name += (d == 0 ? "" : ", ") +
                    std::to_string(array->bounds[d].lower) + " To " +
                    std::to_string(array->bounds[d].upper);
        }
        return name + ")";
    }
    return type.count > 0 ? name + "(" + std::to_string(type.count) + ")"
                          : name;
}

namespace {

// The size of one element of an inline array of `type`.
std::size_t element_size(const compiler::NativeImage& image,
                         const ir::DebugType& type) {
    if (type.record >= 0 &&
        static_cast<std::size_t>(type.record) < image.records.size()) {
        return static_cast<std::size_t>(
            image.records[static_cast<std::size_t>(type.record)].size);
    }
    if (type.string || type.variant || type.object_class >= 0 ||
        type.builtin == 0x0041 || type.builtin == 0x0603) {
        return 8;
    }
    return 4;
}

}  // namespace

std::string NativeDebugger::show(const std::uint8_t* address,
                                 const ir::DebugType& type,
                                 const int depth) const {
    if (address == nullptr) {
        return "<no address>";
    }
    if (type.array) {
        const auto* array =
            reinterpret_cast<const ArrayBlock*>(pointer_at(address));
        if (array == nullptr) {
            return "{}";
        }
        if (depth > 2) {
            return "{...}";
        }
        ir::DebugType element = type;
        element.array = false;
        const auto* data =
            reinterpret_cast<const std::uint8_t*>(array) + sizeof(ArrayBlock);
        std::string result = "{";
        for (std::int32_t i = 0; i < array->count; ++i) {
            if (i == 20) {
                result += ", ...";
                break;
            }
            result += (i == 0 ? "" : ", ") +
                      show(data + static_cast<std::size_t>(i) *
                                      static_cast<std::size_t>(array->size),
                           element, depth + 1);
        }
        return result + "}";
    }
    if (type.count > 0) {
        ir::DebugType element = type;
        element.count = 0;
        const auto size = element_size(image_, element);
        std::string result = "{";
        for (std::int64_t i = 0; i < type.count; ++i) {
            if (i == 20) {
                result += ", ...";
                break;
            }
            result += (i == 0 ? "" : ", ") +
                      show(address + static_cast<std::size_t>(i) * size,
                           element, depth + 1);
        }
        return result + "}";
    }
    if (type.string) {
        const auto* block =
            reinterpret_cast<const StringBlock*>(pointer_at(address));
        return block == nullptr
                   ? std::string("\"\"")
                   : quoted(std::string(
                         block->data, static_cast<std::size_t>(block->length)));
    }
    if (type.variant) {
        const auto* box =
            reinterpret_cast<const VariantBox*>(pointer_at(address));
        return box == nullptr ? std::string("Empty")
                              : helper_->debug_display(box->value, depth);
    }
    if (type.record >= 0 &&
        static_cast<std::size_t>(type.record) < image_.records.size()) {
        if (depth > 2) {
            return "{...}";
        }
        const auto& record =
            image_.records[static_cast<std::size_t>(type.record)];
        std::string result = "{";
        bool first = true;
        for (const auto& field : record.fields) {
            result += (first ? "" : ", ") + field.name + " = " +
                      show(address + field.offset, field.type, depth + 1);
            first = false;
        }
        return result + "}";
    }
    if (type.object_class >= 0 && static_cast<std::size_t>(type.object_class) <
                                      image_.object_types.size()) {
        const auto* object = pointer_at(address);
        const auto& item =
            image_.object_types[static_cast<std::size_t>(type.object_class)];
        if (object == nullptr) {
            return "Nothing";
        }
        if (depth > 2) {
            return item.name + " {...}";
        }
        std::string result = item.name + " {";
        bool first = true;
        for (const auto& field : item.fields) {
            result += (first ? "" : ", ") + field.name + " = " +
                      show(object + field.offset, field.type, depth + 1);
            first = false;
        }
        return result + "}";
    }
    switch (type.builtin) {
        case 0x0011:
            return std::to_string(read<std::int16_t>(address));
        case 0x0020:
            return std::to_string(read<std::uint8_t>(address));
        case 0x0074:
            return std::to_string(read<std::int32_t>(address));
        case 0x0041:
            return helper_->debug_display(detail::Value{read<double>(address)},
                                          depth);
        default: {
            const auto* handle = pointer_at(address);
            return handle == nullptr ? std::string("Nothing")
                                     : std::string("<object>");
        }
    }
}

bool NativeDebugger::expandable(const std::uint8_t* address,
                                const ir::DebugType& type) const {
    if (type.array) {
        const auto* array =
            reinterpret_cast<const ArrayBlock*>(pointer_at(address));
        return array != nullptr && array->count > 0;
    }
    if (type.count > 0 || type.record >= 0) {
        return true;
    }
    return type.object_class >= 0 && pointer_at(address) != nullptr;
}

void NativeDebugger::bind(const std::vector<Slot>& slots) {
    helper_->debug_unbind_all();
    for (const auto& slot : slots) {
        const auto& type = slot.type;
        if (type.count > 0 || slot.address == nullptr) {
            continue;
        }
        if (type.string) {
            const auto* block =
                reinterpret_cast<const StringBlock*>(pointer_at(slot.address));
            helper_->debug_bind(
                lowered(slot.name),
                detail::Value{
                    block == nullptr
                        ? std::string{}
                        : std::string(block->data,
                                      static_cast<std::size_t>(block->length))},
                false);
        } else if (type.variant) {
            const auto* box =
                reinterpret_cast<const VariantBox*>(pointer_at(slot.address));
            helper_->debug_bind(
                lowered(slot.name),
                box == nullptr ? detail::Value{detail::Empty{}} : box->value,
                true);
        } else if (type.builtin == 0x0011) {
            helper_->debug_bind(lowered(slot.name),
                                detail::Value{static_cast<detail::Int16>(
                                    read<std::int16_t>(slot.address))},
                                false);
        } else if (type.builtin == 0x0020) {
            helper_->debug_bind(lowered(slot.name),
                                detail::Value{static_cast<detail::Byte>(
                                    read<std::uint8_t>(slot.address))},
                                false);
        } else if (type.builtin == 0x0074) {
            helper_->debug_bind(lowered(slot.name),
                                detail::Value{static_cast<detail::Integer>(
                                    read<std::int32_t>(slot.address))},
                                false);
        } else if (type.builtin == 0x0041) {
            helper_->debug_bind(lowered(slot.name),
                                detail::Value{read<double>(slot.address)},
                                false);
        }
    }
}

std::vector<detail::DebugVariable> NativeDebugger::locals(const Frame& frame) {
    std::vector<detail::DebugVariable> result;
    if (frame.native_function < 0) {
        return result;
    }
    const auto& function =
        image_.functions[static_cast<std::size_t>(frame.native_function)];
    const auto slots = slots_of(&frame);
    for (std::size_t i = 0; i < function.locals.size(); ++i) {
        const auto& slot = slots[i];
        result.push_back({slot.name,
                          type_name(slot.type, slot.address),
                          show(slot.address, slot.type, 0),
                          expandable(slot.address, slot.type),
                          {},
                          {}});
    }
    return result;
}

std::vector<detail::DebugVariable> NativeDebugger::globals() {
    std::vector<detail::DebugVariable> result;
    for (const auto& global : image_.globals) {
        const auto* address = base_ + global.offset;
        result.push_back({global.name,
                          type_name(global.type, address),
                          show(address, global.type, 0),
                          expandable(address, global.type),
                          {},
                          {}});
    }
    return result;
}

std::vector<detail::DebugVariable> NativeDebugger::children(
    const std::string_view root, const std::vector<std::string>& steps,
    const Frame* frame) {
    const auto slots = slots_of(frame);
    const auto* slot = find_slot(slots, root);
    if (slot == nullptr) {
        return {};
    }
    const std::uint8_t* address = slot->address;
    ir::DebugType type = slot->type;
    // Each step is a field (its name) or an element (`#index`).
    const auto members = [&](const std::uint8_t* at, const ir::DebugType& of,
                             std::vector<detail::DebugVariable>* out,
                             const std::string& step,
                             const std::uint8_t** next_address,
                             ir::DebugType* next_type) -> bool {
        if (of.array) {
            const auto* array =
                reinterpret_cast<const ArrayBlock*>(pointer_at(at));
            if (array == nullptr) {
                return false;
            }
            ir::DebugType element = of;
            element.array = false;
            const auto* data = reinterpret_cast<const std::uint8_t*>(array) +
                               sizeof(ArrayBlock);
            for (std::int32_t i = 0; i < array->count && i < 1000; ++i) {
                const auto* place =
                    data + static_cast<std::size_t>(i) *
                               static_cast<std::size_t>(array->size);
                const auto label = index_label(*array, i);
                if (out != nullptr) {
                    out->push_back({label, type_name(element),
                                    show(place, element, 1),
                                    expandable(place, element),
                                    "#" + std::to_string(i), label});
                } else if (step == "#" + std::to_string(i)) {
                    *next_address = place;
                    *next_type = element;
                    return true;
                }
            }
            return out != nullptr;
        }
        if (of.count > 0) {
            ir::DebugType element = of;
            element.count = 0;
            const auto size = element_size(image_, element);
            for (std::int64_t i = 0; i < of.count; ++i) {
                const auto* place = at + static_cast<std::size_t>(i) * size;
                const auto label = "(" + std::to_string(i) + ")";
                if (out != nullptr) {
                    out->push_back({label, type_name(element),
                                    show(place, element, 1),
                                    expandable(place, element),
                                    "#" + std::to_string(i), label});
                } else if (step == "#" + std::to_string(i)) {
                    *next_address = place;
                    *next_type = element;
                    return true;
                }
            }
            return out != nullptr;
        }
        const std::vector<ir::DebugField>* fields = nullptr;
        const std::uint8_t* origin = at;
        if (of.record >= 0 &&
            static_cast<std::size_t>(of.record) < image_.records.size()) {
            fields =
                &image_.records[static_cast<std::size_t>(of.record)].fields;
        } else if (of.object_class >= 0 &&
                   static_cast<std::size_t>(of.object_class) <
                       image_.object_types.size()) {
            origin = pointer_at(at);
            if (origin == nullptr) {
                return false;
            }
            fields =
                &image_.object_types[static_cast<std::size_t>(of.object_class)]
                     .fields;
        }
        if (fields == nullptr) {
            return false;
        }
        for (const auto& field : *fields) {
            const auto* place = origin + field.offset;
            if (out != nullptr) {
                out->push_back({field.name, type_name(field.type, place),
                                show(place, field.type, 1),
                                expandable(place, field.type),
                                lowered(field.name), "." + field.name});
            } else if (lowered(field.name) == lowered(step)) {
                *next_address = place;
                *next_type = field.type;
                return true;
            }
        }
        return out != nullptr;
    };
    for (const auto& step : steps) {
        const std::uint8_t* next_address = nullptr;
        ir::DebugType next_type;
        if (!members(address, type, nullptr, step, &next_address, &next_type)) {
            return {};
        }
        address = next_address;
        type = next_type;
    }
    std::vector<detail::DebugVariable> result;
    members(address, type, &result, {}, nullptr, nullptr);
    return result;
}

bool NativeDebugger::evaluate(const std::string_view expression,
                              std::string& shown, const Frame* frame,
                              std::string* type) {
    // A variable or a path into one (`p.X`, `c.Items`) is read directly.
    const auto slots = slots_of(frame);
    std::string text(expression);
    text.erase(0, text.find_first_not_of(" \t"));
    text.erase(text.find_last_not_of(" \t") + 1U);
    std::vector<std::string> parts;
    std::size_t start = 0;
    bool path = !text.empty();
    for (std::size_t i = 0; i <= text.size() && path; ++i) {
        if (i == text.size() || text[i] == '.') {
            const auto part = text.substr(start, i - start);
            path =
                !part.empty() &&
                std::all_of(part.begin(), part.end(), [](const char ch) {
                    return std::isalnum(static_cast<unsigned char>(ch)) != 0 ||
                           ch == '_';
                });
            parts.push_back(part);
            start = i + 1U;
        }
    }
    if (path) {
        if (const auto* slot = find_slot(slots, parts.front())) {
            const std::uint8_t* address = slot->address;
            ir::DebugType at = slot->type;
            bool found = true;
            for (std::size_t i = 1; i < parts.size() && found; ++i) {
                found = false;
                const std::vector<ir::DebugField>* fields = nullptr;
                const std::uint8_t* origin = address;
                if (at.count == 0 && at.record >= 0 &&
                    static_cast<std::size_t>(at.record) <
                        image_.records.size()) {
                    fields =
                        &image_.records[static_cast<std::size_t>(at.record)]
                             .fields;
                } else if (at.count == 0 && at.object_class >= 0 &&
                           static_cast<std::size_t>(at.object_class) <
                               image_.object_types.size()) {
                    origin = pointer_at(address);
                    fields = origin == nullptr
                                 ? nullptr
                                 : &image_
                                        .object_types[static_cast<std::size_t>(
                                            at.object_class)]
                                        .fields;
                }
                if (fields != nullptr) {
                    for (const auto& field : *fields) {
                        if (lowered(field.name) == lowered(parts[i])) {
                            address = origin + field.offset;
                            at = field.type;
                            found = true;
                            break;
                        }
                    }
                }
            }
            if (found) {
                shown = show(address, at, 0);
                if (type != nullptr) {
                    *type = type_name(at, address);
                    if (at.variant && at.count == 0 && !at.array) {
                        const auto* box = reinterpret_cast<const VariantBox*>(
                            pointer_at(address));
                        *type =
                            "Variant/" +
                            (box == nullptr ? std::string("Empty")
                                            : helper_->debug_type(box->value));
                    }
                }
                return true;
            }
        }
    }
    // Any other expression: over the frame's values, by the interpreter's
    // own evaluator; a path into a record or an object (`p.X`) is its value.
    std::string rewritten;
    for (std::size_t i = 0; i < text.size();) {
        const char ch = text[i];
        if (ch == '"') {
            const auto close = text.find('"', i + 1U);
            const auto end =
                close == std::string::npos ? text.size() : close + 1U;
            rewritten += text.substr(i, end - i);
            i = end;
            continue;
        }
        if (std::isalpha(static_cast<unsigned char>(ch)) == 0) {
            rewritten.push_back(ch);
            ++i;
            continue;
        }
        auto end = i;
        while (end < text.size() &&
               (std::isalnum(static_cast<unsigned char>(text[end])) != 0 ||
                text[end] == '_' || text[end] == '.')) {
            ++end;
        }
        const auto word = text.substr(i, end - i);
        std::string value;
        // (Not the whole text: it was tried as a path above.)
        if (word.find('.') != std::string::npos && word.back() != '.' &&
            word != text && evaluate(word, value, frame, nullptr)) {
            rewritten += "(" + value + ")";
        } else {
            rewritten += word;
        }
        i = end;
    }
    bind(slots);
    return helper_->debug_evaluate(rewritten, shown, nullptr, type);
}

bool NativeDebugger::resolve_path(const std::vector<Slot>& slots,
                                  const std::string_view path,
                                  const std::uint8_t** address,
                                  ir::DebugType* type) const {
    std::vector<std::string> parts;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= path.size(); ++i) {
        if (i == path.size() || path[i] == '.') {
            parts.emplace_back(path.substr(start, i - start));
            start = i + 1U;
        }
    }
    const auto* slot = parts.empty() ? nullptr : find_slot(slots, parts[0]);
    if (slot == nullptr) {
        return false;
    }
    const std::uint8_t* at = slot->address;
    ir::DebugType of = slot->type;
    for (std::size_t i = 1; i < parts.size(); ++i) {
        const std::vector<ir::DebugField>* fields = nullptr;
        const std::uint8_t* origin = at;
        if (of.count == 0 && !of.array && of.record >= 0 &&
            static_cast<std::size_t>(of.record) < image_.records.size()) {
            fields =
                &image_.records[static_cast<std::size_t>(of.record)].fields;
        } else if (of.count == 0 && !of.array && of.object_class >= 0 &&
                   static_cast<std::size_t>(of.object_class) <
                       image_.object_types.size()) {
            origin = pointer_at(at);
            if (origin != nullptr) {
                fields = &image_
                              .object_types[static_cast<std::size_t>(
                                  of.object_class)]
                              .fields;
            }
        }
        if (fields == nullptr) {
            return false;
        }
        bool found = false;
        for (const auto& field : *fields) {
            if (lowered(field.name) == lowered(parts[i])) {
                at = origin + field.offset;
                of = field.type;
                found = true;
                break;
            }
        }
        if (!found) {
            return false;
        }
    }
    *address = at;
    *type = of;
    return true;
}

bool NativeDebugger::execute(const std::string_view statement,
                             std::string& message, const Frame* frame) {
    // `name = expression` for a numeric variable.
    const auto equals = statement.find('=');
    if (equals == std::string_view::npos) {
        message = "Only `variable = expression` can be run in native code.";
        return false;
    }
    std::string name(statement.substr(0, equals));
    name.erase(0, name.find_first_not_of(" \t"));
    name.erase(name.find_last_not_of(" \t") + 1U);
    const auto slots = slots_of(frame);
    const std::uint8_t* target_address = nullptr;
    ir::DebugType target_type;
    if (!resolve_path(slots, name, &target_address, &target_type)) {
        // A name the program does not have: the evaluator says so as the
        // interpreter does (WFC0015).
        std::string shown;
        bind(slots);
        if (!helper_->debug_evaluate(name, shown, nullptr, nullptr)) {
            message = shown;
            return false;
        }
    }
    // The conversion an assignment to the variable makes (VB's rounding,
    // its overflow error).
    const char* convert = nullptr;
    if (target_address != nullptr && target_type.count == 0 &&
        !target_type.array) {
        if (target_type.string) {
            convert = "CStr";
        } else if (target_type.builtin == 0x0011) {
            convert = "CInt";
        } else if (target_type.builtin == 0x0020) {
            convert = "CByte";
        } else if (target_type.builtin == 0x0074) {
            convert = "CLng";
        } else if (target_type.builtin == 0x0041) {
            convert = "CDbl";
        }
    }
    if (convert == nullptr) {
        message =
            "Only a number or String variable or field can be set in "
            "native code.";
        return false;
    }
    std::string shown;
    bind(slots);
    if (!helper_->debug_evaluate(
            std::string(convert) + "(" +
                std::string(statement.substr(equals + 1U)) + ")",
            shown, nullptr, nullptr)) {
        message = shown;
        return false;
    }
    auto* address = const_cast<std::uint8_t*>(target_address);
    if (target_type.string) {
        // The value is shown quoted, its quotes doubled.
        std::string text;
        for (std::size_t i = 1; i + 1 < shown.size(); ++i) {
            text.push_back(shown[i]);
            if (shown[i] == '"') {
                ++i;
            }
        }
        if (target_type.fixed_length > 0) {
            text.resize(static_cast<std::size_t>(target_type.fixed_length),
                        ' ');
        }
        compiler::debug_assign_string(address, text);
        return true;
    }
    const double value = std::stod(shown);
    switch (target_type.builtin) {
        case 0x0011: {
            const auto narrow = static_cast<std::int16_t>(value);
            std::memcpy(address, &narrow, sizeof(narrow));
            break;
        }
        case 0x0020: {
            const auto narrow = static_cast<std::uint8_t>(value);
            std::memcpy(address, &narrow, sizeof(narrow));
            break;
        }
        case 0x0074: {
            const auto narrow = static_cast<std::int32_t>(value);
            std::memcpy(address, &narrow, sizeof(narrow));
            break;
        }
        default:
            std::memcpy(address, &value, sizeof(value));
            break;
    }
    return true;
}

}  // namespace wfc::debugger
