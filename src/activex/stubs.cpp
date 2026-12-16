#include "stubs.hpp"

#if defined(_WIN32) && !defined(__WINE__)

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <cstring>
#include <initializer_list>

namespace wfc::activex {

namespace {

// Bytes of machine code, written one after the other.
class Code final {
public:
    void bytes(const std::initializer_list<int> values) {
        for (const int value : values) {
            bytes_.push_back(static_cast<std::uint8_t>(value));
        }
    }
    void word32(const std::uint32_t value) { append(&value, sizeof(value)); }
    void word64(const std::uint64_t value) { append(&value, sizeof(value)); }
    void align(const std::size_t to) {
        while (bytes_.size() % to != 0U) {
            bytes_.push_back(0xCC);
        }
    }
    [[nodiscard]] std::size_t size() const { return bytes_.size(); }
    [[nodiscard]] const std::uint8_t* data() const { return bytes_.data(); }

private:
    void append(const void* const from, const std::size_t size) {
        const auto* const at = static_cast<const std::uint8_t*>(from);
        bytes_.insert(bytes_.end(), at, at + size);
    }

    std::vector<std::uint8_t> bytes_;
};

}  // namespace

Stubs::Stubs(const std::vector<std::uint32_t>& argument_bytes,
             const StubTarget target) {
    Code code;
    const auto address = reinterpret_cast<std::uintptr_t>(target);
#if defined(_M_X64)
    // The shared part: the registers go to their homes above the return
    // address, the floating-point ones into the frame, and the addresses of
    // both to the C++ function in a RawArguments. The member is in eax.
    code.bytes({0x48, 0x89, 0x4C, 0x24, 0x08});  // mov [rsp+8], rcx
    code.bytes({0x48, 0x89, 0x54, 0x24, 0x10});  // mov [rsp+16], rdx
    code.bytes({0x4C, 0x89, 0x44, 0x24, 0x18});  // mov [rsp+24], r8
    code.bytes({0x4C, 0x89, 0x4C, 0x24, 0x20});  // mov [rsp+32], r9
    code.bytes({0x48, 0x83, 0xEC, 0x58});        // sub rsp, 88
    const std::size_t prolog = code.size();
    code.bytes({0xF2, 0x0F, 0x11, 0x4C, 0x24, 0x30});  // movsd [rsp+48], xmm1
    code.bytes({0xF2, 0x0F, 0x11, 0x54, 0x24, 0x38});  // movsd [rsp+56], xmm2
    code.bytes({0xF2, 0x0F, 0x11, 0x5C, 0x24, 0x40});  // movsd [rsp+64], xmm3
    code.bytes({0x89, 0xC1});                          // mov ecx, eax
    code.bytes({0x48, 0x8D, 0x44, 0x24, 0x60});        // lea rax, [rsp+96]
    code.bytes({0x48, 0x89, 0x44, 0x24, 0x20});        // mov [rsp+32], rax
    code.bytes({0x48, 0x8D, 0x44, 0x24, 0x30});        // lea rax, [rsp+48]
    code.bytes({0x48, 0x89, 0x44, 0x24, 0x28});        // mov [rsp+40], rax
    code.bytes({0x48, 0x8D, 0x54, 0x24, 0x20});        // lea rdx, [rsp+32]
    code.bytes({0x48, 0xB8});                          // mov rax, target
    code.word64(address);
    code.bytes({0xFF, 0xD0});              // call rax
    code.bytes({0x48, 0x83, 0xC4, 0x58});  // add rsp, 88
    code.bytes({0xC3});                    // ret
    const std::size_t shared_end = code.size();
    code.align(4);
    // Its unwind data: a frame of 88 bytes, so debuggers and exceptions pass.
    const std::size_t unwind_info = code.size();
    code.bytes({0x01, static_cast<int>(prolog), 0x01, 0x00});
    code.bytes({static_cast<int>(prolog), ((88 / 8 - 1) << 4) | 0x02});
    code.align(4);
    const std::size_t unwind_table = code.size();
    code.word32(0);
    code.word32(static_cast<std::uint32_t>(shared_end));
    code.word32(static_cast<std::uint32_t>(unwind_info));
    for (std::size_t i = 0; i < argument_bytes.size(); ++i) {
        code.align(16);
        entries_.push_back(code.size());
        code.bytes({0xB8});  // mov eax, member
        code.word32(static_cast<std::uint32_t>(i));
        code.bytes({0xE9});  // jmp to the shared part
        code.word32(static_cast<std::uint32_t>(
            -static_cast<std::int64_t>(code.size() + 4U)));
    }
#elif defined(_M_ARM64)
    // The shared part: every argument register goes into the frame. The
    // member is in w17.
    const std::uint32_t shared[] = {
        0xA9B57BFD,  // stp x29, x30, [sp, #-176]!
        0x910003FD,  // mov x29, sp
        0xA90107E0,  // stp x0, x1, [sp, #16]
        0xA9020FE2,  // stp x2, x3, [sp, #32]
        0xA90317E4,  // stp x4, x5, [sp, #48]
        0xA9041FE6,  // stp x6, x7, [sp, #64]
        0x6D0507E0,  // stp d0, d1, [sp, #80]
        0x6D060FE2,  // stp d2, d3, [sp, #96]
        0x6D0717E4,  // stp d4, d5, [sp, #112]
        0x6D081FE6,  // stp d6, d7, [sp, #128]
        0x910043E9,  // add x9, sp, #16
        0x910143EA,  // add x10, sp, #80
        0xA9092BE9,  // stp x9, x10, [sp, #144]
        0x9102C3E9,  // add x9, sp, #176
        0xF90053E9,  // str x9, [sp, #160]
        0x2A1103E0,  // mov w0, w17
        0x910243E1,  // add x1, sp, #144
        0x58000090,  // ldr x16, [pc, #16]
        0xD63F0200,  // blr x16
        0xA8CB7BFD,  // ldp x29, x30, [sp], #176
        0xD65F03C0,  // ret
    };
    static_assert(sizeof(shared) == 21U * 4U);
    for (const auto word : shared) {
        code.word32(word);
    }
    code.word64(address);  // at 84 = 17 * 4 + 16
    for (std::size_t i = 0; i < argument_bytes.size(); ++i) {
        entries_.push_back(code.size());
        // movz w17, #member; b to the shared part
        code.word32(0x52800011U | (static_cast<std::uint32_t>(i) << 5U));
        code.word32(0x14000000U |
                    ((0U - static_cast<std::uint32_t>(code.size() / 4U)) &
                     0x03FFFFFFU));
    }
#else
    for (std::size_t i = 0; i < argument_bytes.size(); ++i) {
        code.align(16);
        entries_.push_back(code.size());
        code.bytes({0x8D, 0x44, 0x24, 0x04});  // lea eax, [esp+4]
        code.bytes({0x50});                    // push eax (RawArguments)
        code.bytes({0x89, 0xE0});              // mov eax, esp
        code.bytes({0x50});                    // push eax
        code.bytes({0x68});                    // push member
        code.word32(static_cast<std::uint32_t>(i));
        code.bytes({0xB8});  // mov eax, target
        code.word32(static_cast<std::uint32_t>(address));
        code.bytes({0xFF, 0xD0});        // call eax
        code.bytes({0x83, 0xC4, 0x0C});  // add esp, 12
        code.bytes({0xC2});              // ret bytes
        code.bytes({static_cast<int>(argument_bytes[i] & 0xFFU),
                    static_cast<int>((argument_bytes[i] >> 8U) & 0xFFU)});
    }
#endif
    void* const memory =
        VirtualAlloc(nullptr, std::max<std::size_t>(code.size(), 1U),
                     MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (memory == nullptr) {
        return;
    }
    std::memcpy(memory, code.data(), code.size());
    DWORD previous = 0;
    if (VirtualProtect(memory, std::max<std::size_t>(code.size(), 1U),
                       PAGE_EXECUTE_READ, &previous) == FALSE) {
        VirtualFree(memory, 0, MEM_RELEASE);
        return;
    }
    FlushInstructionCache(GetCurrentProcess(), memory, code.size());
    code_ = static_cast<std::uint8_t*>(memory);
#if defined(_M_X64)
    auto* const table =
        reinterpret_cast<PRUNTIME_FUNCTION>(code_ + unwind_table);
    if (RtlAddFunctionTable(table, 1, reinterpret_cast<DWORD64>(code_)) !=
        FALSE) {
        unwind_ = table;
    }
#endif
}

Stubs::~Stubs() {
#if defined(_M_X64)
    if (unwind_ != nullptr) {
        RtlDeleteFunctionTable(static_cast<PRUNTIME_FUNCTION>(unwind_));
    }
#endif
    if (code_ != nullptr) {
        VirtualFree(code_, 0, MEM_RELEASE);
    }
}

const void* ArgumentReader::next(const std::size_t size, const bool is_float) {
#if defined(_M_ARM64)
    static_cast<void>(size);
    if (is_float && floating_ < 8U) {
        return raw_.floating + floating_++;
    }
    if (!is_float && general_ < 8U) {
        return raw_.general + general_++;
    }
    const void* const at = raw_.stack + stack_;
    stack_ += 8U;
    return at;
#elif defined(_M_X64)
    static_cast<void>(size);
    const std::size_t at = general_++;
    return is_float && at >= 1U && at <= 3U ? raw_.floating + (at - 1U)
                                            : raw_.general + at;
#else
    static_cast<void>(is_float);
    const void* const at = raw_.stack + stack_;
    stack_ += (size + 3U) & ~std::size_t{3U};
    return at;
#endif
}

const void* ArgumentReader::whole(const std::size_t size) {
#if defined(_M_ARM64) || defined(_M_X64)
    static_cast<void>(size);
    return *static_cast<void* const*>(next(sizeof(void*), false));
#else
    return next(size, false);
#endif
}

}  // namespace wfc::activex

#endif
