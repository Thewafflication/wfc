// Interpreter: calling the routines of `Declare Function|Sub ... Lib "dll"`
// in the real DLL (REQ-0307). Windows only. Internal to the WFC evaluator;
// not part of the public API.

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstring>
#include <optional>
#include <type_traits>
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

#ifdef _WIN32
// A function of any type, as GetProcAddress gives it; GCC's
// -Wcast-function-type accepts casts to and from void (*)(), and a template
// argument keeps no calling-convention attribute of FARPROC.
using AnyFunction = void (*)();

// How an argument reaches a DLL routine: as a whole number (an integer
// register or stack slot), or as a Single or a Double, which go in the
// floating-point registers on x64 and ARM64 (REQ-0307).
enum class Lane : std::uint8_t { whole, single, real };

struct DllArgument {
    Lane lane{Lane::whole};
    std::intptr_t whole{};
    double real{};  // the value of a Single or a Double
};

struct DllResult {
    std::intptr_t whole{};
    double real{};
};

// The bits of a Single or a Double as they sit in a stack slot (a Single in
// the low four bytes).
// Not every target passes floating-point values on the stack.
[[nodiscard, maybe_unused]] std::uint64_t slot_bits(
    const DllArgument& argument) {
    if (argument.lane == Lane::single) {
        return std::bit_cast<std::uint32_t>(static_cast<float>(argument.real));
    }
    return std::bit_cast<std::uint64_t>(argument.real);
}

#if defined(_M_X64) || defined(_M_ARM64) || defined(__x86_64__) || \
    defined(__aarch64__)
// A floating-point register holding a Single: the routine reads the low
// four bytes.
[[nodiscard]] double register_value(const DllArgument& argument) {
    if (argument.lane == Lane::single) {
        return std::bit_cast<double>(static_cast<std::uint64_t>(
            std::bit_cast<std::uint32_t>(static_cast<float>(argument.real))));
    }
    return argument.real;
}
#endif

template <typename R>
[[nodiscard]] DllResult result_of(const R value) {
    if constexpr (std::is_floating_point_v<R>) {
        return DllResult{0, static_cast<double>(value)};
    } else {
        return DllResult{value, 0.0};
    }
}

#if defined(_M_X64) || defined(__x86_64__)
// x64: the first four arguments go in RCX, RDX, R8, R9 or in XMM0 to XMM3
// by position, the others on the stack. Extra arguments do no harm (the
// caller removes them), so every call passes twelve.
using Words = std::array<std::intptr_t, 12>;
using Reals = std::array<double, 4>;

template <unsigned Mask, std::size_t K>
using RegisterType =
    std::conditional_t<((Mask >> K) & 1U) != 0U, double, std::intptr_t>;

template <unsigned Mask, std::size_t K>
[[nodiscard]] RegisterType<Mask, K> register_at(const Words& words,
                                                const Reals& reals) {
    if constexpr (((Mask >> K) & 1U) != 0U) {
        return reals[K];
    } else {
        return words[K];
    }
}

template <typename R, unsigned Mask>
DllResult call_x64(AnyFunction function, const Words& w, const Reals& r) {
    using Function = R(__stdcall*)(RegisterType<Mask, 0>, RegisterType<Mask, 1>,
                                   RegisterType<Mask, 2>, RegisterType<Mask, 3>,
                                   std::intptr_t, std::intptr_t, std::intptr_t,
                                   std::intptr_t, std::intptr_t, std::intptr_t,
                                   std::intptr_t, std::intptr_t);
    return result_of(reinterpret_cast<Function>(function)(
        register_at<Mask, 0>(w, r), register_at<Mask, 1>(w, r),
        register_at<Mask, 2>(w, r), register_at<Mask, 3>(w, r), w[4], w[5],
        w[6], w[7], w[8], w[9], w[10], w[11]));
}

