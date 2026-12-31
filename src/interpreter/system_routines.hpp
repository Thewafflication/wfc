#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace wfc::detail {

// The routines of Windows DLLs that WFC has of its own (ADR-0016): the ones a
// `Declare` names most often and that need no Windows. A program built for
// Linux calls them there; on Windows the real DLL answers.
using RoutineWords = std::array<std::intptr_t, 12>;
using SystemRoutine = std::intptr_t (*)(const RoutineWords& arguments);

// Null when WFC has none. `library` with or without `.dll`, in any case;
// `name` as exported, with or without the A of a routine that takes text.
[[nodiscard]] SystemRoutine find_system_routine(const std::string& library,
                                                const std::string& name);

// Whether Interpreter::emulate_win32_call answers the routine itself, on
// every system.
[[nodiscard]] bool emulates_win32_call(const std::string& lowered_name);

}  // namespace wfc::detail
