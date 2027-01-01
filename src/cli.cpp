#include "cli.hpp"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

#include "compiler/native_image.hpp"
#include "console_host.hpp"
#include "elf_file.hpp"
#include "package.hpp"
#include "remote/client.hpp"
#include "remote/server.hpp"
#include "target.hpp"
#include "version_order.hpp"
#include "wfc/version.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#ifdef _MSC_VER
#pragma comment(lib, "version.lib")
#endif
#endif

#ifndef WFC_MSCOMCTL_VERSION_STRING
#define WFC_MSCOMCTL_VERSION_STRING "unknown"
#endif
#ifndef WFC_COMDLG32_VERSION_STRING
#define WFC_COMDLG32_VERSION_STRING "unknown"
#endif
#ifndef WFC_MSWINSCK_VERSION_STRING
#define WFC_MSWINSCK_VERSION_STRING "unknown"
#endif

namespace fs = std::filesystem;

namespace wfc::cli {
namespace {

// An option and how many values follow it.
struct Option {
    const char* name;
    int values;
};

constexpr Option kOptions[] = {
    {"--help", 0},
    {"-h", 0},
    {"-?", 0},
    {"/?", 0},
    {"--version", 0},
    {"--verbose", 0},
    {"--gui", 0},
    {"--text-ui", 0},
    {"--console", 0},
    {"--fullscreen", 0},
    {"--native", 0},
    {"--interpret", 0},
    {"--debug", 0},
    {"--dap", 0},
    {"--prompt", 0},
    {"--listen", 1},
    {"--once", 0},
    {"--connect", 1},
    {"--token-file", 1},
    {"--remote-program", 1},
    {"--send", 1},
    {"--exit-after", 1},
    {"--ui-script", 1},
    {"--screenshots", 1},
    {"--build", 0},
    {"--check", 0},
    {"-o", 1},
    {"--link", 1},
    {"--target", 1},
    {"--runtime", 1},
    {"--bundle", 0},
    {"--appimage", 0},
    {"--manifest", 0},
    {"--serve", 0},
    {"--server", 0},
    {"--server-timeout", 1},
    {"--register", 0},
    {"--unregister", 0},
    {"--write-typelib", 1},
    {"--native-image", 1},
    {"--native-code", 1},
    {"--pdb", 0},
    {"--eval", 1},
    {"--class", 2},
    {"-Embedding", 0},
    {"/Embedding", 0},
};

constexpr const char* kSubcommands[] = {"run",   "build",   "check",
                                        "debug", "libs",    "env",
                                        "help",  "version", "completion"};

// The PowerShell completer of the commands and options (`wfc completion
// powershell | Out-String | Invoke-Expression`).
void print_powershell_completion() {
    std::cout << R"ps(Register-ArgumentCompleter -Native )ps"
                 R"ps(-CommandName wfc, wfc.exe -ScriptBlock {
    param($wordToComplete, $commandAst, $cursorPosition)
    $elements = $commandAst.CommandElements
    $previous = ''
    if ($elements.Count -gt 1) {
        $previous = $elements[$elements.Count - 1].ToString()
    }
    if ($wordToComplete -eq '' -and $previous -eq '--link') {
        $words = 'static', 'dynamic'
    } elseif ($wordToComplete -eq '' -and $previous -eq '--target') {
        $words = 'x86', 'x64', 'arm64', 'linux-x64', 'linux-arm64',
            'win2000', 'host'
    } else {
        $words = @()ps";
    bool first = true;
    const auto item = [&](const std::string_view name) {
        std::cout << (first ? "" : ", ") << "'" << name << "'";
        first = false;
    };
    for (const char* const name : kSubcommands) {
        item(name);
    }
    for (const auto& option : kOptions) {
        const std::string_view name = option.name;
        if (name.rfind("--", 0) == 0) {
            item(name);
        }
    }
    std::cout << R"ps()
    }
    $words | Where-Object { $_ -like "$wordToComplete*" } | ForEach-Object {
        [System.Management.Automation.CompletionResult]::new(
            $_, $_, 'ParameterValue', $_)
    }
}
)ps";
}

