#include "native_host.hpp"

#include "code_dll.hpp"
#include "library.hpp"
#include "native_call.hpp"
#include "native_library.hpp"

#include "../interpreter/native_engine.hpp"
#include "../interpreter/pds_screen.hpp"
#include "../old_windows.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <functional>
#include <iostream>
#include <memory>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <pthread.h>
#include <sys/mman.h>
#endif

#include "../interpreter/interpreter.hpp"
#include "../interpreter/member_call.hpp"
#include "../interpreter/program_context.hpp"

namespace wfc::compiler {

namespace {

// ----- Strings ----------------------------------------------------------
//
// A string handle points to a `RtString`; the null handle is the empty
// string. A literal of the generated image has the same layout with a
// reference count of -1 and is never freed or counted.

struct RtString final {
    std::int32_t refs;
    std::int32_t length;
    char data[1];
};

constexpr std::int32_t kOmitted = INT32_MIN;  // an omitted Mid length

[[nodiscard]] std::int32_t length_of(const RtString* text) {
    return text == nullptr ? 0 : text->length;
}

[[nodiscard]] std::string_view view_of(const RtString* text) {
    return text == nullptr
               ? std::string_view{}
               : std::string_view(text->data,
                                  static_cast<std::size_t>(text->length));
}

// A new string with a reference count of one; the empty string is null.
[[nodiscard]] RtString* make_string(const char* data, const std::size_t size) {
    if (size == 0U) {
        return nullptr;
    }
    auto* text = static_cast<RtString*>(
        std::malloc(offsetof(RtString, data) + size + 1U));
    if (text == nullptr) {
        std::cerr << "out of memory\n";
        std::exit(1);
    }
    text->refs = 1;
    text->length = static_cast<std::int32_t>(size);
    std::memcpy(text->data, data, size);
    text->data[size] = '\0';
    return text;
}

[[nodiscard]] RtString* make_string(const std::string_view text) {
    return make_string(text.data(), text.size());
}

RtString* retain(RtString* text) {
    if (text != nullptr && text->refs > 0) {
        ++text->refs;
    }
    return text;
}

void release(RtString* text) {
    if (text != nullptr && text->refs > 0 && --text->refs == 0) {
        std::free(text);
    }
}

// ----- The program ------------------------------------------------------

struct RtObject;
struct ClassRecord;
struct ThunkFrame;

// The error state: Err and the flag that generated code tests after every
// operation that can fail. `pending` points into the loaded image.
struct ErrorState final {
    std::int32_t* pending{};
    std::int32_t number{};
    std::string description;
    std::string source;
    std::string help_file;
    std::int32_t help_context{};
};

// The objects that listen to the events of an object (WithEvents): the
// handler of event E is the method prefix + E of the sink.
struct EventSink final {
    RtObject* sink;
    std::string prefix;
};

// Everything the services keep for one running program. A process has one,
// unless it loads ActiveX DLLs that share this runtime library (ADR-0015):
// then each DLL is a program of its own and `ProgramScope` says which one
// runs.
struct ClassShapes;

struct ProgramState final : wfc::detail::ProgramContext {
    // The column of the output line the next character lands in (a comma in
    // a Print moves to the next zone of 14 columns).
    int column = 0;
    bool engine_line_open = false;
    ErrorState error;
    // The debugger of the program (ADR-0013), or null.
    NativeDebugHook* debug = nullptr;
    std::unique_ptr<wfc::detail::NativeEngine> engine;
    // The Variant wrapper of each object that has crossed into the Variant
    // world.
    std::unordered_map<RtObject*, std::weak_ptr<wfc::detail::InstanceData>>
        wrappers;
    // The engine form behind each compiled form object: the form's own code
    // runs in a compiled object, but every other reference to the form (a
    // control's Container, Me passed on as a Variant) must be the one form
    // object, or `Is` tells two views of one form apart.
    std::unordered_map<RtObject*, std::weak_ptr<wfc::detail::InstanceData>>
        form_of;
    std::uint8_t* image_base = nullptr;
    std::unordered_map<RtObject*, std::vector<EventSink>> event_sinks;
    // The sinks that are still alive, for the events of objects of the
    // runtime.
    std::unordered_map<RtObject*, std::shared_ptr<bool>> sink_alive;
    ThunkFrame* thunk = nullptr;
    // The forms of the engine get their code from compiled classes.
    std::unordered_map<std::string, const ClassRecord*> class_records;
    // What the members of the classes take, read when it is first needed.
    std::unordered_map<const ClassRecord*, std::shared_ptr<const ClassShapes>>
        shapes;
    // The shapes of the AddressOf routines, and the object they run on.
    std::unordered_map<std::string, std::string> callback_shapes;
    RtObject* callbacks = nullptr;
    // An ActiveX DLL: the clients that listen to its objects.
    NativeLibrary::EventHook event_hook;
    // `Err` as a value, made when it is first asked for.
    std::shared_ptr<wfc::detail::InstanceData> err_object;
};

// The program of the process itself; current until a DLL's code runs.
struct MainProgram final {
    MainProgram() { wfc::detail::g_program = &state; }
    ProgramState state;
} g_main_program;

[[nodiscard]] ProgramState& program() {
    return *static_cast<ProgramState*>(wfc::detail::g_program);
}

// ----- The services, in the order of `ir::Service` ----------------------

// The output of the interpreter (forms) comes in order with the program's own.
void flush_engine_output();
void end_engine_line();

void put(const char* text, const std::size_t length) {
    flush_engine_output();
    end_engine_line();
    if (wfc::detail::pds::active()) {
        // A PDS program that uses the text screen prints on it (ADR-0011):
        // each piece is a Print item, a line break ends the line.
        const std::string_view all(text, length);
        std::size_t start = 0;
        while (start <= all.size()) {
            const auto end = all.find(char{10}, start);
            const auto piece = all.substr(start, end == std::string_view::npos
                                                     ? std::string_view::npos
                                                     : end - start);
            if (!piece.empty()) {
                wfc::detail::pds::print_item(piece);
            }
            if (end == std::string_view::npos) {
                break;
            }
            wfc::detail::pds::new_line();
            start = end + 1U;
        }
        return;
    }
    std::cout.write(text, static_cast<std::streamsize>(length));
    for (std::size_t i = 0; i < length; ++i) {
        program().column = text[i] == '\n' ? 0 : program().column + 1;
    }
}

void put(const std::string& text) {
    put(text.data(), text.size());
}

void print_number(const std::int32_t value) {
    // VB6 prints a number with a sign position and a trailing space.
    put(std::string(value >= 0 ? " " : "") + std::to_string(value) + ' ');
}

void print_boolean(const std::int32_t value) {
    put(std::string(value != 0 ? "True" : "False"));
}

void print_text(const char* text, const std::int32_t length) {
    put(text, static_cast<std::size_t>(length));
}

void print_newline() {
    put("\n", 1U);
}

// Tab(n): to column n (a new line first when the column has passed).
void print_tab(const std::int32_t column) {
    if (wfc::detail::pds::active()) {
        flush_engine_output();
        wfc::detail::pds::tab(static_cast<int>(column));
        return;
    }
    const auto at = static_cast<std::int32_t>(program().column) + 1;
    if (column < at) {
        put("\n", 1U);
        put(std::string(static_cast<std::size_t>(column > 1 ? column - 1 : 0),
                        ' '));
    } else {
        put(std::string(static_cast<std::size_t>(column - at), ' '));
    }
}

void print_spc(const std::int32_t count) {
    if (wfc::detail::pds::active()) {
        flush_engine_output();
        wfc::detail::pds::spc(static_cast<int>(count));
        return;
    }
    if (count > 0) {
        put(std::string(static_cast<std::size_t>(count), ' '));
    }
}

void print_zone() {
    if (wfc::detail::pds::active()) {
        flush_engine_output();
        wfc::detail::pds::comma();
        return;
    }
    put(std::string(static_cast<std::size_t>(14 - program().column % 14), ' '));
}

[[nodiscard]] std::string standard_error_text(const std::int32_t number) {
    if (number < 0) {
        // An HRESULT: the text Windows has for it follows.
        const std::string text =
            wfc::detail::system_error_text(static_cast<std::uint32_t>(number));
        return text.empty() ? "Automation error" : "Automation error\n" + text;
    }
    switch (number) {
#define WFC_ERROR_TEXT(code, text) \
    case code:                     \
        return text;
#include "../interpreter/error_texts.inc"
#undef WFC_ERROR_TEXT
        default:
            return "Application-defined or object-defined error";
    }
}

// Records a run-time error and marks it pending. The caller returns at once;
// generated code sees the flag and goes to the procedure's handler.
void raise_error(const std::int32_t number) {
    program().error.number = number;
    program().error.description = standard_error_text(number);
    program().error.source = program().name;
    program().error.help_file.clear();
    program().error.help_context = 0;
    if (program().error.pending != nullptr) {
        *program().error.pending = 1;
    }
    if (program().debug != nullptr) {
        program().debug->error_raised(number, program().error.description);
    }
}

[[nodiscard]] bool error_pending() {
    return program().error.pending != nullptr && *program().error.pending != 0;
}

void finish_output();

[[noreturn]] void end_program() {
    finish_output();
    std::exit(0);
}

// `Stop`: the debugger breaks there; without one the program ends, as in
// the interpreter.
void stop_statement() {
    if (program().debug != nullptr) {
        program().debug->statement_break(false);
        return;
    }
    if (program().library) {
        return;  // a DLL does not end the program that uses it
    }
    end_program();
}

// A False `Debug.Assert`: only a debugger takes note.
void assertion_failed() {
    if (program().debug != nullptr) {
        program().debug->statement_break(true);
    }
}

void print_string(const RtString* text) {
    const auto content = view_of(text);
    put(content.data(), content.size());
}

RtString* string_concat(const RtString* a, const RtString* b) {
    if (length_of(a) == 0) {
        return retain(const_cast<RtString*>(b));
    }
    if (length_of(b) == 0) {
        return retain(const_cast<RtString*>(a));
    }
    std::string joined(view_of(a));
    joined += view_of(b);
    // `ChrB$(65) & ChrB$(0)`: two lone bytes that now touch are one
    // character ("A"), as in the interpreter.
    wfc::detail::merge_byte_halves(joined,
                                   static_cast<std::size_t>(length_of(a)));
    return make_string(joined);
}

// A fixed-length String: the text cut or padded with blanks to its length.
RtString* string_fixed(const RtString* text, const std::int32_t length);

void trace_call(const RtString* name) {
    std::fputs(std::string(view_of(name)).c_str(), stderr);
    std::fputc(10, stderr);
}

void string_assign(RtString** variable, RtString* value) {
    retain(value);
    release(*variable);
    *variable = value;
}

void string_release(RtString* text) {
    release(text);
}

void string_addref(RtString* text) {
    static_cast<void>(retain(text));
}

// Strings are UTF-8; Visual Basic counts and cuts them in UTF-16 units. ASCII
// text takes the quick paths here; anything else goes to the interpreter's own
// functions (defined with the Variants).
[[nodiscard]] bool all_ascii(const std::string_view text) {
    return std::all_of(text.begin(), text.end(), [](const char c) {
        return static_cast<unsigned char>(c) < 0x80U;
    });
}

RtString* via_engine_text(std::string_view function,
                          std::vector<wfc::detail::Value> arguments);
std::int32_t via_engine_long(std::string_view function,
                             std::vector<wfc::detail::Value> arguments);

[[nodiscard]] wfc::detail::Value text_value(const RtString* text) {
    return wfc::detail::Value{std::string(view_of(text))};
}

[[nodiscard]] wfc::detail::Value long_value(const std::int32_t number) {
    return wfc::detail::Value{static_cast<wfc::detail::Integer>(number)};
}

std::int32_t string_length(const RtString* text) {
    if (!all_ascii(view_of(text))) {
        return via_engine_long("len", {text_value(text)});
    }
    return length_of(text);
}

std::int32_t string_compare(const RtString* a, const RtString* b) {
    const auto left = view_of(a);
    const auto right = view_of(b);
    const int order = left.compare(right);
    return order < 0 ? -1 : (order > 0 ? 1 : 0);
}

[[nodiscard]] wfc::detail::NativeEngine& engine();

std::int32_t string_like(const RtString* text, const RtString* pattern) {
    // A list must be closed and a range go up (measured: error 93, for any
    // text but an empty one).
    if (length_of(text) != 0 && !wfc::detail::NativeEngine::like_pattern_valid(
                                    std::string(view_of(pattern)))) {
        raise_error(93);
        return 0;
    }
    return wfc::detail::NativeEngine::like(std::string(view_of(text)),
                                           std::string(view_of(pattern)),
                                           engine().text_compare())
               ? -1
               : 0;
}

// `String * n`: cut or padded to n UTF-16 units.
RtString* string_fixed(const RtString* text, const std::int32_t length) {
    if (all_ascii(view_of(text))) {
        std::string result(view_of(text));
        result.resize(static_cast<std::size_t>(length), ' ');
        return make_string(result);
    }
    const auto units = string_length(text);
    if (units >= length) {
        RtString* cut =
            via_engine_text("left", {text_value(text), long_value(length)});
        return cut;
    }
    std::string result(view_of(text));
    result.append(static_cast<std::size_t>(length - units), ' ');
    return make_string(result);
}

// Mid(variable, start[, length]) = text
void string_mid_assign(RtString** variable, const std::int32_t start,
                       const std::int32_t length, const RtString* text) {
    const bool whole = length == std::numeric_limits<std::int32_t>::min();
    if (start < 1 || start > string_length(*variable) ||
        (length < 0 && !whole)) {
        raise_error(5);
        return;
    }
    if (!all_ascii(view_of(*variable)) || !all_ascii(view_of(text))) {
        // UTF-16 units: the pieces are cut by the interpreter's functions.
        const auto target_units = string_length(*variable);
        auto count = std::min(string_length(text), target_units - (start - 1));
        if (length >= 0) {
            count = std::min(count, length);
        }
        RtString* head = via_engine_text(
            "left", {text_value(*variable), long_value(start - 1)});
        RtString* piece =
            via_engine_text("left", {text_value(text), long_value(count)});
        RtString* tail = via_engine_text(
            "mid", {text_value(*variable), long_value(start + count)});
        std::string joined(view_of(head));
        joined.append(view_of(piece));
        joined.append(view_of(tail));
        release(head);
        release(piece);
        release(tail);
        RtString* replaced = make_string(joined);
        release(*variable);
        *variable = replaced;
        return;
    }
    std::string target(view_of(*variable));
    const auto begin = static_cast<std::size_t>(start - 1);
    if (begin >= target.size()) {
        return;
    }
    std::size_t count = std::min<std::size_t>(
        static_cast<std::size_t>(length_of(text)), target.size() - begin);
    if (length >= 0) {
        count = std::min(count, static_cast<std::size_t>(length));
    }
    target.replace(begin, count, view_of(text).substr(0, count));
    RtString* replaced = make_string(target);
    release(*variable);
    *variable = replaced;
}

RtString* string_left(RtString* text, const std::int32_t count) {
    if (!all_ascii(view_of(text))) {
        return via_engine_text("left", {text_value(text), long_value(count)});
    }
    if (count < 0) {
        raise_error(5);
        return nullptr;
    }
    if (count >= length_of(text)) {
        return retain(text);
    }
    return make_string(text->data, static_cast<std::size_t>(count));
}

RtString* string_right(RtString* text, const std::int32_t count) {
    if (!all_ascii(view_of(text))) {
        return via_engine_text("right", {text_value(text), long_value(count)});
    }
    if (count < 0) {
        raise_error(5);
        return nullptr;
    }
    if (count >= length_of(text)) {
        return retain(text);
    }
    return make_string(text->data + (text->length - count),
                       static_cast<std::size_t>(count));
}

RtString* string_mid(RtString* text, const std::int32_t start,
                     const std::int32_t count) {
    if (!all_ascii(view_of(text))) {
        std::vector<wfc::detail::Value> arguments{text_value(text),
                                                  long_value(start)};
        if (count != kOmitted) {
            arguments.push_back(long_value(count));
        }
        return via_engine_text("mid", std::move(arguments));
    }
    if (start < 1 || (count < 0 && count != kOmitted)) {
        raise_error(5);
        return nullptr;
    }
    if (start > length_of(text)) {
        return nullptr;
    }
    const auto rest = static_cast<std::size_t>(text->length - (start - 1));
    const auto wanted = count == kOmitted
                            ? rest
                            : std::min(rest, static_cast<std::size_t>(count));
    if (start == 1 && wanted == static_cast<std::size_t>(text->length)) {
        return retain(text);
    }
    return make_string(text->data + (start - 1), wanted);
}

[[nodiscard]] char to_upper(const char c) {
    return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
}

[[nodiscard]] char to_lower(const char c) {
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

RtString* string_upper(const RtString* text) {
    if (!all_ascii(view_of(text))) {
        return via_engine_text("ucase", {text_value(text)});
    }
    std::string result(view_of(text));
    std::transform(result.begin(), result.end(), result.begin(), to_upper);
    return make_string(result);
}

RtString* string_lower(const RtString* text) {
    if (!all_ascii(view_of(text))) {
        return via_engine_text("lcase", {text_value(text)});
    }
    std::string result(view_of(text));
    std::transform(result.begin(), result.end(), result.begin(), to_lower);
    return make_string(result);
}

RtString* string_trim(const RtString* text) {
    auto content = view_of(text);
    while (!content.empty() && content.front() == ' ') {
        content.remove_prefix(1);
    }
    while (!content.empty() && content.back() == ' ') {
        content.remove_suffix(1);
    }
    return make_string(content);
}

RtString* string_ltrim(const RtString* text) {
    auto content = view_of(text);
    while (!content.empty() && content.front() == ' ') {
        content.remove_prefix(1);
    }
    return make_string(content);
}

RtString* string_rtrim(const RtString* text) {
    auto content = view_of(text);
    while (!content.empty() && content.back() == ' ') {
        content.remove_suffix(1);
    }
    return make_string(content);
}

RtString* string_chr(const std::int32_t code) {
    if (code > 127 && code <= 255) {
        return via_engine_text("chr", {long_value(code)});
    }
    if (code < 0 || code > 255) {
        raise_error(5);
        return nullptr;
    }
    const char c = static_cast<char>(code);
    return make_string(&c, 1U);
}

std::int32_t string_asc(const RtString* text) {
    if (length_of(text) == 0) {
        raise_error(5);
        return 0;
    }
    if (static_cast<unsigned char>(text->data[0]) >= 0x80U) {
        return via_engine_long("asc", {text_value(text)});
    }
    return static_cast<unsigned char>(text->data[0]);
}

RtString* string_from_number(const std::int32_t value) {
    const auto digits = std::to_string(value);
    return make_string(value >= 0 ? " " + digits : digits);
}

RtString* string_from_integer(const std::int32_t value) {
    return make_string(std::to_string(value));
}

RtString* string_from_boolean(const std::int32_t value) {
    return make_string(value != 0 ? "True" : "False");
}

std::int32_t string_instr(const std::int32_t start, const RtString* text,
                          const RtString* pattern) {
    // Measured (argument probe): an empty text gives 0 and an empty pattern
    // gives the start, whatever the start; only then is a start below 1
    // refused.
    if (length_of(text) == 0) {
        return 0;
    }
    if (length_of(pattern) == 0) {
        return start;
    }
    if (start < 1) {
        raise_error(5);
        return 0;
    }
    if (!all_ascii(view_of(text)) || !all_ascii(view_of(pattern))) {
        // The plain call is the one of a module that compares as Binary.
        const bool program_mode = engine().text_compare();
        engine().set_text_compare(false);
        const auto found = via_engine_long(
            "instr",
            {long_value(start), text_value(text), text_value(pattern)});
        engine().set_text_compare(program_mode);
        return found;
    }
    const auto content = view_of(text);
    if (static_cast<std::size_t>(start) > content.size()) {
        return 0;
    }
    const auto at =
        content.find(view_of(pattern), static_cast<std::size_t>(start - 1));
    return at == std::string_view::npos ? 0 : static_cast<std::int32_t>(at) + 1;
}

RtString* string_space(const std::int32_t count) {
    if (count < 0) {
        raise_error(5);
        return nullptr;
    }
    return make_string(std::string(static_cast<std::size_t>(count), ' '));
}

// VB6 writes a Double with 15 significant digits and a Single with 7.
[[nodiscard]] std::string format_float(const double value, const int digits) {
    return wfc::detail::float_text(value, digits);
}

void print_double(const double value, const std::int32_t digits) {
    // A sign position before the number and a trailing space.
    put(std::string(value >= 0 ? " " : "") + format_float(value, digits) + ' ');
}

RtString* string_from_double(const double value, const std::int32_t digits,
                             const std::int32_t sign_space) {
    auto text = format_float(value, digits);
    if (sign_space != 0) {
        // Str writes no 0 before the point: " .5", "-.4" (measured).
        const std::size_t zero = text.starts_with("-0.") ? 1U : 0U;
        if (text.compare(zero, 2, "0.") == 0) {
            text.erase(zero, 1);
        }
    }
    return make_string(sign_space != 0 && value >= 0 ? " " + text : text);
}

std::int32_t double_to_long(const double value) {
    const double rounded = std::nearbyint(value);  // to even, as CInt and CLng
    if (!(rounded >= -2147483648.0 && rounded <= 2147483647.0)) {
        raise_error(6);
        return 0;
    }
    return static_cast<std::int32_t>(rounded);
}

double math_function(const std::int32_t which, const double value) {
    switch (static_cast<ir::MathFunction>(which)) {
        case ir::MathFunction::square_root:
            if (value < 0) {
                raise_error(5);
                return 0;
            }
            return std::sqrt(value);
        case ir::MathFunction::sine:
            return std::sin(value);
        case ir::MathFunction::cosine:
            return std::cos(value);
        case ir::MathFunction::tangent:
            return std::tan(value);
        case ir::MathFunction::arctangent:
            return std::atan(value);
        case ir::MathFunction::logarithm:
            if (value <= 0) {
                raise_error(5);
                return 0;
            }
            return std::log(value);
        case ir::MathFunction::exponential: {
            const double result = std::exp(value);
            if (std::isinf(result)) {
                raise_error(6);
                return 0;
            }
            // Measured: an underflow to a subnormal number is 0 (Exp(-745)).
            return std::fpclassify(result) == FP_SUBNORMAL ? 0.0 : result;
        }
        case ir::MathFunction::floor:
            return std::floor(value);
        case ir::MathFunction::truncate:
            return std::trunc(value);
        case ir::MathFunction::absolute:
            return std::fabs(value);
    }
    return value;
}

double double_power(const double base, const double exponent) {
    // Measured under VB6: zero to a negative power and a negative number to a
    // fraction are error 5, an overflow is error 6.
    if ((base == 0.0 && exponent < 0.0) ||
        (base < 0.0 && exponent != std::trunc(exponent))) {
        raise_error(5);
        return 0.0;
    }
    const double result = std::pow(base, exponent);
    if (!std::isfinite(result)) {
        raise_error(6);
        return 0.0;
    }
    return result;
}

std::int32_t double_sign(const double value) {
    return value > 0 ? 1 : (value < 0 ? -1 : 0);
}

// ----- Arrays -------------------------------------------------------------
//
// An array handle points to a `RtArray`; elements follow the header. Kind 0
// holds 32-bit integers (Boolean, Integer, Long), kind 1 doubles and kind 2
// string handles (released with the array). The null handle is an array that
// has not been dimensioned.

struct RtBound final {
    std::int32_t lower;
    std::int32_t upper;
};

struct RtArray final {
    std::int32_t kind;
    std::int32_t dims;
    std::int32_t fixed;  // 1, or 2 for one that lies in a record
    std::int32_t count;
    RtBound bounds[3];
    std::int32_t size;  // bytes per element
    // What a new element is: the length of a `String * n` (kind 2), or the
    // type of a kind 4 that is no Variant (see `typed_zero`).
    std::int32_t element;
    const std::int32_t* strings;  // kind 3: a count, then the String offsets
};

constexpr std::int32_t kInRecord = 2;
static_assert(sizeof(RtArray) <= ir::kInlineArrayHeader);

[[nodiscard]] std::size_t element_size(const RtArray* array) {
    return static_cast<std::size_t>(array->size);
}

[[nodiscard]] char* data_of(RtArray* array) {
    return reinterpret_cast<char*>(array) + sizeof(RtArray);
}

// A string element occupies eight bytes on every architecture (the generated
// code uses 8-byte cells), whatever the size of a pointer.
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4324)  // padded to eight bytes on purpose
#endif
struct alignas(8) HandleCell final {
    RtString* handle;
};
#ifdef _MSC_VER
#pragma warning(pop)
#endif

struct RtVariant;
struct RtObject;
void variant_release(RtVariant* handle);
void object_release(RtObject* object);

RtVariant* variant_retain(RtVariant* handle);
void object_addref(RtObject* object);
RtArray* array_clone(const RtArray* source);
void array_release(RtArray* array);

[[nodiscard]] RtVariant* typed_zero(std::int32_t kind);

// Element i of an array of Variants or objects. A cell is 8 bytes wide, also
// where a pointer has 4.
[[nodiscard]] void*& object_cell(RtArray* array, const std::int32_t i) {
    return *reinterpret_cast<void**>(data_of(array) +
                                     static_cast<std::size_t>(i) * 8U);
}

// New elements of fixed-length Strings are blanks, those of dates, Currency
// and Decimal a zero of the type.
void fill_new_elements(RtArray* array) {
    if (array->element <= 0) {
        return;
    }
    if (array->kind == 2) {
        const std::string start(static_cast<std::size_t>(array->element), '\0');
        auto* cells = reinterpret_cast<HandleCell*>(data_of(array));
        for (std::int32_t i = 0; i < array->count; ++i) {
            cells[i].handle = make_string(start);
        }
    } else if (array->kind == 4) {
        for (std::int32_t i = 0; i < array->count; ++i) {
            *reinterpret_cast<RtVariant**>(data_of(array) +
                                           static_cast<std::size_t>(i) * 8U) =
                variant_retain(typed_zero(array->element));
        }
    }
}

// After a copy of the bytes of an array: its handles are shared.
void array_retain_elements(RtArray* array) {
    if (array->kind == 3 && array->strings != nullptr) {
        for (std::int32_t i = 0; i < array->count; ++i) {
            char* base =
                data_of(array) + static_cast<std::size_t>(i) *
                                     static_cast<std::size_t>(array->size);
            for (std::int32_t k = 0; k < array->strings[0]; ++k) {
                const std::int32_t where = array->strings[1 + k];
                if ((where & 0x40000000) != 0) {
                    auto** handle = reinterpret_cast<RtVariant**>(
                        base + (where & ~0x60000000));
                    variant_retain(*handle);
                    continue;
                }
                if ((where & 0x20000000) != 0) {
                    // An array inside a record: the copy has an array of its
                    // own.
                    auto** handle = reinterpret_cast<RtArray**>(
                        base + (where & ~0x60000000));
                    *handle = array_clone(*handle);
                    continue;
                }
                auto** handle = reinterpret_cast<RtString**>(base + where);
                retain(*handle);
            }
        }
    } else if (array->kind == 2) {
        auto* cells = reinterpret_cast<HandleCell*>(data_of(array));
        for (std::int32_t i = 0; i < array->count; ++i) {
            retain(cells[i].handle);
        }
    } else if (array->kind == 4 || array->kind == 5) {
        for (std::int32_t i = 0; i < array->count; ++i) {
            void*& cell = object_cell(array, i);
            if (array->kind == 4) {
                variant_retain(static_cast<RtVariant*>(cell));
            } else {
                object_addref(static_cast<RtObject*>(cell));
            }
        }
    }
}

void release_elements(RtArray* array) {
    if (array->kind == 3 && array->strings != nullptr) {
        for (std::int32_t i = 0; i < array->count; ++i) {
            char* base =
                data_of(array) + static_cast<std::size_t>(i) *
                                     static_cast<std::size_t>(array->size);
            for (std::int32_t k = 0; k < array->strings[0]; ++k) {
                const std::int32_t where = array->strings[1 + k];
                if ((where & 0x40000000) != 0) {
                    auto** handle = reinterpret_cast<RtVariant**>(
                        base + (where & ~0x60000000));
                    variant_release(*handle);
                    *handle = nullptr;
                    continue;
                }
                if ((where & 0x20000000) != 0) {
                    auto** handle = reinterpret_cast<RtArray**>(
                        base + (where & ~0x60000000));
                    array_release(*handle);
                    *handle = nullptr;
                    continue;
                }
                auto** handle = reinterpret_cast<RtString**>(base + where);
                release(*handle);
                *handle = nullptr;
            }
        }
    } else if (array->kind == 2) {
        auto* cells = reinterpret_cast<HandleCell*>(data_of(array));
        for (std::int32_t i = 0; i < array->count; ++i) {
            release(cells[i].handle);
            cells[i].handle = nullptr;
        }
    } else if (array->kind == 4 || array->kind == 5) {
        for (std::int32_t i = 0; i < array->count; ++i) {
            void*& cell = object_cell(array, i);
            if (array->kind == 4) {
                variant_release(static_cast<RtVariant*>(cell));
            } else {
                object_release(static_cast<RtObject*>(cell));
            }
            cell = nullptr;
        }
    }
}

void array_retain_elements(RtArray* array);
void array_release(RtArray* array);

// A copy of an array (its handles are shared, arrays inside records copied).
RtArray* array_clone(const RtArray* source) {
    if (source == nullptr) {
        return nullptr;
    }
    const std::size_t bytes =
        sizeof(RtArray) + static_cast<std::size_t>(source->count) *
                              static_cast<std::size_t>(source->size);
    auto* copy = static_cast<RtArray*>(std::malloc(bytes));
    if (copy == nullptr) {
        raise_error(7);
        return nullptr;
    }
    std::memcpy(copy, source, bytes);
    copy->fixed = source->fixed != 0 ? 1 : 0;
    array_retain_elements(copy);
    return copy;
}

// `target = source` for arrays: the target becomes a copy.
void array_assign(RtArray** variable, RtArray* source) {
    if (source == nullptr) {
        array_release(*variable);
        *variable = nullptr;
        return;
    }
    if (*variable == source) {
        return;
    }
    const std::size_t bytes =
        sizeof(RtArray) + static_cast<std::size_t>(source->count) *
                              static_cast<std::size_t>(source->size);
    auto* copy = static_cast<RtArray*>(std::malloc(bytes));
    if (copy == nullptr) {
        raise_error(7);
        return;
    }
    std::memcpy(copy, source, bytes);
    // The target keeps being fixed-size or dynamic.
    copy->fixed = *variable != nullptr && (*variable)->fixed != 0 ? 1 : 0;
    array_retain_elements(copy);
    array_release(*variable);
    *variable = copy;
}

void array_release(RtArray* array) {
    if (array != nullptr && array->fixed != kInRecord) {
        release_elements(array);
        std::free(array);
    }
}

void array_redim(RtArray** variable, const std::int32_t flags,
                 const std::int32_t dims, const std::int64_t* bounds,
                 const std::int32_t preserve, const std::int32_t record_size,
                 const std::int32_t* record_strings) {
    const std::int32_t kind = flags & 0xFF;
    if (dims < 1 || dims > 3) {
        raise_error(9);
        return;
    }
    RtArray header{};
    header.kind = kind;
    header.dims = dims;
    header.fixed = (flags >> 8) & 1;
    header.size = kind == 0 ? 4 : (kind == 3 ? record_size : 8);
    header.element = flags >> 16;
    const bool empty_allowed = (flags & 0x200) != 0;
    header.strings = kind == 3 ? record_strings : nullptr;
    std::int64_t count = 1;
    for (std::int32_t k = 0; k < dims; ++k) {
        const auto lower = static_cast<std::int32_t>(bounds[2 * k]);
        const auto upper = static_cast<std::int32_t>(bounds[2 * k + 1]);
        if (upper < lower && !(empty_allowed && upper == lower - 1)) {
            raise_error(9);
            return;
        }
        header.bounds[k] = RtBound{lower, upper};
        count *= static_cast<std::int64_t>(upper) - lower + 1;
        if (count > (1LL << 28)) {
            raise_error(7);
            return;
        }
    }
    header.count = static_cast<std::int32_t>(count);
    if (*variable != nullptr && (*variable)->fixed != 0 && header.fixed == 0) {
        raise_error(10);
        return;
    }
    if (preserve != 0 && *variable != nullptr) {
        // Only the upper bound of the last dimension may change.
        if ((*variable)->dims != dims || (*variable)->bounds[dims - 1].lower !=
                                             header.bounds[dims - 1].lower) {
            raise_error(9);
            return;
        }
        for (std::int32_t k = 0; k + 1 < dims; ++k) {
            if ((*variable)->bounds[k].lower != header.bounds[k].lower ||
                (*variable)->bounds[k].upper != header.bounds[k].upper) {
                raise_error(9);
                return;
            }
        }
    }
    auto* array = static_cast<RtArray*>(std::calloc(
        1, sizeof(RtArray) + static_cast<std::size_t>(count) *
                                 static_cast<std::size_t>(header.size)));
    if (array == nullptr) {
        raise_error(7);
        return;
    }
    *array = header;
    fill_new_elements(array);
    RtArray* old = *variable;
    if (preserve != 0 && old != nullptr && old->dims == dims &&
        old->kind == kind) {
        // Elements that exist in both keep their values.
        const std::size_t size = static_cast<std::size_t>(header.size);
        for (std::int32_t at = 0; at < old->count; ++at) {
            std::int32_t index[3] = {0, 0, 0};
            std::int32_t rest = at;
            for (std::int32_t k = dims - 1; k >= 0; --k) {
                const std::int32_t extent =
                    old->bounds[k].upper - old->bounds[k].lower + 1;
                index[k] = old->bounds[k].lower + rest % extent;
                rest /= extent;
            }
            std::int64_t target = 0;
            bool inside = true;
            for (std::int32_t k = 0; k < dims; ++k) {
                if (index[k] < header.bounds[k].lower ||
                    index[k] > header.bounds[k].upper) {
                    inside = false;
                    break;
                }
                target =
                    target *
                        (static_cast<std::int64_t>(header.bounds[k].upper) -
                         header.bounds[k].lower + 1) +
                    (index[k] - header.bounds[k].lower);
            }
            if (inside) {
                char* from = data_of(old) + static_cast<std::size_t>(at) * size;
                char* to =
                    data_of(array) + static_cast<std::size_t>(target) * size;
                if (kind == 2) {
                    release(reinterpret_cast<HandleCell*>(to)->handle);
                } else if (kind == 4) {
                    variant_release(*reinterpret_cast<RtVariant**>(to));
                }
                std::memcpy(to, from, size);
                if (kind == 2 || kind == 4 || kind == 5) {
                    std::memset(from, 0, size);  // the handle moved
                } else if (kind == 3 && old->strings != nullptr) {
                    for (std::int32_t k = 0; k < old->strings[0]; ++k) {
                        std::memset(from + (old->strings[1 + k] & ~0x60000000),
                                    0, 8U);
                    }
                }
            }
        }
    }
    array_release(old);
    *variable = array;
}

// An array of fixed size in a record: its header is written before the
// elements, where the record has room for it, each time the whole array is
// used (a copy of the record need not copy it). Elements that were never set
// get what `fill_new_elements` gives.
RtArray* array_in_place(char* first, const std::int32_t flags,
                        const std::int32_t lower, const std::int32_t count,
                        const std::int32_t record_size,
                        const std::int32_t* record_strings) {
    auto* array = reinterpret_cast<RtArray*>(first - sizeof(RtArray));
    RtArray header{};
    header.kind = flags & 0xFF;
    header.dims = 1;
    header.fixed = kInRecord;
    header.count = count;
    header.bounds[0] = RtBound{lower, lower + count - 1};
    header.size = header.kind == 0 ? 4 : header.kind == 3 ? record_size : 8;
    header.element = flags >> 16;
    header.strings = header.kind == 3 ? record_strings : nullptr;
    *array = header;
    if (header.element > 0) {
        for (std::int32_t i = 0; i < count; ++i) {
            void*& cell = object_cell(array, i);
            if (cell != nullptr) {
                continue;
            }
            if (header.kind == 2) {
                cell = make_string(std::string(
                    static_cast<std::size_t>(header.element), '\0'));
            } else if (header.kind == 4) {
                cell = variant_retain(typed_zero(header.element));
            }
        }
    }
    return array;
}

// The offset of an index inside a dimension, or -1 after raising error 9.
[[nodiscard]] std::int64_t offset_in(const RtArray* array, const std::int32_t k,
                                     const std::int32_t index) {
    const auto& bound = array->bounds[k];
    if (index < bound.lower || index > bound.upper) {
        raise_error(9);
        return -1;
    }
    return static_cast<std::int64_t>(index) - bound.lower;
}

[[nodiscard]] std::int64_t extent_of(const RtArray* array,
                                     const std::int32_t k) {
    return static_cast<std::int64_t>(array->bounds[k].upper) -
           array->bounds[k].lower + 1;
}

[[nodiscard]] bool has_dims(const RtArray* array, const std::int32_t dims) {
    if (array == nullptr || array->dims != dims) {
        raise_error(9);
        return false;
    }
    return true;
}

[[nodiscard]] void* element_at(RtArray* array, const std::int64_t at) {
    return at < 0 ? nullptr
                  : data_of(array) +
                        static_cast<std::size_t>(at) * element_size(array);
}

void* array_element1(RtArray* array, const std::int32_t i) {
    if (!has_dims(array, 1)) {
        return nullptr;
    }
    return element_at(array, offset_in(array, 0, i));
}

void* array_element2(RtArray* array, const std::int32_t i,
                     const std::int32_t j) {
    if (!has_dims(array, 2)) {
        return nullptr;
    }
    const auto a = offset_in(array, 0, i);
    const auto b = offset_in(array, 1, j);
    return element_at(array, a < 0 || b < 0 ? -1 : a * extent_of(array, 1) + b);
}

void* array_element3(RtArray* array, const std::int32_t i, const std::int32_t j,
                     const std::int32_t k) {
    if (!has_dims(array, 3)) {
        return nullptr;
    }
    const auto a = offset_in(array, 0, i);
    const auto b = offset_in(array, 1, j);
    const auto c = offset_in(array, 2, k);
    return element_at(
        array, a < 0 || b < 0 || c < 0
                   ? -1
                   : (a * extent_of(array, 1) + b) * extent_of(array, 2) + c);
}

std::int32_t array_bound(const RtArray* array, const std::int32_t dimension,
                         const std::int32_t which) {
    if (array == nullptr || dimension < 1 || dimension > array->dims) {
        raise_error(9);
        return 0;
    }
    const auto& bound = array->bounds[dimension - 1];
    return which == 0 ? bound.lower : bound.upper;
}

std::int32_t array_count(const RtArray* array) {
    return array == nullptr ? 0 : array->count;
}

void* array_flat_element(RtArray* array, const std::int32_t index) {
    if (array == nullptr || index < 0 || index >= array->count) {
        raise_error(9);
        return nullptr;
    }
    return element_at(array, index);
}

void array_erase(RtArray** variable) {
    RtArray* array = *variable;
    if (array == nullptr) {
        return;
    }
    if (array->fixed != 0) {
        release_elements(array);
        std::memset(
            data_of(array), 0,
            static_cast<std::size_t>(array->count) * element_size(array));
        fill_new_elements(array);
        return;
    }
    array_release(array);
    *variable = nullptr;
}

std::int32_t error_number() {
    return program().error.number;
}

RtString* error_description() {
    return make_string(program().error.description);
}

RtString* error_source() {
    return make_string(program().error.source);
}

void error_clear() {
    program().error.number = 0;
    program().error.description.clear();
    program().error.source.clear();
    program().error.help_file.clear();
    program().error.help_context = 0;
}

RtString* error_help_file() {
    return make_string(program().error.help_file);
}

std::int32_t error_help_context() {
    return program().error.help_context;
}

// `Err.Number = n` and the others. Each keeps what the others hold.
void error_assign(const std::int32_t field, const std::int32_t number,
                  const RtString* text) {
    switch (field) {
        case 0:
            if (number > 65535) {
                raise_error(5);
                return;
            }
            program().error.number = wfc::detail::raised_error_number(number);
            break;
        case 1:
            program().error.source = std::string(view_of(text));
            break;
        case 2:
            program().error.description = std::string(view_of(text));
            break;
        case 3:
            program().error.help_file = std::string(view_of(text));
            break;
        default:
            program().error.help_context = number;
            break;
    }
}

// Err.Raise number[, source[, description]]; 0 is no error to raise: 5.
void error_raise(const std::int32_t given, const RtString* source,
                 const RtString* description) {
    const std::int32_t number = wfc::detail::raised_error_number(given);
    if (given == 0 || given > 65535) {
        // Error 5 with what Err holds, not what was given.
        const auto held = program().error;
        raise_error(5);
        if (!held.description.empty()) {
            program().error.description = held.description;
        }
        if (!held.source.empty()) {
            program().error.source = held.source;
        }
        program().error.help_file = held.help_file;
        program().error.help_context = held.help_context;
        return;
    }
    if (number == 0) {
        return;  // 800A0000: no error
    }
    // What Err holds already stays where nothing is given.
    const auto held = program().error;
    raise_error(number);
    if (length_of(description) != 0) {
        program().error.description = std::string(view_of(description));
    } else if (!held.description.empty()) {
        program().error.description = held.description;
    }
    if (length_of(source) != 0) {
        program().error.source = std::string(view_of(source));
    } else if (!held.source.empty()) {
        program().error.source = held.source;
    }
}

// The help context that the compiler gives for the statement `Error`.
constexpr std::int32_t kErrorStatement = -2;

void error_raise_help(const std::int32_t number, const RtString* source,
                      const RtString* description, const RtString* help_file,
                      const std::int32_t help_context) {
    if (help_context == kErrorStatement) {
        // `Error number`: no HRESULT.
        raise_error(number < 1 || number > 65535 ? 5 : number);
        return;
    }
    if (number < 0 && help_context == -1) {
        // A class of WFC that raises an HRESULT as it is, like a server.
        raise_error(number);
        program().error.description = std::string(view_of(description));
        return;
    }
    error_raise(number, source, description);
    if (number == 0 || number > 65535) {
        return;
    }
    program().error.help_file = std::string(view_of(help_file));
    program().error.help_context = help_context;
}

// A handler took over: the error is no longer pending.
void error_acknowledge() {
    if (program().error.pending != nullptr) {
        *program().error.pending = 0;
    }
}

// ----- Variants (ADR-0009) ------------------------------------------------
//
// A Variant handle points to a `RtVariant`: a reference count and an
// interpreter `Value` that never changes after it is boxed. The null handle is
// Empty. The engine implements every operator and conversion.

struct RtVariant final {
    std::int32_t refs;
    wfc::detail::Value value;
};

[[nodiscard]] wfc::detail::NativeEngine& engine() {
    if (!program().engine) {
        program().engine = std::make_unique<wfc::detail::NativeEngine>();
    }
    return *program().engine;
}

// A program without a console (started from the desktop) shows the error that
// ends it in a message box, as VB6 programs do; stderr would lose it.
void show_error(const std::int32_t number, const std::string& description) {
#ifdef _WIN32
    const HANDLE stream = GetStdHandle(STD_ERROR_HANDLE);
    if (stream != nullptr && stream != INVALID_HANDLE_VALUE &&
        GetFileType(stream) != FILE_TYPE_UNKNOWN) {
        return;
    }
    const auto wide = [](const std::string& text) {
        std::wstring result(text.size() + 1, L'\0');
        const int size = MultiByteToWideChar(
            CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()),
            result.data(), static_cast<int>(result.size()));
        result.resize(static_cast<std::size_t>(std::max(size, 0)));
        return result;
    };
    std::wstring path(32768, L'\0');
    path.resize(GetModuleFileNameW(nullptr, path.data(),
                                   static_cast<DWORD>(path.size())));
    // The program's name without its folder and extension. (Not through
    // std::filesystem: Winelib's paths are narrow.)
    std::size_t first = 0;
    std::size_t last = path.size();
    for (std::size_t at = 0; at < path.size(); ++at) {
        if (path[at] == L'\\') {
            first = at + 1;
            last = path.size();
        } else if (path[at] == L'.') {
            last = at;
        }
    }
    const std::wstring title = path.substr(first, last - first);
    const std::wstring text = wide("Run-time error '" + std::to_string(number) +
                                   "':\n\n" + description);
    MessageBoxW(nullptr, text.c_str(), title.c_str(),
                MB_OK | MB_ICONERROR | MB_SETFOREGROUND);
#else
    static_cast<void>(number);
    static_cast<void>(description);
#endif
}

// The end of the program: what the interpreter printed, and its open line.
void finish_output() {
    flush_engine_output();
    if (program().engine_line_open) {
        std::cout.put(char{10});
        program().engine_line_open = false;
    }
    // The text screen of a PDS program, after the plain output (ADR-0011).
    if (const std::string screen = wfc::detail::pds::finish();
        !screen.empty()) {
        if (program().column != 0) {
            std::cout.put(char{10});
        }
        std::cout << screen << char{10};
        program().column = 0;
    }
    std::cout.flush();
}

void flush_engine_output() {
    if (!program().engine) {
        return;
    }
    bool open = false;
    const std::string text = program().engine->take_output(open);
    if (!text.empty()) {
        std::cout.write(text.data(), static_cast<std::streamsize>(text.size()));
        program().column = 0;
    }
    program().engine_line_open = open;
}

// The program prints after the interpreter left a line open: end it.
void end_engine_line() {
    if (program().engine_line_open && program().engine) {
        std::cout.put('\n');
        program().engine->close_output_line();
        program().engine_line_open = false;
        program().column = 0;
    }
}

[[nodiscard]] const wfc::detail::Value& value_of(const RtVariant* handle) {
    static const wfc::detail::Value empty{wfc::detail::Empty{}};
    return handle == nullptr ? empty : handle->value;
}

[[nodiscard]] RtVariant* box(wfc::detail::Value value) {
    if (std::holds_alternative<wfc::detail::Empty>(value)) {
        return nullptr;  // Empty is the null handle
    }
    return new RtVariant{1, std::move(value)};
}

RtVariant* variant_retain(RtVariant* handle) {
    if (handle != nullptr) {
        ++handle->refs;
    }
    return handle;
}

void variant_release(RtVariant* handle) {
    if (handle != nullptr && --handle->refs == 0) {
        if (program().engine &&
            std::holds_alternative<wfc::detail::ObjectInstance>(
                handle->value)) {
            program().engine->release(handle->value);
        }
        delete handle;
    }
}

// The zero of a Date (1), Currency (2) or Decimal (3); null for a Variant. The
// first reference is never given back.
RtVariant* typed_zero(const std::int32_t kind) {
    static RtVariant date{1, wfc::detail::DateValue{}};
    static RtVariant currency{1, wfc::detail::Currency{}};
    static RtVariant decimal{1, wfc::detail::Decimal{}};
    return kind == 1   ? &date
           : kind == 2 ? &currency
           : kind == 3 ? &decimal
                       : nullptr;
}

// What the procedure left in an element of its ParamArray.
RtVariant* rest_item(RtArray* array, const std::int32_t index) {
    if (array == nullptr || array->kind != 4 || index < 0 ||
        index >= array->count) {
        return nullptr;
    }
    return variant_retain(*reinterpret_cast<RtVariant**>(
        data_of(array) + static_cast<std::size_t>(index) * 8U));
}

// Makes the error of a call that failed the pending error: its source is the
// project unless it names one.
template <typename Failure>
void raise_failure(const Failure& failure) {
    raise_error(static_cast<std::int32_t>(failure.number));
    auto& error = program().error;
    error.description = failure.description;
    if (!failure.source.empty()) {
        error.source = failure.source;
    }
    error.help_file = failure.help_file;
    error.help_context = static_cast<std::int32_t>(failure.help_context);
}

// Makes an error of the engine the pending error.
void raise_engine_error(const wfc::detail::NativeError& problem) {
    raise_failure(problem);
}

// The same error for another caller.
template <typename To, typename From>
void pass_failure(To& to, const From& from) {
    to.number = from.number;
    to.description = from.description;
    to.source = from.source;
    to.help_file = from.help_file;
    to.help_context = from.help_context;
}

RtVariant* variant_from_long(const std::int32_t value) {
    return box(wfc::detail::Value{static_cast<wfc::detail::Integer>(value)});
}

RtVariant* variant_from_byte(const std::int32_t value) {
    return box(wfc::detail::Value{static_cast<wfc::detail::Byte>(value)});
}

RtVariant* variant_from_integer(const std::int32_t value) {
    return box(wfc::detail::Value{static_cast<wfc::detail::Int16>(value)});
}

RtVariant* variant_from_double(const double value) {
    return box(wfc::detail::Value{value});
}

RtVariant* variant_from_single(const double value) {
    return box(wfc::detail::Value{static_cast<float>(value)});
}

RtVariant* variant_from_string(const RtString* text) {
    return box(wfc::detail::Value{std::string(view_of(text))});
}

RtVariant* variant_from_boolean(const std::int32_t value) {
    return box(wfc::detail::Value{value != 0});
}

RtVariant* variant_null() {
    return box(wfc::detail::Value{wfc::detail::Null{}});
}

RtVariant* variant_let(RtVariant* value) {
    const auto& held = value_of(value);
    if (!std::holds_alternative<wfc::detail::ObjectInstance>(held) &&
        !std::holds_alternative<wfc::detail::Nothing>(held)) {
        return variant_retain(value);
    }
    wfc::detail::NativeError problem;
    auto taken = engine().let_value(held, problem);
    if (!taken.has_value()) {
        raise_engine_error(problem);
        return nullptr;
    }
    return box(std::move(*taken));
}

// Puts a value in the default member of the object that a variable holds, as
// an assignment without Set does.
[[nodiscard]] bool let_default(const wfc::detail::Value& object,
                               const wfc::detail::Value& value,
                               wfc::detail::NativeError& problem) {
    if (std::holds_alternative<wfc::detail::ObjectInstance>(object)) {
        return engine()
            .late_member(object, {}, wfc::detail::kCallLet, {}, &value, problem)
            .has_value();
    }
    problem.number = 91;
    problem.description = standard_error_text(91);
    return false;
}

[[nodiscard]] bool is_object_value(const wfc::detail::Value& value) {
    return std::holds_alternative<wfc::detail::ObjectInstance>(value) ||
           std::holds_alternative<wfc::detail::Nothing>(value);
}

RtVariant* variant_take_back(RtVariant* before, RtVariant* after) {
    if (is_object_value(value_of(after))) {
        return variant_retain(after);
    }
    wfc::detail::NativeError problem;
    if (!let_default(value_of(before), value_of(after), problem)) {
        raise_engine_error(problem);
        return nullptr;
    }
    return variant_retain(before);
}

void variant_let_default(RtVariant* object, RtVariant* value) {
    // The member can give the variable another object.
    variant_retain(object);
    wfc::detail::NativeError problem;
    if (!let_default(value_of(object), value_of(value), problem)) {
        raise_engine_error(problem);
    }
    variant_release(object);
}

RtVariant* variant_set(RtVariant* value, const std::int32_t number) {
    const auto& held = value_of(value);
    if (std::holds_alternative<wfc::detail::ObjectInstance>(held) ||
        std::holds_alternative<wfc::detail::Nothing>(held)) {
        return variant_retain(value);
    }
    raise_error(number);
    return nullptr;
}

void variant_assign(RtVariant** variable, RtVariant* value) {
    variant_retain(value);
    variant_release(*variable);
    *variable = value;
}

void variant_addref(RtVariant* handle) {
    static_cast<void>(variant_retain(handle));
}

RtVariant* variant_binary(const std::int32_t op, const RtVariant* a,
                          const RtVariant* b) {
    static const char* const names[] = {
        "+", "-", "*",  "/",  "\\",  "mod", "&",   "^",   "=",   "<>",
        "<", ">", "<=", ">=", "and", "or",  "xor", "eqv", "imp", "like"};
    wfc::detail::NativeError problem;
    // Bits 8 and 9 say that an operand is a Variant of the program; bit 10
    // that the comparison is a Select Case's (its own rules, see
    // select_case.cpp).
    // Bit 12 says that the option of the module is given (bit 11: Text).
    const bool mode_given = (op & 0x1000) != 0 && (op & 0x400) == 0;
    const bool program_mode = engine().text_compare();
    if (mode_given) {
        engine().set_text_compare((op & 0x800) != 0);
    }
    auto result =
        (op & 0x400) != 0
            ? engine().select_case_test(
                  names[op & 0xFF], value_of(a), value_of(b), (op & 0x100) != 0,
                  (op & 0x200) != 0, (op & 0x800) != 0, problem)
            : engine().binary(names[op & 0xFF], value_of(a), value_of(b),
                              (op & 0x100) != 0, (op & 0x200) != 0, problem);
    if (mode_given) {
        engine().set_text_compare(program_mode);
    }
    if (!result.has_value()) {
        raise_engine_error(problem);
        return nullptr;
    }
    return box(std::move(*result));
}

RtVariant* variant_negate(const RtVariant* a) {
    wfc::detail::NativeError problem;
    auto result = engine().negate(value_of(a), problem);
    if (!result.has_value()) {
        raise_engine_error(problem);
        return nullptr;
    }
    return box(std::move(*result));
}

RtVariant* variant_not(const RtVariant* a) {
    wfc::detail::NativeError problem;
    auto result = engine().logical_not(value_of(a), problem);
    if (!result.has_value()) {
        raise_engine_error(problem);
        return nullptr;
    }
    return box(std::move(*result));
}

std::int32_t variant_is_missing(const RtVariant* handle);

std::int32_t variant_to_long(const RtVariant* a) {
    wfc::detail::NativeError problem;
    const auto result = engine().to_long(value_of(a), problem);
    if (!result.has_value()) {
        raise_engine_error(problem);
        return 0;
    }
    return *result;
}

double variant_to_double(const RtVariant* a) {
    wfc::detail::NativeError problem;
    const auto result = engine().to_double(value_of(a), problem);
    if (!result.has_value()) {
        raise_engine_error(problem);
        return 0.0;
    }
    return *result;
}

RtString* variant_to_string(const RtVariant* a) {
    if (std::holds_alternative<wfc::detail::ErrorValue>(value_of(a)) &&
        variant_is_missing(a) == 0) {
        raise_error(13);  // only CStr makes text of an error value
        return nullptr;
    }
    wfc::detail::NativeError problem;
    const auto result = engine().to_text(value_of(a), problem);
    if (!result.has_value()) {
        raise_engine_error(problem);
        return nullptr;
    }
    return make_string(*result);
}

std::int32_t variant_to_boolean(const RtVariant* a) {
    wfc::detail::NativeError problem;
    const auto result = engine().to_boolean(value_of(a), problem);
    if (!result.has_value()) {
        raise_engine_error(problem);
        return 0;
    }
    return *result ? -1 : 0;
}

void variant_print(const RtVariant* a) {
    if (std::holds_alternative<wfc::detail::ObjectInstance>(value_of(a))) {
        // An object prints its default member.
        wfc::detail::NativeError problem;
        const auto resolved = engine().default_value(value_of(a), problem);
        if (!resolved.has_value()) {
            raise_engine_error(problem);
            return;
        }
        if (std::holds_alternative<wfc::detail::ObjectInstance>(*resolved)) {
            raise_error(13);
            return;
        }
        put(wfc::detail::NativeEngine::print_text(*resolved));
        return;
    }
    put(wfc::detail::NativeEngine::print_text(value_of(a)));
}

RtString* variant_type_name(const RtVariant* a) {
    if (variant_is_missing(a) != 0) {
        return make_string("Error");
    }
    return make_string(engine().type_name(value_of(a)));
}

std::int32_t variant_var_type(const RtVariant* a) {
    if (variant_is_missing(a) != 0) {
        return 10;  // vbError
    }
    const auto& value = value_of(a);
    if (const auto* const array =
            std::get_if<wfc::detail::ArrayValue>(&value)) {
        if (array->is_object_element &&
            engine().is_record_type(array->element_class_name)) {
            return 36 + 8192;  // vbUserDefinedType + vbArray
        }
    } else if (!engine().record_type(value).empty()) {
        return 36;
    }
    return wfc::detail::NativeEngine::var_type(value);
}

// What CLng, CStr and the others read of an error value.
RtVariant* variant_error_value(RtVariant* value, const std::int32_t as_text) {
    const auto* const held =
        std::get_if<wfc::detail::ErrorValue>(&value_of(value));
    if (held == nullptr) {
        return variant_retain(value);
    }
    if (as_text != 0) {
        return box(wfc::detail::Value{
            wfc::detail::NativeEngine::render(value_of(value))});
    }
    return box(
        wfc::detail::Value{static_cast<wfc::detail::Integer>(held->code)});
}

std::int32_t variant_is_numeric(const RtVariant* a) {
    wfc::detail::NativeError problem;
    const auto& value = value_of(a);
    if (std::holds_alternative<std::string>(value)) {
        return engine().to_double(value, problem).has_value() ? -1 : 0;
    }
    const int type = wfc::detail::NativeEngine::var_type(value);
    return type == 0 || (type >= 2 && type <= 6) || type == 11 || type == 14 ||
                   type == 17
               ? -1
               : 0;
}

// ----- Objects of compiled classes (ADR-0009) ------------------------------
//
// An object is a block: a 16-byte header (the reference count and the class
// record), then the fields. The class record is a literal of the image: the
// size of the fields, the image offset of Class_Terminate (-1 for none), and
// the offsets and kinds of the fields that hold counted handles.

struct ClassRecord final {
    std::int32_t size;
    std::int32_t terminate;
    std::int32_t count;
    std::int32_t name_length;
    std::int32_t handles[1];  // offset, kind (ir::HandleKind) pairs, the name
};

struct RtObject final {
    std::int32_t refs;
    std::int32_t pad;
    const ClassRecord* record;
    wfc::detail::NativeStore* store;  // the store of a Collection (WfcStore)
};

[[nodiscard]] std::string class_name_of(const ClassRecord* record) {
    return std::string(
        reinterpret_cast<const char*>(&record->handles[2 * record->count]),
        static_cast<std::size_t>(record->name_length));
}

constexpr std::size_t kObjectHeaderSize = 24U;
static_assert(sizeof(RtObject) <= kObjectHeaderSize);

void object_release(RtObject* object);
void events_forget(RtObject* object);

// Releases the counted handle at `cell`, of the given kind.
void release_cell(void* cell, const std::int32_t kind) {
    switch (static_cast<ir::HandleKind>(kind)) {
        case ir::HandleKind::string:
            release(*static_cast<RtString**>(cell));
            *static_cast<RtString**>(cell) = nullptr;
            break;
        case ir::HandleKind::variant:
            variant_release(*static_cast<RtVariant**>(cell));
            *static_cast<RtVariant**>(cell) = nullptr;
            break;
        case ir::HandleKind::object:
            object_release(*static_cast<RtObject**>(cell));
            *static_cast<RtObject**>(cell) = nullptr;
            break;
        case ir::HandleKind::array:
            array_release(*static_cast<RtArray**>(cell));
            *static_cast<RtArray**>(cell) = nullptr;
            break;
    }
}

RtObject* object_new(const RtString* record_literal) {
    const auto* record =
        reinterpret_cast<const ClassRecord*>(record_literal->data);
    auto* object = static_cast<RtObject*>(std::calloc(
        1, kObjectHeaderSize + static_cast<std::size_t>(record->size)));
    if (object == nullptr) {
        raise_error(7);
        return nullptr;
    }
    object->refs = 1;
    object->record = record;
    return object;
}

void object_addref(RtObject* object) {
    if (object != nullptr) {
        ++object->refs;
    }
}

void object_end(RtObject* object, const bool terminate) {
    object->refs = 1000000;  // a release inside Terminate must not recurse
    if (terminate && object->record->terminate >= 0) {
        // Class_Terminate runs even while an error is pending: it sees none.
        const std::int32_t saved =
            program().error.pending != nullptr ? *program().error.pending : 0;
        if (program().error.pending != nullptr) {
            *program().error.pending = 0;
        }
        reinterpret_cast<GeneratedFunction<void, void*>>(
            program().image_base + object->record->terminate)(object);
        if (program().error.pending != nullptr &&
            *program().error.pending == 0) {
            *program().error.pending = saved;
        }
    }
    auto* fields = reinterpret_cast<std::uint8_t*>(object) + kObjectHeaderSize;
    for (std::int32_t i = 0; i < object->record->count; ++i) {
        release_cell(fields + object->record->handles[2 * i],
                     object->record->handles[2 * i + 1]);
    }
    program().wrappers.erase(object);
    program().form_of.erase(object);
    events_forget(object);
    delete object->store;
    std::free(object);
}

void object_release(RtObject* object) {
    if (object != nullptr && --object->refs <= 0) {
        object_end(object, true);
    }
}

// An object whose Class_Initialize failed: Class_Terminate does not run.
void object_discard(RtObject* object) {
    if (object != nullptr && --object->refs <= 0) {
        object_end(object, false);
    }
}

void events_attach(RtObject* source, RtObject* sink, const RtString* prefix) {
    if (source == nullptr || sink == nullptr) {
        return;
    }
    auto& list = program().event_sinks[source];
    const std::string text(view_of(prefix));
    for (const auto& item : list) {
        if (item.sink == sink && item.prefix == text) {
            return;
        }
    }
    list.push_back(EventSink{sink, text});
}

[[nodiscard]] bool call_member_by_name(
    RtObject* object, const std::string& names, bool put,
    const wfc::detail::Value* assigned,
    std::vector<wfc::detail::CallArgument>& arguments,
    wfc::detail::Value& result, wfc::detail::NativeFailure& failure);

void engine_events_attach(const RtVariant* source, RtObject* sink,
                          const RtString* prefix) {
    if (source == nullptr || sink == nullptr) {
        return;
    }
    auto& alive = program().sink_alive[sink];
    if (!alive) {
        alive = std::make_shared<bool>(true);
    }
    const std::weak_ptr<bool> still = alive;
    const std::string text(view_of(prefix));
    engine().attach_events(
        value_of(source),
        [sink, still, text](const std::string& name,
                            std::vector<wfc::detail::Value>& arguments) {
            const auto flag = still.lock();
            if (!flag || !*flag) {
                return;
            }
            std::vector<wfc::detail::CallArgument> call;
            for (auto& argument : arguments) {
                call.push_back(
                    wfc::detail::CallArgument{argument, &argument, false, {}});
            }
            wfc::detail::Value ignored{wfc::detail::Empty{}};
            wfc::detail::NativeFailure failure;
            object_addref(sink);
            static_cast<void>(call_member_by_name(
                sink, text + name, false, nullptr, call, ignored, failure));
            object_release(sink);
        });
}

void engine_events_detach(const RtVariant* source) {
    if (source != nullptr) {
        engine().attach_events(value_of(source), {});
    }
}

void events_detach(RtObject* source, RtObject* sink, const RtString* prefix) {
    const auto found = program().event_sinks.find(source);
    if (source == nullptr || found == program().event_sinks.end()) {
        return;
    }
    const std::string text(view_of(prefix));
    auto& list = found->second;
    list.erase(std::remove_if(list.begin(), list.end(),
                              [&](const EventSink& item) {
                                  return item.sink == sink &&
                                         item.prefix == text;
                              }),
               list.end());
}

// An object that goes away: it has no sinks and is nobody's sink.
void events_forget(RtObject* object) {
    if (const auto found = program().sink_alive.find(object);
        found != program().sink_alive.end()) {
        *found->second = false;
        program().sink_alive.erase(found);
    }
    program().event_sinks.erase(object);
    for (auto& [source, list] : program().event_sinks) {
        list.erase(std::remove_if(list.begin(), list.end(),
                                  [&](const EventSink& item) {
                                      return item.sink == object;
                                  }),
                   list.end());
    }
}

void object_assign(RtObject** variable, RtObject* value) {
    object_addref(value);
    object_release(*variable);
    *variable = value;
}

void object_check(const RtObject* object) {
    if (object == nullptr) {
        raise_error(91);
    }
}

std::int32_t object_is(const RtObject* a, const RtObject* b) {
    return a == b ? -1 : 0;
}

// Whether the class of the record implements the interface named `name`
// (lower case): its member table has the marker "implements:name".
[[nodiscard]] bool record_implements(const ClassRecord* record,
                                     const std::string& name) {
    const std::string key = "implements:" + name;
    const char* at =
        reinterpret_cast<const char*>(&record->handles[2 * record->count]) +
        record->name_length;
    std::int32_t count = 0;
    std::memcpy(&count, at, sizeof(count));
    at += sizeof(count);
    for (std::int32_t i = 0; i < count; ++i) {
        std::int32_t length = 0;
        std::memcpy(&length, at, sizeof(length));
        at += 8;
        if (static_cast<std::size_t>(length) == key.size() &&
            std::memcmp(at, key.data(), key.size()) == 0) {
            return true;
        }
        at += length;
    }
    return false;
}

[[nodiscard]] bool object_is_a(const RtObject* object,
                               const RtString* record_literal) {
    if (object == nullptr) {
        return false;
    }
    if (reinterpret_cast<const char*>(object->record) == record_literal->data) {
        return true;
    }
    const auto* target =
        reinterpret_cast<const ClassRecord*>(record_literal->data);
    std::string name(
        reinterpret_cast<const char*>(&target->handles[2 * target->count]),
        static_cast<std::size_t>(target->name_length));
    for (auto& c : name) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return record_implements(object->record, name);
}

std::int32_t object_is_class(const RtObject* object,
                             const RtString* record_literal) {
    return object_is_a(object, record_literal) ? -1 : 0;
}

void object_fits(const RtObject* object, const RtString* record_literal) {
    if (object != nullptr && !object_is_a(object, record_literal)) {
        raise_error(13);
    }
}

std::int32_t object_is_null(const RtObject* object) {
    return object == nullptr ? -1 : 0;
}

// An object inside the engine's world: it keeps the object alive and says
// what it is; its members are not reached late bound yet.
// The arguments of the call into a compiled member that is running (the
// thunk services read them; calls nest, so each frame remembers the last).
struct ThunkFrame final {
    std::vector<RtVariant*> arguments;
    std::vector<bool> stored;
};

// An argument of a late-bound call that goes to compiled code as it is: the
// handle of a Variant that holds an array, whose elements are not copied. A
// handle that another holds as well is never changed, so both can have it.
// `CallArgument::lent_variant` points to it.
struct LentVariant final {
    RtVariant* handle{};
    bool stored{};  // the member left another value: `handle` holds it