template <typename R, unsigned... Masks>
[[nodiscard]] DllResult call_x64_masked(
    const unsigned mask, AnyFunction function, const Words& w, const Reals& r,
    std::integer_sequence<unsigned, Masks...> /*masks*/) {
    using Call = DllResult (*)(AnyFunction, const Words&, const Reals&);
    static constexpr std::array<Call, sizeof...(Masks)> calls{
        &call_x64<R, Masks>...};
    return calls[mask](function, w, r);
}

template <typename R>
[[nodiscard]] std::optional<DllResult> call_routine(
    FARPROC function, const std::vector<DllArgument>& arguments) {
    if (arguments.size() > 12U) {
        return std::nullopt;
    }
    Words words{};
    Reals reals{};
    unsigned mask = 0;
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        const auto& argument = arguments[i];
        if (argument.lane == Lane::whole) {
            words[i] = argument.whole;
        } else if (i < 4U) {
            reals[i] = register_value(argument);
            mask |= 1U << i;
        } else {
            words[i] = static_cast<std::intptr_t>(slot_bits(argument));
        }
    }
    return call_x64_masked<R>(mask, reinterpret_cast<AnyFunction>(function),
                              words, reals,
                              std::make_integer_sequence<unsigned, 16>{});
}
#elif defined(_M_ARM64) || defined(__aarch64__)
// ARM64: whole numbers in X0 to X7, Singles and Doubles in V0 to V7, each
// counted apart; further whole numbers on the stack, in order.
template <typename R>
[[nodiscard]] std::optional<DllResult> call_routine(
    FARPROC function, const std::vector<DllArgument>& arguments) {
    std::array<std::intptr_t, 12> words{};
    std::array<double, 8> reals{};
    std::size_t whole_count = 0;
    std::size_t real_count = 0;
    for (const auto& argument : arguments) {
        if (argument.lane == Lane::whole) {
            if (whole_count == words.size()) {
                return std::nullopt;
            }
            words[whole_count++] = argument.whole;
        } else {
            if (real_count == reals.size()) {
                return std::nullopt;  // a ninth one would go on the stack
            }
            reals[real_count++] = register_value(argument);
        }
    }
    using Function = R(__stdcall*)(
        std::intptr_t, std::intptr_t, std::intptr_t, std::intptr_t,
        std::intptr_t, std::intptr_t, std::intptr_t, std::intptr_t, double,
        double, double, double, double, double, double, double, std::intptr_t,
        std::intptr_t, std::intptr_t, std::intptr_t);
    const auto& w = words;
    const auto& r = reals;
    return result_of(
        reinterpret_cast<Function>(reinterpret_cast<AnyFunction>(function))(
            w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7], r[0], r[1], r[2],
            r[3], r[4], r[5], r[6], r[7], w[8], w[9], w[10], w[11]));
}
#else
// x86 (stdcall): everything on the stack in 4-byte words, a Double in two;
// the routine removes exactly the words it takes, so the count must match.
using Word = std::uint32_t;
constexpr std::size_t kMaxWords = 24;

template <typename R, std::size_t... I>
DllResult call_words(AnyFunction function,
                     const std::array<Word, kMaxWords>& words,
                     std::index_sequence<I...> /*indices*/) {
    using Function = R(__stdcall*)(decltype(static_cast<void>(I), Word{})...);
    return result_of(reinterpret_cast<Function>(function)(words[I]...));
}

template <typename R, std::size_t... N>
[[nodiscard]] DllResult call_counted(const std::size_t count,
                                     AnyFunction function,
                                     const std::array<Word, kMaxWords>& words,
                                     std::index_sequence<N...> /*counts*/) {
    using Call = DllResult (*)(AnyFunction, const std::array<Word, kMaxWords>&);
    static constexpr std::array<Call, sizeof...(N)> calls{
        +[](AnyFunction f, const std::array<Word, kMaxWords>& w) {
            return call_words<R>(f, w, std::make_index_sequence<N>{});
        }...};
    return calls[count](function, words);
}

