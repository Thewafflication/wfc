// Debug information of native programs (ADR-0013, phase 2): the line tables
// the x64 back end records for each generated function.
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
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
#if defined(_M_X64)
// A symbol's type, as dbghelp reads it from the PDB.
struct TypeView final {
    std::wstring name;
    ULONG64 length{};
    DWORD children{};
    DWORD tag{};
    DWORD pointee{};  // for a pointer: the type it points to
};

TypeView type_view(const HANDLE process, const DWORD64 base,
                   const ULONG index) {
    TypeView view;
    WCHAR* name = nullptr;
    if (SymGetTypeInfo(process, base, index, TI_GET_SYMNAME, &name) != FALSE &&
        name != nullptr) {
        view.name = name;
        LocalFree(name);
    }
    SymGetTypeInfo(process, base, index, TI_GET_LENGTH, &view.length);
    SymGetTypeInfo(process, base, index, TI_GET_CHILDRENCOUNT, &view.children);
    SymGetTypeInfo(process, base, index, TI_GET_SYMTAG, &view.tag);
    SymGetTypeInfo(process, base, index, TI_GET_TYPEID, &view.pointee);
    return view;
}

std::wstring lower_case(std::wstring text) {
    for (auto& ch : text) {
        ch = static_cast<wchar_t>(std::towlower(ch));
    }
    return text;
}
#endif

// The types of variables in the PDB: a UDT with its fields, a String as a
// pointer to the runtime's string block, a ByRef UDT parameter as a pointer,
// and module-level variables.
// Objects and Variants: an object of a class points to a structure of its
// fields (after the runtime's header), a Variant to the runtime's box.
void test_pdb_objects() {
    constexpr std::string_view module =
        "Sub Main()\n"
        "    Dim c As New Counter\n"
        "    Dim v As Variant\n"
        "    v = 42\n"
        "    c.Total = 7\n"
        "    Print c.Total; v\n"
        "End Sub\n";
    const std::vector<wfc::compiler::ClassSource> classes{
        {"Counter",
         "Public Total As Long\n"
         "Public Label As String\n"
         "Public Following As Counter\n",
         false,
         {}}};
    const auto result = wfc::compiler::compile_project(
        module, classes, wfc::compiler::Architecture::x64);
    expect(result.error.empty(), "the class program compiles: " + result.error);
    if (!result.error.empty()) {
        return;
    }
    expect(result.image.object_types.size() == 1U &&
               result.image.object_types.front().fields.size() == 3U &&
               result.image.object_types.front().fields.front().offset == 24,
           "the class Counter is described: three fields after the header");
#if defined(_M_X64)
    const auto folder =
        std::filesystem::temp_directory_path() /
        ("wfc-objects-" + std::to_string(GetCurrentProcessId()));
    std::error_code ignored;
    std::filesystem::create_directories(folder, ignored);
    const auto dll_path = folder / "__wfc_code.dll";
    const auto pdb_path = folder / "objects.pdb";
    const auto identity = wfc::compiler::new_pdb_identity(pdb_path.string());
    const auto dll = wfc::compiler::write_code_dll(result.image, &identity);
    const auto pdb = wfc::compiler::write_pdb(
        result.image, identity,
        [&](const std::string& owner, const std::uint32_t line) {
            return wfc::compiler::SourcePlace{
                (folder / (owner.empty() ? "Main.bas" : owner + ".cls"))
                    .string(),
                line};
        });
    {
        std::ofstream out(dll_path, std::ios::binary);
        out.write(dll.data(), static_cast<std::streamsize>(dll.size()));
        std::ofstream pdb_out(pdb_path, std::ios::binary);
        pdb_out.write(pdb.data(), static_cast<std::streamsize>(pdb.size()));
    }
    HMODULE loaded = LoadLibraryExW(dll_path.wstring().c_str(), nullptr,
                                    LOAD_WITH_ALTERED_SEARCH_PATH);
    const HANDLE process = GetCurrentProcess();
    SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME |
                  SYMOPT_FAIL_CRITICAL_ERRORS);
    const bool initialized = SymInitialize(process, nullptr, FALSE) != FALSE;
    const auto* main = find(result.image, "Main");
    if (loaded != nullptr && initialized && main != nullptr) {
        const auto base = reinterpret_cast<DWORD64>(loaded);
        expect(SymLoadModuleExW(process, nullptr, dll_path.wstring().c_str(),
                                nullptr, base, 0, nullptr, 0) == base,
               "dbghelp loads the module with classes");
        IMAGEHLP_STACK_FRAME frame{};
        frame.InstructionOffset =
            base + wfc::compiler::kCodeDllImageRva + main->start + 20U;
        SymSetContext(process, &frame, nullptr);
        std::map<std::string, ULONG> locals;
        SymEnumSymbols(
            process, 0, nullptr,
            [](PSYMBOL_INFO symbol, ULONG, PVOID context) -> BOOL {
                (*static_cast<std::map<std::string, ULONG>*>(
                    context))[symbol->Name] = symbol->TypeIndex;
                return TRUE;
            },
            &locals);
        if (locals.contains("c")) {
            const auto pointer = type_view(process, base, locals["c"]);
            const auto object = type_view(process, base, pointer.pointee);
            expect(object.name == L"Counter" && object.length == 48U &&
                       object.children == 4U,
                   "c points to a Counter: the header and three fields");
        } else {
            expect(false, "Main's local c is listed");
        }
        if (locals.contains("v")) {
            const auto pointer = type_view(process, base, locals["v"]);
            const auto box = type_view(process, base, pointer.pointee);
            expect(box.name == L"VBVariant" && box.children >= 11U,
                   "v points to the runtime's Variant box");
        } else {
            expect(false, "Main's local v is listed");
        }
        SymUnloadModule64(process, base);
    }
    if (initialized) {
        SymCleanup(process);
    }
    if (loaded != nullptr) {
        FreeLibrary(loaded);
    }
    std::filesystem::remove_all(folder, ignored);
