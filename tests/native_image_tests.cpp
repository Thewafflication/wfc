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

}  // namespace

int main() {
    test_entry_table_versions();
    if (failures == 0) {
        std::cout << "native image tests passed\n";
    }
    return failures == 0 ? 0 : 1;
}