template <typename R>
[[nodiscard]] std::optional<DllResult> call_routine(
    FARPROC function, const std::vector<DllArgument>& arguments) {
    std::array<Word, kMaxWords> words{};
    std::size_t count = 0;
    for (const auto& argument : arguments) {
        if (argument.lane == Lane::real) {
            if (count + 2U > kMaxWords) {
                return std::nullopt;
            }
            const std::uint64_t bits = slot_bits(argument);
            words[count++] = static_cast<Word>(bits);
            words[count++] = static_cast<Word>(bits >> 32U);
            continue;
        }
        if (count == kMaxWords) {
            return std::nullopt;
        }
        words[count++] = argument.lane == Lane::single
                             ? static_cast<Word>(slot_bits(argument))
                             : static_cast<Word>(argument.whole);
    }
    return call_counted<R>(count, reinterpret_cast<AnyFunction>(function),
                           words, std::make_index_sequence<kMaxWords + 1>{});
}
#endif
#endif

[[nodiscard]] std::string lower(std::string text) {
    for (auto& c : text) {
        c = ascii_lower(c);
    }
    return text;
}

[[nodiscard]] std::string trimmed(const std::string_view text) {
    std::size_t first = 0;
    std::size_t last = text.size();
    while (first < last && (text[first] == ' ' || text[first] == '\t')) {
        ++first;
    }
    while (last > first && (text[last - 1U] == ' ' || text[last - 1U] == '\t' ||
                            text[last - 1U] == '\r')) {
        --last;
    }
    return std::string(text.substr(first, last - first));
}

[[nodiscard]] ExternalType type_named(const std::string& name,
                                      std::string& udt) {
    const std::string key = lower(name);
    if (key == "long") {
        return ExternalType::Long;
    }
    if (key == "integer") {
        return ExternalType::Integer;
    }
    if (key == "byte") {
        return ExternalType::Byte;
    }
    if (key == "boolean") {
        return ExternalType::Boolean;
    }
    if (key == "single") {
        return ExternalType::Single;
    }
    if (key == "double") {
        return ExternalType::Double;
    }
    if (key == "string") {
        return ExternalType::String;
    }
    if (key == "any") {
        return ExternalType::Any;
    }
    if (key == "variant" || key == "object") {
        return ExternalType::Variant;
    }
    udt = key;
    return ExternalType::Udt;
}

// The bytes of one element of an array handed to a DLL (`bytes(0)`): 1 for
// Byte, 2 for Integer, 4 for Long and Single, 8 for Double and Currency; 0
// when the elements have no fixed layout (Variant, String, objects).
[[nodiscard]] std::size_t element_width(const ArrayValue& array) {
    if (array.is_variant_element || array.is_object_element) {
        return 0U;
    }
    const std::size_t type = array.element_type_index;
    if (type == Value{Byte{}}.index()) {
        return 1U;
    }
    if (type == Value{Int16{}}.index()) {
        return 2U;
    }
    if (type == Value{Integer{}}.index() || type == Value{0.0F}.index()) {
        return 4U;
    }
    if (type == Value{0.0}.index() || type == Value{Currency{}}.index()) {
        return 8U;
    }
    return 0U;
}

}  // namespace