#if !defined(_WIN32) && defined(__x86_64__)
constexpr const char* kArchitecture = "linux-x64";
#elif !defined(_WIN32) && defined(__aarch64__)
constexpr const char* kArchitecture = "linux-arm64";
#elif defined(_M_ARM64)
constexpr const char* kArchitecture = "arm64";
#elif defined(_M_X64) || defined(__x86_64__)
constexpr const char* kArchitecture = "x64";
#else
constexpr const char* kArchitecture = "x86";
#endif

bool is_option(const std::string_view text) {
    return (!text.empty() && text.front() == '-') || text == "/?";
}

const Option* find_option(const std::string_view text) {
    for (const auto& option : kOptions) {
        if (text == option.name) {
            return &option;
        }
    }
    return nullptr;
}

std::size_t distance(const std::string_view a, const std::string_view b) {
    std::vector<std::size_t> row(b.size() + 1U);
    for (std::size_t j = 0; j <= b.size(); ++j) {
        row[j] = j;
    }
    for (std::size_t i = 1; i <= a.size(); ++i) {
        std::size_t diagonal = row[0];
        row[0] = i;
        for (std::size_t j = 1; j <= b.size(); ++j) {
            const std::size_t above = row[j];
            row[j] = std::min({row[j] + 1U, row[j - 1U] + 1U,
                               diagonal + (a[i - 1U] == b[j - 1U] ? 0U : 1U)});
            diagonal = above;
        }
    }
    return row[b.size()];
}

std::string environment(const char* const name) {
#ifdef _WIN32
    char buffer[4096];
    const DWORD length = GetEnvironmentVariableA(name, buffer, sizeof(buffer));
    return length > 0 && length < sizeof(buffer) ? std::string(buffer, length)
                                                 : std::string{};
#else
    const char* const value = std::getenv(name);
    return value != nullptr ? value : "";
#endif
}

bool color_enabled() {
#ifdef _WIN32
    if (!environment("NO_COLOR").empty()) {
        return false;
    }
    const HANDLE error = GetStdHandle(STD_ERROR_HANDLE);
    DWORD mode = 0;
    if (error == INVALID_HANDLE_VALUE || !GetConsoleMode(error, &mode)) {
        return false;
    }
    return SetConsoleMode(error, mode | 0x0004U) != 0;  // VT output
#else
    return false;
#endif
}

void complain(const std::string& message) {
    static const bool color = color_enabled();
    std::cerr << (color ? "\x1b[31mwfc: error:\x1b[0m " : "wfc: error: ")
              << message << '\n';
}

