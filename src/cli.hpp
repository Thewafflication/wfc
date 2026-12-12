#pragma once

// The command line of wfc: help, version and library listings, the
// subcommands (`run`, `build`, `check`, `libs`, `env`, `help`) and the checks
// that give a clear message for an unknown option or a missing file.

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace wfc::cli {

// Handles the commands that need no project (help, version, libs, env) and
// the mistakes in the command line. Returns the exit code when it handled the
// command line; otherwise `arguments` holds the command line to run, with a
// subcommand rewritten into the options the evaluator understands.
[[nodiscard]] std::optional<int> dispatch(std::vector<std::string>& arguments);

// The option closest to `option` among the known ones, or empty.
[[nodiscard]] std::string suggestion(std::string_view option);

// The libraries of this installation: name, version, how it is linked
// ("static" inside the program, "dynamic" with the file found) and the path.
struct LibraryInfo {
    std::string name;
    std::string version;
    std::string linking;
    std::string path;
};
[[nodiscard]] std::vector<LibraryInfo> libraries();

// A file of the runtime (wfcl.exe, wfcrt.dll, ...): beside the running wfc, in
// `bin` of the installation, or in the highest version of its library folder
// (`lib\<name>\<version>\<arch>`) of the installation. Empty when not found.
[[nodiscard]] std::string find_runtime_file(std::string_view file);

// A file of the runtime for programs of `architecture` (x86, x64, arm64),
// which may not be the one this wfc runs on: in `folder` (or its
// `<architecture>` subfolder) when given; then, for another architecture,
// in `<architecture>` beside the running wfc, in `bin\<architecture>` of the
// installation, and in `lib\<name>\<version>\<architecture>` (this wfc's
// version first). Empty when not found.
[[nodiscard]] std::string find_runtime_file(std::string_view file,
                                            std::string_view architecture,
                                            const std::string& folder);

// The version of a program or library ("0.9.12"), empty when it has none.
[[nodiscard]] std::string runtime_file_version(const std::string& file);

// Whether this wfc loaded the library (a DLL such as msvbvm60.dll) instead of
// carrying it inside itself.
[[nodiscard]] bool library_is_loaded(const char* file);

// The folder wfc is installed in (WFC_HOME, Programs\WFC of the user,
// Program Files\WFC, or C:\wfc of WFC 0.8.23 and earlier), or
// empty when none of them holds an installation.
[[nodiscard]] std::string install_root();

}  // namespace wfc::cli