#endif
}

// The PDB of another architecture's code DLL: dbghelp reads the DLL and its
// PDB from their files (an x86 or ARM64 DLL cannot be loaded here), maps
// lines and lists the locals relative to that architecture's frame register.
// The parameters are read only where dbghelp runs (x64).
void test_pdb_other(
    [[maybe_unused]] const wfc::compiler::Architecture architecture,
    [[maybe_unused]] const char* tag,
    [[maybe_unused]] const ULONG frame_register,
    [[maybe_unused]] const ULONG pointer_size) {
    constexpr std::string_view source =
        "Sub Main()\n"                               // 1
        "    Print Twice(4)\n"                       // 2
        "End Sub\n"                                  // 3
        "Function Twice(ByVal n As Long) As Long\n"  // 4
        "    Dim k As Long\n"                        // 5
        "    Dim s As String\n"                      // 6
        "    k = n + 1\n"                            // 7
        "    Twice = k * 2\n"                        // 8
        "End Function\n";                            // 9
    const auto result = wfc::compiler::compile_source(source, architecture);
    expect(result.error.empty(),
           std::string(tag) + " compiles: " + result.error);
    if (!result.error.empty()) {
        return;
    }
    const auto* twice = find(result.image, "Twice");
    expect(twice != nullptr && !twice->lines.empty() && !twice->locals.empty(),
           std::string(tag) + " records lines and locals");
#if defined(_M_X64)
    if (twice == nullptr) {
        return;
    }
    const auto folder = std::filesystem::temp_directory_path() /
                        ("wfc-" + std::string(tag) + "-" +
                         std::to_string(GetCurrentProcessId()));
    std::error_code ignored;
    std::filesystem::create_directories(folder, ignored);
    const auto dll_path = folder / "__wfc_code.dll";
    const auto pdb_path = folder / "other.pdb";
    const auto source_path = (folder / "Other.bas").string();
    const auto identity = wfc::compiler::new_pdb_identity(pdb_path.string());
    const auto dll = wfc::compiler::write_code_dll(result.image, &identity);
    const auto pdb = wfc::compiler::write_pdb(
        result.image, identity,
        [&](const std::string& module, const std::uint32_t line) {
            return wfc::compiler::SourcePlace{
                module.empty() ? source_path : std::string{}, line};
        });
    expect(!dll.empty() && !pdb.empty(),
           std::string(tag) + " has a code DLL and a PDB");
    {
        std::ofstream out(dll_path, std::ios::binary);
        out.write(dll.data(), static_cast<std::streamsize>(dll.size()));
        std::ofstream pdb_out(pdb_path, std::ios::binary);
        pdb_out.write(pdb.data(), static_cast<std::streamsize>(pdb.size()));
    }
    const HANDLE process = GetCurrentProcess();
    SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME |
                  SYMOPT_FAIL_CRITICAL_ERRORS);
    const bool initialized = SymInitialize(process, nullptr, FALSE) != FALSE;
    constexpr DWORD64 kBase = 0x10000000;  // where dbghelp pretends it lies
    if (initialized) {
        expect(SymLoadModuleExW(process, nullptr, dll_path.wstring().c_str(),
                                nullptr, kBase, 0, nullptr, 0) == kBase,
               std::string(tag) + ": dbghelp loads the module from its file");
        for (const auto& entry : twice->lines) {
            IMAGEHLP_LINE64 line{};
            line.SizeOfStruct = sizeof(line);
            DWORD skipped = 0;
            const DWORD64 address = kBase + wfc::compiler::kCodeDllImageRva +
                                    twice->start + entry.offset;
            expect(SymGetLineFromAddr64(process, address, &skipped, &line) !=
                           FALSE &&
                       line.LineNumber == entry.line,
                   std::string(tag) + ": Twice +" +
                       std::to_string(entry.offset) + " maps to line " +
                       std::to_string(entry.line));
        }
        IMAGEHLP_STACK_FRAME frame{};
        frame.InstructionOffset =
            kBase + wfc::compiler::kCodeDllImageRva + twice->start +
            (twice->lines.size() > 1U ? twice->lines[1].offset : 0U);
        SymSetContext(process, &frame, nullptr);
        struct Seen {
            std::map<std::string, ULONG> types;
            bool relative{true};
            ULONG frame_register{};
        } seen;
        seen.frame_register = frame_register;
        SymEnumSymbols(
            process, 0, nullptr,
            [](PSYMBOL_INFO symbol, ULONG, PVOID context) -> BOOL {
                auto* found = static_cast<Seen*>(context);
                found->types[symbol->Name] = symbol->TypeIndex;
                found->relative = found->relative &&
                                  (symbol->Flags & SYMFLAG_REGREL) != 0 &&
                                  symbol->Register == found->frame_register;
                return TRUE;
            },
            &seen);
        expect(seen.types.contains("n") && seen.types.contains("k") &&
                   seen.types.contains("s"),
               std::string(tag) + ": Twice's locals are listed");
        expect(seen.relative,
               std::string(tag) + ": the locals lie relative to the frame");
        if (seen.types.contains("s")) {
            const auto pointer = type_view(process, kBase, seen.types["s"]);
            expect(pointer.length == pointer_size &&
                       type_view(process, kBase, pointer.pointee).name ==
                           L"VBString",
                   std::string(tag) + ": a String is a pointer of " +
                       std::to_string(pointer_size) + " bytes to VBString");
        }
        SymUnloadModule64(process, kBase);
        SymCleanup(process);
    }
    std::filesystem::remove_all(folder, ignored);