void print_help() {
    std::cout
        << "wfc " << wfc::version
        << " - Waughtal Form Compiler: run and build Visual Basic 6 "
           "programs\n\n"
           "usage:\n"
           "  wfc <project.vbp>                 run a project (compiled to "
           "machine code)\n"
           "  wfc <file.bas> [class.cls ...]    run modules\n"
           "  wfc run <project.vbp> [options]   the same, spelled out\n"
           "  wfc check <project.vbp>           compile only: report errors, "
           "run nothing\n"
           "  wfc build <project.vbp> -o <app.exe> [options]\n"
           "                                    write a program that runs "
           "without wfc\n"
           "  wfc debug <project.vbp>           debug a project in the "
           "interpreter\n"
           "  wfc debug --listen <port>         let another machine debug "
           "here; see\n"
           "                                    'wfc help debug'\n"
           "  wfc libs                          the libraries and their "
           "versions\n"
           "  wfc env                           where wfc is installed and "
           "what it finds\n"
           "  wfc --eval <VB source>            run a few lines\n"
           "  wfc help [command]                this text, or help on one "
           "command\n\n"
           "run options:\n"
           "  --interpret          use the interpreter instead of compiling\n"
           "  --native             require the compiler (no fallback)\n"
           "  --gui                show forms in real windows\n"
           "  --text-ui            show forms on the text screen\n"
           "  --fullscreen         scale the forms to fill the screen\n"
           "  --exit-after <ms>    close the program after the time\n"
           "  --ui-script <file>   drive the forms from a script\n"
           "  --screenshots <dir>  save a PNG of each form\n"
           "  -- <arguments>       the program's own command line "
           "(Command$)\n\n"
           "build options:\n"
           "  -o <file>            the program to write (required)\n"
           "  --gui                the program shows its forms in windows\n"
           "  --fullscreen         the program scales its forms to fill the "
           "screen\n"
           "  --native             machine code; a project that does not "
           "compile is an error\n"
           "  --interpret          carry the project for the interpreter\n"
           "                       (default: machine code, or the interpreter "
           "when the\n"
           "                       project does not compile)\n"
           "  --link static       one file with the whole runtime "
           "(default)\n"
           "  --link dynamic       a small program that loads wfcrt.dll\n"
           "  --pdb                write PROGRAM.pdb beside the program "
           "for\n"
           "                       Visual Studio, WinDbg and cdb (ADR-0013)\n"
           "  --bundle             with --link dynamic: copy the runtime "
           "libraries\n"
           "                       next to the program\n"
           "  --manifest           of an ActiveX DLL: write "
           "NAME.assembly.manifest, for\n"
           "                       programs that use it without "
           "registration\n"
           "  --target win2000     a console program of x86 machine code that "
           "runs on\n"
           "                       Windows 2000 and later (small runtime, "
           "no forms); the\n"
           "                       default of an x86 wfc, which falls back "
           "to the full runtime\n"
           "  --target host        always the runtime of this wfc\n"
           "  --target x86|x64|arm64\n"
           "                       a program for that architecture "
           "(cross-compiling);\n"
           "  --target linux-x64|linux-arm64\n"
           "                       a native Linux program (ADR-0016);\n"
           "                       also WfcTarget= in the .vbp\n"
           "  --appimage           with a linux target: an AppImage, one file "
           "with the\n"
           "                       program, its icon and its desktop entry\n"
           "  --runtime <dir>      where the target's wfc.exe, wfcl.exe "
           "and wfcrt.dll lie\n"
           "                       (the folder, or <dir>\\<arch>)\n\n"
           "environment:\n"
           "  WFC_TARGET           win2000: the default target of "
           "`build` on any wfc\n"
           "  WFC_HOME             installation folder (default Program "
           "Files\\WFC)\n"
           "  WFC_SCREEN           pretend the screen is WIDTHxHEIGHT\n"
           "  NO_COLOR             no colors in messages\n\n"
           "exit codes: 0 done, 1 the program failed, 2 usage error, 3 "
           "compile error\n"
           "see https://github.com/Thewafflication/wfc\n";
}

