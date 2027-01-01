#pragma once

// What programs need of Windows and Windows 7 or Vista does not have. A
// function that is only looked up when it is called cannot keep a program from
// starting, as an import that is missing does.

#ifdef _WIN32

#include <cstdint>

namespace wfc {

// The lowest and highest address of this thread's stack, all that is reserved
// for it.
void thread_stack_limits(std::uintptr_t& low, std::uintptr_t& high);

// The same without the function of Windows 8, for the tests.
void thread_stack_limits_before_windows_8(std::uintptr_t& low,
                                          std::uintptr_t& high);

// The program lays its windows out for the DPI of the system.
void use_system_dpi();

}  // namespace wfc

#endif