    explicit LentVariant(RtVariant* held) : handle(variant_retain(held)) {}
    LentVariant(LentVariant&& other) noexcept
        : handle(std::exchange(other.handle, nullptr)), stored(other.stored) {}
    LentVariant(const LentVariant&) = delete;
    LentVariant& operator=(const LentVariant&) = delete;
    LentVariant& operator=(LentVariant&&) = delete;
    ~LentVariant() { variant_release(handle); }
};

std::int32_t thunk_count() {
    return program().thunk == nullptr
               ? 0
               : static_cast<std::int32_t>(program().thunk->arguments.size());
}

RtVariant* thunk_arg(const std::int32_t i) {
    if (program().thunk == nullptr || i < 0 ||
        static_cast<std::size_t>(i) >= program().thunk->arguments.size()) {
        return nullptr;
    }
    return variant_retain(
        program().thunk->arguments[static_cast<std::size_t>(i)]);
}

void thunk_store(const std::int32_t i, RtVariant* value) {
    if (i < 0 && value != nullptr) {
        auto* array = reinterpret_cast<RtArray*>(value);
        const std::int32_t count =
            std::min(array->count, thunk_count() - (-1 - i));
        for (std::int32_t k = 0; k < count; ++k) {
            RtVariant* element = nullptr;
            std::memcpy(&element, data_of(array) + 8 * k, sizeof(element));
            thunk_store(-1 - i + k, element);
        }
        return;
    }
    if (program().thunk == nullptr || i < 0 ||
        static_cast<std::size_t>(i) >= program().thunk->arguments.size()) {
        return;
    }
    const auto at = static_cast<std::size_t>(i);
    variant_release(program().thunk->arguments[at]);
    program().thunk->arguments[at] = variant_retain(value);
    program().thunk->stored[at] = true;
}

// The arguments from the i-th on, as the array of a ParamArray.
RtArray* thunk_rest(const std::int32_t from) {
    const std::int32_t count = std::max(0, thunk_count() - from);
    auto* array = static_cast<RtArray*>(std::calloc(
        1, sizeof(RtArray) + static_cast<std::size_t>(count) * sizeof(double)));
    if (array == nullptr) {
        raise_error(7);
        return nullptr;
    }
    array->kind = 4;
    array->dims = 1;
    array->size = 8;
    array->count = count;
    array->bounds[0] = RtBound{0, count - 1};
    for (std::int32_t i = 0; i < count; ++i) {
        *reinterpret_cast<RtVariant**>(data_of(array) + 8 * i) =
            thunk_arg(from + i);
    }
    return array;
}

// The image offset of the thunk with this key ("call:name", "get:name", ...)
// in a class record, or -1.
[[nodiscard]] std::int32_t find_thunk(const ClassRecord* record,
                                      const std::string& key) {
    const char* at =
        reinterpret_cast<const char*>(&record->handles[2 * record->count]) +
        record->name_length;
    std::int32_t count = 0;
    std::memcpy(&count, at, sizeof(count));
    at += sizeof(count);
    for (std::int32_t i = 0; i < count; ++i) {
        std::int32_t length = 0;
        std::int32_t offset = 0;
        std::memcpy(&length, at, sizeof(length));
        std::memcpy(&offset, at + 4, sizeof(offset));
        at += 8;
        if (static_cast<std::size_t>(length) == key.size() &&
            std::memcmp(at, key.data(), key.size()) == 0) {
            return offset;
        }
        at += length;
    }
    return -1;
}

[[nodiscard]] std::string lower_text(std::string text) {
    for (auto& c : text) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return text;
}

RtVariant* variant_missing();

// What the class records say about the members of a class (see lower.cpp):
// the parameters by key ("call:add"), the variables and the default member.
struct ClassShapes final {
    std::unordered_map<std::string,
                       std::vector<wfc::detail::ProcedureParameter>>
        parameters;
    std::unordered_map<std::string, wfc::detail::MemberShape::Field> fields;
    std::unordered_set<std::string> hidden;  // keys that are not Public
    std::string default_member;
    bool library{};
    bool methods_only{};
};

// The type of a ByRef parameter from its letter in the class record.
void set_parameter_type(wfc::detail::ProcedureParameter& parameter,
                        const char letter) {
    using namespace wfc::detail;
    parameter.is_object_reference = letter == 'o' || letter == 'O';
    parameter.by_val = letter == 'O';
    const Value sample = letter == 'q'   ? Value{false}
                         : letter == 'b' ? Value{Byte{}}
                         : letter == 'i' ? Value{Int16{}}
                         : letter == 'f' ? Value{float{}}
                         : letter == 'd' ? Value{double{}}
                         : letter == 's' ? Value{std::string{}}
                         : letter == 't' ? Value{DateValue{}}
                         : letter == 'c' ? Value{Currency{}}
                         : letter == 'm' ? Value{Decimal{}}
                                         : Value{Integer{}};
    parameter.type_index = sample.index();
}

[[nodiscard]] const ClassShapes& shapes_of(const ClassRecord* record) {
    using wfc::detail::MemberShape;
    const auto [entry, is_new] = program().shapes.try_emplace(record);
    if (!is_new) {
        return *entry->second;
    }
    auto shapes = std::make_shared<ClassShapes>();
    const std::string class_name = lower_text(class_name_of(record));
    shapes->methods_only = class_name == "collection";
    shapes->library = shapes->methods_only || class_name.rfind("wfc", 0) == 0;
    const char* at =
        reinterpret_cast<const char*>(&record->handles[2 * record->count]) +
        record->name_length;
    const auto read = [&at] {
        std::int32_t value = 0;
        std::memcpy(&value, at, sizeof(value));
        at += sizeof(value);
        return value;
    };
    for (std::int32_t i = read(); i > 0; --i) {
        const std::int32_t length = read();
        at += sizeof(std::int32_t) + length;
    }
    for (std::int32_t i = read(); i > 0; --i) {
        const auto length = static_cast<std::size_t>(read());
        std::string_view shape(at, length);
        at += length;
        const bool hidden = shape.front() == '-';
        if (hidden) {
            shape.remove_prefix(1U);
        }
        const auto open = shape.find('(');
        const std::string key(shape.substr(0, open));
        if (key.rfind("default:", 0) == 0) {
            shapes->default_member = key.substr(8U);
            continue;
        }
        if (key.rfind("field:", 0) == 0) {
            const char kind = shape.at(open + 1U);
            shapes->fields[key.substr(6U)] =
                kind == 'o'   ? MemberShape::Field::object
                : kind == 'v' ? MemberShape::Field::variant
                              : MemberShape::Field::typed;
            continue;
        }
        if (hidden) {
            shapes->hidden.insert(key);
        }
        auto& list = shapes->parameters[key];
        wfc::detail::ProcedureParameter fresh;
        fresh.by_val = true;
        wfc::detail::ProcedureParameter one = fresh;
        const std::string_view text = shape.substr(open + 1U);
        for (std::size_t c_at = 0; c_at < text.size(); ++c_at) {
            const char c = text[c_at];
            if (c == ',' || c == ')') {
                if (one.is_param_array || !one.name.empty()) {
                    list.push_back(std::exchange(one, fresh));
                }
            } else if (c == '&' && c_at + 1U < text.size()) {
                set_parameter_type(one, text[++c_at]);
            } else if (c == '*') {
                one.is_param_array = true;
            } else if (c == '~') {
                one.is_variant = true;
            } else if (c == '?') {
                one.is_optional = true;
            } else {
                one.name += c;
            }
        }
    }
    entry->second = std::move(shapes);
    return *entry->second;
}

// What the class has under a name, for a call that is checked at run time;
// false when the record does not list it.
[[nodiscard]] bool shape_of(const ClassRecord* record, const std::string& name,
                            wfc::detail::MemberShape& shape) {
    const ClassShapes& shapes = shapes_of(record);
    const std::string& member = name.empty() ? shapes.default_member : name;
    bool hidden = false;
    const auto parameters = [&](const char* kind)
        -> const std::vector<wfc::detail::ProcedureParameter>* {
        const std::string key = kind + member;
        const auto found = shapes.parameters.find(key);
        if (found == shapes.parameters.end()) {
            return nullptr;
        }
        if (shapes.hidden.contains(key)) {
            hidden = true;
            return nullptr;
        }
        return &found->second;
    };
    shape.method = parameters("call:");
    shape.get = parameters("get:");
    shape.let = parameters("let:");
    shape.set = parameters("set:");
    if (const auto field = shapes.fields.find(member);
        field != shapes.fields.end()) {
        shape.field = field->second;
    }
    shape.library = shapes.library;
    shape.methods_only = shapes.methods_only;
    return hidden || shape.known();
}

// The parameters of the member with this key.
[[nodiscard]] std::vector<std::string> parameters_of(const ClassRecord* record,
                                                     const std::string& key) {
    std::vector<std::string> names;
    const ClassShapes& shapes = shapes_of(record);
    if (const auto found = shapes.parameters.find(key);
        found != shapes.parameters.end()) {
        for (const auto& parameter : found->second) {
            names.push_back((parameter.is_param_array ? "*" : parameter.name) +
                            (parameter.is_optional ? "?" : ""));
        }
    }
    return names;
}

// Puts arguments given by name in the order of the parameters.
[[nodiscard]] std::int32_t order_arguments(
    const std::vector<std::string>& parameters,
    const std::vector<wfc::detail::CallArgument>& arguments,
    std::vector<wfc::detail::CallArgument>& ordered) {
    std::vector<bool> given;
    for (const auto& argument : arguments) {
        std::size_t at = ordered.size();
        if (!argument.name.empty()) {
            at = 0;
            while (at < parameters.size() && parameters[at] != argument.name &&
                   parameters[at] != argument.name + "?") {
                ++at;
            }
            if (at == parameters.size() || (at < given.size() && given[at])) {
                return 448;
            }
        }
        while (ordered.size() <= at) {
            ordered.push_back(wfc::detail::CallArgument{
                wfc::detail::Value{wfc::detail::Empty{}}, nullptr, true, {}});
            given.push_back(false);
        }
        ordered[at] = argument;
        ordered[at].name.clear();
        given[at] = true;
    }
    for (std::size_t i = 0; i < given.size() && i < parameters.size(); ++i) {
        if (!given[i] && parameters[i].back() != '?') {
            return 450;
        }
    }
    return 0;
}

// Calls a thunk of the object with the arguments the shared runtime has; the
// key is the one the thunk was found with.
void call_thunk(RtObject* object, const std::string& key,
                const std::int32_t offset,
                std::vector<wfc::detail::CallArgument>& given,
                const wfc::detail::Value* assigned, wfc::detail::Value& result,
                wfc::detail::NativeFailure& failure) {
    std::vector<wfc::detail::CallArgument> ordered;
    const bool named = std::any_of(
        given.begin(), given.end(),
        [](const auto& argument) { return !argument.name.empty(); });
    if (named) {
        const auto problem =
            order_arguments(parameters_of(object->record, key), given, ordered);
        if (problem != 0) {
            failure.number = problem;
            failure.description = standard_error_text(problem);
            return;
        }
    }
    const auto& arguments = named ? ordered : given;
    ThunkFrame frame;
    for (const auto& argument : arguments) {
        const auto* lent =
            static_cast<const LentVariant*>(argument.lent_variant);
        frame.arguments.push_back(argument.omitted ? variant_missing()
                                  : lent != nullptr
                                      ? variant_retain(lent->handle)
                                      : box(argument.value));
    }
    if (assigned != nullptr) {
        frame.arguments.push_back(box(*assigned));
    }
    frame.stored.assign(frame.arguments.size(), false);
    ThunkFrame* saved = program().thunk;
    program().thunk = &frame;
    object_addref(object);
    RtVariant* returned =
        reinterpret_cast<GeneratedFunction<RtVariant*, RtObject*>>(
            program().image_base + offset)(object);
    program().thunk = saved;
    if (program().error.pending != nullptr && *program().error.pending != 0) {
        pass_failure(failure, program().error);
        *program().error.pending = 0;
    } else {
        if (returned != nullptr && returned->refs == 1 &&
            std::holds_alternative<wfc::detail::ArrayValue>(returned->value)) {
            result = std::move(returned->value);  // nobody else has the array
        } else {
            result = value_of(returned);
        }
        for (std::size_t i = 0; i < arguments.size(); ++i) {
            if (!frame.stored[i]) {
                continue;
            }
            if (auto* lent =
                    static_cast<LentVariant*>(arguments[i].lent_variant)) {
                variant_release(lent->handle);
                lent->handle = variant_retain(frame.arguments[i]);
                lent->stored = true;
            } else if (arguments[i].byref_target != nullptr) {
                *arguments[i].byref_target = value_of(frame.arguments[i]);
            }
        }
    }
    variant_release(returned);
    for (auto* handle : frame.arguments) {
        variant_release(handle);
    }
    object_release(object);
}

// Calls a member of a compiled object by name: `names` are alternatives
// separated by '|' (an interface member, then the member of the class
// itself). False when the object has none of them.
[[nodiscard]] bool call_member_by_name(
    RtObject* object, const std::string& names, const bool put,
    const wfc::detail::Value* assigned,
    std::vector<wfc::detail::CallArgument>& arguments,
    wfc::detail::Value& result, wfc::detail::NativeFailure& failure) {
    std::size_t begin = 0;
    while (begin <= names.size()) {
        auto end = names.find('|', begin);
        if (end == std::string::npos) {
            end = names.size();
        }
        const std::string name = lower_text(names.substr(begin, end - begin));
        begin = end + 1U;
        if (!put) {
            for (const char* kind : {"call:", "get:"}) {
                const auto offset = find_thunk(object->record, kind + name);
                if (offset >= 0) {
                    result = wfc::detail::Value{wfc::detail::Empty{}};
                    call_thunk(object, kind + name, offset, arguments, nullptr,
                               result, failure);
                    return true;
                }
            }
        } else {
            const bool is_object =
                std::holds_alternative<wfc::detail::ObjectInstance>(
                    *assigned) ||
                std::holds_alternative<wfc::detail::Nothing>(*assigned);
            for (const char* kind : is_object ? std::array{"set:", "let:"}
                                              : std::array{"let:", "set:"}) {
                const auto offset = find_thunk(object->record, kind + name);
                if (offset >= 0) {
                    wfc::detail::Value ignored;
                    call_thunk(object, kind + name, offset, arguments, assigned,
                               ignored, failure);
                    return true;
                }
            }
        }
    }
    return false;
}

// The key of the thunk for a way to reach the member.
[[nodiscard]] std::string thunk_key(const wfc::detail::MemberAccess access,
                                    const std::string& member,
                                    const wfc::detail::Value* assigned) {
    using wfc::detail::MemberAccess;
    switch (access) {
        case MemberAccess::method:
            return "call:" + member;
        case MemberAccess::get:
            return "get:" + member;
        case MemberAccess::let:
            return "let:" + member;
        case MemberAccess::set:
            return "set:" + member;
        case MemberAccess::field:
            break;
    }
    if (assigned == nullptr) {
        return "get:" + member;
    }
    const bool is_object =
        std::holds_alternative<wfc::detail::ObjectInstance>(*assigned) ||
        std::holds_alternative<wfc::detail::Nothing>(*assigned);
    return (is_object ? "set:" : "let:") + member;
}

class CompiledObject final : public wfc::detail::NativeObject {
public:
    explicit CompiledObject(RtObject* object) : object_(object) {
        object_addref(object_);
    }
    ~CompiledObject() override { object_release(object_); }
    [[nodiscard]] std::string type_name() const override {
        return class_name_of(object_->record);
    }
    [[nodiscard]] bool has_member(const std::string& name) const override {
        for (const char* kind : {"call:", "get:", "let:", "set:"}) {
            if (find_thunk(object_->record, kind + lower_text(name)) >= 0) {
                return true;
            }
        }
        return false;
    }
    [[nodiscard]] bool get(wfc::detail::Interpreter&, const std::string& name,
                           std::vector<wfc::detail::CallArgument>& arguments,
                           wfc::detail::Value& result,
                           wfc::detail::NativeFailure& failure) override {
        for (const char* kind : {"call:", "get:"}) {
            const auto offset =
                find_thunk(object_->record, kind + lower_text(name));
            if (offset >= 0) {
                result = wfc::detail::Value{wfc::detail::Empty{}};
                call_thunk(object_, kind + lower_text(name), offset, arguments,
                           nullptr, result, failure);
                return true;
            }
        }
        wfc::detail::Value host;
        if (!form_host(host, failure)) {
            return false;
        }
        if (failure.number != 0) {
            return true;
        }
        std::vector<wfc::detail::Value> values;
        for (const auto& argument : arguments) {
            values.push_back(argument.value);
        }
        wfc::detail::NativeError problem;
        auto found =
            engine().member_get(host, lower_text(name), values, problem);
        if (!found.has_value()) {
            pass_failure(failure, problem);
        } else {
            result = std::move(*found);
        }
        return true;
    }
    [[nodiscard]] bool put(wfc::detail::Interpreter&, const std::string& name,
                           std::vector<wfc::detail::CallArgument>& arguments,
                           const wfc::detail::Value& value,
                           wfc::detail::NativeFailure& failure) override {
        const bool is_object =
            std::holds_alternative<wfc::detail::ObjectInstance>(value) ||
            std::holds_alternative<wfc::detail::Nothing>(value);
        for (const char* kind : is_object ? std::array{"set:", "let:"}
                                          : std::array{"let:", "set:"}) {
            const auto offset =
                find_thunk(object_->record, kind + lower_text(name));
            if (offset >= 0) {
                wfc::detail::Value ignored;
                call_thunk(object_, kind + lower_text(name), offset, arguments,
                           &value, ignored, failure);
                return true;
            }
        }
        wfc::detail::Value host;
        if (!form_host(host, failure)) {
            return false;
        }
        if (failure.number != 0) {
            return true;
        }
        std::vector<wfc::detail::Value> values;
        for (const auto& argument : arguments) {
            values.push_back(argument.value);
        }
        wfc::detail::NativeError problem;
        if (!engine().member_put(host, lower_text(name), values, value,
                                 is_object, problem)) {
            pass_failure(failure, problem);
        }
        return true;
    }
    [[nodiscard]] bool member_shape(
        const std::string& member,
        wfc::detail::MemberShape& shape) const override {
        return shape_of(object_->record, member, shape);
    }
    [[nodiscard]] bool call(wfc::detail::Interpreter&,
                            const std::string& member,
                            const wfc::detail::MemberAccess access,
                            std::vector<wfc::detail::CallArgument>& arguments,
                            const wfc::detail::Value* assigned,
                            wfc::detail::Value& result,
                            wfc::detail::NativeFailure& failure) override {
        const std::string key = thunk_key(
            access,
            member.empty() ? shapes_of(object_->record).default_member : member,
            assigned);
        const auto offset = find_thunk(object_->record, key);
        if (offset < 0) {
            return false;
        }
        result = wfc::detail::Value{wfc::detail::Empty{}};
        call_thunk(object_, key, offset, arguments, assigned, result, failure);
        return true;
    }
    // `For Each` over a compiled object that lists its items (a Collection).
    [[nodiscard]] bool enumerate(
        wfc::detail::Interpreter&,
        std::vector<wfc::detail::Value>& items) override {
        const auto offset = find_thunk(object_->record, "call:wfcitems");
        if (offset < 0) {
            return false;
        }
        std::vector<wfc::detail::CallArgument> none;
        wfc::detail::Value listed{wfc::detail::Empty{}};
        wfc::detail::NativeFailure failure;
        call_thunk(object_, {}, offset, none, nullptr, listed, failure);
        if (failure.number != 0) {
            return false;
        }
        if (const auto* array = std::get_if<wfc::detail::ArrayValue>(&listed)) {
            items = array->elements;
            return true;
        }
        return false;
    }
    [[nodiscard]] RtObject* object() const { return object_; }

private:
    // The form of the engine this object stands for (false: not a form).
    [[nodiscard]] bool form_host(wfc::detail::Value& host,
                                 wfc::detail::NativeFailure& failure) const {
        const auto offset = find_thunk(object_->record, "call:wfcgethost");
        if (offset < 0) {
            return false;
        }
        std::vector<wfc::detail::CallArgument> none;
        host = wfc::detail::Value{wfc::detail::Empty{}};
        call_thunk(object_, {}, offset, none, nullptr, host, failure);
        return true;
    }

