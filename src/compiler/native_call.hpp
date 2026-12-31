#pragma once

// How generated code and the runtime call each other (ADR-0008, ADR-0016).
//
// The x64 back end emits the Windows x64 calling convention, on every
// system: an image runs on Windows and on Linux alike. GCC and Clang make a
// function of that convention with `ms_abi`, so on Linux each runtime service
// gets a small entry of it, and the runtime calls the generated functions
// through pointers of it. On ARM64 both systems use AAPCS64, and on Windows
// the convention is the compiler's own: nothing is in between.

#if defined(__x86_64__) && !defined(_MSC_VER)
#define WFC_NATIVE_ABI __attribute__((ms_abi))
#define WFC_NATIVE_ABI_ENTRIES 1
#else
#define WFC_NATIVE_ABI
#endif

namespace wfc::compiler {

#ifdef WFC_NATIVE_ABI_ENTRIES
template <auto Function>
struct ServiceEntry;

template <typename Result, typename... Arguments,
          Result (*Function)(Arguments...)>
struct ServiceEntry<Function> final {
    static WFC_NATIVE_ABI Result call(Arguments... arguments) {
        return Function(arguments...);
    }
};
#endif

// The address generated code calls for a service of the runtime.
template <auto Function>
[[nodiscard]] void* service_address() {
#ifdef WFC_NATIVE_ABI_ENTRIES
    return reinterpret_cast<void*>(&ServiceEntry<Function>::call);
#else
    return reinterpret_cast<void*>(Function);
#endif
}

// A function of the generated code, for the runtime to call.
template <typename Result, typename... Arguments>
using GeneratedFunction = Result(WFC_NATIVE_ABI*)(Arguments...);

}  // namespace wfc::compiler