void print_command_help(const std::string& command) {
    if (command == "run") {
        std::cout << "wfc run <project.vbp | file.bas ...> [--interpret] "
                     "[--gui] [--fullscreen]\n"
                     "        [--exit-after <ms>] [--ui-script <file>] "
                     "[--screenshots <dir>]\n\n"
                     "Compiles the project to machine code and runs it. A "
                     "project that cannot be\ncompiled, or whose program "
                     "does not start, runs in the interpreter, which\n"
                     "reports what is wrong.\n";
    } else if (command == "debug") {
        std::cout << "wfc debug <project.vbp | file.bas ...> [run options]\n\n"
                     "Runs the project in the interpreter under a debugger "
                     "with gdb-style\ncommands read from the terminal "
                     "('help' at the prompt lists them):\n"
                     "break, tbreak, watch, delete, info break, run, "
                     "continue, next, step,\nfinish, backtrace, frame, up, "
                     "down, print (or ?), whatis, set var,\ninfo locals, "
                     "info globals, display, undisplay, quit.\n\n"
                     "wfc debug --native debugs the program compiled to "
                     "machine code (x64) with\nthe same commands.\n\n"
                     "wfc debug --dap serves the Debug Adapter Protocol on "
                     "stdin and stdout for\nVS Code and other editors; the "
                     "launch request names the program. See\nADR-0013.\n\n"
                     "wfc debug --listen [ADDRESS:]PORT [--token-file <file>] "
                     "[--once]\n\n"
                     "Lets a debugger on another machine run and debug "
                     "programs on this one, one\nclient at a time. Without an "
                     "address only this machine can connect: reach it\n"
                     "through an SSH tunnel. The connection is not encrypted; "
                     "any other address needs\na token (a file with one line, "
                     "or WFC_DEBUG_TOKEN). --once ends after one\nsession.\n\n"
                     "wfc debug "
                  << wfc::remote::client_help();
    } else if (command == "check") {
        std::cout << "wfc check <project.vbp | file.bas ...>\n\n"
                     "Compiles without running. Prints the first error with "
                     "its file and line and\nexits 3, or exits 0 when the "
                     "program compiles.\n";
    } else if (command == "build") {
        std::cout << "wfc build <project.vbp> -o <app.exe> "
                     "[--gui|--fullscreen|--console] "
                     "[--native] [--link static|dynamic]\n          "
                     "[--bundle] [--target <target>]\n"
                     "          [--runtime <dir>] [--manifest] "
                     "[--appimage]\n\n"
                     "A project with forms shows them in windows (--gui: a "
                     "Windows program with no\nconsole, as VB6 makes them) "
                     "unless --console asks for the headless console\n"
                     "program.\n\n"
                     "A project of Type=OleDll makes an ActiveX DLL "
                     "(-o Name.dll) for any COM client:\nits public classes "
                     "keep their ids from build to build, and regsvr32 "
                     "registers it\n(regsvr32 /n /i:user Name.dll for one "
                     "user). --manifest also writes\n"
                     "Name.assembly.manifest, with which a program uses it "
                     "without registration.\nA project of Type=Control "
                     "makes an ActiveX control (-o Name.ocx)\nthe same way.\n\n"
                     "Writes a program of the architecture of this wfc, or "
                     "of the one --target\nnames (x86, x64 or arm64; or "
                     "WfcTarget=x86 in the .vbp). A program for\nanother "
                     "architecture is a copy of that architecture's wfc.exe "
                     "(static) or\nwfcl.exe (dynamic), of this wfc's "
                     "version, taken from --runtime <dir> (or\n"
                     "<dir>\\<arch>), from bin\\<arch> of the installation "
                     "(Install-Wfc.ps1 installs\nthe other architectures "
                     "there) or from lib\\wfcrt\\<version>\\<arch>.\n\n"
                     "linux-x64 and linux-arm64 make a native Linux "
                     "program, a copy of the Linux\nwfc of that name, which "
                     "needs no Wine. ActiveX controls and COM do not exist\n"
                     "there; the build says what the program cannot "
                     "use. --appimage wraps the\nprogram in an AppImage; it "
                     "needs the file appimage-runtime beside the\nLinux wfc "
                     "(WFC does not download it and says where it is).\n\n"
                     "Static (default) copies\nthe whole runtime into the "
                     "program; dynamic writes a small launcher that\nloads "
                     "wfcrt.dll from beside it or from the installation, and "
                     "--bundle copies\nthe runtime libraries next to the "
                     "program.\n\n"
                     "--target win2000 writes a console program of x86 machine "
                     "code with a small\nruntime written in C, which runs on "
                     "Windows 2000 and later without the\nC++ runtime. The "
                     "program may not use Variants, classes, forms, files or "
                     "other\nlibrary statements yet; the build says which "
                     "feature is missing.\nThis is the default of an x86 wfc "
                     "(or with WFC_TARGET=win2000): a program that\ncannot "
                     "use it gets the full runtime with a note. --target "
                     "win2000 makes that\nan error; --target host always "
                     "takes the full runtime.\n";
    } else if (command == "libs") {
        std::cout << "wfc libs\n\nLists wfc, the runtime and the libraries "
                     "with their versions, and whether\neach is linked into "
                     "the program (static) or loaded from a file "
                     "(dynamic).\n";
    } else if (command == "env") {
        std::cout << "wfc env\n\nShows the installation folder, the "
                     "architecture and the libraries found.\n";
    } else {
        print_help();
    }
}

