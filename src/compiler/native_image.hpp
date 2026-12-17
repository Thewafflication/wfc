#pragma once

// The product of a back end: position-independent machine code with its data,
// and where the loader finds the entry table (ADR-0008).
//
//   offset 0                  entry table, `table_count` pointers filled by the
//                             loader (one per runtime service)
//   `globals`                 module-level variables, zero-initialized
//   `strings`                 string literals of Print
//   `code`                    the generated functions
//
// Every reference inside the image is relative to the instruction pointer, so
// the loader only fills the entry table.

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "ir.hpp"

namespace wfc::compiler {

enum class Architecture { x86, x64, arm64 };

// A class of the program: its lower-case name and where its record lies.
struct ImageClass final {
    std::string name;
    std::size_t record{};
};

// Debug information of one generated function (ADR-0013): where its code
// lies in the image and the source line each run of its code comes from.
// Lines are in the text of `module` (empty: the standard modules, joined).
struct ImageLine final {
    std::uint32_t offset{};  // from the function's start
    std::uint32_t line{};
};

// A local of a generated function: where it lies from the frame pointer.
struct ImageLocal final {
    std::string name;
    std::int32_t frame_offset{};  // from RBP (x64)
    bool by_reference{};
    ir::DebugType type;
};

// A module-level variable: where it lies in the image.
struct ImageGlobal final {
    std::string name;
    std::size_t offset{};
    ir::DebugType type;
};

struct ImageFunction final {
    std::string name;      // the compiler's name (`class.method`)
    std::string module;    // the class or form; empty for standard modules
    std::string spelling;  // the procedure as written; empty for helpers
    std::size_t start{};
    std::size_t end{};
    std::vector<ImageLine> lines;
    std::vector<ImageLocal> locals;
    bool handles_errors{};  // it has `On Error`
};

struct NativeImage final {
    Architecture architecture{Architecture::x64};
    std::vector<ImageClass> classes;
    std::vector<std::uint8_t> bytes;
    std::size_t table_count{};
    std::size_t entry{};  // offset of the function that starts the program
    // An ActiveX DLL: the offset of the function that releases its
    // module-level variables before the code goes away (0: none).
    std::size_t finish{};
    // Offset of the 32-bit pending-error flag. The pointer-sized stack limit
    // follows it eight bytes later: the lowest stack address a call may
    // reach, set by the loader (error 28 below it).
    std::size_t error_flag{};
    // The `Name` of the project: Err.Source of a run-time error. Empty for a
    // program without one.
    std::string project_name;
    // The runtime services the code calls (`ir::Service` numbers, sorted). Not
    // part of the file: the build reads it to see whether a smaller runtime
    // can run the program.
    std::vector<int> services_used;
    // The library functions of the `variant_call` service (lower case, as
    // the program names them).
    std::vector<std::string> library_calls;
    // x64: where the RUNTIME_FUNCTION entries of the generated functions lie
    // (offsets from the image's start, which is their base), and how many;
    // the loader registers them so debuggers and exceptions can unwind
    // through the program (ADR-0013). 0 entries on other architectures.
    std::size_t unwind_table{};
    std::size_t unwind_count{};
    // Debug information (x64 back end; not part of the file).
    std::vector<ImageFunction> functions;
    std::vector<ir::DebugRecord> records;
    std::vector<ir::DebugRecord> object_types;  // the classes
    std::vector<ImageGlobal> globals;
};

// Version of the entry table layout (the order of `ir::Service`). The loader
// refuses an image made for another version.
inline constexpr int kRuntimeApiVersion = 2;

struct BackEndResult final {
    NativeImage image;
    std::string error;  // empty on success
};

// The architecture this build of WFC runs on.
[[nodiscard]] constexpr Architecture host_architecture() {
#if defined(_M_ARM64) || defined(__aarch64__)
    return Architecture::arm64;
#elif defined(_M_X64) || defined(__x86_64__)
    return Architecture::x64;
#else
    return Architecture::x86;
#endif
}

// The name of an architecture as the command line, the `.vbp` and the
// library folders (`lib\<name>\<version>\<arch>`) spell it.
[[nodiscard]] constexpr const char* architecture_name(
    const Architecture architecture) {
    return architecture == Architecture::x86   ? "x86"
           : architecture == Architecture::x64 ? "x64"
                                               : "arm64";
}

// The architecture of a name (`x86`, `x64`, `arm64`; `amd64` and `i386`
// too), or false when the name is none of them.
[[nodiscard]] inline bool parse_architecture(std::string text,
                                             Architecture& architecture) {
    for (auto& c : text) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    if (text == "x86" || text == "i386" || text == "win32") {
        architecture = Architecture::x86;
    } else if (text == "x64" || text == "amd64" || text == "x86_64") {
        architecture = Architecture::x64;
    } else if (text == "arm64" || text == "aarch64") {
        architecture = Architecture::arm64;
    } else {
        return false;
    }
    return true;
}

// Writes the image offset of each class's Terminate function into its record
// (a literal of the image; `string_offsets` says where each literal lies).
inline std::vector<ImageClass> patch_class_records(
    std::vector<std::uint8_t>& image, const ir::Program& program,
    const std::vector<std::size_t>& string_offsets,
    const std::vector<std::size_t>& function_starts) {
    std::vector<ImageClass> table;
    for (const auto& item : program.classes) {
        const auto base = string_offsets[static_cast<std::size_t>(item.record)];
        table.push_back(ImageClass{item.name, base + 8U});
        if (item.terminate >= 0) {
            const auto offset = static_cast<std::int32_t>(
                function_starts[static_cast<std::size_t>(item.terminate)]);
            std::memcpy(image.data() + base + 8U + 4U, &offset, sizeof(offset));
        }
        for (const auto& member : item.members) {
            if (member.function < 0) {
                continue;  // a marker ("implements:name"): no code
            }
            const auto offset = static_cast<std::int32_t>(
                function_starts[static_cast<std::size_t>(member.function)]);
            std::memcpy(image.data() + base + 8U + member.patch_at, &offset,
                        sizeof(offset));
        }
    }
    return table;
}

// Generates machine code for the program. `error` says why a back end cannot.
[[nodiscard]] BackEndResult generate_code(const ir::Program& program,
                                          Architecture architecture);

// The AMD64 back end (x64.cpp).
[[nodiscard]] BackEndResult generate_x64(const ir::Program& program);

// The x86 back end (x86.cpp).
[[nodiscard]] BackEndResult generate_x86(const ir::Program& program);

// The ARM64 back end (arm64.cpp).
[[nodiscard]] BackEndResult generate_arm64(const ir::Program& program);

}  // namespace wfc::compiler
