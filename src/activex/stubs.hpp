// The functions behind the vtables that an ActiveX DLL makes while it runs
// (ADR-0015): one small piece of machine code for each member of an
// interface, which hands the arguments as they came to one C++ function.
// Windows only.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace wfc::activex {

// Where the arguments of a call lie. The object (`this`) is the first.
struct RawArguments final {
#if defined(_M_ARM64)
    const std::uint64_t* general;   // x0 to x7
    const std::uint64_t* floating;  // d0 to d7
    const std::uint8_t* stack;
#elif defined(_M_X64)
    const std::uint64_t* general;   // all arguments, eight bytes each
    const std::uint64_t* floating;  // xmm1 to xmm3
#else
    const std::uint8_t* stack;
#endif
};

// What every stub calls: the index of the member and its arguments; the
// result is the HRESULT of the call.
using StubTarget = long (*)(std::uint32_t member,
                            const RawArguments* arguments);

class Stubs final {
public:
    // One stub for each entry of `argument_bytes`: how many bytes of
    // arguments, `this` included, the member takes on the stack (only x86
    // uses it: the function called takes them off).
    Stubs(const std::vector<std::uint32_t>& argument_bytes, StubTarget target);
    ~Stubs();
    Stubs(const Stubs&) = delete;
    Stubs& operator=(const Stubs&) = delete;

    [[nodiscard]] bool ready() const { return code_ != nullptr; }
    [[nodiscard]] const void* entry(const std::size_t index) const {
        return code_ + entries_[index];
    }

private:
    std::uint8_t* code_{};
    void* unwind_{};
    std::vector<std::size_t> entries_;
};

// Reads the arguments of a call one after the other.
class ArgumentReader final {
public:
    explicit ArgumentReader(const RawArguments& raw) : raw_(raw) {}

    // The next argument of `size` bytes (at most eight; a larger one is
    // passed by its address on x64 and ARM64, and whole on x86: `whole`).
    [[nodiscard]] const void* next(std::size_t size, bool is_float);
    // The next VARIANT (or another value larger than a register).
    [[nodiscard]] const void* whole(std::size_t size);

private:
    RawArguments raw_;
    std::size_t general_{};
    std::size_t floating_{};
    std::size_t stack_{};
};

}  // namespace wfc::activex