    RtObject* object_;
};

// How a late-bound call of the compiled object's member goes, when the class
// lists it: `plan` for one that needs nothing else, else the engine does it.
enum class LateRoute { unlisted, direct, engine, failed };

[[nodiscard]] LateRoute late_route(
    RtObject* object, const std::string& member, const int flags,
    std::vector<wfc::detail::CallArgument>& arguments,
    const wfc::detail::Value* assigned, std::string& key,
    wfc::detail::NativeError& problem) {
    using namespace wfc::detail;
    MemberShape shape;
    if (member.find('|') != std::string::npos ||
        !shape_of(object->record, member, shape)) {
        return LateRoute::unlisted;
    }
    MemberPlan plan;
    if (const Integer number = plan_member_call(shape, flags, arguments, plan);
        number != 0) {
        problem.number = static_cast<int>(number);
        problem.description =
            standard_error_text(static_cast<std::int32_t>(number));
        return LateRoute::failed;
    }
    const bool plain = assigned == nullptr ||
                       !(std::holds_alternative<ObjectInstance>(*assigned) ||
                         std::holds_alternative<Nothing>(*assigned) ||
                         std::holds_alternative<Null>(*assigned));
    if (plan.through || !plain || flags == kCallSet) {
        return LateRoute::engine;
    }
    key = thunk_key(plan.access, member, assigned);
    return LateRoute::direct;
}

class FormHooks final : public wfc::detail::NativeHooks {
public:
    void form_created(
        const std::shared_ptr<wfc::detail::InstanceData>& form) override {
        const auto found =
            program().class_records.find(lower_text(form->class_name));
        if (found == program().class_records.end()) {
            return;
        }
        const ClassRecord* record = found->second;
        const auto made = find_thunk(record, "new:");
        if (made < 0) {
            return;
        }
        auto* object = reinterpret_cast<GeneratedFunction<RtObject*>>(
            program().image_base + made)();
        if (object == nullptr || (program().error.pending != nullptr &&
                                  *program().error.pending != 0)) {
            if (program().error.pending != nullptr) {
                *program().error.pending = 0;
            }
            return;
        }
        // The compiled code reaches the window through this link.
        if (const auto link = find_thunk(record, "call:wfcsethost");
            link >= 0) {
            std::vector<wfc::detail::CallArgument> arguments;
            arguments.push_back(wfc::detail::CallArgument{
                wfc::detail::Value{wfc::detail::ObjectInstance{form}},
                nullptr,
                false,
                {}});
            wfc::detail::Value ignored;
            wfc::detail::NativeFailure failure;
            call_thunk(object, {}, link, arguments, nullptr, ignored, failure);
        }
        program().form_of[object] = form;
        form->compiled = std::shared_ptr<void>(object, [](void* held) {
            object_release(static_cast<RtObject*>(held));
        });
    }

