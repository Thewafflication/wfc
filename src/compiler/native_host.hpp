#pragma once

// The loader and the runtime services of native code (ADR-0008): maps a
// generated image executable, fills its entry table with the runtime's
// functions and runs it.

#include <string>
#include <string_view>

#include "native_image.hpp"

namespace wfc::detail {
struct EngineSetup;
}

namespace wfc::compiler {

// A debugger of native code in this process (ADR-0013): told where the code
// is before it runs and before it goes away.
class NativeDebugHook {
public:
    NativeDebugHook() = default;
    NativeDebugHook(const NativeDebugHook&) = delete;
    NativeDebugHook& operator=(const NativeDebugHook&) = delete;
    virtual ~NativeDebugHook() = default;
    virtual void loaded(std::uint8_t* base) = 0;
    virtual void unloaded() = 0;
    // A run-time error is raised (before any handler takes it).
    virtual void error_raised(std::int32_t number,
                              const std::string& description) = 0;
    // A `Stop` statement, or a `Debug.Assert` whose condition is False.
    virtual void statement_break(bool assertion) = 0;
};

// Runs the image on this machine and returns the program's exit code. `error`
// is set (and -1 returned) when the image cannot be loaded. `setup` is what
// the engine needs for the forms of the project (null for none). With
// `code_dll` (a DLL `write_code_dll` made of this image, ADR-0013) the code
// runs where that DLL is loaded, so debuggers see it as a module.
[[nodiscard]] int run_native_image(
    const NativeImage& image, std::string& error,
    const wfc::detail::EngineSetup* setup = nullptr,
    const std::string& code_dll = {}, NativeDebugHook* debug = nullptr);

// Sets a String variable of running native code (`variable` is its handle)
// to `text`, as an assignment does: a debugger's `set var` (ADR-0013).
void debug_assign_string(void* variable, std::string_view text);

}  // namespace wfc::compiler