std::string file_version(const fs::path& file) {
    if (const auto linux_file = wfc::elf::read(file); linux_file.ok) {
        return linux_file.version;
    }
#ifndef _MSC_VER
    // No version calls for a Windows file here: find its VS_FIXEDFILEINFO.
    std::ifstream stream(file, std::ios::binary);
    const std::string bytes((std::istreambuf_iterator<char>(stream)),
                            std::istreambuf_iterator<char>());
    const std::string signature("\xBD\x04\xEF\xFE\x00\x00\x01\x00", 8);
    const auto at = bytes.find(signature);
    if (at == std::string::npos || bytes.size() - at < 16U) {
        return {};
    }
    const auto word = [&](const std::size_t offset) {
        return std::to_string(
            static_cast<unsigned char>(bytes[at + offset]) |
            (static_cast<unsigned char>(bytes[at + offset + 1U]) << 8U));
    };
    return word(10) + "." + word(8) + "." + word(14);
#else
    DWORD ignored = 0;
    const std::wstring wide = file.wstring();
    const DWORD size = GetFileVersionInfoSizeW(wide.c_str(), &ignored);
    if (size == 0U) {
        return {};
    }
    std::vector<char> data(size);
    if (!GetFileVersionInfoW(wide.c_str(), 0, size, data.data())) {
        return {};
    }
    void* value = nullptr;
    UINT length = 0;
    if (!VerQueryValueW(data.data(), L"\\", &value, &length) ||
        length < sizeof(VS_FIXEDFILEINFO)) {
        return {};
    }
    const auto* info = static_cast<const VS_FIXEDFILEINFO*>(value);
    return std::to_string(HIWORD(info->dwFileVersionMS)) + "." +
           std::to_string(LOWORD(info->dwFileVersionMS)) + "." +
           std::to_string(HIWORD(info->dwFileVersionLS));
#endif
}

fs::path running_folder() {
#ifndef _MSC_VER
    return wfc::package::running_image().parent_path();
#else
    std::wstring buffer(32768, L'\0');
    const DWORD length = GetModuleFileNameW(nullptr, buffer.data(),
                                            static_cast<DWORD>(buffer.size()));
    buffer.resize(length);
    return fs::path(buffer).parent_path();
#endif
}

void print_libraries(const bool header) {
    if (header) {
        std::cout << "wfc " << wfc::version << " (" << kArchitecture << ")\n";
    }
    for (const auto& library : libraries()) {
        std::string name = library.name;
        name.resize(std::max<std::size_t>(12U, name.size() + 1U), ' ');
        std::cout << "  " << name << library.version << "  " << library.linking;
        if (!library.path.empty()) {
            std::cout << "  " << library.path;
        }
        std::cout << '\n';
    }
}

void print_environment() {
    const auto root = install_root();
    const auto home = environment("WFC_HOME");
    std::cout << "version       " << wfc::version << '\n'
              << "architecture  " << kArchitecture << '\n'
              << "WFC_HOME      " << (home.empty() ? "(not set)" : home) << '\n'
              << "install root  " << (root.empty() ? "(none found)" : root)
              << '\n'
              << "libraries\n";
    print_libraries(false);
    // What `wfc build --target` finds for each architecture.
    std::cout << "targets\n";
    for (const std::string_view name : wfc::kTargetNames) {
        const std::string padding(13U - name.size(), ' ');
        if (name == kArchitecture) {
            std::cout << "  " << name << padding << "(this wfc)\n";
            continue;
        }
        wfc::Target target;
        static_cast<void>(wfc::parse_target(std::string(name), target));
        const auto program =
            find_runtime_file(wfc::runtime_program(target), name, {});
        std::cout << "  " << name << padding
                  << (program.empty() ? "not installed" : program) << '\n';
    }
}

}  // namespace

std::string suggestion(const std::string_view option) {
    std::string best;
    std::size_t best_distance = 3U;
    for (const auto& known : kOptions) {
        const auto d = distance(option, known.name);
        if (d < best_distance) {
            best_distance = d;
            best = known.name;
        }
    }
    return best;
}

