// The loader of native images (ADR-0008) runs an image an earlier runtime
// of the series made. Services are only ever appended to the entry table, so
// an image with fewer entries uses the first ones: the dynamically linked
// games built with WFC 0.9.11 (127 services) must run on a later wfcrt.dll.

#include <iostream>
#include <string>
#include <string_view>

#include "../src/compiler/compile.hpp"
#include "../src/compiler/native_host.hpp"

namespace {

int failures = 0;

void expect(const bool condition, const std::string& what) {
    if (!condition) {
        std::cerr << "FAILED: " << what << '\n';
        ++failures;
    }
}

constexpr wfc::compiler::Architecture host_architecture() {
#if defined(_M_ARM64) || defined(__aarch64__)
    return wfc::compiler::Architecture::arm64;
#elif defined(_M_X64) || defined(__x86_64__)
    return wfc::compiler::Architecture::x64;
#else
    return wfc::compiler::Architecture::x86;
#endif
}

void test_entry_table_versions() {
    constexpr std::string_view source =
        "Option Explicit\n"
        "Sub Main()\n"
        "    Dim total As Long\n"
        "    total = 2 + 3\n"
        "End Sub\n";
    const auto result =
        wfc::compiler::compile_source(source, host_architecture());
    expect(result.error.empty(), "the module compiles: " + result.error);
    if (!result.error.empty()) {
        return;
    }
    const auto services =
        static_cast<std::size_t>(wfc::compiler::ir::Service::count);
    expect(result.image.table_count == services,
           "a new image has an entry for every service");

    std::string error;
    const int current = wfc::compiler::run_native_image(result.image, error);
    expect(error.empty(), "the current image runs: " + error);

    // An image of 0.9.11 had the services up to callback_address.
    auto older = result.image;
    older.table_count = services - 2U;
    error.clear();
    const int earlier = wfc::compiler::run_native_image(older, error);
    expect(error.empty(), "an image with fewer services runs: " + error);
    expect(earlier == current, "and ends the same way");

    // An image of a later runtime needs services this one lacks.
    auto newer = result.image;
    newer.table_count = services + 1U;
    error.clear();
    static_cast<void>(wfc::compiler::run_native_image(newer, error));
    expect(error.find("entry table") != std::string::npos,
           "an image with more services is refused");
}

// Runs a program that must end by itself; a crash ends this test with it.
void runs(const std::string& source, const std::string& what) {
    const auto result =
        wfc::compiler::compile_source(source, host_architecture());
    expect(result.error.empty(), what + " compiles: " + result.error);
    if (!result.error.empty()) {
        return;
    }
    std::string error;
    const int code = wfc::compiler::run_native_image(result.image, error);
    expect(error.empty() && code == 0,
           what + " runs: " + std::to_string(code) + " " + error);
}

// A procedure with a frame of many pages that calls another one before it
// has used most of them: each page must be touched on entry, or the call
// writes past the guard page of the stack.
void test_large_frame() {
    std::string source =
        "Option Explicit\n"
        "Function Deep(ByVal n As Long, ByVal skip As Boolean) As Long\n"
        "    Dim s As Long\n"
        "    If Not skip Then\n";
    for (int i = 0; i < 2000; ++i) {
        source += "        s = s + (n * 3 + s) \\ 7\n";
    }
    source +=
        "    End If\n"
        "    If n > 0 Then s = Deep(n - 1, skip)\n"
        "    Deep = s + 1\n"
        "End Function\n"
        "Sub Main()\n"
        "    If Deep(3, True) <> 4 Then Err.Raise 5\n"
        "End Sub\n";
    runs(source, "a procedure with a large frame");
}

// The last element of an array as an argument: a load of eight bytes for a
// Long or a Boolean reads past the array. A block of this size has pages of
// its own, so one of the 1,024 lengths ends at a page that is not there.
void test_last_element() {
    runs(
        "Option Explicit\n"
        "Function Same(ByVal n As Long) As Long\n"
        "    Same = n\n"
        "End Function\n"
        "Sub Main()\n"
        "    Dim a() As Long, i As Long\n"
        "    For i = 300000 To 301023\n"
        "        ReDim a(1 To i)\n"
        "        a(i) = i\n"
        "        If Same(a(i)) <> i Then Err.Raise 5\n"
        "    Next\n"
        "End Sub\n",
        "the last element of an array as an argument");
}

}  // namespace

int main() {
    test_entry_table_versions();
    test_large_frame();
    test_last_element();
    if (failures == 0) {
        std::cout << "native image tests passed\n";
    }
    return failures == 0 ? 0 : 1;
}