#endif
}

// The ARM64 unwind data, decoded (it cannot be run here): one .pdata entry
// per function, each .xdata record as long as its function, with the codes
// alloc, set_fp, save_fplr_x, end.
void test_arm64_unwind() {
    constexpr std::string_view source =
        "Sub Main()\n"
        "    Print Twice(4)\n"
        "End Sub\n"
        "Function Twice(ByVal n As Long) As Long\n"
        "    Dim a(1 To 100) As Long\n"
        "    Twice = n * 2\n"
        "End Function\n";
    const auto result = wfc::compiler::compile_source(
        source, wfc::compiler::Architecture::arm64);
    expect(result.error.empty(), "arm64 compiles: " + result.error);
    if (!result.error.empty()) {
        return;
    }
    const auto& image = result.image;
    expect(
        image.unwind_count == image.functions.size() &&
            image.unwind_table + 8U * image.unwind_count <= image.bytes.size(),
        "arm64: one .pdata entry per function");
    const auto word = [&](const std::size_t at) {
        std::uint32_t value = 0;
        std::memcpy(&value, image.bytes.data() + at, sizeof(value));
        return value;
    };
    for (std::size_t i = 0; i < image.unwind_count; ++i) {
        const auto& function = image.functions[i];
        const auto begin = word(image.unwind_table + 8U * i);
        const auto xdata = word(image.unwind_table + 8U * i + 4U);
        const auto header = word(xdata);
        const auto length = (header & 0x3FFFFU) * 4U;
        const auto code_words = header >> 27U;
        const auto* codes = image.bytes.data() + xdata + 4U;
        // The allocation's size in 16 bytes, then set_fp and save_fplr_x.
        std::size_t at = 0;
        if (codes[0] < 0x20U) {
            at = 1;
        } else if ((codes[0] & 0xF8U) == 0xC0U) {
            at = 2;
        } else {
            at = 4;
        }
        expect(begin == function.start &&
                   length == function.end - function.start &&
                   code_words >= 1U && codes[at] == 0xE1U &&
                   codes[at + 1U] == 0x81U && codes[at + 2U] == 0xE4U,
               "arm64: the unwind record of " + function.name +
                   " describes its frame");
    }
}