    bool make(const std::string& class_name,
              wfc::detail::Value& result) override;

    bool has(wfc::detail::InstanceData& form,
             const std::string& name) override {
        auto* object = static_cast<RtObject*>(form.compiled.get());
        if (object == nullptr) {
            return false;
        }
        const std::string key = lower_text(name);
        for (const char* kind : {"call:", "get:", "let:", "set:"}) {
            if (find_thunk(object->record, kind + key) >= 0) {
                return true;
            }
        }
        return false;
    }

    bool get(wfc::detail::InstanceData& form, const std::string& name,
             std::vector<wfc::detail::CallArgument>& arguments,
             wfc::detail::Value& result,
             wfc::detail::NativeFailure& failure) override {
        auto* object = static_cast<RtObject*>(form.compiled.get());
        if (object == nullptr) {
            return false;
        }
        for (const char* kind : {"call:", "get:"}) {
            const auto offset =
                find_thunk(object->record, kind + lower_text(name));
            if (offset >= 0) {
                result = wfc::detail::Value{wfc::detail::Empty{}};
                call_thunk(object, kind + lower_text(name), offset, arguments,
                           nullptr, result, failure);
                return true;
            }
        }
        return false;
    }

    bool put(wfc::detail::InstanceData& form, const std::string& name,
             std::vector<wfc::detail::CallArgument>& arguments,
             const wfc::detail::Value& value,
             wfc::detail::NativeFailure& failure) override {
        auto* object = static_cast<RtObject*>(form.compiled.get());
        if (object == nullptr) {
            return false;
        }
        for (const char* kind : {"let:", "set:"}) {
            const auto offset =
                find_thunk(object->record, kind + lower_text(name));
            if (offset >= 0) {
                wfc::detail::Value ignored;
                call_thunk(object, kind + lower_text(name), offset, arguments,
                           &value, ignored, failure);
                return true;
            }
        }
        return false;
    }
};

// `Err` as an object (`Set e = Err`): it stands for the Err of the program, so
// what it says changes with that.
class ErrObject final : public wfc::detail::NativeObject {
public:
    [[nodiscard]] std::string type_name() const override { return "ErrObject"; }
    [[nodiscard]] bool has_member(const std::string& name) const override {
        const auto member = lower_text(name);
        return field_of(member) >= 0 || member == "lastdllerror" ||
               member == "clear" || member == "raise";
    }
    [[nodiscard]] bool get(wfc::detail::Interpreter&, const std::string& name,
                           std::vector<wfc::detail::CallArgument>& arguments,
                           wfc::detail::Value& result,
                           wfc::detail::NativeFailure& failure) override {
        using namespace wfc::detail;
        const auto member = lower_text(name);
        const auto& error = program().error;
        result = Value{Empty{}};
        switch (field_of(member)) {
            case 0:
                result = Value{static_cast<Integer>(error.number)};
                return true;
            case 1:
                result = Value{error.source};
                return true;
            case 2:
                result = Value{error.description};
                return true;
            case 3:
                result = Value{error.help_file};
                return true;
            case 4:
                result = Value{static_cast<Integer>(error.help_context)};
                return true;
            default:
                break;
        }
        if (member == "clear") {
            error_clear();
            return true;
        }
        if (member == "raise") {
            raise(arguments, failure);
            return true;
        }
        if (member == "lastdllerror") {
            // The shared runtime makes the Declare calls and keeps it.
            std::vector<Value> values(1);
            NativeError problem;
            if (engine().run_statement("wfcarg0 = Err.LastDllError", values, 0U,
                                       problem)) {
                result = values[0];
            } else {
                pass_failure(failure, problem);
            }
            return true;
        }
        return false;
    }
    [[nodiscard]] bool put(wfc::detail::Interpreter&, const std::string& name,
                           std::vector<wfc::detail::CallArgument>&,
                           const wfc::detail::Value& value,
                           wfc::detail::NativeFailure& failure) override {
        const int field = field_of(lower_text(name));
        if (field < 0) {
            return false;
        }
        std::int32_t number = 0;
        std::string text;
        if (take(value, field == 0 || field == 4, number, text, failure)) {
            assign(field, number, text, failure);
        }
        return true;
    }

private:
    // The number `error_assign` has for the property, or -1.
    [[nodiscard]] static int field_of(const std::string& member) {
        static const std::array names{"number", "source", "description",
                                      "helpfile", "helpcontext"};
        if (member == "_default") {
            return 0;
        }
        const auto found = std::find(names.begin(), names.end(), member);
        return found == names.end() ? -1
                                    : static_cast<int>(found - names.begin());
    }

    // The value as the number or the text a property takes.
    [[nodiscard]] static bool take(const wfc::detail::Value& value,
                                   const bool as_number, std::int32_t& number,
                                   std::string& text,
                                   wfc::detail::NativeFailure& failure) {
        wfc::detail::NativeError problem;
        if (as_number) {
            if (const auto taken = engine().to_long(value, problem)) {
                number = *taken;
                return true;
            }
        } else if (auto taken = engine().to_text(value, problem)) {
            text = std::move(*taken);
            return true;
        }
        pass_failure(failure, problem);
        return false;
    }

    static void assign(const int field, const std::int32_t number,
                       const std::string& text,
                       wfc::detail::NativeFailure& failure) {
        if (field == 0 && number > 65535) {
            failure.number = 5;
            failure.description = standard_error_text(5);
            return;
        }
        RtString* const made = make_string(text);
        error_assign(field, number, made);
        release(made);
    }

