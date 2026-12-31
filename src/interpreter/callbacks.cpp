// Interpreter: `AddressOf` (REQ-0307). A procedure of a standard module is
// handed to a DLL routine as the address of a stdcall trampoline; when the
// routine calls it, the trampoline runs the procedure in the interpreter.
// Internal to the WFC evaluator; not part of the public API.

#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

#include "interpreter.hpp"

namespace wfc::detail {

namespace {

// As many procedures as a program hands out, each with up to this many
// parameters.
constexpr std::size_t kCallbackSlots = 32;
constexpr std::size_t kCallbackArity = 10;

struct CallbackBinding {
    void* owner{};
    CallbackHandler handler{};
    std::string key;
    std::size_t arity{};
};

std::array<CallbackBinding, kCallbackSlots>& bindings() {
    static std::array<CallbackBinding, kCallbackSlots> table;
    return table;
}

[[maybe_unused]] std::intptr_t dispatch(const std::size_t slot,
                                        const std::intptr_t* raw,
                                        const std::size_t count) {
    const CallbackBinding binding = bindings()[slot];
    if (binding.handler == nullptr) {
        return 0;
    }
    return binding.handler(binding.owner, binding.key, raw, count);
}

#ifdef _WIN32
// One stdcall function per slot and parameter count: on x86 the routine
// that calls it expects it to remove exactly its arguments.
template <std::size_t>
using Word = std::intptr_t;

template <std::size_t Slot, typename Indices>
struct Trampoline;

template <std::size_t Slot, std::size_t... I>
struct Trampoline<Slot, std::index_sequence<I...>> {
    static std::intptr_t __stdcall call(Word<I>... arguments) {
        const std::array<std::intptr_t, sizeof...(I) + 1U> raw{arguments..., 0};
        return dispatch(Slot, raw.data(), sizeof...(I));
    }
};

template <std::size_t Arity, std::size_t... Slot>
constexpr std::array<void*, kCallbackSlots> trampolines_of(
    std::index_sequence<Slot...> /*slots*/) {
    return {reinterpret_cast<void*>(
        &Trampoline<Slot, std::make_index_sequence<Arity>>::call)...};
}

template <std::size_t... Arity>
std::array<std::array<void*, kCallbackSlots>, kCallbackArity + 1U> table_of(
    std::index_sequence<Arity...> /*arities*/) {
    return {
        trampolines_of<Arity>(std::make_index_sequence<kCallbackSlots>{})...};
}

#if defined(_M_X64) || defined(__x86_64__) || defined(_M_ARM64) || \
    defined(__aarch64__)
// VB code keeps the address in a Long: on 64-bit Windows each trampoline is
// reached through a jump in a page below 2 GB.
constexpr std::size_t kStubSize = 16;

std::uint8_t* stub_page(const std::array<std::array<void*, kCallbackSlots>,
                                         kCallbackArity + 1U>& table) {
    const std::size_t size = table.size() * kCallbackSlots * kStubSize;
    std::uint8_t* page = nullptr;
    for (std::uintptr_t at = 0x10000000U; at < 0x7FF00000U && page == nullptr;
         at += 0x100000U) {
        page = static_cast<std::uint8_t*>(
            VirtualAlloc(reinterpret_cast<void*>(at), size,
                         MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    }
    if (page == nullptr) {
        return nullptr;
    }
    for (std::size_t arity = 0; arity < table.size(); ++arity) {
        for (std::size_t slot = 0; slot < kCallbackSlots; ++slot) {
            std::uint8_t* const stub =
                page + (arity * kCallbackSlots + slot) * kStubSize;
            const auto target =
                reinterpret_cast<std::uint64_t>(table[arity][slot]);
#if defined(_M_X64) || defined(__x86_64__)
            // mov rax, target; jmp rax
            stub[0] = 0x48;
            stub[1] = 0xB8;
            std::memcpy(stub + 2, &target, 8);
            stub[10] = 0xFF;
            stub[11] = 0xE0;
#else
            // ldr x16, #8; br x16; .quad target
            const std::uint32_t load = 0x58000050U;
            const std::uint32_t branch = 0xD61F0200U;
            std::memcpy(stub, &load, 4);
            std::memcpy(stub + 4, &branch, 4);
            std::memcpy(stub + 8, &target, 8);
#endif
        }
    }
    DWORD old_protection = 0;
    if (VirtualProtect(page, size, PAGE_EXECUTE_READ, &old_protection) ==
        FALSE) {
        VirtualFree(page, 0, MEM_RELEASE);
        return nullptr;
    }
    FlushInstructionCache(GetCurrentProcess(), page, size);
    return page;
}
#endif

// The address a DLL routine calls; empty when none can be made.
void* trampoline(const std::size_t arity, const std::size_t slot) {
    static const auto table =
        table_of(std::make_index_sequence<kCallbackArity + 1U>{});
#if defined(_M_X64) || defined(__x86_64__) || defined(_M_ARM64) || \
    defined(__aarch64__)
    static std::uint8_t* const page = stub_page(table);
    if (page == nullptr) {
        return nullptr;
    }
    return page + (arity * kCallbackSlots + slot) * kStubSize;
#else
    return table[arity][slot];
#endif
}
#endif

}  // namespace

void* callback_entry(void* const owner, const CallbackHandler handler,
                     const std::string& key, const std::size_t arity) {
#ifdef _WIN32
    if (arity > kCallbackArity) {
        return nullptr;
    }
    auto& table = bindings();
    std::size_t slot = kCallbackSlots;
    for (std::size_t i = 0; i < kCallbackSlots; ++i) {
        if (table[i].owner == owner && table[i].key == key &&
            table[i].arity == arity) {
            slot = i;
            break;
        }
        if (table[i].owner == nullptr && slot == kCallbackSlots) {
            slot = i;
        }
    }
    if (slot == kCallbackSlots) {
        return nullptr;
    }
    void* const entry = trampoline(arity, slot);
    if (entry != nullptr) {
        table[slot] = CallbackBinding{owner, handler, key, arity};
    }
    return entry;
#else
    static_cast<void>(owner);
    static_cast<void>(handler);
    static_cast<void>(key);
    static_cast<void>(arity);
    return nullptr;
#endif
}

void forget_callback_owner(void* const owner) noexcept {
    for (auto& binding : bindings()) {
        if (binding.owner == owner) {
            binding = CallbackBinding{};
        }
    }
}

std::optional<Value> Interpreter::address_of(const std::string& name,
                                             const std::size_t offset) {
    const auto found = procedures_.find(name);
    if (found == procedures_.end() || !found->second.external_library.empty()) {
        static_cast<void>(
            raise_runtime(35, "Sub or Function not defined: " + name, offset));
        return std::nullopt;
    }
    const std::size_t arity = found->second.parameters.size();
    if (arity > kCallbackArity) {
        static_cast<void>(
            raise_runtime(5, "Invalid procedure call or argument", offset));
        return std::nullopt;
    }
    const auto handler = [](void* owner, const std::string& key,
                            const std::intptr_t* raw,
                            const std::size_t count) -> std::intptr_t {
        return static_cast<Interpreter*>(owner)->run_callback(key, raw, count);
    };
    void* const entry = callback_entry(this, handler, name, arity);
    if (entry == nullptr) {
        static_cast<void>(raise_runtime(7, "Out of memory", offset));
        return std::nullopt;
    }
    // A Long, as in VB6 (the entry lies below 2 GB).
    return Value{static_cast<Integer>(reinterpret_cast<std::intptr_t>(entry))};
}

void Interpreter::forget_callbacks() noexcept {
    forget_callback_owner(this);
}

std::intptr_t Interpreter::run_callback(const std::string& name,
                                        const std::intptr_t* raw,
                                        const std::size_t count) {
    const auto found = procedures_.find(name);
    if (found == procedures_.end() || !error_.diagnostic.empty()) {
        return 0;
    }
    const ProcedureDef& definition = found->second;
    // Each argument as its parameter takes it: a ByVal whole number, or a
    // ByRef one through the address the routine passed.
    std::vector<Value> held(count);
    std::vector<CallArgument> arguments(count);
    const auto read = [](const std::size_t type, const void* at) -> Value {
        if (type == Value{Int16{}}.index()) {
            Int16 v{};
            std::memcpy(&v, at, sizeof v);
            return Value{v};
        }
        if (type == Value{Byte{}}.index()) {
            Byte v{};
            std::memcpy(&v, at, sizeof v);
            return Value{v};
        }
        if (type == Value{0.0F}.index()) {
            float v{};
            std::memcpy(&v, at, sizeof v);
            return Value{v};
        }
        if (type == Value{0.0}.index()) {
            double v{};
            std::memcpy(&v, at, sizeof v);
            return Value{v};
        }
        if (type == Value{false}.index()) {
            Int16 v{};
            std::memcpy(&v, at, sizeof v);
            return Value{v != 0};
        }
        Integer v{};
        std::memcpy(&v, at, sizeof v);
        return Value{v};
    };
    for (std::size_t i = 0; i < count && i < definition.parameters.size();
         ++i) {
        const auto& parameter = definition.parameters[i];
        if (parameter.by_val || raw[i] == 0) {
            const auto whole = static_cast<std::int32_t>(raw[i]);
            if (parameter.type_index == Value{Int16{}}.index()) {
                arguments[i].value = Value{static_cast<Int16>(whole)};
            } else if (parameter.type_index == Value{Byte{}}.index()) {
                arguments[i].value = Value{static_cast<Byte>(whole)};
            } else if (parameter.type_index == Value{false}.index()) {
                arguments[i].value = Value{whole != 0};
            } else {
                arguments[i].value = Value{static_cast<Integer>(whole)};
            }
            continue;
        }
        held[i] =
            read(parameter.type_index, reinterpret_cast<const void*>(raw[i]));
        arguments[i].value = held[i];
        arguments[i].byref_target = &held[i];
    }
    const auto saved_offset = offset_;
    auto result = invoke_definition(definition, name, std::move(arguments),
                                    offset_, main_source_, nullptr);
    offset_ = saved_offset;
    // What the procedure assigned to a ByRef parameter goes back.
    for (std::size_t i = 0; i < count && i < definition.parameters.size();
         ++i) {
        const auto& parameter = definition.parameters[i];
        if (parameter.by_val || raw[i] == 0) {
            continue;
        }
        void* const at = reinterpret_cast<void*>(raw[i]);
        const Value& value = held[i];
        if (const auto* v = std::get_if<Int16>(&value)) {
            std::memcpy(at, v, sizeof *v);
        } else if (const auto* b = std::get_if<Byte>(&value)) {
            std::memcpy(at, b, sizeof *b);
        } else if (const auto* f = std::get_if<float>(&value)) {
            std::memcpy(at, f, sizeof *f);
        } else if (const auto* d = std::get_if<double>(&value)) {
            std::memcpy(at, d, sizeof *d);
        } else if (const auto* flag = std::get_if<bool>(&value)) {
            const Int16 truth = *flag ? Int16{-1} : Int16{0};
            std::memcpy(at, &truth, sizeof truth);
        } else if (const auto whole = whole_value(value)) {
            const auto number = static_cast<Integer>(*whole);
            std::memcpy(at, &number, sizeof number);
        }
    }
    if (!result.has_value() || !definition.is_function) {
        return 0;
    }
    if (const auto* flag = std::get_if<bool>(&*result)) {
        return *flag ? -1 : 0;
    }
    return static_cast<std::intptr_t>(whole_value(*result).value_or(0));
}

}  // namespace wfc::detail