void test_pdb_types() {
    constexpr std::string_view source =
        "Type Point\n"
        "    X As Long\n"
        "    Y As Integer\n"
        "    Label As String\n"
        "    Cells(1 To 3) As Long\n"
        "End Type\n"
        "Dim Origin As Point\n"
        "Dim Title As String\n"
        "Dim Total As Long\n"
        "Sub Main()\n"
        "    Dim p As Point\n"
        "    Dim s As String\n"
        "    p.X = 3\n"
        "    s = \"hi\"\n"
        "    Total = Area(p)\n"
        "    Print Total; s\n"
        "End Sub\n"
        "Function Area(q As Point) As Long\n"
        "    Area = q.X * 2\n"
        "End Function\n";
    const auto result =
        wfc::compiler::compile_source(source, wfc::compiler::Architecture::x64);
    expect(result.error.empty(), "the typed program compiles: " + result.error);
    if (!result.error.empty()) {
        return;
    }
    expect(result.image.records.size() == 1U &&
               result.image.records.front().fields.size() == 4U,
           "the record Point is described with its four fields");
#if defined(_M_X64)
    const auto folder = std::filesystem::temp_directory_path() /
                        ("wfc-types-" + std::to_string(GetCurrentProcessId()));
    std::error_code ignored;
    std::filesystem::create_directories(folder, ignored);
    const auto dll_path = folder / "__wfc_code.dll";
    const auto pdb_path = folder / "typed.pdb";
    const auto source_path = (folder / "Typed.bas").string();
    const auto identity = wfc::compiler::new_pdb_identity(pdb_path.string());
    const auto dll = wfc::compiler::write_code_dll(result.image, &identity);
    const auto pdb = wfc::compiler::write_pdb(
        result.image, identity,
        [&](const std::string& module, const std::uint32_t line) {
            return wfc::compiler::SourcePlace{
                module.empty() ? source_path : std::string{}, line};
        });
    {
        std::ofstream out(dll_path, std::ios::binary);
        out.write(dll.data(), static_cast<std::streamsize>(dll.size()));
        std::ofstream pdb_out(pdb_path, std::ios::binary);
        pdb_out.write(pdb.data(), static_cast<std::streamsize>(pdb.size()));
    }
    HMODULE module = LoadLibraryExW(dll_path.wstring().c_str(), nullptr,
                                    LOAD_WITH_ALTERED_SEARCH_PATH);
    const HANDLE process = GetCurrentProcess();
    SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME |
                  SYMOPT_FAIL_CRITICAL_ERRORS);
    const bool initialized = SymInitialize(process, nullptr, FALSE) != FALSE;
    if (module != nullptr && initialized) {
        const auto base = reinterpret_cast<DWORD64>(module);
        expect(SymLoadModuleExW(process, nullptr, dll_path.wstring().c_str(),
                                nullptr, base, 0, nullptr, 0) == base,
               "dbghelp loads the typed module");
        // Main's locals.
        if (const auto* main = find(result.image, "Main")) {
            IMAGEHLP_STACK_FRAME frame{};
            frame.InstructionOffset =
                base + wfc::compiler::kCodeDllImageRva + main->start + 20U;
            SymSetContext(process, &frame, nullptr);
            std::map<std::string, ULONG> locals;
            SymEnumSymbols(
                process, 0, nullptr,
                [](PSYMBOL_INFO symbol, ULONG, PVOID context) -> BOOL {
                    (*static_cast<std::map<std::string, ULONG>*>(
                        context))[symbol->Name] = symbol->TypeIndex;
                    return TRUE;
                },
                &locals);
            expect(locals.contains("p") && locals.contains("s"),
                   "Main's locals p and s are listed");
            if (locals.contains("p")) {
                const auto p = type_view(process, base, locals["p"]);
                expect(lower_case(p.name) == L"point" && p.length == 32U &&
                           p.children == 4U,
                       "p is a Point of four fields in 32 bytes");
            }
            if (locals.contains("s")) {
                const auto s = type_view(process, base, locals["s"]);
                const auto block = type_view(process, base, s.pointee);
                expect(s.length == 8U && block.name == L"VBString",
                       "s points to the runtime's string block");
            }
        }
        // Area's ByRef parameter.
        if (const auto* area = find(result.image, "Area")) {
            IMAGEHLP_STACK_FRAME frame{};
            frame.InstructionOffset =
                base + wfc::compiler::kCodeDllImageRva + area->start + 20U;
            SymSetContext(process, &frame, nullptr);
            ULONG q = 0;
            SymEnumSymbols(
                process, 0, nullptr,
                [](PSYMBOL_INFO symbol, ULONG, PVOID context) -> BOOL {
                    if (std::string_view(symbol->Name) == "q") {
                        *static_cast<ULONG*>(context) = symbol->TypeIndex;
                    }
                    return TRUE;
                },
                &q);
            const auto pointer = type_view(process, base, q);
            expect(
                q != 0 && lower_case(
                              type_view(process, base, pointer.pointee).name) ==
                              L"point",
                "the ByRef parameter q points to a Point");
        }
        // Module-level variables.
        alignas(SYMBOL_INFO) char storage[sizeof(SYMBOL_INFO) + 256] = {};
        auto* global = reinterpret_cast<SYMBOL_INFO*>(storage);
        global->SizeOfStruct = sizeof(SYMBOL_INFO);
        global->MaxNameLen = 255;
        expect(SymFromName(process, "Total", global) != FALSE &&
                   global->Size == 4U,
               "the module variable Total is a Long in the image");
        expect(
            SymFromName(process, "Origin", global) != FALSE &&
                lower_case(type_view(process, base, global->TypeIndex).name) ==
                    L"point",
            "the module variable Origin is a Point");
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
            expect(has("n") && has("k") && has("Twice"),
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
    test_pdb_types();
    test_pdb_objects();
    test_pdb_other(wfc::compiler::Architecture::x86, "x86", 22, 4);
    test_pdb_other(wfc::compiler::Architecture::arm64, "arm64", 79, 8);
    test_arm64_unwind();
    if (failures != 0) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "debug info tests passed\n";
    return 0;
}