    // `e.Raise number, source, description, helpfile, helpcontext`: the error
    // is made as `Err.Raise` makes it and handed to the caller.
    static void raise(const std::vector<wfc::detail::CallArgument>& arguments,
                      wfc::detail::NativeFailure& failure) {
        if (arguments.empty() || arguments.size() > 5U) {
            failure.number = arguments.empty() ? 449 : 450;
            failure.description = standard_error_text(failure.number);
            return;
        }
        static const std::array names{"number", "source", "description",
                                      "helpfile", "helpcontext"};
        std::array<std::int32_t, 5> numbers{};
        std::array<std::string, 5> texts;
        for (std::size_t i = 0; i < arguments.size(); ++i) {
            const auto& argument = arguments[i];
            std::size_t at = i;
            if (!argument.name.empty()) {
                const auto found = std::find(names.begin(), names.end(),
                                             lower_text(argument.name));
                if (found == names.end()) {
                    failure.number = 448;
                    failure.description = standard_error_text(448);
                    return;
                }
                at = static_cast<std::size_t>(found - names.begin());
            }
            if (argument.omitted ||
                std::holds_alternative<wfc::detail::ErrorValue>(
                    argument.value)) {
                continue;
            }
            if (!take(argument.value, at == 0 || at == 4, numbers[at],
                      texts[at], failure)) {
                return;
            }
        }
        std::array<RtString*, 5> made{};
        for (std::size_t i = 0; i < made.size(); ++i) {
            made[i] = texts[i].empty() ? nullptr : make_string(texts[i]);
        }
        error_raise(numbers[0], made[1], made[2]);
        for (RtString* const text : made) {
            release(text);
        }
        auto& error = program().error;
        if (!texts[3].empty()) {
            error.help_file = texts[3];
        }
        if (numbers[4] != 0) {
            error.help_context = numbers[4];
        }
        if (error_pending()) {
            pass_failure(failure, error);
            *error.pending = 0;  // the caller makes it pending again
        }
    }
};

// The value of `Err`: one object, so that `Is` works.
[[nodiscard]] wfc::detail::Value err_object() {
    auto& kept = program().err_object;
    if (!kept) {
        kept = std::make_shared<wfc::detail::InstanceData>();
        kept->class_name = "wfcnative";
        kept->native = std::make_shared<ErrObject>();
    }
    return wfc::detail::Value{wfc::detail::ObjectInstance{kept}};
}

// `VarType(value)`: an object of a class whose default member needs no
// arguments gives the type of that.
std::int32_t variant_value_type(const RtVariant* handle) {
    using namespace wfc::detail;
    const auto* const instance = std::get_if<ObjectInstance>(&value_of(handle));
    if (instance == nullptr || instance->data->native == nullptr) {
        return variant_var_type(handle);
    }
    const auto* const native = instance->data->native.get();
    if (const auto* const compiled =
            dynamic_cast<const CompiledObject*>(native)) {
        MemberShape shape;
        const auto* const record = compiled->object()->record;
        if (shapes_of(record).default_member.empty() ||
            !shape_of(record, {}, shape)) {
            return variant_var_type(handle);
        }
        const auto* const parameters =
            shape.get != nullptr ? shape.get : shape.method;
        if (parameters == nullptr
                ? shape.field == MemberShape::Field::none
                : std::any_of(parameters->begin(), parameters->end(),
                              [](const ProcedureParameter& parameter) {
                                  return !parameter.is_optional;
                              })) {
            return variant_var_type(handle);
        }
    } else if (dynamic_cast<const ErrObject*>(native) == nullptr) {
        return variant_var_type(handle);
    }
    NativeError problem;
    const auto held = engine().let_value(value_of(handle), problem);
    if (!held.has_value()) {
        raise_engine_error(problem);
        return 0;
    }
    return NativeEngine::var_type(*held);
}

FormHooks g_form_hooks;

// The Value that stands for an object (one wrapper per object while any copy
// of the Value lives, so that `Is` still works).
[[nodiscard]] wfc::detail::Value wrap_object(RtObject* object) {
    using namespace wfc::detail;
    if (object == nullptr) {
        return Value{Nothing{}};
    }
    if (const auto form = program().form_of.find(object);
        form != program().form_of.end()) {
        if (auto alive = form->second.lock()) {
            return Value{ObjectInstance{std::move(alive)}};
        }
    }
    if (const auto found = program().wrappers.find(object);
        found != program().wrappers.end()) {
        if (auto alive = found->second.lock()) {
            return Value{ObjectInstance{std::move(alive)}};
        }
    }
    auto data = std::make_shared<InstanceData>();
    data->class_name = "wfcnative";
    data->native = std::make_shared<CompiledObject>(object);
    program().wrappers[object] = data;
    return Value{ObjectInstance{std::move(data)}};
}

bool FormHooks::make(const std::string& class_name,
                     wfc::detail::Value& result) {
    const auto found = program().class_records.find(class_name);
    const auto made = found != program().class_records.end()
                          ? find_thunk(found->second, "new:")
                          : -1;
    if (made < 0) {
        return false;
    }
    auto* object = reinterpret_cast<GeneratedFunction<RtObject*>>(
        program().image_base + made)();
    if (object == nullptr) {
        return false;
    }
    result = wrap_object(object);
    object_release(object);  // the Value keeps it
    return true;
}

// The compiled object a Value stands for (null for Nothing and Empty).
[[nodiscard]] RtObject* object_of(const wfc::detail::Value& value,
                                  bool& valid) {
    using namespace wfc::detail;
    valid = true;
    if (const auto* instance = std::get_if<ObjectInstance>(&value)) {
        if (const auto* compiled =
                dynamic_cast<CompiledObject*>(instance->data->native.get())) {
            return compiled->object();
        }
        valid = false;  // an object of the engine: not reachable yet
        return nullptr;
    }
    if (std::holds_alternative<Nothing>(value) ||
        std::holds_alternative<Empty>(value)) {
        return nullptr;
    }
    valid = false;
    return nullptr;
}

void* inline_element(void* base, const std::int32_t index,
                     const std::int32_t lower, const std::int32_t count,
                     const std::int32_t size) {
    if (index < lower || index - lower >= count) {
        raise_error(9);
        return nullptr;
    }
    return static_cast<char*>(base) +
           static_cast<std::int64_t>(index - lower) * size;
}

}  // namespace

bool is_library_function(const std::string_view name) {
    return wfc::detail::NativeEngine::is_library_function(name);
}