std::string install_root() {
    std::vector<fs::path> candidates;
    if (const auto home = environment("WFC_HOME"); !home.empty()) {
        candidates.emplace_back(home);  // names the installation; no other
    } else {
        // The installation this wfc.exe lies in (<root>in\wfc.exe).
        const auto parent = running_folder().parent_path();
        std::error_code ignored;
        if (fs::exists(parent / "install.json", ignored)) {
            candidates.push_back(parent);
        }
#ifndef _WIN32
        if (const auto user = environment("HOME"); !user.empty()) {
            candidates.push_back(fs::path(user) / ".local" / "lib" / "wfc");
        }
        candidates.emplace_back("/usr/local/lib/wfc");
        candidates.emplace_back("/opt/wfc");
    }
    std::error_code found;
    for (const auto& candidate : candidates) {
        if (fs::exists(candidate / "bin" / "wfc", found)) {
            return candidate.string();
        }
    }
    return {};
#else
        if (const auto local = environment("LOCALAPPDATA"); !local.empty()) {
            candidates.push_back(fs::path(local) / "Programs" / "WFC");
        }
        auto programs = environment("ProgramW6432");
        if (programs.empty()) {
            programs = environment("ProgramFiles");
        }
        if (!programs.empty()) {
            candidates.push_back(fs::path(programs) / "WFC");
        }
        // Where WFC 0.8.23 and earlier installed.
        if (const auto user = environment("USERNAME"); !user.empty()) {
            candidates.push_back(fs::path("C:\\wfc\\users") / user);
        }
        candidates.emplace_back("C:\\wfc");
    }
    std::error_code error;
    for (const auto& candidate : candidates) {
        if (fs::exists(candidate / "bin" / "wfc.exe", error)) {
            return candidate.string();
        }
    }
    return {};
#endif
}

// The folder below lib\ that holds a library file: the file is named after
// the Microsoft original (mscomctl.ocx), the folder after the WFC library.
static std::string library_folder_name(const std::string& stem) {
    static const std::pair<const char*, const char*> names[] = {
        {"msvbvm60", "wfcvbrun"},     {"mscomctl", "wfcmscomctl"},
        {"mscomct2", "wfcmscomctl2"}, {"comdlg32", "wfccomdlg32"},
        {"mswinsck", "wfcmswinsck"},  {"gauge32", "wfcgauge32"},
    };
    for (const auto& [file, folder] : names) {
        if (stem == file) {
            return folder;
        }
    }
    return stem;
}

bool library_is_loaded(const char* const file) {
#ifdef _WIN32
    return GetModuleHandleA(file) != nullptr;
#else
    static_cast<void>(file);
    return false;
#endif
}

namespace {

// `lib\<name>\<version>\<architecture>\<file>` of the installation:
// `preferred` when it has the file, otherwise the highest version.
fs::path library_file(const fs::path& root, const std::string_view file,
                      const std::string_view architecture,
                      const std::string_view preferred) {
    std::error_code error;
    const auto stem = fs::path(file).stem().string();
    const auto library = root / "lib" / library_folder_name(stem);
    if (!preferred.empty()) {
        const auto candidate = library / preferred / architecture / file;
        if (fs::exists(candidate, error)) {
            return candidate;
        }
    }
    std::string best_version;
    fs::path best;
    for (const auto& entry : fs::directory_iterator(library, error)) {
        const auto candidate = entry.path() / architecture / file;
        const auto folder = entry.path().filename().string();
        if (fs::exists(candidate, error) &&
            (best.empty() || wfc::version_less<char>(best_version, folder))) {
            best_version = folder;
            best = candidate;
        }
    }
    return best;
}

}  // namespace

std::string find_runtime_file(const std::string_view file) {
    std::error_code error;
    const auto beside = running_folder() / file;
    if (fs::exists(beside, error)) {
        return beside.string();
    }
    const auto root = install_root();
    if (root.empty()) {
        return {};
    }
    const auto in_bin = fs::path(root) / "bin" / file;
    if (fs::exists(in_bin, error)) {
        return in_bin.string();
    }
    return library_file(root, file, kArchitecture, {}).string();
}

