// The launcher of a program linked dynamically to the WFC runtime: a small
// executable that finds wfcrt.dll (the runtime library carrying the version
// it was built for), checks the version and hands the command line over.

#include "runtime_library.hpp"
// The order matters: windows.h comes first.
#include <cstdio>
#include <string>

#include "wfc/version.hpp"

using namespace wfc::launch;

namespace {

using EntryFunction = int(__cdecl*)(int, const char* const*);

}  // namespace

int main(const int argument_count, const char* const arguments[]) {
    const fs::path executable = module_path(nullptr);
    fs::path found;
    const HMODULE runtime = load_runtime(executable.parent_path(), found);
    const std::string expected(wfc::version);
    if (runtime == nullptr) {
        std::fprintf(
            stderr,
            "%s needs the WFC runtime library wfcrt.dll %s, which was "
            "not found beside the program, in WFC_HOME or in an installation. "
            "Install WFC or copy wfcrt.dll next to the program.\n",
            narrow(executable.filename().wstring()).c_str(), expected.c_str());
        return 9009;
    }
    const auto version = reinterpret_cast<VersionFunction>(
        GetProcAddress(runtime, "wfc_runtime_version"));
    const auto entry =
        reinterpret_cast<EntryFunction>(GetProcAddress(runtime, "wfc_entry"));
    if (version == nullptr || entry == nullptr ||
        series(version()) != series(expected)) {
        std::fprintf(stderr,
                     "%s was built for the WFC runtime %s, but %s is version "
                     "%s.\n",
                     narrow(executable.filename().wstring()).c_str(),
                     expected.c_str(), narrow(found.wstring()).c_str(),
                     version != nullptr ? version() : "unknown");
        return 9009;
    }
    return entry(argument_count, arguments);
}