namespace {

// The argument of an omitted Optional Variant: an Empty that IsMissing knows.
RtVariant g_missing{1000000000, wfc::detail::Value{wfc::detail::Empty{}}};

// The Nothing an unset `Object` variable holds.
RtVariant g_nothing{1000000000, wfc::detail::Value{wfc::detail::Nothing{}}};

RtVariant* variant_nothing() {
    g_nothing.refs = 1000000000;  // never released
    return &g_nothing;
}

RtVariant* variant_missing() {
    ++g_missing.refs;
    return &g_missing;
}

std::int32_t variant_is_missing(const RtVariant* handle) {
    return handle == &g_missing ? -1 : 0;
}

void randomize(const std::int32_t has_seed, const double seed,
               const std::int32_t is_timer) {
    engine().randomize(has_seed != 0, seed, is_timer != 0);
}

RtVariant* variant_from_object(RtObject* object);

RtString* via_engine_text(std::string_view function,
                          std::vector<wfc::detail::Value> arguments) {
    wfc::detail::NativeError problem;
    auto result = engine().call_function(function, arguments, problem);
    if (!result.has_value()) {
        raise_engine_error(problem);
        return nullptr;
    }
    return make_string(wfc::detail::NativeEngine::render(*result));
}

std::int32_t via_engine_long(std::string_view function,
                             std::vector<wfc::detail::Value> arguments) {
    wfc::detail::NativeError problem;
    auto result = engine().call_function(function, arguments, problem);
    if (!result.has_value()) {
        raise_engine_error(problem);
        return 0;
    }
    const auto number = engine().to_long(*result, problem);
    return number.value_or(0);
}

// The arguments of a late-bound call: handles read upward from the block.
[[nodiscard]] std::vector<wfc::detail::Value> block_values(
    const std::int32_t count, const char* block) {
    std::vector<wfc::detail::Value> values;
    for (std::int32_t i = 0; i < count; ++i) {
        RtVariant* handle;
        std::memcpy(&handle, block + 8 * i, sizeof(handle));
        values.push_back(value_of(handle));
    }
    return values;
}

// Which of the arguments in the block were left out.
[[nodiscard]] std::uint32_t omitted_in(const std::int32_t count,
                                       const char* block) {
    std::uint32_t mask = 0;
    for (std::int32_t i = 0; i < count && i < 32; ++i) {
        RtVariant* handle;
        std::memcpy(&handle, block + 8 * i, sizeof(handle));
        if (handle == &g_missing) {
            mask |= std::uint32_t{1} << i;
        }
    }
    return mask;
}

RtVariant* host_global(const RtString* name) {
    if (view_of(name) == "err") {
        return box(err_object());
    }
    wfc::detail::NativeError problem;
    auto result = engine().global(std::string(view_of(name)), problem);
    if (!result.has_value()) {
        raise_engine_error(problem);
        return nullptr;
    }
    return box(std::move(*result));
}

RtVariant* host_new(const RtString* name) {
    wfc::detail::NativeError problem;
    auto result = engine().new_form(std::string(view_of(name)), problem);
    if (!result.has_value()) {
        raise_engine_error(problem);
        return nullptr;
    }
    return box(std::move(*result));
}

void array_from_string(RtArray** variable, const RtString* text);

// ----- Records -------------------------------------------------------------
//
// The descriptor of a record type (`record_descriptor` in lower.cpp): the
// lower-case name, the size, the count and the offsets of the handles inside,
// a count and for each field its name, its kind and its offset. The kinds are
// 1 Integer, 2 Long, 3 Byte, 4 Boolean, 5 Single, 6 Double, 7 String,
// 8 Variant, 9 a record, 10 an array in place and 11 a dynamic array. A 1
// before the name: the runtime gets such a record, which has numbers only, as
// a String of the bytes it has in memory in VB6 (for a routine of a DLL).

struct RecordShape;

struct RecordField final {
    std::string name;
    std::int32_t kind{};
    std::int32_t offset{};
    std::int32_t lower{};                // 10: the first index,
    std::int32_t count{};                // the number of elements,
    std::int32_t element_size{};         // the size of one;
    std::int32_t element{};              // 10, 11: the kind of an element
    std::int32_t type{};                 // 11: the type code of a whole number
    std::shared_ptr<RecordShape> shape;  // of a record, also in an array
};

struct RecordShape final {
    std::string type;
    bool packed{};
    std::int32_t size{};
    const std::int32_t* handles{};  // a count, then the offsets
    std::vector<RecordField> fields;
};

[[nodiscard]] RecordShape read_shape(const char*& at) {
    RecordShape shape;
    const auto read_int = [&at]() {
        std::int32_t value = 0;
        std::memcpy(&value, at, sizeof(value));
        at += sizeof(value);
        return value;
    };
    const auto read_text = [&]() {
        const auto length = read_int();
        std::string text(at, static_cast<std::size_t>(length));
        at += (length + 3) / 4 * 4;
        return text;
    };
    shape.type = read_text();
    if (shape.type.starts_with('\1')) {
        shape.packed = true;
        shape.type.erase(0, 1);
    }
    shape.size = read_int();
    shape.handles = reinterpret_cast<const std::int32_t*>(at);
    const auto handles = read_int();
    at += 4 * handles;
    const auto count = read_int();
    for (std::int32_t i = 0; i < count; ++i) {
        RecordField field;
        field.name = read_text();
        field.kind = read_int();
        field.offset = read_int();
        bool record = field.kind == 9;
        if (field.kind == 10) {
            field.lower = read_int();
            field.count = read_int();
            field.element_size = read_int();
            field.element = read_int();
            record = field.element == 9;
        } else if (field.kind == 11) {
            field.element = read_int();
            field.type = read_int();
            record = field.element == 3;
        }
        if (record) {
            field.shape = std::make_shared<RecordShape>(read_shape(at));
        }
        shape.fields.push_back(std::move(field));
    }
    return shape;
}

[[nodiscard]] RecordShape shape_of(const RtString* descriptor) {
    const char* at = descriptor->data;
    return read_shape(at);
}

[[nodiscard]] bool read_record(const RecordShape& shape, char* record,
                               const wfc::detail::Value& held);
void fill_array(RtArray** variable, const wfc::detail::Value& source,
                std::int32_t kind, const RecordShape* shape);
[[nodiscard]] bool array_fits(const wfc::detail::ArrayValue& array,
                              ir::ArrayResult wanted);
[[nodiscard]] std::size_t element_index(ir::ArrayResult type);

// `words = Split(text)`: the array a Variant holds becomes the array of the
// variable (element kind 0 whole numbers, 1 fractions, 2 Strings, 4 Variants;
// 6 a Byte array, which also takes the bytes of a String, 7 one that takes the
// ANSI characters of a String). The higher bits are the type the array must
// have (`ir::ArrayResult`).
void array_from_variant(RtArray** variable, const RtVariant* source,
                        std::int32_t kind) {
    const auto wanted = static_cast<ir::ArrayResult>(kind >> 8);
    kind &= 0xFF;
    if (const auto* array =
            std::get_if<wfc::detail::ArrayValue>(&value_of(source));
        array != nullptr && !array->is_type_unknown &&
        (!array_fits(*array, wanted) ||
         ((wanted == ir::ArrayResult::single_precision ||
           wanted == ir::ArrayResult::double_precision) &&
          array->element_type_index != element_index(wanted)) ||
         (wanted == ir::ArrayResult::variant && !array->is_variant_element))) {
        raise_error(13);
        return;
    }
    if (kind == 7) {
        // A control gave text to a Byte array: its ANSI characters.
        kind = 0;
        if (const auto* text = std::get_if<std::string>(&value_of(source))) {
            wfc::detail::ArrayValue bytes{};
            for (const char byte : wfc::detail::text_to_ansi_bytes(*text)) {
                bytes.elements.emplace_back(
                    static_cast<wfc::detail::Byte>(byte));
            }
            const RtVariant* made = box(wfc::detail::Value{std::move(bytes)});
            array_from_variant(variable, made, 0);
            variant_release(const_cast<RtVariant*>(made));
            return;
        }
    }
    if (kind == 6) {
        kind = 0;
        if (const auto* text = std::get_if<std::string>(&value_of(source))) {
            RtString* made = make_string(*text);
            array_from_string(variable, made);
            release(made);
            return;
        }
    }
    fill_array(variable, value_of(source), kind, nullptr);
}

// Writes the value to an element that holds nothing yet; false after an error.
[[nodiscard]] bool fill_element(char* where, const wfc::detail::Value& item,
                                const std::int32_t kind,
                                const RecordShape* shape) {
    wfc::detail::NativeError problem;
    if (kind == 2) {
        const auto text = engine().to_text(item, problem);
        if (!text.has_value()) {
            raise_engine_error(problem);
            return false;
        }
        *reinterpret_cast<RtString**>(where) = make_string(*text);
    } else if (kind == 4) {
        *reinterpret_cast<RtVariant**>(where) = box(item);
    } else if (kind == 3) {
        return read_record(*shape, where, item);
    } else if (kind == 5) {
        bool valid = false;
        RtObject* object = object_of(item, valid);
        if (!valid) {
            raise_error(13);
            return false;
        }
        object_addref(object);
        *reinterpret_cast<RtObject**>(where) = object;
    } else if (kind == 1) {
        const auto number = engine().to_double(item, problem);
        if (!number.has_value()) {
            raise_engine_error(problem);
            return false;
        }
        std::memcpy(where, &*number, sizeof(double));
    } else if (const auto* byte = std::get_if<wfc::detail::Byte>(&item)) {
        const std::int32_t number = *byte;
        std::memcpy(where, &number, sizeof(number));
    } else {
        const auto number = engine().to_long(item, problem);
        if (!number.has_value()) {
            raise_engine_error(problem);
            return false;
        }
        std::memcpy(where, &*number, sizeof(std::int32_t));
    }
    return true;
}

void fill_array(RtArray** variable, const wfc::detail::Value& source,
                const std::int32_t kind, const RecordShape* shape) {
    const auto* held = std::get_if<wfc::detail::ArrayValue>(&source);
    if (held == nullptr) {
        raise_error(13);
        return;
    }
    if (!held->is_allocated && (kind == 3 || held->is_dynamic)) {
        array_release(*variable);  // an array without elements yet
        *variable = nullptr;
        return;
    }
    const auto count = static_cast<std::int32_t>(held->elements.size());
    const bool fixed = *variable != nullptr && (*variable)->fixed != 0;
    if (fixed && (*variable)->count != count) {
        return;  // an array of fixed size does not take another size
    }
    RtArray header{};
    header.fixed = fixed ? 1 : 0;
    header.kind = kind;
    header.dims = 1;
    header.size = kind == 0 ? 4 : 8;
    if (*variable != nullptr && (*variable)->kind == kind) {
        header.element = (*variable)->element;
    }
    if (kind == 3) {
        header.size = shape->size;
        header.strings = shape->handles;
    }
    header.count = count;
    header.bounds[0] =
        RtBound{static_cast<std::int32_t>(held->lower_bound),
                static_cast<std::int32_t>(held->lower_bound) + count - 1};
    if (held->dimensions.size() > 1U) {
        // Both keep the elements in row-major order.
        if (held->dimensions.size() > 3U) {
            raise_error(13);
            return;
        }
        header.dims = static_cast<std::int32_t>(held->dimensions.size());
        for (std::size_t d = 0; d < held->dimensions.size(); ++d) {
            header.bounds[d] =
                RtBound{static_cast<std::int32_t>(held->dimensions[d].first),
                        static_cast<std::int32_t>(held->dimensions[d].second)};
        }
    }
    auto* array = static_cast<RtArray*>(std::calloc(
        1, sizeof(RtArray) + static_cast<std::size_t>(count) *
                                 static_cast<std::size_t>(header.size)));
    if (array == nullptr) {
        raise_error(7);
        return;
    }
    *array = header;
    for (std::int32_t i = 0; i < count; ++i) {
        if (!fill_element(
                data_of(array) + static_cast<std::size_t>(i) * header.size,
                held->elements[static_cast<std::size_t>(i)], kind, shape)) {
            array_release(array);
            return;
        }
    }
    if (RtArray *const old = *variable;
        old != nullptr && old->kind == array->kind &&
        old->size == array->size && old->count == count &&
        (old->fixed == kInRecord ||
         (old->dims == array->dims &&
          std::equal(std::begin(old->bounds),
                     std::begin(old->bounds) + old->dims,
                     std::begin(array->bounds),
                     [](const RtBound& a, const RtBound& b) {
                         return a.lower == b.lower && a.upper == b.upper;
                     })))) {
        // The elements stay where they are: a ByRef parameter may be one.
        std::swap_ranges(
            data_of(old),
            data_of(old) + static_cast<std::size_t>(count) * element_size(old),
            data_of(array));
        array_release(array);
        return;
    }
    array_release(*variable);
    *variable = array;
}

// `bytes = text`: the UTF-16 bytes of the text, one per element.
void array_from_string(RtArray** variable, const RtString* text) {
    // A last lone byte (`StrConv("abc", vbFromUnicode)`) is one element.
    const std::string bytes =
        wfc::detail::string_to_bytes(std::string(view_of(text)));
    const auto count = static_cast<std::int32_t>(bytes.size());
    RtArray header{};
    header.kind = 0;
    header.dims = 1;
    header.size = 4;
    header.count = count;
    header.bounds[0] = RtBound{0, count - 1};
    auto* array = static_cast<RtArray*>(
        std::calloc(1, sizeof(RtArray) + static_cast<std::size_t>(count) * 4U));
    if (array == nullptr) {
        raise_error(7);
        return;
    }
    *array = header;
    for (std::int32_t i = 0; i < count; ++i) {
        const std::int32_t value =
            static_cast<std::uint8_t>(bytes[static_cast<std::size_t>(i)]);
        std::memcpy(data_of(array) + static_cast<std::size_t>(i) * 4U, &value,
                    sizeof(value));
    }
    array_release(*variable);
    *variable = array;
}

// `text = bytes`: the bytes are UTF-16 units.
RtString* string_from_array(const RtArray* array) {
    if (array == nullptr || array->dims != 1) {
        return make_string(std::string());
    }
    const char* base = reinterpret_cast<const char*>(array) + sizeof(RtArray);
    std::string bytes;
    bytes.reserve(static_cast<std::size_t>(array->count));
    for (std::int32_t i = 0; i < array->count; ++i) {
        std::int32_t value;
        std::memcpy(&value, base + static_cast<std::size_t>(i) * 4U,
                    sizeof(value));
        bytes.push_back(static_cast<char>(value & 0xFF));
    }
    return make_string(wfc::detail::bytes_to_string(bytes));
}

[[nodiscard]] std::optional<wfc::detail::Value> record_value(
    const RecordShape& shape, const char* record);

// `Join(words, " ")`, `v = a`: a one-dimensional array as the array a Variant
// holds (element kinds as for array_from_variant; `type` tells the elements of
// one kind apart: 1 Integer, 2 Byte, 3 Boolean, 4 Object, 5 Single,
// 6 Long, 7 Double, 8 String and 9 Variant, of an array that may have no
// elements yet; 0 is any other).
[[nodiscard]] std::optional<wfc::detail::Value> array_value(
    const RtArray* array, const std::int32_t type, const RecordShape* shape,
    const bool with_elements = true) {
    if (array == nullptr && type != 0) {
        // `Dim b() As Byte` without elements: the type is known.
        using namespace wfc::detail;
        ArrayValue unset{};
        unset.is_dynamic = true;
        unset.is_allocated = false;
        unset.is_object_element = type == 4;
        unset.element_type_index = type == 2   ? Value{Byte{}}.index()
                                   : type == 1 ? Value{Int16{}}.index()
                                   : type == 3 ? Value{false}.index()
                                   : type == 4 ? Value{Nothing{}}.index()
                                   : type == 5 ? Value{0.0F}.index()
                                   : type == 7 ? Value{0.0}.index()
                                   : type == 8 ? Value{std::string{}}.index()
                                   : type == 9 ? Value{Empty{}}.index()
                                               : Value{Integer{}}.index();
        unset.is_variant_element = type == 9;
        return Value{std::move(unset)};
    }
    if (array == nullptr || array->dims < 1 || array->dims > 3 ||
        (array->kind == 3) != (shape != nullptr)) {
        raise_error(13);
        return std::nullopt;
    }
    // An array of objects stays an array of objects.
    wfc::detail::ArrayValue held{};
    held.lower_bound = array->bounds[0].lower;
    if (array->dims > 1) {
        // Both keep the elements in row-major order.
        for (std::int32_t d = 0; d < array->dims; ++d) {
            held.dimensions.emplace_back(array->bounds[d].lower,
                                         array->bounds[d].upper);
        }
    }
    // The element type, so the runtime sees a Byte array as one.
    // The elements of an array of Object are Variants that hold one.
    const bool of_objects = array->kind == 4 && type == 4;
    held.is_variant_element =
        array->kind == 4 && !of_objects && array->element == 0;
    held.is_object_element = array->kind == 5 || array->kind == 3 || of_objects;
    if (shape != nullptr) {
        held.element_class_name = shape->type;
    }
    held.element_type_index =
        array->kind == 4   ? value_of(typed_zero(array->element)).index()
        : array->kind == 2 ? wfc::detail::Value{std::string{}}.index()
        : array->kind == 1 ? (type == 5 ? wfc::detail::Value{0.0F}.index()
                                        : wfc::detail::Value{0.0}.index())
        : type == 2        ? wfc::detail::Value{wfc::detail::Byte{}}.index()
        : type == 1        ? wfc::detail::Value{wfc::detail::Int16{}}.index()
        : type == 3        ? wfc::detail::Value{false}.index()
                           : wfc::detail::Value{wfc::detail::Integer{}}.index();
    if (!with_elements) {
        // As array_shape gives it.
        if (held.dimensions.empty()) {
            held.dimensions.emplace_back(array->bounds[0].lower,
                                         array->bounds[0].upper);
        }
        return wfc::detail::Value{std::move(held)};
    }
    held.elements.reserve(static_cast<std::size_t>(array->count));
    const char* base = reinterpret_cast<const char*>(array) + sizeof(RtArray);
    for (std::int32_t i = 0; i < array->count; ++i) {
        const char* where = base + static_cast<std::size_t>(i) * array->size;
        if (array->kind == 2) {
            const RtString* text;
            std::memcpy(&text, where, sizeof(text));
            held.elements.emplace_back(std::string(view_of(text)));
        } else if (array->kind == 4) {
            const RtVariant* item;
            std::memcpy(&item, where, sizeof(item));
            held.elements.push_back(
                of_objects && item == nullptr
                    ? wfc::detail::Value{wfc::detail::Nothing{}}
                    : value_of(item));
        } else if (array->kind == 3) {
            auto item = record_value(*shape, where);
            if (!item.has_value()) {
                return std::nullopt;
            }
            held.elements.push_back(std::move(*item));
        } else if (array->kind == 5) {
            RtObject* item;
            std::memcpy(&item, where, sizeof(item));
            held.elements.push_back(wrap_object(item));
        } else if (array->kind == 1) {
            double number;
            std::memcpy(&number, where, sizeof(number));
            if (type == 5) {
                held.elements.emplace_back(static_cast<float>(number));
            } else {
                held.elements.emplace_back(number);
            }
        } else {
            std::int32_t number;
            std::memcpy(&number, where, sizeof(number));
            if (type == 2) {
                held.elements.emplace_back(
                    static_cast<wfc::detail::Byte>(number));
            } else if (type == 1) {
                held.elements.emplace_back(
                    static_cast<wfc::detail::Int16>(number));
            } else if (type == 3) {
                held.elements.emplace_back(number != 0);
            } else {
                held.elements.emplace_back(
                    static_cast<wfc::detail::Integer>(number));
            }
        }
    }
    return wfc::detail::Value{std::move(held)};
}

// The elements of an array of the type, as the runtime tells types apart.
[[nodiscard]] std::size_t element_index(const ir::ArrayResult type) {
    using namespace wfc::detail;
    using ir::ArrayResult;
    return type == ArrayResult::integer            ? Value{Int16{}}.index()
           : type == ArrayResult::byte             ? Value{Byte{}}.index()
           : type == ArrayResult::boolean          ? Value{false}.index()
           : type == ArrayResult::object           ? Value{Nothing{}}.index()
           : type == ArrayResult::single_precision ? Value{0.0F}.index()
           : type == ArrayResult::double_precision ? Value{0.0}.index()
           : type == ArrayResult::string   ? Value{std::string{}}.index()
           : type == ArrayResult::variant  ? Value{Empty{}}.index()
           : type == ArrayResult::date     ? Value{DateValue{}}.index()
           : type == ArrayResult::currency ? Value{Currency{}}.index()
                                           : Value{Integer{}}.index();
}

// The arrays that ByRef Variant parameters stand for now, the innermost call
// last. The parameter holds a copy; `before` holds that copy too, so the first
// change gives the parameter an array of its own, and nothing goes back when
// there was none.
struct LentArray final {
    RtVariant** place;
    RtArray** variable;
    ir::ArrayResult type;
    std::int32_t kind;
    RtVariant* before;
};
std::vector<LentArray>& lent_arrays() {
    static std::vector<LentArray> list;
    return list;
}

void array_lend(RtVariant** place, RtArray** variable, const std::int32_t code,
                const std::int32_t earlier) {
    using namespace wfc::detail;
    const auto type = static_cast<ir::ArrayResult>(code & 0xFF);
    const std::int32_t kind = code >> 8;
    const RtArray* const array = *variable;
    std::optional<Value> value;
    if (array == nullptr) {
        ArrayValue unset{};
        unset.is_allocated = false;
        unset.is_object_element = kind == 5 || type == ir::ArrayResult::object;
        unset.is_variant_element = type == ir::ArrayResult::variant;
        unset.element_type_index = unset.is_object_element
                                       ? Value{Nothing{}}.index()
                                       : element_index(type);
        value = Value{std::move(unset)};
    } else {
        value = array_value(array,
                            type == ir::ArrayResult::byte               ? 2
                            : type == ir::ArrayResult::integer          ? 1
                            : type == ir::ArrayResult::boolean          ? 3
                            : type == ir::ArrayResult::object           ? 4
                            : type == ir::ArrayResult::single_precision ? 5
                                                                        : 0,
                            nullptr);
    }
    if (!value.has_value()) {
        // The call is not made: its other arrays are not lent any more.
        for (std::int32_t i = 0; i < earlier; ++i) {
            variant_release(lent_arrays().back().before);
            lent_arrays().pop_back();
        }
        return;
    }
    std::get<ArrayValue>(*value).is_dynamic =
        array == nullptr || array->fixed == 0;
    RtVariant* const held = box(std::move(*value));
    variant_assign(place, held);
    lent_arrays().push_back(LentArray{place, variable, type, kind, held});
}

[[nodiscard]] LentArray* lent_array_at(RtVariant* const* place) {
    auto& list = lent_arrays();
    const auto found =
        std::find_if(list.rbegin(), list.rend(),
                     [&](const LentArray& one) { return one.place == place; });
    return found == list.rend() ? nullptr : &*found;
}

void array_return(RtVariant** place, const RtVariant* now) {
    using namespace wfc::detail;
    const auto* const found = lent_array_at(place);
    if (found == nullptr) {
        return;
    }
    const LentArray lent = *found;
    lent_arrays().erase(lent_arrays().begin() + (found - lent_arrays().data()));
    const auto* after = std::get_if<ArrayValue>(&value_of(now));
    if (now == lent.before || after == nullptr) {
        variant_release(lent.before);
        return;
    }
    const auto& before = std::get<ArrayValue>(value_of(lent.before));
    RtArray* const array = *lent.variable;
    if (!after->is_allocated && after->is_dynamic) {
        array_release(array);
        *lent.variable = nullptr;
    } else if (array != nullptr && before.is_allocated &&
               before.lower_bound == after->lower_bound &&
               before.dimensions == after->dimensions &&
               before.elements.size() == after->elements.size() &&
               static_cast<std::size_t>(array->count) ==
                   after->elements.size()) {
        // Only what changed: the procedure may have changed other elements of
        // the array by its own name.
        for (std::size_t i = 0; i < after->elements.size(); ++i) {
            if (before.elements[i] == after->elements[i]) {
                continue;
            }
            alignas(8) char made[8] = {};
            if (!fill_element(made, after->elements[i], lent.kind, nullptr)) {
                break;
            }
            char* const where =
                data_of(array) + i * static_cast<std::size_t>(array->size);
            alignas(8) char old[8] = {};
            std::memcpy(old, where, static_cast<std::size_t>(array->size));
            std::memcpy(where, made, static_cast<std::size_t>(array->size));
            if (lent.kind == 2) {
                release(*reinterpret_cast<RtString**>(old));
            } else if (lent.kind == 4) {
                variant_release(*reinterpret_cast<RtVariant**>(old));
            } else if (lent.kind == 5) {
                object_release(*reinterpret_cast<RtObject**>(old));
            }
        }
    } else {
        fill_array(lent.variable, value_of(now), lent.kind, nullptr);
    }
    variant_release(lent.before);
}

void lent_array_check(RtVariant** place, const RtVariant* value,
                      const std::int32_t code) {
    using namespace wfc::detail;
    if (lent_arrays().empty()) {
        return;
    }
    const auto* const lent = lent_array_at(place);
    if (lent == nullptr) {
        return;
    }
    const auto& before = std::get<ArrayValue>(value_of(lent->before));
    if (code >= -2 && code != -1) {
        if (!before.is_dynamic) {
            raise_error(10);
        } else if (code >= 0 && element_index(static_cast<ir::ArrayResult>(
                                    code)) != before.element_type_index) {
            raise_error(13);
        }
        return;
    }
    if (code == -3) {
        raise_error(13);
        return;
    }
    const auto* given = std::get_if<ArrayValue>(&value_of(value));
    if (given == nullptr ||
        given->element_type_index != before.element_type_index ||
        given->is_variant_element != before.is_variant_element ||
        given->is_object_element != before.is_object_element) {
        raise_error(458);
    }
}

// `F = value` in a function declared `As Byte()`: the array becomes its
// result. Its type is checked, and a String becomes its bytes.
// Whether the array has elements of the type (true where any will do).
bool array_fits(const wfc::detail::ArrayValue& array,
                const ir::ArrayResult wanted) {
    using namespace wfc::detail;
    using ir::ArrayResult;
    const bool plain = !array.is_variant_element && !array.is_object_element;
    switch (wanted) {
        case ArrayResult::integer:
        case ArrayResult::byte:
        case ArrayResult::boolean:
        case ArrayResult::long_integer:
        case ArrayResult::string:
            return plain && array.element_type_index == element_index(wanted);
        case ArrayResult::single_precision:
        case ArrayResult::double_precision:
            // The arrays of compiled code hold a Single as a Double.
            return plain && (array.element_type_index == Value{0.0}.index() ||
                             array.element_type_index == Value{0.0F}.index());
        default:
            return true;
    }
}

RtVariant* array_result(RtVariant* value, const std::int32_t code) {
    using namespace wfc::detail;
    using ir::ArrayResult;
    const auto wanted =
        static_cast<ArrayResult>(code & (ir::kArrayResultStart - 1));
    const std::size_t element = element_index(wanted);
    if ((code & ir::kArrayResultStart) != 0) {
        ArrayValue unset{};
        unset.is_dynamic = true;
        unset.is_allocated = false;
        unset.is_object_element = wanted == ArrayResult::object;
        unset.is_variant_element = wanted == ArrayResult::variant;
        unset.element_type_index = element;
        return box(Value{std::move(unset)});
    }
    const auto& given = value_of(value);
    if (const auto* text = std::get_if<std::string>(&given);
        text != nullptr && wanted == ArrayResult::byte) {
        ArrayValue bytes{};
        bytes.is_dynamic = true;
        bytes.element_type_index = element;
        const std::string units = string_to_bytes(*text);
        bytes.elements.reserve(units.size());
        for (const char byte : units) {
            bytes.elements.emplace_back(static_cast<Byte>(byte));
        }
        return box(Value{std::move(bytes)});
    }
    const auto* array = std::get_if<ArrayValue>(&given);
    if (array == nullptr || !array_fits(*array, wanted)) {
        raise_error(13);
        return nullptr;
    }
    return variant_retain(value);
}

RtVariant* array_to_variant(const RtArray* array, const std::int32_t type) {
    auto value = array_value(array, type & (ir::kArrayShapeOnly - 1), nullptr,
                             (type & ir::kArrayShapeOnly) == 0);
    return value.has_value() ? box(std::move(*value)) : nullptr;
}

// What a cell of a record holds (the kinds of `RecordField`); nothing for the
// null handle of a Variant, which keeps the default of its type.
[[nodiscard]] std::optional<wfc::detail::Value> cell_value(
    const std::int32_t kind, const char* where) {
    using wfc::detail::Value;
    if (kind <= 4) {
        std::int32_t number = 0;
        std::memcpy(&number, where, sizeof(number));
        return kind == 1   ? Value{static_cast<wfc::detail::Int16>(number)}
               : kind == 2 ? Value{static_cast<wfc::detail::Integer>(number)}
               : kind == 3 ? Value{static_cast<wfc::detail::Byte>(number)}
                           : Value{number != 0};
    }
    if (kind <= 6) {
        double number = 0;
        std::memcpy(&number, where, sizeof(number));
        return kind == 5 ? Value{static_cast<float>(number)} : Value{number};
    }
    if (kind == 8) {
        const RtVariant* held = nullptr;
        std::memcpy(&held, where, sizeof(held));
        return held == nullptr ? std::nullopt
                               : std::optional<Value>{value_of(held)};
    }
    const RtString* text = nullptr;
    std::memcpy(&text, where, sizeof(text));
    return Value{std::string(view_of(text))};
}

void store_cell(const std::int32_t kind, char* where,
                const wfc::detail::Value& value) {
    wfc::detail::NativeError problem;
    if (kind == 8) {
        RtVariant** cell = reinterpret_cast<RtVariant**>(where);
        RtVariant* made = box(value);
        variant_release(*cell);
        *cell = made;
    } else if (kind == 7) {
        RtString** cell = reinterpret_cast<RtString**>(where);
        const auto text = engine().to_text(value, problem);
        RtString* made = make_string(text.value_or(std::string{}));
        release(*cell);
        *cell = made;
    } else if (kind == 5 || kind == 6) {
        const double number = engine().to_double(value, problem).value_or(0.0);
        std::memcpy(where, &number, sizeof(number));
    } else {
        const std::int32_t number =
            engine().to_long(value, problem).value_or(0);
        std::memcpy(where, &number, sizeof(number));
    }
}

// Hands `visit` each field of a packed record: its place in the compiled
// record, the bytes of a value of its type and their place in memory, where a
// field is aligned to its size, at most 4. Gives the size in memory.
template <typename Visit>
std::size_t each_packed_field(const RecordShape& shape, const Visit& visit) {
    std::size_t at = 0;
    std::size_t alignment = 1;
    for (const auto& field : shape.fields) {
        const std::size_t size = field.kind == 3                      ? 1U
                                 : field.kind == 1 || field.kind == 4 ? 2U
                                 : field.kind == 6                    ? 8U
                                                                      : 4U;
        const std::size_t align = std::min<std::size_t>(size, 4U);
        at = (at + align - 1U) / align * align;
        alignment = std::max(alignment, align);
        visit(field, at, size);
        at += size;
    }
    return (at + alignment - 1U) / alignment * alignment;
}

// A compiled record keeps whole numbers in 4 bytes (True is not 0) and
// fractions as a Double.
[[nodiscard]] std::string packed_record(const RecordShape& shape,
                                        const char* record) {
    std::string bytes;
    const std::size_t whole = each_packed_field(
        shape, [&](const RecordField& field, const std::size_t at,
                   const std::size_t size) {
            bytes.resize(at + size, '\0');
            const char* where = record + field.offset;
            if (field.kind == 5) {
                double number = 0;
                std::memcpy(&number, where, sizeof(number));
                const auto single = static_cast<float>(number);
                std::memcpy(bytes.data() + at, &single, size);
            } else if (field.kind == 4) {
                std::int32_t flag = 0;
                std::memcpy(&flag, where, sizeof(flag));
                const std::int16_t word = flag != 0 ? -1 : 0;
                std::memcpy(bytes.data() + at, &word, size);
            } else {
                std::memcpy(bytes.data() + at, where, size);
            }
        });
    bytes.resize(whole, '\0');
    return bytes;
}

void unpack_record(const RecordShape& shape, char* record,
                   const std::string& bytes) {
    static_cast<void>(each_packed_field(
        shape, [&](const RecordField& field, const std::size_t at,
                   const std::size_t size) {
            if (at + size > bytes.size()) {
                return;
            }
            const char* from = bytes.data() + at;
            char* where = record + field.offset;
            if (field.kind == 5) {
                float single = 0;
                std::memcpy(&single, from, size);
                const double number = single;
                std::memcpy(where, &number, sizeof(number));
            } else if (field.kind == 6) {
                std::memcpy(where, from, size);
            } else {
                std::int32_t number = 0;
                if (size == 2U) {
                    std::int16_t word = 0;
                    std::memcpy(&word, from, size);
                    number = field.kind == 4 ? (word != 0 ? -1 : 0) : word;
                } else {
                    std::memcpy(&number, from, size);
                }
                std::memcpy(where, &number, sizeof(number));
            }
        }));
}

// The record of the engine that has the fields of a compiled one.
std::optional<wfc::detail::Value> record_value(const RecordShape& shape,
                                               const char* record) {
    using wfc::detail::NativeEngine;
    if (shape.packed) {
        return wfc::detail::Value{packed_record(shape, record)};
    }
    wfc::detail::NativeError problem;
    auto made = engine().new_record(shape.type, problem);
    if (!made.has_value()) {
        raise_engine_error(problem);
        return std::nullopt;
    }
    for (const auto& field : shape.fields) {
        const char* where = record + field.offset;
        std::optional<wfc::detail::Value> value;
        if (field.kind == 9) {
            value = record_value(*field.shape, where);
            if (!value.has_value()) {
                return std::nullopt;
            }
        } else if (field.kind == 10) {
            // The array the type declares, with the elements of the record.
            auto whole = NativeEngine::field(*made, field.name);
            auto* array = std::get_if<wfc::detail::ArrayValue>(&whole);
            if (array == nullptr) {
                continue;
            }
            array->elements.resize(static_cast<std::size_t>(field.count));
            for (std::int32_t i = 0; i < field.count; ++i) {
                const char* cell =
                    where + static_cast<std::size_t>(i) *
                                static_cast<std::size_t>(field.element_size);
                auto item = field.element == 9
                                ? record_value(*field.shape, cell)
                                : cell_value(field.element, cell);
                if (item.has_value()) {
                    array->elements[static_cast<std::size_t>(i)] =
                        std::move(*item);
                } else if (field.element == 9) {
                    return std::nullopt;
                }
            }
            value = std::move(whole);
        } else if (field.kind == 11) {
            const RtArray* array = nullptr;
            std::memcpy(&array, where, sizeof(array));
            if (array == nullptr) {
                continue;  // not dimensioned yet
            }
            value = array_value(array, field.type, field.shape.get());
            if (!value.has_value()) {
                return std::nullopt;
            }
            if (auto* whole = std::get_if<wfc::detail::ArrayValue>(&*value)) {
                whole->is_dynamic = true;
            }
        } else {
            value = cell_value(field.kind, where);
        }
        if (value.has_value()) {
            NativeEngine::set_field(*made, field.name, std::move(*value));
        }
    }
    return made;
}

// Gives a compiled record the fields of one of the engine. Anything but a
// record of its type is error 13.
bool read_record(const RecordShape& shape, char* record,
                 const wfc::detail::Value& held) {
    using wfc::detail::NativeEngine;
    if (const auto* bytes = std::get_if<std::string>(&held);
        shape.packed && bytes != nullptr) {
        unpack_record(shape, record, *bytes);
        return true;
    }
    if (engine().record_type(held) != shape.type) {
        raise_error(13);
        return false;
    }
    for (const auto& field : shape.fields) {
        char* where = record + field.offset;
        const auto value = NativeEngine::field(held, field.name);
        if (field.kind == 9) {
            if (!read_record(*field.shape, where, value)) {
                return false;
            }
        } else if (field.kind == 10) {
            const auto* array = std::get_if<wfc::detail::ArrayValue>(&value);
            for (std::int32_t i = 0;
                 array != nullptr && i < field.count &&
                 static_cast<std::size_t>(i) < array->elements.size();
                 ++i) {
                char* cell =
                    where + static_cast<std::size_t>(i) *
                                static_cast<std::size_t>(field.element_size);
                const auto& item = array->elements[static_cast<std::size_t>(i)];
                if (field.element != 9) {
                    store_cell(field.element, cell, item);
                } else if (!read_record(*field.shape, cell, item)) {
                    return false;
                }
            }
        } else if (field.kind == 11) {
            RtArray** cell = reinterpret_cast<RtArray**>(where);
            const auto* array = std::get_if<wfc::detail::ArrayValue>(&value);
            if (array == nullptr || !array->is_allocated) {
                array_release(*cell);
                *cell = nullptr;
                continue;
            }
            fill_array(cell, value, field.element, field.shape.get());
            if (error_pending()) {
                return false;
            }
        } else {
            store_cell(field.kind, where, value);
        }
    }
    return true;
}

RtVariant* udt_to_engine(const RtString* descriptor, const char* record) {
    auto made = record_value(shape_of(descriptor), record);
    return made.has_value() ? box(std::move(*made)) : nullptr;
}

void udt_from_engine(const RtString* descriptor, char* record,
                     const RtVariant* held) {
    static_cast<void>(
        read_record(shape_of(descriptor), record, value_of(held)));
}

// A whole array of records as the array a Variant holds, and back.
RtVariant* records_to_variant(const RtArray* array,
                              const RtString* descriptor) {
    const auto shape = shape_of(descriptor);
    if (array == nullptr) {
        wfc::detail::ArrayValue none{};
        none.is_dynamic = true;
        none.is_allocated = false;
        none.is_object_element = true;
        none.element_class_name = shape.type;
        return box(wfc::detail::Value{std::move(none)});
    }
    auto value = array_value(array, 0, &shape);
    return value.has_value() ? box(std::move(*value)) : nullptr;
}

void records_from_variant(RtArray** variable, const RtVariant* source,
                          const RtString* descriptor) {
    const auto shape = shape_of(descriptor);
    fill_array(variable, value_of(source), 3, &shape);
}

// `RaiseEvent Name(args)`: every sink of the object runs its handler.
void raise_event(RtObject* source, const RtString* name,
                 const std::int32_t count, const char* block) {
    const auto found = program().event_sinks.find(source);
    const auto link = program().form_of.find(source);
    const auto form =
        link != program().form_of.end() ? link->second.lock() : nullptr;
    if (found == program().event_sinks.end() && form == nullptr &&
        !program().event_hook) {
        return;
    }
    const auto sinks = found != program().event_sinks.end()
                           ? found->second  // handlers may change the list
                           : std::vector<EventSink>{};
    auto arguments = block_values(count, block);
    // By-reference arguments (Cancel) are handed back through the block.
    const auto hand_back = [&]() {
        auto* slots = const_cast<char*>(block);
        for (std::int32_t i = 0; i < count; ++i) {
            RtVariant* old;
            std::memcpy(&old, slots + 8 * i, sizeof(old));
            RtVariant* now = box(arguments[static_cast<std::size_t>(i)]);
            variant_release(old);
            std::memcpy(slots + 8 * i, &now, sizeof(now));
        }
    };
    if (program().event_hook) {
        LibraryFailure failure;
        program().event_hook(source, std::string(view_of(name)), arguments,
                             failure);
        if (failure.number != 0) {
            raise_failure(failure);
            return;
        }
    }
    if (form != nullptr) {
        wfc::detail::NativeError problem;
        if (!engine().raise_user_control_event(
                *form, lower_text(std::string(view_of(name))), arguments,
                problem)) {
            raise_failure(problem);
            return;
        }
    }
    for (const auto& item : sinks) {
        std::vector<wfc::detail::CallArgument> call;
        for (auto& argument : arguments) {
            call.push_back(
                wfc::detail::CallArgument{argument, &argument, false, {}});
        }
        wfc::detail::Value ignored{wfc::detail::Empty{}};
        wfc::detail::NativeFailure failure;
        object_addref(item.sink);
        static_cast<void>(call_member_by_name(
            item.sink, item.prefix + std::string(view_of(name)), false, nullptr,
            call, ignored, failure));
        object_release(item.sink);
        if (failure.number != 0) {
            raise_failure(failure);
            return;
        }
    }
    hand_back();
}

// `AddressOf Proc` (REQ-0307): the routine a DLL calls runs the procedure
// through its forwarder in the class WfcCallbacks. The shape says how each
// parameter is passed: 'v' ByVal or 'r' ByRef, then l, i, b, o, s or d.

[[nodiscard]] wfc::detail::Value callback_value(const char type,
                                                const void* at) {
    using wfc::detail::Value;
    switch (type) {
        case 'i': {
            wfc::detail::Int16 v{};
            std::memcpy(&v, at, sizeof v);
            return Value{v};
        }
        case 'b': {
            wfc::detail::Byte v{};
            std::memcpy(&v, at, sizeof v);
            return Value{v};
        }
        case 'o': {
            wfc::detail::Int16 v{};
            std::memcpy(&v, at, sizeof v);
            return Value{v != 0};
        }
        case 's': {
            float v{};
            std::memcpy(&v, at, sizeof v);
            return Value{v};
        }
        case 'd': {
            double v{};
            std::memcpy(&v, at, sizeof v);
            return Value{v};
        }
        default: {
            wfc::detail::Integer v{};
            std::memcpy(&v, at, sizeof v);
            return Value{v};
        }
    }
}

void callback_store(const char type, const wfc::detail::Value& value,
                    void* at) {
    const double number = wfc::detail::as_double(value);
    switch (type) {
        case 'i':
        case 'o': {
            const auto v =
                std::holds_alternative<bool>(value)
                    ? static_cast<std::int16_t>(std::get<bool>(value) ? -1 : 0)
                    : static_cast<std::int16_t>(number);
            std::memcpy(at, &v, sizeof v);
            break;
        }
        case 'b': {
            const auto v = static_cast<std::uint8_t>(number);
            std::memcpy(at, &v, sizeof v);
            break;
        }
        case 's': {
            const auto v = static_cast<float>(number);
            std::memcpy(at, &v, sizeof v);
            break;
        }
        case 'd':
            std::memcpy(at, &number, sizeof number);
            break;
        default: {
            const auto v = static_cast<std::int32_t>(number);
            std::memcpy(at, &v, sizeof v);
            break;
        }
    }
}

std::intptr_t run_compiled_callback(void* const owner, const std::string& key,
                                    const std::intptr_t* raw,
                                    const std::size_t count) {
    const wfc::detail::ProgramScope scope(static_cast<ProgramState*>(owner));
    const auto found = program().callback_shapes.find(key);
    if (found == program().callback_shapes.end() ||
        (program().error.pending != nullptr && *program().error.pending != 0)) {
        return 0;
    }
    const std::string shape = found->second;
    if (program().callbacks == nullptr) {
        const auto record = program().class_records.find("wfccallbacks");
        if (record == program().class_records.end()) {
            return 0;
        }
        const auto made = find_thunk(record->second, "new:");
        if (made < 0) {
            return 0;
        }
        program().callbacks = reinterpret_cast<GeneratedFunction<RtObject*>>(
            program().image_base + made)();
        if (program().callbacks == nullptr) {
            return 0;
        }
    }
    const std::size_t total = std::min(count, shape.size() / 2U);
    std::vector<wfc::detail::Value> held(total);
    std::vector<wfc::detail::CallArgument> call;
    for (std::size_t i = 0; i < total; ++i) {
        const bool by_value = shape[2 * i] == 'v' || raw[i] == 0;
        const char type = shape[2 * i + 1];
        if (by_value) {
            // The slot's bytes, little-endian, with room for the widest
            // value callback_value reads.
            std::array<unsigned char, 16> slot{};
            std::memcpy(slot.data(), &raw[i], sizeof raw[i]);
            held[i] = callback_value(type, slot.data());
        } else {
            held[i] =
                callback_value(type, reinterpret_cast<const void*>(raw[i]));
        }
        call.push_back(wfc::detail::CallArgument{held[i], &held[i], false, {}});
    }
    wfc::detail::Value result{wfc::detail::Empty{}};
    wfc::detail::NativeFailure failure;
    static_cast<void>(call_member_by_name(program().callbacks, "wfccb_" + key,
                                          false, nullptr, call, result,
                                          failure));
    if (failure.number != 0) {
        raise_failure(failure);
        return 0;
    }
    for (std::size_t i = 0; i < total; ++i) {
        if (shape[2 * i] == 'r' && raw[i] != 0) {
            callback_store(shape[2 * i + 1], held[i],
                           reinterpret_cast<void*>(raw[i]));
        }
    }
    if (const auto* flag = std::get_if<bool>(&result)) {
        return *flag ? -1 : 0;
    }
    if (std::holds_alternative<wfc::detail::Empty>(result)) {
        return 0;
    }
    return static_cast<std::intptr_t>(
        static_cast<std::int64_t>(wfc::detail::as_double(result)));
}

std::int32_t callback_address(const RtString* name, const RtString* shape) {
    const std::string key(view_of(name));
    program().callback_shapes[key] = std::string(view_of(shape));
    void* const entry =
        wfc::detail::callback_entry(&program(), &run_compiled_callback, key,
                                    program().callback_shapes[key].size() / 2U);
    if (entry == nullptr) {
        raise_error(7);
        return 0;
    }
    return static_cast<std::int32_t>(reinterpret_cast<std::intptr_t>(entry));
}

// The member of a late-bound call and the names of its arguments: the text
// the compiler made, "add(,qty)" for `x.Add 1, Qty:=2`.
struct MemberCall final {
    std::string name;
    std::vector<std::string> names;  // empty when no argument has one
    std::string kinds;               // of the variables given: t, o, v or blank
    std::uint32_t omitted{};