std::string find_runtime_file(const std::string_view file,
                              const std::string_view architecture,
                              const std::string& folder) {
    std::error_code error;
    if (!folder.empty()) {
        // --runtime: the folder of that architecture's files, or the folder
        // of a package with one folder per architecture.
        for (const auto& candidate : {fs::path(folder) / architecture / file,
                                      fs::path(folder) / file}) {
            if (fs::exists(candidate, error)) {
                return candidate.string();
            }
        }
    }
    if (architecture == kArchitecture) {
        return find_runtime_file(file);
    }
    // An installation of several architectures: bin\<arch> holds the
    // programs of the others (Install-Wfc.ps1).
    const auto beside = running_folder() / architecture / file;
    if (fs::exists(beside, error)) {
        return beside.string();
    }
    const auto root = install_root();
    if (root.empty()) {
        return {};
    }
    const auto in_bin = fs::path(root) / "bin" / architecture / file;
    if (fs::exists(in_bin, error)) {
        return in_bin.string();
    }
    return library_file(root, file, architecture, wfc::version).string();
}

std::string runtime_file_version(const std::string& file) {
    return file_version(file);
}

std::vector<LibraryInfo> libraries() {
    std::vector<LibraryInfo> result;
    result.push_back({"wfc", std::string(wfc::version), "program", ""});
#ifdef _WIN32
    const auto find = [](const char* const dll) {
        return fs::path(find_runtime_file(dll));
    };
    const struct {
        const char* name;
        const char* dll;
        const char* built_in;
    } entries[] = {
        {"wfcrt", "wfcrt.dll", nullptr},
        {"wfcmscomctl", "mscomctl.ocx", WFC_MSCOMCTL_VERSION_STRING},
        {"wfcmscomctl2", "mscomct2.ocx", WFC_MSCOMCTL2_VERSION_STRING},
        {"wfccomdlg32", "comdlg32.ocx", WFC_COMDLG32_VERSION_STRING},
        {"wfcmswinsck", "mswinsck.ocx", WFC_MSWINSCK_VERSION_STRING},
        {"wfcgauge32", "gauge32.ocx", nullptr},
        {"wfcvbrun", "msvbvm60.dll", nullptr},
    };
    for (const auto& entry : entries) {
        // A library this wfc carries inside itself is static, whether or not
        // a copy of its DLL lies around.
        const bool carried =
            entry.built_in != nullptr && !library_is_loaded(entry.dll);
        const auto file = carried ? fs::path{} : find(entry.dll);
        if (!file.empty()) {
            const auto found = file_version(file);
            result.push_back({entry.name, found.empty() ? "unknown" : found,
                              "dynamic", file.string()});
        } else if (entry.built_in != nullptr) {
            result.push_back({entry.name, entry.built_in, "static", ""});
        } else {
            result.push_back({entry.name, "-", "not found", ""});
        }
    }
#else
    result.push_back(
        {"wfcmscomctl", WFC_MSCOMCTL_VERSION_STRING, "static", ""});
    result.push_back(
        {"wfcmscomctl2", WFC_MSCOMCTL2_VERSION_STRING, "static", ""});
    result.push_back(
        {"wfccomdlg32", WFC_COMDLG32_VERSION_STRING, "static", ""});
    result.push_back(
        {"wfcmswinsck", WFC_MSWINSCK_VERSION_STRING, "static", ""});
#endif
    return result;
}

// How to start this wfc again.
static std::vector<std::string> own_command() {
#ifdef __WINE__
    // The loader that runs this process, and the shared object it loaded.
    std::error_code error;
    const auto loader = fs::read_symlink("/proc/self/exe", error);
    return {loader.string(), wfc::package::running_image().string()};
#elif defined(_WIN32)
    std::string buffer(32768, '\0');
    buffer.resize(GetModuleFileNameA(nullptr, buffer.data(),
                                     static_cast<DWORD>(buffer.size())));
    return {buffer};
#else
        std::error_code error;
        return {fs::read_symlink("/proc/self/exe", error).string()};
#endif
}