void Interpreter::scan_declare_signature(ProcedureDef& external,
                                         const std::string& declared_name,
                                         const std::size_t from) {
    const auto line_end = std::min(source_.find('\n', from), source_.size());
    const std::string line(source_.substr(from, line_end - from));
    const std::string key = lower(line);
    external.external_export = declared_name;
    const auto quoted_after = [&](const std::string& word) -> std::string {
        const auto at = key.find(word);
        if (at == std::string::npos) {
            return {};
        }
        const auto open = line.find('"', at);
        const auto close =
            open == std::string::npos ? open : line.find('"', open + 1U);
        return close == std::string::npos
                   ? std::string{}
                   : line.substr(open + 1U, close - open - 1U);
    };
    external.external_library = quoted_after(" lib ");
    if (const auto alias = quoted_after(" alias "); !alias.empty()) {
        external.external_export = alias;
    }
    // The parameter list and the result type.
    const auto open = line.find(
        '(', key.find(" lib ") == std::string::npos ? 0U : key.find(" lib "));
    if (open == std::string::npos) {
        return;
    }
    int depth = 0;
    std::size_t close = std::string::npos;
    for (std::size_t i = open; i < line.size(); ++i) {
        depth += line[i] == '(' ? 1 : line[i] == ')' ? -1 : 0;
        if (depth == 0) {
            close = i;
            break;
        }
    }
    if (close == std::string::npos) {
        return;
    }
    external.external_signature_known = true;
    std::vector<std::string> pieces;
    {
        std::string piece;
        int nested = 0;
        for (std::size_t i = open + 1U; i < close; ++i) {
            const char c = line[i];
            nested += c == '(' ? 1 : c == ')' ? -1 : 0;
            if (c == ',' && nested == 0) {
                pieces.push_back(piece);
                piece.clear();
            } else {
                piece.push_back(c);
            }
        }
        if (!trimmed(piece).empty()) {
            pieces.push_back(piece);
        }
    }
    for (const auto& piece : pieces) {
        ExternalParameter parameter;
        std::vector<std::string> words;
        std::string word;
        for (const char c : piece + " ") {
            if (c == ' ' || c == '\t') {
                if (!word.empty()) {
                    words.push_back(word);
                    word.clear();
                }
            } else {
                word.push_back(c);
            }
        }
        std::size_t at = 0;
        while (at < words.size()) {
            const std::string w = lower(words[at]);
            if (w == "optional" || w == "byref") {
                ++at;
            } else if (w == "byval") {
                parameter.by_val = true;
                ++at;
            } else {
                break;
            }
        }
        // `name [()] [As Type]`: array parameters pass their data pointer.
        std::string type_name = "Variant";
        for (std::size_t i = at; i + 1U < words.size(); ++i) {
            if (lower(words[i]) == "as") {
                type_name = words[i + 1U];
                break;
            }
        }
        parameter.type = type_named(type_name, parameter.udt);
        external.external_parameters.push_back(std::move(parameter));
    }
    // `As Type` after the closing parenthesis.
    const std::string tail = lower(trimmed(line.substr(close + 1U)));
    if (tail.rfind("as ", 0) == 0) {
        std::string ignored;
        external.external_return = type_named(trimmed(tail.substr(3)), ignored);
        external.external_has_return = true;
    }
}

