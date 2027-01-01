#include "old_windows.hpp"

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace wfc {
namespace {

template <typename Function>
Function find(const wchar_t* module, const char* name) {
    const HMODULE loaded = GetModuleHandleW(module);
    if (loaded == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<Function>(
        reinterpret_cast<void*>(GetProcAddress(loaded, name)));
}

}  // namespace

void thread_stack_limits_before_windows_8(std::uintptr_t& low,
                                          std::uintptr_t& high) {
    const auto* tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
    high = reinterpret_cast<std::uintptr_t>(tib->StackBase);
    // StackLimit is only as far as the stack has grown; the allocation holds
    // all of it.
    MEMORY_BASIC_INFORMATION region{};
    low = VirtualQuery(&region, &region, sizeof(region)) != 0
              ? reinterpret_cast<std::uintptr_t>(region.AllocationBase)
              : reinterpret_cast<std::uintptr_t>(tib->StackLimit);
}

void thread_stack_limits(std::uintptr_t& low, std::uintptr_t& high) {
    using Limits = void(WINAPI*)(PULONG_PTR, PULONG_PTR);
    static const auto limits =
        find<Limits>(L"kernel32.dll", "GetCurrentThreadStackLimits");
    if (limits == nullptr) {
        thread_stack_limits_before_windows_8(low, high);
        return;
    }
    ULONG_PTR first = 0;
    ULONG_PTR last = 0;
    limits(&first, &last);
    low = first;
    high = last;
}

void use_system_dpi() {
    using SetContext = BOOL(WINAPI*)(HANDLE);
    if (const auto set =
            find<SetContext>(L"user32.dll", "SetProcessDpiAwarenessContext")) {
        // DPI_AWARENESS_CONTEXT_SYSTEM_AWARE
        set(reinterpret_cast<HANDLE>(static_cast<LONG_PTR>(-2)));
        return;
    }
    SetProcessDPIAware();
}

}  // namespace wfc

// The C++ library linked into a program imports TryAcquireSRWLockExclusive for
// std::mutex, and Vista has no such function. This is the import's own pointer:
// the linker takes it instead of the one of kernel32.lib. (A program that has
// the C++ library in a DLL does not ask for it. 32-bit Windows decorates the
// name in a way that C++ cannot write, so there it is as before.)
#if defined(_MSC_VER) && !defined(_DLL) && defined(_M_X64)

namespace {

BOOLEAN WINAPI try_acquire(PSRWLOCK lock) {
    using Try = BOOLEAN(WINAPI*)(PSRWLOCK);
    static const auto present =
        wfc::find<Try>(L"kernel32.dll", "TryAcquireSRWLockExclusive");
    if (present != nullptr) {
        return present(lock);
    }
    // A free lock is 0 and one that is held, with nobody waiting, is 1.
    return static_cast<BOOLEAN>(
        InterlockedCompareExchangePointer(
            &lock->Ptr, reinterpret_cast<void*>(1), nullptr) == nullptr);
}

}  // namespace

extern "C" BOOLEAN(WINAPI* const __imp_TryAcquireSRWLockExclusive)(PSRWLOCK) =
    &try_acquire;

#endif

#endif
