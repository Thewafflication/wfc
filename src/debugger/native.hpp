// `wfc debug --native` (ADR-0013): debugs a program compiled to machine code
// (x64, x86 or ARM64) in this process. Breakpoints are int3 (brk on ARM64)
// at the starts of lines (from the line tables the compiler made), caught by
// a vectored exception handler or, on Linux, a handler of SIGTRAP; the stack
// is walked with the unwind data of the generated code (x86: its EBP chain;
// Linux: call frame information made when the program is loaded); values are
// read from the frames the compiler described.
#pragma once

#ifndef _WIN32
#include <signal.h>
#endif

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "../compiler/native_host.hpp"
#include "../compiler/pdb_writer.hpp"
#include "session.hpp"
#include "target.hpp"

namespace wfc::detail {
class Interpreter;
}

namespace wfc::debugger {

namespace ir = compiler::ir;

class NativeDebugger final : public compiler::NativeDebugHook, public Target {
public:
    // `session` is the front end; `place` maps a line of a module's text to
    // its file, as the session names the files.
    NativeDebugger(Session& session, const compiler::NativeImage& image,
                   compiler::PlaceOfLine place);
    ~NativeDebugger() override;

    // NativeDebugHook
    void loaded(std::uint8_t* base) override;
    void unloaded() override;
    void error_raised(std::int32_t number,
                      const std::string& description) override;
    void statement_break(bool assertion) override;

    // Target
    bool evaluate(std::string_view expression, std::string& shown,
                  const Frame* frame, std::string* type) override;
    bool execute(std::string_view statement, std::string& message,
                 const Frame* frame) override;
    std::vector<detail::DebugVariable> locals(const Frame& frame) override;
    std::vector<detail::DebugVariable> globals() override;
    std::vector<detail::DebugVariable> children(
        std::string_view root, const std::vector<std::string>& steps,
        const Frame* frame) override;
    std::string_view output() override { return {}; }  // printed as it runs
    std::string_view debug_output() override { return {}; }
    bool has_windows() override { return false; }
    void repaint() override {}

    // The program was ended from the debugger (`quit`).
    [[nodiscard]] bool quit() const { return quit_; }
    // From another thread while the program runs: arms every line, so the
    // program reaches the session at its next line (a pause, new
    // breakpoints). Does nothing while the program is stopped.
    void interrupt();

private:
    // A place where a line's code starts.
    struct Site final {
        std::size_t offset{};  // in the image
        int function{};
        Location where;
        bool entry{};  // the procedure's first line
    };
    // A variable of a frame (or a module variable): where it lies and what
    // it is.
    struct Slot final {
        std::string name;
        const std::uint8_t* address{};
        ir::DebugType type;
    };

    friend long native_debug_exception(void* pointers);
#ifndef _WIN32
    friend void native_debug_signal(int number, siginfo_t* info, void* raw);
#endif
    long on_exception(void* pointers);  // Windows
    bool on_trap(bool stepped, std::uint8_t* address, void* registers);
    std::vector<Frame> walk(const void* context);
    std::vector<Frame> walk_from_here();
    void arm();
    // A breakpoint instruction at a line start (int3, or brk on ARM64),
    // and the code it replaced put back.
    void arm_site(std::size_t offset);
    void write_code(std::size_t offset, std::uint32_t value);
    // The generated function whose code holds `offset`, or -1.
    [[nodiscard]] int function_at(std::size_t offset) const;
    // The session's name of a generated function (`Module1.Main`).
    [[nodiscard]] std::string frame_name(std::size_t function) const;

    [[nodiscard]] std::vector<Slot> slots_of(const Frame* frame) const;
    [[nodiscard]] const Slot* find_slot(const std::vector<Slot>& slots,
                                        std::string_view name) const;
    // A variable or a path into one (`p.X`): where it lies and its type.
    [[nodiscard]] bool resolve_path(const std::vector<Slot>& slots,
                                    std::string_view path,
                                    const std::uint8_t** address,
                                    ir::DebugType* type) const;
    // The type as VB writes it; an array's bounds when its handle (at
    // `address`) is known, as in `String(1 To 3)`.
    [[nodiscard]] std::string type_name(
        const ir::DebugType& type, const std::uint8_t* address = nullptr) const;
    [[nodiscard]] std::string show(const std::uint8_t* address,
                                   const ir::DebugType& type, int depth) const;
    [[nodiscard]] bool expandable(const std::uint8_t* address,
                                  const ir::DebugType& type) const;
    // Binds the frame's scalar, String and Variant values in the helper
    // interpreter, so expressions can be evaluated over them.
    void bind(const std::vector<Slot>& slots);

    Session& session_;
    const compiler::NativeImage& image_;
    compiler::PlaceOfLine place_;
    std::uint8_t* base_{};
    void* handler_{};
    std::vector<std::uint8_t> frame_table_;  // Linux: for the unwinder
    std::vector<Site> sites_;
    std::map<std::size_t, std::size_t> site_at_;  // offset -> sites_ index
    std::map<std::size_t, std::uint32_t> armed_;  // offset -> saved code
    std::size_t rearm_{static_cast<std::size_t>(-1)};
    bool quit_{};
    std::unique_ptr<detail::Interpreter> helper_;
    // Held while the program is stopped and while bytes change.
    std::recursive_mutex lock_;
};

}  // namespace wfc::debugger