    MemberCall(const RtString* text, const std::int32_t count,
               const char* block)
        : name(view_of(text)), omitted(omitted_in(count, block)) {
        const auto open = name.find('(');
        if (open == std::string::npos) {
            return;
        }
        std::string one;
        for (std::size_t i = open + 1U; i < name.size(); ++i) {
            if (name[i] == ',' || name[i] == ')') {
                names.push_back(std::exchange(one, {}));
                kinds.resize(names.size(), ' ');
            } else if (name[i] == '&') {
                kinds += name[++i];
            } else {
                one += name[i];
            }
        }
        name.erase(open);
        if (std::all_of(names.begin(), names.end(),
                        [](const auto& each) { return each.empty(); })) {
            names.clear();
        }
    }

    // The values of the block for a member of compiled code. An array stays
    // where it is: `lent` holds it and the value is its shape.
    [[nodiscard]] std::vector<wfc::detail::Value> lend_arrays(
        const std::int32_t count, const char* block,
        std::vector<std::optional<LentVariant>>& lent) const {
        std::vector<wfc::detail::Value> values;
        for (std::int32_t i = 0; i < count; ++i) {
            RtVariant* handle;
            std::memcpy(&handle, block + 8 * i, sizeof(handle));
            const auto& value = value_of(handle);
            const auto at = static_cast<std::size_t>(i);
            const auto* array = std::get_if<wfc::detail::ArrayValue>(&value);
            if (array == nullptr || (at < kinds.size() && kinds[at] == 'o')) {
                values.push_back(value);
                continue;
            }
            lent[at].emplace(handle);
            values.emplace_back(wfc::detail::array_shape(*array));
        }
        return values;
    }

    // The values as the arguments of the call; changes go back to them.
    [[nodiscard]] std::vector<wfc::detail::CallArgument> arguments(
        std::vector<wfc::detail::Value>& values) const {
        std::vector<wfc::detail::CallArgument> call;
        for (std::size_t i = 0; i < values.size(); ++i) {
            call.push_back(wfc::detail::CallArgument{
                values[i], &values[i], i < 32U && (omitted >> i & 1U) != 0,
                false, i < names.size() ? names[i] : std::string{}});
            const char kind = i < kinds.size() ? kinds[i] : ' ';
            call.back().typed_target = kind == 't';
            call.back().declared_target = kind == 'o';
            call.back().unknown_target = kind == ' ';
        }
        return call;
    }

    // Whether the variables take what the call left in the arguments. One of
    // a fixed type takes no object. A value for a variable that holds an
    // object goes to the default member of that object.
    [[nodiscard]] bool take_back(const std::vector<wfc::detail::Value>& before,
                                 std::vector<wfc::detail::Value>& after,
                                 wfc::detail::NativeError& problem) const {
        for (std::size_t i = 0; i < after.size() && i < kinds.size(); ++i) {
            if (kinds[i] == 't' && is_object_value(after[i])) {
                problem.number = 13;
                problem.description = standard_error_text(13);
                return false;
            }
            if (kinds[i] == 'o' && !is_object_value(after[i])) {
                const auto assigned = std::exchange(after[i], before[i]);
                if (!let_default(before[i], assigned, problem)) {
                    return false;
                }
            }
        }
        return true;
    }
};

RtVariant* variant_member_get(const RtVariant* object, const RtString* name,
                              const std::int32_t count, const char* block) {
    wfc::detail::NativeError problem;
    const MemberCall member(name, count, block);
    bool valid = false;
    RtObject* const compiled = member.name == ir::kCallByNameMark
                                   ? nullptr
                                   : object_of(value_of(object), valid);
    // The arrays that go to compiled code as they are, by argument.
    std::vector<std::optional<LentVariant>> lent(
        static_cast<std::size_t>(count));
    auto arguments = valid && compiled != nullptr
                         ? member.lend_arrays(count, block, lent)
                         : block_values(count, block);
    const auto before = member.kinds.find('o') != std::string::npos
                            ? arguments
                            : std::vector<wfc::detail::Value>(arguments.size());
    std::optional<wfc::detail::Value> result;
    if (member.name == ir::kCallByNameMark) {
        auto call = member.arguments(arguments);
        call.insert(call.begin(),
                    wfc::detail::CallArgument{value_of(object), nullptr});
        result = engine().call_by_name(call, problem);
    } else if (valid && compiled != nullptr) {
        // An object of compiled code: its members are called directly.
        auto call = member.arguments(arguments);
        for (auto& argument : call) {
            auto& held = lent[static_cast<std::size_t>(argument.byref_target -
                                                       arguments.data())];
            argument.lent_variant = held.has_value() ? &*held : nullptr;
        }
        // The engine gets the arrays themselves.
        const auto copy_lent = [&] {
            for (std::size_t i = 0; i < lent.size(); ++i) {
                if (lent[i].has_value()) {
                    arguments[i] = value_of(lent[i]->handle);
                    lent[i].reset();
                }
            }
        };
        wfc::detail::Value value{wfc::detail::Empty{}};
        wfc::detail::NativeFailure failure;
        std::string key;
        const std::string plain_name = lower_text(member.name);
        const LateRoute route =
            late_route(compiled, plain_name, wfc::detail::kCallRead, call,
                       nullptr, key, problem);
        bool found = route != LateRoute::unlisted;
        std::int32_t thunk = -1;
        if (route == LateRoute::direct) {
            thunk = find_thunk(compiled->record, key);
            found = thunk >= 0;
        } else if (!found) {
            found = call_member_by_name(compiled, member.name, false, nullptr,
                                        call, value, failure);
        }
        if (thunk >= 0) {
            call_thunk(compiled, key, thunk, call, nullptr, value, failure);
        }
        if (route == LateRoute::engine) {
            copy_lent();
            for (auto& argument : call) {
                if (argument.lent_variant != nullptr) {
                    argument.lent_variant = nullptr;
                    argument.value = *argument.byref_target;
                }
            }
            result = engine().late_member(value_of(object), plain_name,
                                          wfc::detail::kCallRead,
                                          std::move(call), nullptr, problem);
        } else if (route == LateRoute::failed) {
            // `problem` has the error.
        } else if (!found) {
            // A form of compiled code: the rest is the form of the engine.
            copy_lent();
            wfc::detail::NativeEngine::omit_arguments(member.omitted,
                                                      member.names);
            result = engine().member_get(
                value_of(object), lower_text(member.name), arguments, problem);
        } else if (failure.number != 0) {
            pass_failure(problem, failure);
        } else {
            result = std::move(value);
        }
    } else {
        wfc::detail::NativeEngine::omit_arguments(member.omitted, member.names);
        result = engine().member_get(value_of(object), member.name, arguments,
                                     problem);
    }
    for (std::size_t i = 0; i < lent.size(); ++i) {
        if (lent[i].has_value() && lent[i]->stored &&
            !std::holds_alternative<wfc::detail::ArrayValue>(
                value_of(lent[i]->handle))) {
            arguments[i] = value_of(lent[i]->handle);
            lent[i].reset();
        }
    }
    if (!result.has_value() || !member.take_back(before, arguments, problem)) {
        raise_engine_error(problem);
        return nullptr;
    }
    // By-reference arguments: the slots now hold the values the call left.
    auto* slots = const_cast<char*>(block);
    for (std::int32_t i = 0; i < count; ++i) {
        RtVariant* old;
        std::memcpy(&old, slots + 8 * i, sizeof(old));
        const auto at = static_cast<std::size_t>(i);
        RtVariant* now = lent[at].has_value() ? variant_retain(lent[at]->handle)
                                              : box(std::move(arguments[at]));
        variant_release(old);
        std::memcpy(slots + 8 * i, &now, sizeof(now));
    }
    return box(std::move(*result));
}

void variant_member_put(const RtVariant* object, const RtString* name,
                        const std::int32_t count, const char* block,
                        const RtVariant* value, const std::int32_t is_set) {
    wfc::detail::NativeError problem;
    auto arguments = block_values(count, block);
    const MemberCall member(name, count, block);
    bool valid = false;
    if (RtObject* compiled = object_of(value_of(object), valid);
        valid && compiled != nullptr) {
        auto call = member.arguments(arguments);
        wfc::detail::Value ignored;
        wfc::detail::NativeFailure failure;
        // The call may change the variable that holds the value.
        const LentVariant kept(const_cast<RtVariant*>(value));
        const wfc::detail::Value& assigned = value_of(value);
        std::string key;
        const std::string plain_name = lower_text(member.name);
        const int flags =
            is_set != 0 ? wfc::detail::kCallSet : wfc::detail::kCallLet;
        const LateRoute route = late_route(compiled, plain_name, flags, call,
                                           &assigned, key, problem);
        if (route == LateRoute::failed ||
            (route == LateRoute::engine &&
             !engine()
                  .late_member(value_of(object), plain_name, flags,
                               std::move(call), &assigned, problem)
                  .has_value())) {
            raise_engine_error(problem);
            return;
        }
        if (route == LateRoute::engine) {
            return;
        }
        bool found = false;
        if (route == LateRoute::direct) {
            if (const auto thunk = find_thunk(compiled->record, key);
                thunk >= 0) {
                found = true;
                call_thunk(compiled, key, thunk, call, &assigned, ignored,
                           failure);
            }
        } else {
            found = call_member_by_name(compiled, member.name, true, &assigned,
                                        call, ignored, failure);
        }
        if (!found) {
            wfc::detail::NativeEngine::omit_arguments(member.omitted,
                                                      member.names);
            if (!engine().member_put(value_of(object), lower_text(member.name),
                                     arguments, assigned, is_set != 0,
                                     problem)) {
                raise_engine_error(problem);
            }
        } else if (failure.number != 0) {
            raise_failure(failure);
        }
        return;
    }
    wfc::detail::NativeEngine::omit_arguments(member.omitted, member.names);
    if (!engine().member_put(value_of(object), member.name, arguments,
                             value_of(value), is_set != 0, problem)) {
        raise_engine_error(problem);
    }
}

std::int32_t variant_is(const RtVariant* a, const RtVariant* b) {
    return wfc::detail::NativeEngine::same_object(value_of(a), value_of(b)) ? -1
                                                                            : 0;
}

std::int32_t variant_type_of(const RtVariant* object,
                             const RtString* record_literal) {
    bool valid = false;
    const RtObject* compiled = object_of(value_of(object), valid);
    return valid && compiled != nullptr && object_is_a(compiled, record_literal)
               ? -1
               : 0;
}

RtVariant* variant_items(const RtVariant* object) {
    const auto& listed = value_of(object);
    if (const auto* array = std::get_if<wfc::detail::ArrayValue>(&listed)) {
        if (array->is_dynamic && !array->is_allocated) {
            raise_error(92);  // an array without elements yet
            return nullptr;
        }
    } else if (!std::holds_alternative<wfc::detail::ObjectInstance>(listed)) {
        raise_error(std::holds_alternative<wfc::detail::Nothing>(listed) ? 424
                                                                         : 13);
        return nullptr;
    }
    wfc::detail::NativeError problem;
    auto items = engine().items(value_of(object), problem);
    if (!items.has_value()) {
        raise_engine_error(problem);
        return nullptr;
    }
    wfc::detail::ArrayValue array{};
    array.elements = std::move(*items);
    array.is_variant_element = true;
    array.element_type_index = wfc::detail::Value{wfc::detail::Empty{}}.index();
    return box(wfc::detail::Value{std::move(array)});
}

RtVariant* variant_items_more(const RtVariant* object,
                              const std::int32_t visited) {
    const auto* instance =
        std::get_if<wfc::detail::ObjectInstance>(&value_of(object));
    if (instance == nullptr || instance->data->com != nullptr) {
        return nullptr;  // an array, or an enumerator of COM
    }
    if (instance->data->native != nullptr) {
        const auto* const compiled =
            dynamic_cast<const CompiledObject*>(instance->data->native.get());
        if (compiled == nullptr) {
            return nullptr;  // the forms, the controls of a form
        }
        // `Count` tells without a copy of the items whether there are more.
        RtObject* const listed = compiled->object();
        if (const auto offset = find_thunk(listed->record, "get:count");
            offset >= 0) {
            std::vector<wfc::detail::CallArgument> none;
            wfc::detail::Value count{wfc::detail::Empty{}};
            wfc::detail::NativeFailure failure;
            call_thunk(listed, "get:count", offset, none, nullptr, count,
                       failure);
            const auto* const number =
                std::get_if<wfc::detail::Integer>(&count);
            if (failure.number == 0 && number != nullptr &&
                *number <= visited) {
                return nullptr;
            }
        }
    }
    return variant_items(object);
}

void run_forms() {
    wfc::detail::NativeError problem;
    if (!engine().run_forms(problem)) {
        raise_engine_error(problem);
    }
}

// What the engine sees of a value: a compiled form is its window.
[[nodiscard]] wfc::detail::Value engine_value(const wfc::detail::Value& value) {
    if (const auto* instance =
            std::get_if<wfc::detail::ObjectInstance>(&value)) {
        if (const auto* compiled =
                dynamic_cast<CompiledObject*>(instance->data->native.get())) {
            const auto offset =
                find_thunk(compiled->object()->record, "call:wfcgethost");
            if (offset >= 0) {
                std::vector<wfc::detail::CallArgument> none;
                wfc::detail::Value host{wfc::detail::Empty{}};
                wfc::detail::NativeFailure failure;
                call_thunk(compiled->object(), {}, offset, none, nullptr, host,
                           failure);
                return host;
            }
        }
    }
    return value;
}

// `v(i)` of a Variant that holds a one-dimensional array, where the engine has
// nothing to add: the array is not copied to read one element. Null when the
// engine has to do it (also to report an index that is out of range).
[[nodiscard]] const wfc::detail::Value* plain_element(
    const wfc::detail::Value& holder, const wfc::detail::Value& index) {
    using namespace wfc::detail;
    const auto* array = std::get_if<ArrayValue>(&holder);
    if (array == nullptr || !array->is_allocated ||
        array->dimensions.size() > 1U) {
        return nullptr;
    }
    std::int64_t at = 0;
    if (const auto* whole = std::get_if<Integer>(&index)) {
        at = *whole;
    } else if (const auto* small = std::get_if<Int16>(&index)) {
        at = *small;
    } else if (const auto* byte = std::get_if<Byte>(&index)) {
        at = *byte;
    } else {
        return nullptr;
    }
    at -= array->dimensions.empty() ? array->lower_bound
                                    : array->dimensions.front().first;
    if (at < 0 || at >= static_cast<std::int64_t>(array->elements.size())) {
        return nullptr;
    }
    const auto& element = array->elements[static_cast<std::size_t>(at)];
    // An object may be a record, which the engine copies.
    return std::holds_alternative<ObjectInstance>(element) ? nullptr : &element;
}

// The place of `v(i)` when `plain_element` finds one.
[[nodiscard]] wfc::detail::Value* plain_place(wfc::detail::Value& holder,
                                              const wfc::detail::Value& index) {
    const auto* found = plain_element(holder, index);
    if (found == nullptr) {
        return nullptr;
    }
    auto& elements = std::get<wfc::detail::ArrayValue>(holder).elements;
    return &elements[static_cast<std::size_t>(found - elements.data())];
}

// `v(i) = value` of a one-dimensional array that nothing else shares: the
// element is changed in place. False when the engine has to do it: the value
// needs a conversion that can fail, or an object comes or goes.
[[nodiscard]] bool store_plain_element(wfc::detail::Value& holder,
                                       const wfc::detail::Value& index,
                                       const wfc::detail::Value& value) {
    using namespace wfc::detail;
    auto* place = plain_place(holder, index);
    if (place == nullptr) {
        return false;
    }
    const auto& array = std::get<ArrayValue>(holder);
    if (array.is_object_element || array.element_fixed_length != 0) {
        return false;
    }
    Value stored = value;  // it may be this very array
    if (array.is_variant_element) {
        if (is_object_value(stored)) {
            return false;
        }
    } else if (stored.index() != array.element_type_index) {
        const auto* small = std::get_if<Int16>(&stored);
        if (small == nullptr || *small < 0 || *small > 255 ||
            array.element_type_index != Value{Byte{}}.index()) {
            return false;
        }
        stored = Value{static_cast<Byte>(*small)};
    }
    *place = std::move(stored);
    return true;
}

void engine_statement(const RtString* text, const std::int32_t count,
                      const char* in_block, char* out_block,
                      const std::int32_t variant_mask) {
    // `v(i) = x` and `v(i)(j) = x`.
    const bool nested =
        count == 5 && view_of(text) == "wfcarg1(wfcarg2)(wfcarg3) = wfcarg4";
    if (nested ||
        (count == 4 && view_of(text) == "wfcarg1(wfcarg2) = wfcarg3")) {
        RtVariant* given[5];
        for (std::int32_t i = 0; i < count; ++i) {
            std::memcpy(&given[i], in_block + 8 * i, sizeof(given[i]));
        }
        // Another Variant may share the array.
        wfc::detail::Value* holder = given[1] != nullptr && given[1]->refs == 1
                                         ? &given[1]->value
                                         : nullptr;
        if (nested && holder != nullptr) {
            holder = plain_place(*holder, value_of(given[2]));
        }
        if (holder != nullptr &&
            store_plain_element(*holder, value_of(given[count - 2]),
                                value_of(given[count - 1]))) {
            for (std::int32_t i = 0; i < count; ++i) {
                RtVariant* const same = variant_retain(given[i]);
                std::memcpy(out_block + 8 * i, &same, sizeof(same));
            }
            return;
        }
    }
    if (count == 3 && view_of(text) == "?wfcarg0 = wfcarg1(wfcarg2)") {
        RtVariant* given[3];
        for (std::int32_t i = 0; i < 3; ++i) {
            std::memcpy(&given[i], in_block + 8 * i, sizeof(given[i]));
        }
        if (const auto* element =
                plain_element(value_of(given[1]), value_of(given[2]))) {
            RtVariant* const results[3] = {box(*element),
                                           variant_retain(given[1]),
                                           variant_retain(given[2])};
            for (std::int32_t i = 0; i < 3; ++i) {
                std::memcpy(out_block + 8 * i, &results[i], sizeof(results[i]));
            }
            return;
        }
    }
    std::vector<wfc::detail::Value> values;
    for (std::int32_t i = 0; i < count; ++i) {
        RtVariant* handle;
        std::memcpy(&handle, in_block + 8 * i, sizeof(handle));
        values.push_back(engine_value(value_of(handle)));
    }
    wfc::detail::NativeError problem;
    if (!engine().run_statement(std::string(view_of(text)), values,
                                static_cast<std::uint32_t>(variant_mask),
                                problem)) {
        raise_engine_error(problem);
        return;
    }
    for (std::int32_t i = 0; i < count; ++i) {
        RtVariant* handle = box(std::move(values[static_cast<std::size_t>(i)]));
        std::memcpy(out_block + 8 * i, &handle, sizeof(handle));
    }
}

RtVariant* variant_call(const RtString* name, const std::int32_t count,
                        const char* block) {
    // A mark before the name tells the Option Compare of the calling module.
    std::string_view function = view_of(name);
    const bool marked = function.size() > 2U && function[0] == '\001';
    const bool compare_text = marked && function[1] == 'T';
    if (marked) {
        function.remove_prefix(2U);
    }
    const bool shape_only = wfc::detail::reads_array_shape(function);
    std::vector<wfc::detail::Value> arguments;
    for (std::int32_t i = 0; i < count; ++i) {
        RtVariant* handle;
        std::memcpy(&handle, block + 8 * i, sizeof(handle));
        const auto& value = value_of(handle);
        const auto* array =
            shape_only ? std::get_if<wfc::detail::ArrayValue>(&value) : nullptr;
        if (array != nullptr) {
            arguments.emplace_back(wfc::detail::array_shape(*array));
        } else {
            arguments.push_back(value);
        }
    }
    // WfcStore works on the store of the object it is given: lend it.
    RtObject* lender = nullptr;
    std::shared_ptr<wfc::detail::InstanceData> lent;
    if (function == "wfcstore" && arguments.size() >= 2U) {
        bool valid = false;
        lender = object_of(arguments[1], valid);
        if (lender != nullptr) {
            lent = std::get<wfc::detail::ObjectInstance>(arguments[1]).data;
            lent->store.reset(lender->store);
            lender->store = nullptr;
        }
    }
    wfc::detail::NativeError problem;
    const bool program_mode = engine().text_compare();
    if (marked) {
        engine().set_text_compare(compare_text);
    }
    auto result =
        engine().call_function(function, std::move(arguments), problem);
    if (marked) {
        engine().set_text_compare(program_mode);
    }
    if (lender != nullptr) {
        lender->store = lent->store.release();
    }
    if (!result.has_value()) {
        raise_engine_error(problem);
        return nullptr;
    }
    return box(std::move(*result));
}

// Stores the value as an assignment to a place of the kind would. The kinds
// are those of a record's fields (see `store_cell`), and 100 Date, 101
// Currency and 102 Decimal, which are Variants that keep their type.
void convert_into(char* where, const std::int32_t kind,
                  const std::int32_t fixed, const RtVariant* held) {
    if (is_object_value(value_of(held))) {
        raise_error(13);  // a variable of a fixed type takes no object
        return;
    }
    if (kind >= 100) {
        wfc::detail::NativeError problem;
        auto result = engine().call_function(kind == 100   ? "cdate"
                                             : kind == 101 ? "ccur"
                                                           : "cdec",
                                             {value_of(held)}, problem);
        if (!result.has_value()) {
            raise_engine_error(problem);
            return;
        }
        auto* const made = box(std::move(*result));
        auto** const cell = reinterpret_cast<RtVariant**>(where);
        variant_release(*cell);
        *cell = made;
        return;
    }
    if (kind == 7) {
        RtString* text = variant_to_string(held);
        if (error_pending()) {
            return;
        }
        if (fixed > 0) {
            RtString* const fitted = string_fixed(text, fixed);
            release(text);
            text = fitted;
        }
        auto** const cell = reinterpret_cast<RtString**>(where);
        release(*cell);
        *cell = text;
        return;
    }
    if (kind == 5 || kind == 6) {
        double number = variant_to_double(held);
        if (!error_pending() && kind == 5) {
            const auto single = static_cast<float>(number);
            if (std::isinf(single) && !std::isinf(number)) {
                raise_error(6);
            }
            number = single;
        }
        if (!error_pending()) {
            std::memcpy(where, &number, sizeof(number));
        }
        return;
    }
    const std::int32_t number =
        kind == 4 ? variant_to_boolean(held) : variant_to_long(held);
    if (error_pending()) {
        return;
    }
    if ((kind == 1 && (number < -32768 || number > 32767)) ||
        (kind == 3 && (number < 0 || number > 255))) {
        raise_error(6);
        return;
    }
    std::memcpy(where, &number, sizeof(number));
}

void variant_store(char* where, const std::int32_t kind,
                   const RtVariant* held) {
    if (!error_pending()) {
        convert_into(where, kind & 0xFF, kind >> 8, held);
        return;
    }
    const ErrorState raised = program().error;
    *program().error.pending = 0;
    convert_into(where, kind & 0xFF, kind >> 8, held);
    program().error = raised;
    *program().error.pending = 1;
}

RtVariant* variant_from_object(RtObject* object) {
    return box(wrap_object(object));
}

RtObject* variant_to_object(const RtVariant* handle) {
    bool valid = false;
    RtObject* object = object_of(value_of(handle), valid);
    if (!valid) {
        // No object at all is "Object required", another object a mismatch.
        raise_error(std::holds_alternative<wfc::detail::ObjectInstance>(
                        value_of(handle))
                        ? 13
                        : 424);
        return nullptr;
    }
    object_addref(object);
    return object;
}

std::int32_t variant_array_count(const RtVariant* handle) {
    if (const auto* array =
            std::get_if<wfc::detail::ArrayValue>(&value_of(handle))) {
        return static_cast<std::int32_t>(array->elements.size());
    }
    return 0;
}

RtVariant* variant_array_item(const RtVariant* handle, const std::int32_t i) {
    if (const auto* array =
            std::get_if<wfc::detail::ArrayValue>(&value_of(handle));
        array != nullptr && i >= 0 &&
        static_cast<std::size_t>(i) < array->elements.size()) {
        return box(array->elements[static_cast<std::size_t>(i)]);
    }
    raise_error(9);
    return nullptr;
}

using EntryFunction = GeneratedFunction<void>;

}  // namespace

