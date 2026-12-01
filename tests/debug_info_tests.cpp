// Debug information of native programs (ADR-0013, phase 2): the line tables
// the x64 back end records for each generated function.
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "../src/compiler/code_dll.hpp"
#include "../src/compiler/compile.hpp"
#include "../src/compiler/pdb_writer.hpp"

#ifdef _WIN32
#include <windows.h>
// clang-format off
#include <dbghelp.h>
// clang-format on
#endif

namespace {

int failures = 0;

void expect(const bool condition, const std::string& what) {
    if (!condition) {
        std::cerr << "FAILED: " << what << '\n';
        ++failures;
    }
}

const wfc::compiler::ImageFunction* find(
    const wfc::compiler::NativeImage& image, const std::string_view name) {
    const auto found =
        std::find_if(image.functions.begin(), image.functions.end(),
                     [&](const wfc::compiler::ImageFunction& item) {
                         return item.spelling == name;
                     });
    return found == image.functions.end() ? nullptr : &*found;
}

// The line a code offset of a function belongs to.
std::uint32_t line_at(const wfc::compiler::ImageFunction& function,
                      const std::size_t offset) {
    std::uint32_t line = 0;
    for (const auto& entry : function.lines) {
        if (function.start + entry.offset <= offset) {
            line = entry.line;
        }
    }
    return line;
}

void test_line_tables() {
    constexpr std::string_view source =
        "Option Explicit\n"                          // 1
        "\n"                                         // 2
        "Sub Main()\n"                               // 3
        "    Dim total As Long\n"                    // 4
        "    total = Twice(4)\n"                     // 5
        "    If total > 5 Then\n"                    // 6
        "        total = total + 1\n"                // 7
        "    End If\n"                               // 8
        "    Print total\n"                          // 9
        "End Sub\n"                                  // 10
        "\n"                                         // 11
        "Function Twice(ByVal n As Long) As Long\n"  // 12
        "    Twice = n * 2\n"                        // 13
        "End Function\n";                            // 14
    const auto result =
        wfc::compiler::compile_source(source, wfc::compiler::Architecture::x64);
    expect(result.error.empty(), "compiles: " + result.error);
    if (!result.error.empty()) {
        return;
    }
    const auto& image = result.image;
    const auto* main = find(image, "Main");
    const auto* twice = find(image, "Twice");
    expect(main != nullptr && twice != nullptr, "Main and Twice recorded");
    if (main == nullptr || twice == nullptr) {
        return;
    }
    expect(main->module.empty() && twice->module.empty(),
           "standard-module procedures have no class");
    expect(main->start < main->end && main->end <= image.bytes.size(),
           "Main's code range lies in the image");
    expect(!main->lines.empty() && main->lines.front().offset == 0 &&
               main->lines.front().line == 3,
           "Main starts on its header line");
    std::vector<std::uint32_t> lines;
    for (const auto& entry : main->lines) {
        lines.push_back(entry.line);
    }
    for (const std::uint32_t wanted : {5U, 6U, 7U, 9U}) {
        expect(std::find(lines.begin(), lines.end(), wanted) != lines.end(),
               "Main has code for line " + std::to_string(wanted));
    }
    for (std::size_t i = 1; i < main->lines.size(); ++i) {
        expect(main->lines[i].offset > main->lines[i - 1].offset,
               "line entries go forward");
        expect(main->start + main->lines[i].offset < main->end,
               "line entries lie inside the function");
    }
    expect(line_at(*twice, twice->start) == 12, "Twice starts at line 12");
    expect(std::any_of(twice->lines.begin(), twice->lines.end(),
                       [](const auto& entry) { return entry.line == 13; }),
           "Twice has code for line 13");
}

void test_class_methods() {
    constexpr std::string_view module =
        "Sub Main()\n"
        "    Dim c As New Counter\n"
        "    c.Bump\n"
        "End Sub\n";
    const std::vector<wfc::compiler::ClassSource> classes{
        {"Counter",
         "Private total As Long\n"  // 1
         "Public Sub Bump()\n"      // 2
         "    total = total + 1\n"  // 3
         "End Sub\n",               // 4
         false,
         {}}};
    const auto result = wfc::compiler::compile_project(
        module, classes, wfc::compiler::Architecture::x64);
    expect(result.error.empty(), "the class project compiles: " + result.error);
    if (!result.error.empty()) {
        return;
    }
    const auto* bump = find(result.image, "Bump");
    expect(bump != nullptr && bump->module == "Counter",
           "a method belongs to its class");
    if (bump != nullptr) {
        expect(std::any_of(bump->lines.begin(), bump->lines.end(),
                           [](const auto& entry) { return entry.line == 3; }),
               "Bump has code for line 3 of the class");
    }
}

// The unwind data of the generated functions: the loader registers it, and
// RtlVirtualUnwind steps out of a function's frame to its caller.
void test_unwind_data() {
    constexpr std::string_view source =
        "Sub Main()\n"
        "    Print Twice(4)\n"
        "End Sub\n"
        "Function Twice(ByVal n As Long) As Long\n"
        "    Dim a(1 To 40) As Long\n"
        "    Twice = n * 2\n"
        "End Function\n";
    const auto result =
        wfc::compiler::compile_source(source, wfc::compiler::Architecture::x64);
    expect(result.error.empty(), "compiles: " + result.error);
    if (!result.error.empty()) {
        return;
    }
    const auto& image = result.image;
    expect(image.unwind_count == image.functions.size(),
           "one unwind entry per function");
    expect(
        image.unwind_table % 4U == 0U &&
            image.unwind_table + 12U * image.unwind_count <= image.bytes.size(),
        "the unwind table lies in the image");
#if defined(_M_X64)
    const auto* twice = find(image, "Twice");
    if (twice == nullptr) {
        expect(false, "Twice recorded");
        return;
    }
    auto* memory = static_cast<std::uint8_t*>(VirtualAlloc(
        nullptr, image.bytes.size(), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    std::memcpy(memory, image.bytes.data(), image.bytes.size());
    auto* table =
        reinterpret_cast<PRUNTIME_FUNCTION>(memory + image.unwind_table);
    expect(RtlAddFunctionTable(table, static_cast<DWORD>(image.unwind_count),
                               reinterpret_cast<DWORD64>(memory)) != FALSE,
           "the table registers");
    const auto pc = reinterpret_cast<DWORD64>(memory + twice->start + 20U);
    DWORD64 base = 0;
    auto* entry = RtlLookupFunctionEntry(pc, &base, nullptr);
    expect(entry != nullptr && base == reinterpret_cast<DWORD64>(memory) &&
               entry->BeginAddress == twice->start,
           "a pc inside Twice finds Twice's entry");
    if (entry != nullptr) {
        // A frame as Twice's prologue leaves it: [rbp] the caller's rbp,
        // [rbp + 8] the return address, rsp below the locals.
        std::uint64_t stack[512] = {};
        auto* const rbp = &stack[400];
        rbp[0] = 0x1234;
        rbp[1] = 0xABCDEF;
        CONTEXT context{};
        context.Rip = pc;
        context.Rbp = reinterpret_cast<DWORD64>(rbp);
        context.Rsp = reinterpret_cast<DWORD64>(&stack[8]);
        void* handler_data = nullptr;
        DWORD64 establisher = 0;
        RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, pc, entry, &context,
                         &handler_data, &establisher, nullptr);
        expect(context.Rip == 0xABCDEF, "unwinding returns to the caller");
        expect(context.Rbp == 0x1234, "unwinding restores rbp");
        expect(context.Rsp == reinterpret_cast<DWORD64>(rbp + 2),
               "unwinding pops the frame");
    }
    RtlDeleteFunctionTable(table);
    VirtualFree(memory, 0, MEM_RELEASE);
#endif
}

// The code as a DLL of its own: Windows loads it, the code lies where the
// image says, and the module's exception directory covers the functions.
void test_code_dll() {
    constexpr std::string_view source =
        "Sub Main()\n"
        "    Print Twice(4)\n"
        "End Sub\n"
        "Function Twice(ByVal n As Long) As Long\n"
        "    Twice = n * 2\n"
        "End Function\n";
    const auto result =
        wfc::compiler::compile_source(source, wfc::compiler::Architecture::x64);
    expect(result.error.empty(), "compiles: " + result.error);
    if (!result.error.empty()) {
        return;
    }
    const auto dll = wfc::compiler::write_code_dll(result.image);
    expect(!dll.empty() && dll.size() % 0x200U == 0U,
           "an x64 image makes a DLL of whole file blocks");
#if defined(_M_X64)
    const auto path =
        std::filesystem::temp_directory_path() /
        ("wfc-code-" + std::to_string(GetCurrentProcessId()) + ".dll");
    {
        std::ofstream out(path, std::ios::binary);
        out.write(dll.data(), static_cast<std::streamsize>(dll.size()));
    }
    HMODULE module = LoadLibraryExW(path.wstring().c_str(), nullptr,
                                    LOAD_WITH_ALTERED_SEARCH_PATH);
    expect(module != nullptr, "Windows loads the code DLL");
    if (module != nullptr) {
        const auto* base = reinterpret_cast<const std::uint8_t*>(module);
        const auto* code = base + wfc::compiler::kCodeDllImageRva;
        expect(std::memcmp(code, result.image.bytes.data(),
                           result.image.bytes.size()) == 0,
               "the image lies at its place in the DLL");
        const auto* twice = find(result.image, "Twice");
        if (twice != nullptr) {
            const auto pc =
                reinterpret_cast<DWORD64>(code + twice->start + 20U);
            DWORD64 found_base = 0;
            const auto* entry =
                RtlLookupFunctionEntry(pc, &found_base, nullptr);
            expect(entry != nullptr &&
                       found_base == reinterpret_cast<DWORD64>(module) &&
                       entry->BeginAddress ==
                           wfc::compiler::kCodeDllImageRva + twice->start,
                   "the module's exception directory finds Twice");
        }
        FreeLibrary(module);
    }
    std::error_code ignored;
    std::filesystem::remove(path, ignored);
#endif
}

// The PDB: dbghelp (the library of WinDbg and cdb) loads it for the code DLL
// and maps addresses to procedure names and source lines.
void test_pdb() {
    constexpr std::string_view source =
        "Sub Main()\n"                               // 1
        "    Dim total As Long\n"                    // 2
        "    total = Twice(4)\n"                     // 3
        "    Print total\n"                          // 4
        "End Sub\n"                                  // 5
        "Function Twice(ByVal n As Long) As Long\n"  // 6
        "    Dim k As Long\n"                        // 7
        "    k = n + 1\n"                            // 8
        "    Twice = k * 2\n"                        // 9
        "End Function\n";                            // 10
    const auto result =
        wfc::compiler::compile_source(source, wfc::compiler::Architecture::x64);
    expect(result.error.empty(), "compiles: " + result.error);
    if (!result.error.empty()) {
        return;
    }
#if defined(_M_X64)
    const auto folder = std::filesystem::temp_directory_path() /
                        ("wfc-pdb-" + std::to_string(GetCurrentProcessId()));
    std::error_code ignored;
    std::filesystem::create_directories(folder, ignored);
    const auto dll_path = folder / "__wfc_code.dll";
    const auto pdb_path = folder / "program.pdb";
    const auto source_path = (folder / "Module1.bas").string();
    const auto identity = wfc::compiler::new_pdb_identity(pdb_path.string());
    const auto dll = wfc::compiler::write_code_dll(result.image, &identity);
    const auto pdb = wfc::compiler::write_pdb(
        result.image, identity,
        [&](const std::string& module, const std::uint32_t line) {
            return wfc::compiler::SourcePlace{
                module.empty() ? source_path : std::string{}, line};
        });
    expect(!pdb.empty() && pdb.size() % 4096U == 0U,
           "the PDB is whole MSF blocks");
    {
        std::ofstream out(dll_path, std::ios::binary);
        out.write(dll.data(), static_cast<std::streamsize>(dll.size()));
        std::ofstream pdb_out(pdb_path, std::ios::binary);
        pdb_out.write(pdb.data(), static_cast<std::streamsize>(pdb.size()));
    }
    HMODULE module = LoadLibraryExW(dll_path.wstring().c_str(), nullptr,
                                    LOAD_WITH_ALTERED_SEARCH_PATH);
    expect(module != nullptr, "Windows loads the code DLL with its PDB");
    const HANDLE process = GetCurrentProcess();
    SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME |
                  SYMOPT_FAIL_CRITICAL_ERRORS);
    const bool initialized = SymInitialize(process, nullptr, FALSE) != FALSE;
    expect(initialized, "dbghelp starts");
    if (module != nullptr && initialized) {
        const auto base = reinterpret_cast<DWORD64>(module);
        const DWORD64 loaded =
            SymLoadModuleExW(process, nullptr, dll_path.wstring().c_str(),
                             nullptr, base, 0, nullptr, 0);
        expect(loaded == base, "dbghelp loads the module");
        IMAGEHLP_MODULEW64 info{};
        info.SizeOfStruct = sizeof(info);
        expect(SymGetModuleInfoW64(process, base, &info) != FALSE &&
                   info.SymType == SymPdb,
               "dbghelp finds and accepts the PDB");
        // Every line of the line tables maps back to itself.
        for (const auto& function : result.image.functions) {
            for (const auto& entry : function.lines) {
                IMAGEHLP_LINE64 probe{};
                probe.SizeOfStruct = sizeof(probe);
                DWORD skipped = 0;
                const DWORD64 address = base + wfc::compiler::kCodeDllImageRva +
                                        function.start + entry.offset;
                expect(SymGetLineFromAddr64(process, address, &skipped,
                                            &probe) != FALSE &&
                           probe.LineNumber == entry.line,
                       function.name + " +" + std::to_string(entry.offset) +
                           " maps to line " + std::to_string(entry.line));
            }
        }
        // Procedures are found by name (the public and global symbols).
        alignas(SYMBOL_INFO) char by_name[sizeof(SYMBOL_INFO) + 256] = {};
        auto* named = reinterpret_cast<SYMBOL_INFO*>(by_name);
        named->SizeOfStruct = sizeof(SYMBOL_INFO);
        named->MaxNameLen = 255;
        expect(SymFromName(process, "Twice", named) != FALSE &&
                   named->Address > base,
               "Twice is found by name");
        // Twice's locals, relative to RBP, at an address inside it.
        if (const auto* inside = find(result.image, "Twice")) {
            IMAGEHLP_STACK_FRAME frame{};
            frame.InstructionOffset =
                base + wfc::compiler::kCodeDllImageRva + inside->start + 20U;
            SymSetContext(process, &frame, nullptr);
            struct Seen {
                std::vector<std::string> names;
                bool relative{true};
            } seen;
            SymEnumSymbols(
                process, 0, nullptr,
                [](PSYMBOL_INFO symbol, ULONG, PVOID context) -> BOOL {
                    auto* found = static_cast<Seen*>(context);
                    found->names.emplace_back(symbol->Name);
                    found->relative = found->relative &&
                                      (symbol->Flags & SYMFLAG_REGREL) != 0 &&
                                      symbol->Register == 334;  // RBP
                    return TRUE;
                },
                &seen);
            const auto has = [&](const char* name) {
                return std::find(seen.names.begin(), seen.names.end(), name) !=
                       seen.names.end();
            };
            expect(has("n") && has("k") && has("twice"),
                   "Twice's locals n, k and its result are listed");
            expect(seen.relative, "the locals lie relative to RBP");
        }
        const auto* twice = find(result.image, "Twice");
        if (twice != nullptr && info.SymType == SymPdb) {
            // An address in the code of line 9.
            std::uint32_t offset = 0;
            for (const auto& entry : twice->lines) {
                if (entry.line == 9) {
                    offset = entry.offset;
                }
            }
            expect(offset != 0, "Twice has code for line 9");
            const DWORD64 address = base + wfc::compiler::kCodeDllImageRva +
                                    twice->start + offset + 1U;
            IMAGEHLP_LINE64 line{};
            line.SizeOfStruct = sizeof(line);
            DWORD displacement = 0;
            const bool found =
                SymGetLineFromAddr64(process, address, &displacement, &line) !=
                FALSE;
            expect(found && line.LineNumber == 9,
                   "the address maps to line 9 (got " +
                       std::to_string(found ? line.LineNumber : 0) + ")");
            expect(found && std::string(line.FileName) == source_path,
                   "the address maps to Module1.bas");
            alignas(SYMBOL_INFO) char storage[sizeof(SYMBOL_INFO) + 256] = {};
            auto* symbol = reinterpret_cast<SYMBOL_INFO*>(storage);
            symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
            symbol->MaxNameLen = 255;
            DWORD64 symbol_displacement = 0;
            expect(SymFromAddr(process, address, &symbol_displacement,
                               symbol) != FALSE &&
                       std::string(symbol->Name) == "Twice",
                   "the address is in the procedure Twice");
        }
        SymUnloadModule64(process, base);
    }
    if (initialized) {
        SymCleanup(process);
    }
    if (module != nullptr) {
        FreeLibrary(module);
    }
    std::filesystem::remove_all(folder, ignored);
#endif
}

}  // namespace

int main() {
    test_line_tables();
    test_class_methods();
    test_unwind_data();
    test_code_dll();
    test_pdb();
    if (failures != 0) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "debug info tests passed\n";
    return 0;
}