std::optional<Value> Interpreter::call_declared_dll(
    const ProcedureDef& definition, std::vector<CallArgument>& arguments,
    const std::size_t offset) {
#ifdef _WIN32
    if (!definition.external_signature_known ||
        definition.external_library.empty()) {
        return std::nullopt;
    }
    if (arguments.size() > definition.external_parameters.size() ||
        definition.external_parameters.size() > 12U) {
        return std::nullopt;
    }
    // A variable given to an `As Any` parameter decides its type: the routine
    // gets the address of a user-defined type or a number.
    auto parameters = definition.external_parameters;
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        if (parameters[i].type != ExternalType::Any || parameters[i].by_val ||
            arguments[i].by_value || arguments[i].omitted) {
            continue;
        }
        const Value& value = arguments[i].value;
        if (const auto* held = std::get_if<ObjectInstance>(&value)) {
            if (held->data != nullptr && is_udt_class(held->data->class_name)) {
                parameters[i].type = ExternalType::Udt;
                parameters[i].udt = held->data->class_name;
            }
        } else if (arguments[i].element_array != nullptr) {
            continue;  // a buffer: the elements from this one on
        } else if (std::holds_alternative<Integer>(value)) {
            parameters[i].type = ExternalType::Long;
        } else if (std::holds_alternative<Int16>(value)) {
            parameters[i].type = ExternalType::Integer;
        } else if (std::holds_alternative<Byte>(value)) {
            parameters[i].type = ExternalType::Byte;
        } else if (std::holds_alternative<float>(value)) {
            parameters[i].type = ExternalType::Single;
        } else if (std::holds_alternative<double>(value)) {
            parameters[i].type = ExternalType::Double;
        }
    }
    // A Variant is not supported. Any other `As Any` is supported for an
    // element of an array passed by reference (a buffer).
    for (std::size_t i = 0; i < parameters.size(); ++i) {
        const auto& parameter = parameters[i];
        const bool buffer =
            !parameter.by_val && i < arguments.size() &&
            (arguments[i].element_array != nullptr || arguments[i].by_value);
        if (parameter.type == ExternalType::Variant ||
            (parameter.type == ExternalType::Any && !buffer)) {
            return std::nullopt;
        }
    }
    HMODULE module = LoadLibraryA(definition.external_library.c_str());
    if (module == nullptr) {
        static_cast<void>(raise_runtime(
            53, "File not found: " + definition.external_library, offset));
        return std::nullopt;
    }
    FARPROC function =
        GetProcAddress(module, definition.external_export.c_str());
    if (function == nullptr) {
        function =
            GetProcAddress(module, (definition.external_export + "A").c_str());
    }
    if (function == nullptr) {
        static_cast<void>(raise_runtime(
            453,
            "Can't find DLL entry point " + definition.external_export +
                " in " + definition.external_library,
            offset));
        return std::nullopt;
    }

    // Marshal the arguments: ByVal numbers directly, everything else through
    // buffers the call can write to, copied back afterwards.
    struct Buffer {
        std::size_t argument{};
        ExternalType type{};
        std::string bytes;
        std::string udt;
        // An array element passed by reference: the elements of its array,
        // `width` bytes each, as the routine sees them.
        ArrayValue* array{};
        std::size_t width{};
    };
    std::vector<Buffer> buffers;
    buffers.reserve(parameters.size());
    std::array<std::intptr_t, 12> slots{};
    std::array<Lane, 12> lanes{};
    std::array<double, 12> reals{};
    for (std::size_t i = 0; i < parameters.size(); ++i) {
        const auto& parameter = parameters[i];
        Value value = i < arguments.size() && !arguments[i].omitted
                          ? arguments[i].value
                          : Value{Integer{0}};
        if (i < arguments.size() && arguments[i].by_value &&
            !parameter.by_val && parameter.type != ExternalType::String &&
            parameter.type != ExternalType::Udt) {
            // `ByVal x` for an `As Any` or ByRef parameter: a String passes
            // its text, a number itself (`ByVal 0&` is a null pointer).
            if (const auto* text = std::get_if<std::string>(&value)) {
                buffers.push_back(
                    Buffer{i,
                           ExternalType::String,
                           text_to_ansi_bytes(*text) + std::string(1, '\0'),
                           {}});
                slots[i] = reinterpret_cast<std::intptr_t>(
                    buffers.back().bytes.data());
                continue;
            }
            std::int64_t whole = whole_value(value).value_or(0);
            if (std::holds_alternative<bool>(value)) {
                whole = std::get<bool>(value) ? -1 : 0;
            }
            slots[i] = static_cast<std::intptr_t>(whole);
            continue;
        }
        if (parameter.type == ExternalType::String) {
            const std::string text =
                std::holds_alternative<std::string>(value)
                    ? text_to_ansi_bytes(std::get<std::string>(value))
                    : std::string{};
            buffers.push_back(
                Buffer{i, parameter.type, text + std::string(1, '\0'), {}});
            slots[i] =
                reinterpret_cast<std::intptr_t>(buffers.back().bytes.data());
            continue;
        }
        if (parameter.type == ExternalType::Udt) {
            const auto* holder = std::get_if<ObjectInstance>(&value);
            const auto definition_found =
                class_definitions_.find(parameter.udt);
            if (holder == nullptr || holder->data == nullptr ||
                definition_found == class_definitions_.end()) {
                return std::nullopt;
            }
            // Fields in declaration order with natural alignment.
            std::string bytes;
            for (const auto& field_name :
                 definition_found->second.field_order) {
                const auto found =
                    holder->data->fields.variables.find(field_name);
                if (found == holder->data->fields.variables.end()) {
                    return std::nullopt;
                }
                std::size_t size = 0;
                std::array<char, 8> raw{};
                const Value& field = found->second;
                if (const auto* v = std::get_if<Integer>(&field)) {
                    size = 4;
                    std::memcpy(raw.data(), v, 4);
                } else if (const auto* v16 = std::get_if<Int16>(&field)) {
                    size = 2;
                    std::memcpy(raw.data(), v16, 2);
                } else if (const auto* v8 = std::get_if<Byte>(&field)) {
                    size = 1;
                    std::memcpy(raw.data(), v8, 1);
                } else if (const auto* vf = std::get_if<float>(&field)) {
                    size = 4;
                    std::memcpy(raw.data(), vf, 4);
                } else if (const auto* vd = std::get_if<double>(&field)) {
                    size = 8;
                    std::memcpy(raw.data(), vd, 8);
                } else {
                    return std::nullopt;
                }
                while (bytes.size() % size != 0U) {
                    bytes.push_back('\0');
                }
                bytes.append(raw.data(), size);
            }
            while (bytes.size() % 4U != 0U) {
                bytes.push_back('\0');
            }
            buffers.push_back(
                Buffer{i, parameter.type, std::move(bytes), parameter.udt});
            slots[i] =
                reinterpret_cast<std::intptr_t>(buffers.back().bytes.data());
            continue;
        }
        if (!parameter.by_val && i < arguments.size() &&
            arguments[i].element_array != nullptr &&
            (parameter.type == ExternalType::Byte ||
             parameter.type == ExternalType::Integer ||
             parameter.type == ExternalType::Long ||
             parameter.type == ExternalType::Any)) {
            // `bytes(0)`: the address of the element in a copy of the
            // whole array, as in VB6's contiguous arrays. Two elements of
            // one array (`Copy a(1), a(0), n`) are places in one copy.
            ArrayValue& array = *arguments[i].element_array;
            const std::size_t width = element_width(array);
            if (width == 0U) {
                return std::nullopt;
            }
            const std::size_t at = arguments[i].element_index * width;
            const auto shared = std::find_if(
                buffers.begin(), buffers.end(),
                [&](const Buffer& one) { return one.array == &array; });
            if (shared != buffers.end()) {
                slots[i] =
                    reinterpret_cast<std::intptr_t>(shared->bytes.data() + at);
                continue;
            }
            std::string bytes;
            bytes.reserve(array.elements.size() * width + 1U);
            for (std::size_t k = 0; k < array.elements.size(); ++k) {
                std::array<char, 8> raw{};
                const Value& element = array.elements[k];
                if (const auto* v8 = std::get_if<Byte>(&element)) {
                    std::memcpy(raw.data(), v8, 1);
                } else if (const auto* v16 = std::get_if<Int16>(&element)) {
                    std::memcpy(raw.data(), v16, 2);
                } else if (const auto* v32 = std::get_if<Integer>(&element)) {
                    std::memcpy(raw.data(), v32, 4);
                } else if (const auto* vf = std::get_if<float>(&element)) {
                    std::memcpy(raw.data(), vf, 4);
                } else if (const auto* vd = std::get_if<double>(&element)) {
                    std::memcpy(raw.data(), vd, 8);
                } else if (const auto* vc = std::get_if<Currency>(&element)) {
                    std::memcpy(raw.data(), &vc->scaled, 8);
                }
                bytes.append(raw.data(), width);
            }
            // Never an empty buffer: the routine gets a valid address.
            bytes.push_back('\0');
            buffers.push_back(
                Buffer{i, parameter.type, std::move(bytes), {}, &array, width});
            slots[i] = reinterpret_cast<std::intptr_t>(
                buffers.back().bytes.data() + at);
            continue;
        }
        if (parameter.type == ExternalType::Single ||
            parameter.type == ExternalType::Double) {
            const bool single = parameter.type == ExternalType::Single;
            const double real = is_number(value) ? as_double(value) : 0.0;
            if (parameter.by_val) {
                lanes[i] = single ? Lane::single : Lane::real;
                reals[i] = real;
                continue;
            }
            // ByRef: a pointer to a temporary holding the value.
            std::string bytes(single ? 4U : 8U, '\0');
            if (single) {
                const auto narrow = static_cast<float>(real);
                std::memcpy(bytes.data(), &narrow, 4);
            } else {
                std::memcpy(bytes.data(), &real, 8);
            }
            buffers.push_back(Buffer{i, parameter.type, std::move(bytes), {}});
            slots[i] =
                reinterpret_cast<std::intptr_t>(buffers.back().bytes.data());
            continue;
        }
        const auto number = whole_value(value);
        if (!parameter.by_val) {
            // ByRef Long, Integer, Byte or Boolean: a pointer to a temporary.
            std::string bytes(4, '\0');
            const std::int32_t whole =
                static_cast<std::int32_t>(number.value_or(
                    std::holds_alternative<bool>(value) && std::get<bool>(value)
                        ? -1
                        : 0));
            const std::size_t size = parameter.type == ExternalType::Long ? 4U
                                     : parameter.type == ExternalType::Byte
                                         ? 1U
                                         : 2U;
            std::memcpy(bytes.data(), &whole, size);
            buffers.push_back(Buffer{i, parameter.type, std::move(bytes), {}});
            slots[i] =
                reinterpret_cast<std::intptr_t>(buffers.back().bytes.data());
            continue;
        }
        std::int64_t whole = number.value_or(0);
        if (std::holds_alternative<bool>(value)) {
            whole = std::get<bool>(value) ? -1 : 0;
        }
        slots[i] = static_cast<std::intptr_t>(whole);
    }

    std::vector<DllArgument> passed(parameters.size());
    for (std::size_t i = 0; i < parameters.size(); ++i) {
        passed[i] = DllArgument{lanes[i], slots[i], reals[i]};
    }
    std::optional<DllResult> outcome;
    if (definition.is_function &&
        definition.external_return == ExternalType::Single) {
        outcome = call_routine<float>(function, passed);
    } else if (definition.is_function &&
               definition.external_return == ExternalType::Double) {
        outcome = call_routine<double>(function, passed);
    } else {
        outcome = call_routine<std::intptr_t>(function, passed);
    }
    if (!outcome) {
        return std::nullopt;
    }
    const std::intptr_t raw = outcome->whole;

    last_dll_error_ = static_cast<Integer>(GetLastError());
    // Drawing calls may have changed a form surface: show it.
    form_refresh_surfaces();

    // Copy the buffers back into the caller's variables.
    for (const auto& buffer : buffers) {
        if (buffer.argument >= arguments.size()) {
            continue;
        }
        if (buffer.array != nullptr) {
            // What the routine wrote into the buffer goes back into the
            // elements, each keeping the type of the array.
            auto& elements = buffer.array->elements;
            for (std::size_t k = 0; k < elements.size(); ++k) {
                const char* const at = buffer.bytes.data() + k * buffer.width;
                Value& element = elements[k];
                if (std::holds_alternative<Byte>(element)) {
                    Byte v{};
                    std::memcpy(&v, at, 1);
                    element = Value{v};
                } else if (std::holds_alternative<Int16>(element)) {
                    Int16 v{};
                    std::memcpy(&v, at, 2);
                    element = Value{v};
                } else if (std::holds_alternative<Integer>(element)) {
                    Integer v{};
                    std::memcpy(&v, at, 4);
                    element = Value{v};
                } else if (std::holds_alternative<float>(element)) {
                    float v{};
                    std::memcpy(&v, at, 4);
                    element = Value{v};
                } else if (std::holds_alternative<double>(element)) {
                    double v{};
                    std::memcpy(&v, at, 8);
                    element = Value{v};
                } else if (std::holds_alternative<Currency>(element)) {
                    Currency v{};
                    std::memcpy(&v.scaled, at, 8);
                    element = Value{v};
                }
            }
            continue;
        }
        Value* target = arguments[buffer.argument].byref_target;
        if (target == nullptr) {
            continue;
        }
        if (buffer.type == ExternalType::String) {
            // What the function wrote goes back (a ByVal String too, as VB
            // does); the length stays.
            std::string text = buffer.bytes;
            text.pop_back();  // the terminator added for the call
            *target = Value{ansi_bytes_to_text(text)};
        } else if (buffer.type == ExternalType::Udt) {
            auto* holder = std::get_if<ObjectInstance>(target);
            const auto found = class_definitions_.find(buffer.udt);
            if (holder == nullptr || holder->data == nullptr ||
                found == class_definitions_.end()) {
                continue;
            }
            std::size_t at = 0;
            for (const auto& field_name : found->second.field_order) {
                auto slot = holder->data->fields.variables.find(field_name);
                if (slot == holder->data->fields.variables.end()) {
                    break;
                }
                Value& field = slot->second;
                const auto take = [&](auto zero) {
                    constexpr std::size_t size = sizeof(zero);
                    while (at % size != 0U) {
                        ++at;
                    }
                    std::memcpy(&zero, buffer.bytes.data() + at, size);
                    at += size;
                    return zero;
                };
                if (std::holds_alternative<Integer>(field)) {
                    field = Value{take(Integer{})};
                } else if (std::holds_alternative<Int16>(field)) {
                    field = Value{take(Int16{})};
                } else if (std::holds_alternative<Byte>(field)) {
                    field = Value{take(Byte{})};
                } else if (std::holds_alternative<float>(field)) {
                    field = Value{take(0.0F)};
                } else if (std::holds_alternative<double>(field)) {
                    field = Value{take(0.0)};
                }
            }
        } else if (buffer.type == ExternalType::Single) {
            float v{};
            std::memcpy(&v, buffer.bytes.data(), 4);
            *target = Value{v};
        } else if (buffer.type == ExternalType::Double) {
            double v{};
            std::memcpy(&v, buffer.bytes.data(), 8);
            *target = Value{v};
        } else if (!parameters[buffer.argument].by_val) {
            std::int32_t whole = 0;
            const std::size_t size = buffer.type == ExternalType::Long   ? 4U
                                     : buffer.type == ExternalType::Byte ? 1U
                                                                         : 2U;
            std::memcpy(&whole, buffer.bytes.data(), size);
            if (buffer.type == ExternalType::Integer) {
                *target = Value{static_cast<Int16>(whole)};
            } else if (buffer.type == ExternalType::Byte) {
                *target = Value{static_cast<Byte>(whole)};
            } else if (buffer.type == ExternalType::Boolean) {
                *target = Value{static_cast<Int16>(whole) != 0};
            } else {
                *target = Value{static_cast<Integer>(whole)};
            }
        }
    }

    if (!definition.is_function) {
        return Value{Empty{}};
    }
    switch (definition.external_return) {
        case ExternalType::Single:
            return Value{static_cast<float>(outcome->real)};
        case ExternalType::Double:
            return Value{outcome->real};
        case ExternalType::Integer:
            return Value{static_cast<Int16>(raw)};
        case ExternalType::Byte:
            return Value{static_cast<Byte>(raw)};
        case ExternalType::Boolean:
            return Value{static_cast<std::int16_t>(raw) != 0};
        default:
            return Value{static_cast<Integer>(raw)};
    }
#else
    static_cast<void>(definition);
    static_cast<void>(arguments);
    static_cast<void>(offset);
    return std::nullopt;
#endif
}

}  // namespace wfc::detail