std::optional<int> dispatch(std::vector<std::string>& arguments) {
    if (arguments.size() < 2U) {
        print_help();
        return 2;
    }
    const std::string first = arguments[1];
    if (first == "-h" || first == "--help" || first == "-?" || first == "/?") {
        print_help();
        return 0;
    }
    if (first == "help") {
        print_command_help(arguments.size() > 2U ? arguments[2] : "");
        return 0;
    }
    if (first == "version" || (first == "--version" && arguments.size() > 2U &&
                               arguments[2] == "--verbose")) {
        print_libraries(true);
        return 0;
    }
    if (first == "libs") {
        print_libraries(true);
        return 0;
    }
    if (first == "completion") {
        if (arguments.size() < 3U || arguments[2] != "powershell") {
            complain("usage: wfc completion powershell");
            return 2;
        }
        print_powershell_completion();
        return 0;
    }
    if (first == "env") {
        print_environment();
        return 0;
    }
    if (first == "console-host") {
        // WFC Editor starts this for a shell tab; not a command for people.
        return run_console_host({arguments.begin() + 2, arguments.end()});
    }
    if (first == "debug") {
        // Remote debugging (ADR-0017): the server starts this wfc again for
        // each program.
        const std::vector<std::string> rest(arguments.begin() + 2,
                                            arguments.end());
        const auto has = [&](const char* const option) {
            return std::find(rest.begin(), rest.end(), option) != rest.end();
        };
        if (has("--listen")) {
            return remote::server_command(rest, own_command());
        }
        if (has("--connect")) {
            return remote::client_command(rest);
        }
    }

    // `wfc run|check|build <input> [options]` is the long spelling; a file
    // of that name wins.
    std::error_code error;
    const bool subcommand =
        std::any_of(std::begin(kSubcommands), std::end(kSubcommands),
                    [&](const char* const name) { return first == name; });
    if (subcommand && !fs::exists(first, error)) {
        if (first == "run") {
            arguments.erase(arguments.begin() + 1);
        } else if (first == "build") {
            arguments[1] = "--build";
        } else if (first == "check") {
            arguments[1] = "--check";
        } else if (first == "debug") {
            // The interpreter, with the debugger (ADR-0013); with --native
            // the program compiled to machine code.
            arguments.erase(arguments.begin() + 1);
            if (std::find(arguments.begin(), arguments.end(), "--native") ==
                arguments.end()) {
                arguments.emplace_back("--interpret");
            }
            arguments.emplace_back("--debug");
        }
    }
    if (arguments.size() < 2U) {
        complain("'run' needs a project or a source file; try 'wfc help run'");
        return 2;
    }

    // Each argument is an option (known, with its values) or an input that
    // must exist.
    for (std::size_t i = 1; i < arguments.size(); ++i) {
        const std::string& argument = arguments[i];
        if (!is_option(argument)) {
            if (arguments[1] != "--eval" && !fs::exists(argument, error)) {
                complain("cannot open '" + argument + "': no such file");
                return 2;
            }
            continue;
        }
        const Option* const option = find_option(argument);
        if (option == nullptr) {
            std::string message = "unknown option '" + argument + "'";
            if (const auto closest = suggestion(argument); !closest.empty()) {
                message += " (did you mean '" + closest + "'?)";
            }
            complain(message + "; try 'wfc --help'");
            return 2;
        }
        if (option->values > 0 &&
            i + static_cast<std::size_t>(option->values) >= arguments.size()) {
            complain("option '" + argument + "' needs a value");
            return 2;
        }
        if (argument == "--target") {
            const std::string& value = arguments[i + 1U];
            wfc::Target named;
            const bool known = wfc::parse_target(value, named);
            if (value != "win2000" && value != "host" && !known) {
                complain(
                    "--target takes 'x86', 'x64', 'arm64', 'linux-x64', "
                    "'linux-arm64', 'win2000' or 'host', not '" +
                    value + "'");
                return 2;
            }
            if (arguments[1] != "--build" && arguments[1] != "--check" &&
                value != "host" && (!known || named != wfc::host_target())) {
                complain("--target " + value +
                         " is for 'build' and 'check': a program for another "
                         "architecture or system cannot run in this wfc");
                return 2;
            }
        }
        if (argument == "--link" && arguments[i + 1U] != "static" &&
            arguments[i + 1U] != "dynamic") {
            complain("--link takes 'static' or 'dynamic', not '" +
                     arguments[i + 1U] + "'");
            return 2;
        }
        i += static_cast<std::size_t>(option->values);
    }
    return std::nullopt;
}

}  // namespace wfc::cli