void debug_assign_string(void* const variable, const std::string_view text) {
    auto** const handle = static_cast<RtString**>(variable);
    RtString* const value = make_string(text);
    release(*handle);
    *handle = value;
}

namespace {

// How much stack a program keeps free for the services.
enum class StackLimit { half_of_rest, small_reserve };

// Maps the image executable, fills its entry table, starts the engine and
// makes the image the one of the current program. `unmap` undoes it.
[[nodiscard]] bool map_image(const NativeImage& image, std::string& error,
                             const wfc::detail::EngineSetup* setup,
                             const std::string& code_dll,
                             const StackLimit stack,
                             std::function<void()>& unmap) {
    if (image.architecture != host_architecture()) {
        error = "the image was made for another architecture";
        return false;
    }
    constexpr auto count = static_cast<std::size_t>(ir::Service::count);
    // Services are only ever appended to the entry table, so an image made
    // by an earlier runtime of the series uses the first `table_count` of
    // them (Games built with 0.9.11 have 127 entries, this runtime more).
    const std::size_t used = image.table_count;
    if (image.bytes.empty() || used == 0U || used > count ||
        image.bytes.size() < used * sizeof(void*)) {
        error = "the image does not match the runtime entry table";
        return false;
    }
    // The code: in its own DLL (the image's bytes, with the exception and
    // debug directories that debuggers read), or copied to fresh memory.
    // An ActiveX DLL that was unloaded leaves its code DLL behind, for a
    // DLL must not free another while it goes; loaded again, it finds that
    // one used, and takes fresh memory.
    void* memory = nullptr;
#ifdef _WIN32
    const std::wstring path = std::filesystem::path(code_dll).wstring();
    const bool in_dll =
        !code_dll.empty() && GetModuleHandleW(path.c_str()) == nullptr;
    if (in_dll) {
        HMODULE module = LoadLibraryExW(path.c_str(), nullptr,
                                        LOAD_WITH_ALTERED_SEARCH_PATH);
        if (module == nullptr) {
            error = "cannot load the program's code (" + code_dll + ")";
            return false;
        }
        memory = reinterpret_cast<std::uint8_t*>(module) + kCodeDllImageRva;
        // Past the entry table (pointers of this architecture), which the
        // loader fills below.
        const auto* const loaded = static_cast<const std::uint8_t*>(memory);
        for (auto at = used * sizeof(void*); at < image.bytes.size(); ++at) {
            if (loaded[at] == image.bytes[at]) {
                continue;
            }
            // Where and how (ADR-0013: the x86 code DLL is diagnosed this
            // way in CI).
            char where[160];
            std::snprintf(
                where, sizeof(where),
                " (at image offset 0x%zx of 0x%zx: 0x%02x, not 0x%02x; "
                "the DLL is at %p)",
                at, image.bytes.size(), static_cast<unsigned>(loaded[at]),
                static_cast<unsigned>(image.bytes[at]),
                static_cast<void*>(module));
            error = std::string("the program's code does not match its image") +
                    where;
            return false;
        }
    } else {
        memory = VirtualAlloc(nullptr, image.bytes.size(),
                              MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (memory == nullptr) {
            error = "cannot allocate memory for the program";
            return false;
        }
        std::memcpy(memory, image.bytes.data(), image.bytes.size());
    }
#else
    // Always fresh memory: a code DLL is a Windows file (ADR-0016).
    static_cast<void>(code_dll);
    memory = mmap(nullptr, image.bytes.size(), PROT_READ | PROT_WRITE,
                  MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (memory == MAP_FAILED) {
        error = "cannot allocate memory for the program";
        return false;
    }
    std::memcpy(memory, image.bytes.data(), image.bytes.size());
#endif
    // The entry table: one pointer per service.
    void* table[count] = {
        service_address<&print_number>(),
        service_address<&print_boolean>(),
        service_address<&print_text>(),
        service_address<&print_newline>(),
        service_address<&raise_error>(),
        service_address<&end_program>(),
        service_address<&print_string>(),
        service_address<&string_concat>(),
        service_address<&string_assign>(),
        service_address<&string_release>(),
        service_address<&string_addref>(),
        service_address<&string_length>(),
        service_address<&string_compare>(),
        service_address<&string_left>(),
        service_address<&string_right>(),
        service_address<&string_mid>(),
        service_address<&string_upper>(),
        service_address<&string_lower>(),
        service_address<&string_trim>(),
        service_address<&string_ltrim>(),
        service_address<&string_rtrim>(),
        service_address<&string_chr>(),
        service_address<&string_asc>(),
        service_address<&string_from_number>(),
        service_address<&string_from_integer>(),
        service_address<&string_from_boolean>(),
        service_address<&string_instr>(),
        service_address<&string_space>(),
        service_address<&print_double>(),
        service_address<&string_from_double>(),
        service_address<&double_to_long>(),
        service_address<&math_function>(),
        service_address<&double_sign>(),
        service_address<&array_redim>(),
        service_address<&array_element1>(),
        service_address<&array_element2>(),
        service_address<&array_element3>(),
        service_address<&array_bound>(),
        service_address<&array_release>(),
        service_address<&array_erase>(),
        service_address<&error_number>(),
        service_address<&error_description>(),
        service_address<&error_source>(),
        service_address<&error_clear>(),
        service_address<&error_raise>(),
        service_address<&error_acknowledge>(),
        service_address<&print_zone>(),
        service_address<&double_power>(),
        service_address<&variant_from_long>(),
        service_address<&variant_from_integer>(),
        service_address<&variant_from_double>(),
        service_address<&variant_from_single>(),
        service_address<&variant_from_string>(),
        service_address<&variant_from_boolean>(),
        service_address<&variant_null>(),
        service_address<&variant_assign>(),
        service_address<&variant_release>(),
        service_address<&variant_addref>(),
        service_address<&variant_binary>(),
        service_address<&variant_negate>(),
        service_address<&variant_not>(),
        service_address<&variant_to_long>(),
        service_address<&variant_to_double>(),
        service_address<&variant_to_string>(),
        service_address<&variant_to_boolean>(),
        service_address<&variant_print>(),
        service_address<&variant_type_name>(),
        service_address<&variant_var_type>(),
        service_address<&variant_is_numeric>(),
        service_address<&object_new>(),
        service_address<&object_addref>(),
        service_address<&object_release>(),
        service_address<&object_assign>(),
        service_address<&object_check>(),
        service_address<&object_is>(),
        service_address<&object_is_null>(),
        service_address<&inline_element>(),
        service_address<&variant_call>(),
        service_address<&variant_missing>(),
        service_address<&variant_is_missing>(),
        service_address<&array_count>(),
        service_address<&array_flat_element>(),
        service_address<&randomize>(),
        service_address<&variant_from_object>(),
        service_address<&variant_to_object>(),
        service_address<&variant_array_count>(),
        service_address<&variant_array_item>(),
        service_address<&string_like>(),
        service_address<&object_is_class>(),
        service_address<&string_mid_assign>(),
        service_address<&variant_from_byte>(),
        service_address<&engine_statement>(),
        service_address<&host_global>(),
        service_address<&variant_member_get>(),
        service_address<&variant_member_put>(),
        service_address<&variant_is>(),
        service_address<&variant_type_of>(),
        service_address<&variant_items>(),
        service_address<&run_forms>(),
        service_address<&thunk_count>(),
        service_address<&thunk_arg>(),
        service_address<&thunk_store>(),
        service_address<&host_new>(),
        service_address<&array_assign>(),
        service_address<&events_attach>(),
        service_address<&events_detach>(),
        service_address<&raise_event>(),
        service_address<&string_fixed>(),
        service_address<&trace_call>(),
        service_address<&array_from_variant>(),
        service_address<&udt_to_engine>(),
        service_address<&udt_from_engine>(),
        service_address<&print_tab>(),
        service_address<&print_spc>(),
        service_address<&array_to_variant>(),
        service_address<&error_raise_help>(),
        service_address<&error_help_file>(),
        service_address<&error_help_context>(),
        service_address<&array_from_string>(),
        service_address<&string_from_array>(),
        service_address<&engine_events_attach>(),
        service_address<&engine_events_detach>(),
        service_address<&variant_nothing>(),
        service_address<&stop_statement>(),
        service_address<&assertion_failed>(),
        service_address<&error_assign>(),
        service_address<&callback_address>(),
        service_address<&variant_let>(),
        service_address<&variant_set>(),
        service_address<&thunk_rest>(),
        service_address<&records_to_variant>(),
        service_address<&records_from_variant>(),
        service_address<&object_fits>(),
        service_address<&variant_store>(),
        service_address<&variant_take_back>(),
        service_address<&rest_item>(),
        service_address<&typed_zero>(),
        service_address<&array_result>(),
        service_address<&array_lend>(),
        service_address<&array_return>(),
        service_address<&lent_array_check>(),
        service_address<&array_in_place>(),
        service_address<&variant_items_more>(),
        service_address<&variant_error_value>(),
        service_address<&variant_value_type>(),
        service_address<&variant_let_default>(),
        service_address<&object_discard>(),
    };
    std::memcpy(memory, table, used * sizeof(void*));
#ifdef _WIN32
    DWORD previous = 0;
    if (VirtualProtect(memory, image.bytes.size(), PAGE_EXECUTE_READWRITE,
                       &previous) == FALSE) {
        VirtualFree(memory, 0, MEM_RELEASE);
        error = "cannot make the program executable";
        return false;
    }
    FlushInstructionCache(GetCurrentProcess(), memory, image.bytes.size());
#if defined(_M_X64) || defined(_M_ARM64)
    // Unwind data of the generated functions (ADR-0013): debuggers, stack
    // walks and exceptions can pass through the program's frames.
    // (A DLL's own exception directory covers its code.)
    auto* const unwind =
        image.unwind_count != 0U && !in_dll
            ? reinterpret_cast<PRUNTIME_FUNCTION>(
                  static_cast<std::uint8_t*>(memory) + image.unwind_table)
            : nullptr;
    if (unwind != nullptr &&
        RtlAddFunctionTable(unwind, static_cast<DWORD>(image.unwind_count),
                            reinterpret_cast<DWORD64>(memory)) == FALSE) {
        // The program still runs; only unwinding through it is lost.
    }
    unmap = [unwind, memory, owned = !in_dll] {
        if (unwind != nullptr) {
            RtlDeleteFunctionTable(unwind);
        }
        if (owned) {
            VirtualFree(memory, 0, MEM_RELEASE);
        }
    };
#else
    unmap = [memory, owned = !in_dll] {
        if (owned) {
            VirtualFree(memory, 0, MEM_RELEASE);
        }
    };
#endif
#else
    if (mprotect(memory, image.bytes.size(),
                 PROT_READ | PROT_WRITE | PROT_EXEC) != 0) {
        munmap(memory, image.bytes.size());
        error =
            "cannot make the program executable (does a security policy "
            "forbid executable memory?)";
        return false;
    }
    auto* const code = static_cast<char*>(memory);
    __builtin___clear_cache(code, code + image.bytes.size());
    unmap = [memory, size = image.bytes.size()] {
        munmap(memory, size);
    };
#endif
    program().error = ErrorState{};
    program().column = 0;
    program().image_base = static_cast<std::uint8_t*>(memory);
    program().engine.reset();
    program().class_records.clear();
    wfc::detail::forget_callback_owner(&program());
    program().callback_shapes.clear();
    program().callbacks = nullptr;
    for (const auto& item : image.classes) {
        program().class_records[item.name] =
            reinterpret_cast<const ClassRecord*>(program().image_base +
                                                 item.record);
    }
    if (setup != nullptr) {
        wfc::detail::NativeError problem;
        if (!engine().start(*setup, problem)) {
            error = problem.description;
            unmap();
            return false;
        }
        program().hooks = &g_form_hooks;
    }
    // The stack limit: half of the stack that is left (the services need some
    // room too). A library is called from any depth of its host's stack: it
    // keeps a fixed part of the whole stack free.
    {
        std::uintptr_t low = 0;
        std::uintptr_t high = 0;
#if defined(__WINE__)
        {
            const auto* tib = reinterpret_cast<const NT_TIB*>(NtCurrentTeb());
            low = reinterpret_cast<std::uintptr_t>(tib->StackLimit);
            high = reinterpret_cast<std::uintptr_t>(tib->StackBase);
        }
#elif defined(_WIN32)
        thread_stack_limits(low, high);
#else
        pthread_attr_t attributes;
        if (pthread_getattr_np(pthread_self(), &attributes) == 0) {
            void* lowest = nullptr;
            std::size_t size = 0;
            if (pthread_attr_getstack(&attributes, &lowest, &size) == 0) {
                low = reinterpret_cast<std::uintptr_t>(lowest);
                high = low + size;
            }
            pthread_attr_destroy(&attributes);
        }
#endif
        const auto here = reinterpret_cast<std::uintptr_t>(&table);
        const std::uintptr_t remaining = here > low ? here - low : 0;
        const std::uintptr_t limit =
            stack == StackLimit::half_of_rest
                ? here - remaining / 2
                : low + std::min<std::uintptr_t>((high - low) / 4, 0x40000U);
        std::memcpy(static_cast<std::uint8_t*>(memory) + image.error_flag + 8U,
                    &limit, sizeof(limit));
    }
    program().error.pending = reinterpret_cast<std::int32_t*>(
        static_cast<std::uint8_t*>(memory) + image.error_flag);
    return true;
}

}  // namespace

int run_native_image(const NativeImage& image, std::string& error,
                     const wfc::detail::EngineSetup* setup,
                     const std::string& code_dll, NativeDebugHook* debug) {
    std::function<void()> unmap;
    if (!image.project_name.empty()) {
        program().name = image.project_name;
    }
    if (!map_image(image, error, setup, code_dll, StackLimit::half_of_rest,
                   unmap)) {
        return -1;
    }
    const auto entry =
        reinterpret_cast<EntryFunction>(program().image_base + image.entry);
    if (debug != nullptr) {
        debug->loaded(program().image_base);
    }
    program().debug = debug;
    entry();
    program().debug = nullptr;
    if (*program().error.pending != 0 && wfc::detail::pds::active()) {
        // A PDS program ends with BRUN71's message (ADR-0011).
        flush_engine_output();
        if (const char* text = wfc::detail::pds::report_error(
                static_cast<int>(program().error.number))) {
            program().error.description = text;
        }
    }
    finish_output();
    int code = 0;
    if (*program().error.pending != 0) {
        // An error that no handler took ends the program.
        std::cerr << "Run-time error '" << program().error.number
                  << "': " << program().error.description << '\n';
        std::cerr.flush();
        show_error(program().error.number, program().error.description);
        code = 1;
    }
    program().hooks = nullptr;
    // Forms hold compiled objects: they end while the code still exists.
    program().engine.reset();
    program().error.pending = nullptr;
    if (debug != nullptr) {
        debug->unloaded();
    }
    unmap();
    return code;
}

// ----- The program of an ActiveX DLL (ADR-0015) ---------------------------

struct NativeLibrary::State final {
    ProgramState program;
    std::size_t entry{};
    std::size_t finish{};
    bool started{};
    LibraryFailure start_failure;
    std::function<void()> unmap;
};

namespace {

// The error the code left pending, taken away from it.
[[nodiscard]] bool take_error(LibraryFailure& failure) {
    auto& error = program().error;
    if (error.pending == nullptr || *error.pending == 0) {
        return false;
    }
    *error.pending = 0;
    failure.number = error.number;
    failure.description = error.description;
    failure.source = error.source;
    failure.help_file = error.help_file;
    failure.help_context = error.help_context;
    return true;
}

[[nodiscard]] RtObject* object_at(const LibraryObject object) {
    return static_cast<RtObject*>(object);
}

}  // namespace

NativeLibrary::NativeLibrary() : state_(std::make_unique<State>()) {}

std::unique_ptr<NativeLibrary> NativeLibrary::load(
    const NativeImage& image, const wfc::detail::EngineSetup& setup,
    const std::string& code_dll, const std::string& name,
    const std::string& file, std::string& error) {
    std::unique_ptr<NativeLibrary> library(new NativeLibrary);
    auto& state = *library->state_;
    const wfc::detail::ProgramScope scope(&state.program);
    state.program.library = true;
    if (!name.empty()) {
        state.program.name = name;
    }
    state.program.image_path = file;
    if (image.finish == 0U) {
        error = "the image is not the one of an ActiveX DLL";
        return nullptr;
    }
    if (!map_image(image, error, &setup, code_dll, StackLimit::small_reserve,
                   state.unmap)) {
        state.unmap = {};
        return nullptr;
    }
    state.entry = image.entry;
    state.finish = image.finish;
    return library;
}

NativeLibrary::~NativeLibrary() {
    const wfc::detail::ProgramScope scope(&state_->program);
    if (!state_->unmap) {
        return;
    }
    auto& state = state_->program;
    state.event_hook = {};
    if (state_->started) {
        // The module-level variables go, and with them the objects that
        // nothing else holds: their Class_Terminate still runs.
        *state.error.pending = 0;
        reinterpret_cast<EntryFunction>(state.image_base + state_->finish)();
        *state.error.pending = 0;
    }
    object_release(std::exchange(state.callbacks, nullptr));
    state.hooks = nullptr;
    // Forms hold compiled objects: they end while the code still exists.
    state.engine.reset();
    wfc::detail::forget_callback_owner(&state);
    state.error.pending = nullptr;
    state_->unmap();
}

wfc::detail::ProgramContext& NativeLibrary::context() const {
    return state_->program;
}

void NativeLibrary::on_event(EventHook hook) {
    state_->program.event_hook = std::move(hook);
}

bool NativeLibrary::start(LibraryFailure& failure) {
    const wfc::detail::ProgramScope scope(&state_->program);
    if (!state_->started) {
        state_->started = true;
        reinterpret_cast<EntryFunction>(state_->program.image_base +
                                        state_->entry)();
        static_cast<void>(take_error(state_->start_failure));
    }
    failure = state_->start_failure;
    return failure.number == 0;
}

LibraryObject NativeLibrary::create(const std::string& class_name,
                                    LibraryFailure& failure) {
    const wfc::detail::ProgramScope scope(&state_->program);
    const auto record = state_->program.class_records.find(class_name);
    const auto made = record != state_->program.class_records.end()
                          ? find_thunk(record->second, "new:")
                          : -1;
    if (made < 0) {
        failure.number = 429;
        failure.description = standard_error_text(429);
        failure.source = state_->program.name;
        return nullptr;
    }
    auto* const object = reinterpret_cast<GeneratedFunction<RtObject*>>(
        state_->program.image_base + made)();
    if (take_error(failure)) {
        object_release(object);
        return nullptr;
    }
    return object;
}

void NativeLibrary::retain(const LibraryObject object) const {
    object_addref(object_at(object));
}

void NativeLibrary::release(const LibraryObject object) const {
    const wfc::detail::ProgramScope scope(&state_->program);
    object_release(object_at(object));
}

std::string NativeLibrary::class_of(const LibraryObject object) const {
    return lower_text(class_name_of(object_at(object)->record));
}

std::vector<std::string> NativeLibrary::members(
    const LibraryObject object) const {
    std::vector<std::string> keys;
    std::vector<LibraryArgument> none;
    wfc::detail::Value listed;
    LibraryFailure failure;
    static_cast<void>(call(object, "get:wfcprivate", none, listed, failure));
    const auto* const text = std::get_if<std::string>(&listed);
    const std::string hidden = text != nullptr ? *text : std::string{};
    const auto* const record = object_at(object)->record;
    const char* at =
        reinterpret_cast<const char*>(&record->handles[2 * record->count]) +
        record->name_length;
    std::int32_t count = 0;
    std::memcpy(&count, at, sizeof(count));
    at += sizeof(count);
    for (std::int32_t i = 0; i < count; ++i) {
        std::int32_t length = 0;
        std::memcpy(&length, at, sizeof(length));
        at += 8;
        const std::string key(at, static_cast<std::size_t>(length));
        const auto name = key.substr(key.find(':') + 1U);
        if (name.rfind("wfc", 0) != 0 &&
            hidden.find(" " + name + " ") == std::string::npos) {
            keys.push_back(key);
        }
        at += length;
    }
    return keys;
}

bool NativeLibrary::call(const LibraryObject object, const std::string& key,
                         std::vector<LibraryArgument>& arguments,
                         wfc::detail::Value& result,
                         LibraryFailure& failure) const {
    const wfc::detail::ProgramScope scope(&state_->program);
    auto* const held = object_at(object);
    const auto offset = find_thunk(held->record, key);
    if (offset < 0) {
        return false;
    }
    ThunkFrame frame;
    for (const auto& argument : arguments) {
        frame.arguments.push_back(argument.omitted ? variant_missing()
                                                   : box(argument.value));
    }
    frame.stored.assign(frame.arguments.size(), false);
    ThunkFrame* const saved = std::exchange(state_->program.thunk, &frame);
    object_addref(held);
    RtVariant* const returned =
        reinterpret_cast<GeneratedFunction<RtVariant*, RtObject*>>(
            state_->program.image_base + offset)(held);
    state_->program.thunk = saved;
    if (!take_error(failure)) {
        result = value_of(returned);
        for (std::size_t i = 0; i < arguments.size(); ++i) {
            if (frame.stored[i]) {
                arguments[i].stored = true;
                arguments[i].value = value_of(frame.arguments[i]);
            }
        }
    }
    variant_release(returned);
    for (auto* const handle : frame.arguments) {
        variant_release(handle);
    }
    object_release(held);
    return true;
}

bool NativeLibrary::with_engine(
    const std::function<bool(wfc::detail::NativeEngine&,
                             wfc::detail::NativeError&)>& work,
    LibraryFailure& failure) const {
    const wfc::detail::ProgramScope scope(&state_->program);
    wfc::detail::NativeError problem;
    if (work(compiler::engine(), problem)) {
        return true;
    }
    failure.number = problem.number;
    failure.description = problem.description;
    failure.source =
        problem.source.empty() ? state_->program.name : problem.source;
    failure.help_file = problem.help_file;
    failure.help_context = problem.help_context;
    return false;
}

LibraryObject NativeLibrary::control_object(
    const wfc::detail::InstanceData& control) const {
    return control.compiled.get();
}

std::shared_ptr<wfc::detail::InstanceData> NativeLibrary::control_of(
    const LibraryObject object) const {
    const auto found = state_->program.form_of.find(object_at(object));
    return found != state_->program.form_of.end() ? found->second.lock()
                                                  : nullptr;
}

void NativeLibrary::show(const LibraryFailure& failure) const {
    const wfc::detail::ProgramScope scope(&state_->program);
    // To the error stream when there is one, else in a message box.
    std::cerr << "Run-time error '" << failure.number
              << "': " << failure.description << '\n';
    show_error(failure.number, failure.description);
}

wfc::detail::Value NativeLibrary::wrap(const LibraryObject object) const {
    const wfc::detail::ProgramScope scope(&state_->program);
    return wrap_object(object_at(object));
}

LibraryObject NativeLibrary::unwrap(const wfc::detail::Value& value) const {
    const wfc::detail::ProgramScope scope(&state_->program);
    bool valid = false;
    auto* const object = object_of(value, valid);
    return valid ? object : nullptr;
}

std::optional<wfc::detail::Value> NativeLibrary::new_record(
    const std::string& type) const {
    const wfc::detail::ProgramScope scope(&state_->program);
    wfc::detail::NativeError problem;
    return engine().new_record(type, problem);
}

std::string NativeLibrary::record_type(const wfc::detail::Value& value) const {
    const wfc::detail::ProgramScope scope(&state_->program);
    if (const auto* const array =
            std::get_if<wfc::detail::ArrayValue>(&value)) {
        return array->is_object_element ? array->element_class_name
                                        : std::string{};
    }
    return engine().record_type(value);
}

}  // namespace wfc::compiler
