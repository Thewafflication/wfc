#include "event_names.hpp"
#include "wfc/evaluator.hpp"
#include "wfc/project.hpp"
#include "wfc/version.hpp"

#include <fcntl.h>
#ifdef _MSC_VER
#include <io.h>
#endif

#include <functional>
#include <streambuf>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string_view>
#include <vector>
#include "activex/component_build.hpp"
#include "activex/component_program.hpp"
#include "appimage.hpp"
#include "cli.hpp"
#include "com_server.hpp"
#include "compiler/code_dll.hpp"
#include "compiler/compile.hpp"
#include "compiler/image_io.hpp"
#include "compiler/native_host.hpp"
#include "compiler/pdb_writer.hpp"
#include "compiler/small_runtime.hpp"
#include "crash.hpp"
#include "debugger/dap.hpp"
#include "debugger/native.hpp"
#include "debugger/terminal.hpp"
#include "elf_file.hpp"
#include "interpreter/native_engine.hpp"
#include "large_stack.hpp"
#ifndef _WIN32
#include "drawn/window_host.hpp"
#endif
#include "linux_check.hpp"
#include "package.hpp"
#include "pe_file.hpp"
#include "posix_compat.hpp"
#include "target.hpp"

namespace {

void print_usage() {
    std::cerr
        << "usage: wfc --eval <VB source>\n"
        << "       wfc [--class <Name> <class source>]... --eval <VB source>\n"
        << "       wfc <project.vbp | module.bas [class.cls]...>\n"
        << "       wfc --version\n";
}

// "file:line:col: " for a failure inside a loaded project, or "" when unknown.
std::string project_location(const wfc::LoadedProject& project,
                             const wfc::Evaluation& result) {
    if (result.error_line == 0) {
        return {};
    }
    std::string file;
    std::size_t line = result.error_line;
    if (result.error_module.empty()) {
        for (const auto& span : project.module_spans) {
            if (span.first_line <= result.error_line) {
                file = span.file;
                line = result.error_line - span.first_line + 1U;
            }
        }
    } else {
        for (std::size_t i = 0; i < project.class_names.size(); ++i) {
            std::string a = project.class_names[i];
            std::string b = result.error_module;
            for (auto& ch : a) {
                ch = static_cast<char>(
                    std::tolower(static_cast<unsigned char>(ch)));
            }
            for (auto& ch : b) {
                ch = static_cast<char>(
                    std::tolower(static_cast<unsigned char>(ch)));
            }
            if (a == b && i < project.class_files.size()) {
                file = project.class_files[i];
            }
        }
    }
    if (file.empty()) {
        return {};
    }
    return file + ":" + std::to_string(line) + ":" +
           std::to_string(result.error_column) + ": ";
}

}  // namespace

namespace {

int run(int argument_count, const char* const arguments[]);

// The text in lower case (names of modules and classes).
std::string lower(std::string text) {
    for (auto& ch : text) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return text;
}

// A line of a project's compiled text and its file (ADR-0013): the standard
// modules are one text (their spans say where each file starts), a class or
// form is its own file. `absolute` makes the path absolute (for a PDB);
// otherwise it is the project's own name of the file (the debugger's).
wfc::compiler::PlaceOfLine place_of(const wfc::LoadedProject& loaded,
                                    const bool absolute) {
    return [&loaded, absolute](const std::string& module,
                               const std::uint32_t line) {
        wfc::compiler::SourcePlace where;
        if (module.empty()) {
            for (const auto& span : loaded.module_spans) {
                if (span.first_line <= line) {
                    where.file = span.file;
                    where.line =
                        static_cast<std::uint32_t>(line - span.first_line + 1U);
                }
            }
        } else {
            for (std::size_t c = 0; c < loaded.class_names.size(); ++c) {
                if (lower(loaded.class_names[c]) == lower(module) &&
                    c < loaded.class_files.size()) {
                    where.file = loaded.class_files[c];
                    where.line = line;
                }
            }
        }
        if (absolute && !where.file.empty()) {
            std::error_code ignored;
            where.file = std::filesystem::absolute(where.file, ignored)
                             .lexically_normal()
                             .make_preferred()
                             .string();
        }
        return where;
    };
}

// `wfc debug --dap` (ADR-0013): the client's connection and its launch
// request, for run().
wfc::debugger::DapConnection* g_dap_connection = nullptr;
wfc::debugger::Json g_dap_launch;

// The value of an environment variable, empty when it is not set.
[[nodiscard]] std::string environment_text(const char* name) {
#ifdef _WIN32
    char* buffer = nullptr;
    std::size_t length = 0;
    std::string result;
    if (_dupenv_s(&buffer, &length, name) == 0 && buffer != nullptr) {
        result = buffer;
        std::free(buffer);
    }
    return result;
#else
    const char* found = std::getenv(name);
    return found != nullptr ? found : "";
#endif
}

// A line of a Type as the shared runtime reads it: the classes that only the
// compiled program has are objects there. It makes no object of a field `As
// New`: the compiled program does that when the field is used.
std::string with_objects(std::string line,
                         const std::set<std::string>& compiled) {
    const std::string text = lower(line);
    auto at = text.find(" as ");
    if (at == std::string::npos) {
        return line;
    }
    at = text.find_first_not_of(" \t", at + 4U);
    if (at == std::string::npos) {
        return line;
    }
    const auto end = text.find_first_of(" \t\r':", at);
    const std::string name = text.substr(at, end - at);
    if (name == "new") {
        const auto type = text.find_first_not_of(" \t", end);
        if (type == std::string::npos) {
            return line;
        }
        return with_objects(line.erase(at, type - at), compiled);
    }
    const auto dot = name.rfind('.');
    if (compiled.contains(dot == std::string::npos ? name
                                                   : name.substr(dot + 1U))) {
        line.replace(at, name.size(), "Object");
    }
    return line;
}

// The `Type ... End Type` blocks of a source: the shared runtime builds the
// records that are handed to the routines of DLLs and to other programs. The
// enumerations come too: a field can have one as its type.
std::string types_of(const std::string& source,
                     const std::set<std::string>& compiled) {
    std::string found;
    std::istringstream lines(source);
    std::string line;
    bool inside = false;
    bool listing = false;  // in an Enum
    while (std::getline(lines, line)) {
        std::string text;
        for (const char c : line) {
            text.push_back(
                static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
        }
        const auto first = text.find_first_not_of(" \t");
        std::string_view rest = first == std::string::npos
                                    ? std::string_view{}
                                    : std::string_view(text).substr(first);
        for (const std::string_view scope : {"public ", "private "}) {
            if (rest.substr(0, scope.size()) == scope) {
                rest.remove_prefix(scope.size());
                break;
            }
        }
        if (!inside && !listing && rest.substr(0, 5) == "type ") {
            inside = true;
        }
        if (!inside && rest.substr(0, 5) == "enum ") {
            listing = true;
        }
        if (listing) {
            found += line + '\n';
            listing = rest.substr(0, 8) != "end enum";
        }
        if (inside) {
            found += with_objects(line, compiled) + '\n';
            if (rest.substr(0, 8) == "end type") {
                inside = false;
            }
        }
    }
    return found;
}

// The `Declare` statements of a source (with their continuation lines): the
// shared runtime calls the routines of the DLLs.
std::string declares_of(const std::string& source) {
    std::string found;
    std::size_t position = 0;
    while (position < source.size()) {
        auto end = source.find('\n', position);
        if (end == std::string::npos) {
            end = source.size();
        }
        std::string line = source.substr(position, end - position);
        position = end + 1U;
        std::string lowered;
        for (const char c : line) {
            lowered.push_back(
                static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
        }
        const auto first = lowered.find_first_not_of(" \t");
        if (first == std::string::npos) {
            continue;
        }
        std::string_view rest = std::string_view(lowered).substr(first);
        for (const std::string_view scope : {"public ", "private "}) {
            if (rest.substr(0, scope.size()) == scope) {
                rest.remove_prefix(scope.size());
                break;
            }
        }
        if (rest.substr(0, 8) != "declare ") {
            continue;
        }
        // The declaration goes on while a line ends with a continuation.
        auto trim_end = [](std::string& text) {
            while (!text.empty() &&
                   (text.back() == '\r' || text.back() == ' ' ||
                    text.back() == '\t')) {
                text.pop_back();
            }
        };
        trim_end(line);
        std::string joined = line;
        while (!joined.empty() && joined.back() == '_' &&
               position < source.size()) {
            joined.pop_back();
            auto next_end = source.find('\n', position);
            if (next_end == std::string::npos) {
                next_end = source.size();
            }
            std::string next = source.substr(position, next_end - position);
            position = next_end + 1U;
            trim_end(next);
            joined += next;
        }
        found += joined + '\n';
    }
    return found;
}

// Whether the forms can be shown as asked. False, with the reason, on a Linux
// system without a display: never a silent run without them.
// A program without forms starts without a display too: a dialog of it that
// cannot be shown says so then.
bool can_show(const std::string& ui_mode, const wfc::LoadedProject& project,
              const bool quiet = false) {
#ifdef _WIN32
    static_cast<void>(ui_mode);
    static_cast<void>(project);
    static_cast<void>(quiet);
    return true;
#else
    if (ui_mode != "win32" || wfc::ui::has_display() ||
        std::all_of(project.class_form_texts.begin(),
                    project.class_form_texts.end(),
                    [](const std::string& text) { return text.empty(); })) {
        return true;
    }
    if (!quiet) {
        std::cerr << "wfc: error: the forms need a display: there is no X "
                     "server (DISPLAY) or no libX11.so.6; --text-ui shows "
                     "them in the terminal\n";
    }
    return false;
#endif
}

// `wfc --native <project.vbp | module.bas>`: compiles the project to machine
// code in memory and runs it (ADR-0008). Exit code 77 means that this
// architecture has no back end yet.
struct PreparedNative final {
    wfc::LoadedProject project;
    wfc::detail::EngineSetup setup;
    wfc::compiler::NativeImage image;
    // The caller falls back to the interpreter: a program that cannot be
    // compiled is not reported.
    bool quiet_compile{false};
    // The architecture to compile for; the one this wfc runs on when empty.
    std::optional<wfc::compiler::Architecture> target;
    // `--native-code`: the DLL that holds the image's code (ADR-0013).
    std::string code_dll;
    // With quiet_compile: "file:line:column: message" of the compile error.
    std::string compile_error;
    // An ActiveX DLL (ADR-0015), compiled or (`in_host`) loaded into the
    // process of another program, whose folder stays as it is.
    bool library{false};
    bool in_host{false};
    wfc::compiler::CompileResult compiled;
};

// Loads the project and makes everything a native run needs: the compiled
// image (read from `--native-image` when given) and the setup of the shared
// runtime. Returns 0, or the exit code of the failure.
int prepare_native(const int argument_count, const char* const arguments[],
                   const int first, PreparedNative& prepared) {
    std::vector<std::filesystem::path> files;
    wfc::EvaluationOptions options;
    bool fit_screen = false;
    const auto absolute_text = [](const std::string& text) {
        return text.empty() ? text : std::filesystem::absolute(text).string();
    };
    std::string ui_script_override;
    std::string image_file;
    for (int i = first; i < argument_count; ++i) {
        const std::string_view argument = arguments[i];
        if (argument == "--native-image" && i + 1 < argument_count) {
            image_file = arguments[++i];
        } else if (argument == "--native-code" && i + 1 < argument_count) {
            prepared.code_dll = arguments[++i];
        } else if (argument == "--target" && i + 1 < argument_count) {
            // `wfc check --target arm64`: that architecture's back end
            // (win2000 is x86 code; host is this wfc's).
            const std::string value = arguments[++i];
            wfc::Target named;
            if (value == "win2000") {
                prepared.target = wfc::compiler::Architecture::x86;
            } else if (wfc::parse_target(value, named)) {
                prepared.target = named.architecture;
            }
        } else if (argument == "--gui") {
            options.ui_mode = "win32";
        } else if (argument == "--text-ui") {
            options.ui_mode = "text";
        } else if (argument == "--fullscreen") {
            options.ui_mode = "win32";
            fit_screen = true;
        } else if (argument == "--exit-after" && i + 1 < argument_count) {
            options.exit_after_ms = std::atol(arguments[++i]);
        } else if (argument == "--ui-script" && i + 1 < argument_count) {
            ui_script_override = absolute_text(arguments[++i]);
        } else if (argument == "--screenshots" && i + 1 < argument_count) {
            options.screenshot_directory = absolute_text(arguments[++i]);
        } else {
            files.emplace_back(arguments[i]);
        }
    }
    if (!files.empty() && files.front().extension() == ".vbp") {
        for (auto& file : files) {
            file = std::filesystem::absolute(file);
        }
    }
    prepared.project = wfc::load_project(files);
    const auto& project = prepared.project;
    if (!project.ok) {
        std::cerr << project.error << '\n';
        return 2;
    }
    // A built program stays in the folder it was started in.
    if (!files.empty() && files.front().extension() == ".vbp" &&
        wfc::program_image().empty() && !prepared.in_host) {
        std::error_code ignored;
        std::filesystem::current_path(files.front().parent_path(), ignored);
        // App.Path stays this folder when the program calls ChDir.
        wfc::set_program_folder(files.front().parent_path().string());
    }
    auto& setup = prepared.setup;
    const auto architecture =
        prepared.target.value_or(wfc::compiler::host_architecture());
    if (!wfc::compiler::native_back_end_available()) {
        std::cerr << "native compilation is not available on this "
                     "architecture yet\n";
        return 77;
    }
    // The loader ends a project that starts at Sub Main with a `Call Main`
    // statement for the interpreter; the compiler takes Sub Main as the entry.
    std::string source = project.module_source;
    if (const std::string_view call = "Call Main\n";
        source.size() >= call.size() &&
        std::string_view(source).substr(source.size() - call.size()) == call) {
        source.resize(source.size() - call.size());
    }
    if (!environment_text("WFC_DUMP_SOURCE").empty()) {
        std::cerr << source << '\n';
    }
    std::vector<wfc::compiler::ClassSource> classes;
    wfc::compiler::ProjectInfo info;
    const auto lower = [](std::string text) {
        for (auto& c : text) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        return text;
    };
    for (std::size_t i = 0; i < project.class_names.size(); ++i) {
        if (i < project.class_form_texts.size() &&
            !project.class_form_texts[i].empty()) {
            // A form lives in the engine; its code is not compiled yet, so
            // only the design is loaded, and the names of the events.
            static std::deque<std::string> event_texts;
            std::string& events = event_texts.emplace_back();
            for (const auto& names :
                 wfc::declared_events(project.class_sources[i])) {
                events += "Public Event " + names.front() + "(";
                for (std::size_t k = 1; k < names.size(); ++k) {
                    events += (k > 1U ? ", " : "") + names[k];
                }
                events += ")\n";
            }
            setup.classes.push_back(wfc::ClassModuleSource{
                project.class_names[i], events, project.class_form_texts[i],
                project.class_form_directories[i]});
            info.form_names.push_back(lower(project.class_names[i]));
            wfc::compiler::ClassSource form{
                project.class_names[i], project.class_sources[i], true, {}};
            // Its controls: `Begin VB.TextBox Text1`.
            const std::string& design = project.class_form_texts[i];
            std::size_t at = 0;
            while (at < design.size()) {
                auto end = design.find('\n', at);
                if (end == std::string::npos) {
                    end = design.size();
                }
                std::istringstream words(design.substr(at, end - at));
                std::string keyword;
                std::string kind;
                std::string name;
                words >> keyword >> kind >> name;
                if (lower(keyword) == "begin" && !name.empty()) {
                    form.is_user_control =
                        form.is_user_control || lower(kind) == "vb.usercontrol";
                    form.is_mdi_form =
                        form.is_mdi_form || lower(kind) == "vb.mdiform";
                    form.controls.push_back(lower(name));
                }
                at = end + 1U;
            }
            if (form.is_user_control && prepared.library) {
                // The form that stands for the container of an ActiveX
                // control; only the engine knows it.
                static std::deque<std::string> site_names;
                static std::deque<std::string> site_texts;
                const auto& site = site_names.emplace_back(
                    wfc::detail::kSiteFormPrefix + project.class_names[i]);
                const auto& text =
                    site_texts.emplace_back(wfc::detail::site_form_text(
                        project.project_name, project.class_names[i]));
                setup.classes.push_back(
                    wfc::ClassModuleSource{site, "", text, {}});
            }
            classes.push_back(std::move(form));
            continue;
        }
        classes.push_back(wfc::compiler::ClassSource{project.class_names[i],
                                                     project.class_sources[i]});
    }
    info.project_name = project.project_name;
    info.app_properties = project.app_properties;
    // App.Path is where the program runs, not the folder it was built from.
    info.app_properties["path"].clear();
    {
        // The modules: `Attribute VB_Name = "Helpers"`.
        std::istringstream lines(source);
        std::string line;
        while (std::getline(lines, line)) {
            const std::string text = lower(line);
            const std::string head = "attribute vb_name = \"";
            if (text.rfind(head, 0) == 0) {
                const auto end = text.find('"', head.size());
                if (end != std::string::npos) {
                    info.module_names.push_back(
                        text.substr(head.size(), end - head.size()));
                }
            }
        }
    }
    info.library = prepared.library;
    info.startup_form = lower(project.startup_form);
    {
        std::string everything = source;
        for (const auto& text : project.class_sources) {
            everything += '\n' + text;
        }
        info.library_constants = wfc::detail::type_library_constants(
            project.type_libraries, everything);
        info.library_classes = wfc::detail::type_library_classes(
            project.type_libraries, everything);
    }
    info.text_compare_lines = project.option_compare_text_lines;
    for (const auto& [begin_at, end_at] : project.option_explicit_ranges) {
        // The byte range of a module with `Option Explicit`, as lines.
        const auto line_at = [&project](const std::size_t at) {
            const auto begin = project.module_source.begin();
            return static_cast<std::size_t>(std::count(
                       begin, begin + static_cast<std::ptrdiff_t>(at), '\n')) +
                   1U;
        };
        info.explicit_lines.emplace_back(line_at(begin_at), line_at(end_at));
    }
    options.vb6_print_spacing = true;
    options.app_properties = project.app_properties;
    options.per_module_option_explicit = project.per_module_option_explicit;
    options.option_explicit_ranges = project.option_explicit_ranges;
    options.resource_file = project.resource_file;
    options.type_libraries = project.type_libraries;
    options.startup_form = project.startup_form;
    options.ui_script =
        ui_script_override.empty() ? project.ui_script : ui_script_override;
    if (project.text_ui && !prepared.library && options.ui_mode.empty()) {
        options.ui_mode = "text";
    }
    if (const auto forced = environment_text("WFC_FULLSCREEN");
        !prepared.library && !forced.empty() && forced != "0") {
        options.ui_mode = "win32";
        fit_screen = true;
    }
    if (!can_show(options.ui_mode, project, prepared.quiet_compile)) {
        return 3;
    }
    options.fit_screen = fit_screen;
    options.fit_width = project.largest_form_width;
    options.fit_height = project.largest_form_height;
    options.fit_screen_size = environment_text("WFC_SCREEN");
    setup.options = options;
    std::set<std::string> own_classes;
    for (const auto& name : project.class_names) {
        own_classes.insert(lower(name));
    }
    for (const auto& item : setup.classes) {
        own_classes.erase(lower(item.name));
    }
    setup.program = types_of(project.module_source, own_classes) +
                    declares_of(project.module_source);
    for (const auto& text : project.class_sources) {
        setup.program += types_of(text, own_classes) + declares_of(text);
    }
    setup.scan_text = project.module_source;
    for (const auto& text : project.class_sources) {
        setup.scan_text += '\n';
        setup.scan_text += text;
    }
    if (!image_file.empty()) {
        // A packaged program: it was compiled when it was built.
        std::ifstream stream(image_file, std::ios::binary);
        std::ostringstream text;
        text << stream.rdbuf();
        if (!stream.good() && !stream.eof()) {
            std::cerr << "cannot read the program " << image_file << '\n';
            return 2;
        }
        if (!wfc::compiler::deserialize_image(text.str(), prepared.image)) {
            std::cerr << "the program " << image_file
                      << " was not made by this version of WFC\n";
            return 2;
        }
        return 0;
    }
    prepared.compiled =
        wfc::compiler::compile_project(source, classes, architecture, info);
    const auto& compiled = prepared.compiled;
    if (!compiled.error.empty() && prepared.quiet_compile) {
        // The caller may still say why the program is not compiled.
        std::string message = compiled.error;
        std::string module;
        if (message.rfind("class ", 0) == 0) {
            const auto name_end = message.find(": ");
            if (name_end != std::string::npos) {
                module = message.substr(6, name_end - 6);
                message.erase(0, name_end + 2);
            }
        }
        prepared.compile_error = message;
        if (compiled.error_at.line != 0) {
            const auto where = place_of(project, false)(
                module, static_cast<std::uint32_t>(compiled.error_at.line));
            if (!where.file.empty()) {
                prepared.compile_error =
                    where.file + ":" + std::to_string(where.line) + ":" +
                    std::to_string(compiled.error_at.column) + ": " + message;
            }
        }
        return 3;
    }
    if (!compiled.error.empty()) {
        std::cerr << "native compile error";
        if (compiled.error_at.line != 0) {
            std::cerr << " (line " << compiled.error_at.line << ", column "
                      << compiled.error_at.column << ")";
            // The line of the text the module compiler read.
            const std::string* text = &source;
            if (compiled.error.rfind("class ", 0) == 0) {
                const auto name_end = compiled.error.find(':');
                const std::string name =
                    lower(compiled.error.substr(6, name_end - 6));
                for (std::size_t k = 0; k < project.class_names.size(); ++k) {
                    if (name == lower(project.class_names[k])) {
                        text = &project.class_sources[k];
                    }
                }
            }
            std::size_t line_start = 0;
            for (std::size_t n = 1; n < compiled.error_at.line; ++n) {
                const auto next = text->find('\n', line_start);
                if (next == std::string::npos) {
                    break;
                }
                line_start = next + 1U;
            }
            auto line_end = text->find('\n', line_start);
            if (line_end == std::string::npos) {
                line_end = text->size();
            }
            std::cerr << "\n    | "
                      << text->substr(line_start, line_end - line_start);
        }
        std::cerr << ": " << compiled.error << '\n';
        return 3;
    }
    prepared.image = compiled.image;
    return 0;
}

// `wfc --native <project.vbp | module.bas>` and a packaged native program.
int run_native(const int argument_count, const char* const arguments[],
               const int first) {
    auto prepared = std::make_unique<PreparedNative>();
    if (const int failure =
            prepare_native(argument_count, arguments, first, *prepared);
        failure != 0) {
        return failure;
    }
    std::string problem;
    const int code = wfc::compiler::run_native_image(
        prepared->image, problem, &prepared->setup, prepared->code_dll);
    if (!problem.empty()) {
        std::cerr << problem << '\n';
        return 2;
    }
    return code;
}

std::string project_setting(const std::filesystem::path& project,
                            std::string_view key);

// An ActiveX DLL, or an ActiveX control: a DLL whose UserControls other
// programs show (Visual Basic calls it .ocx).
bool is_component(const std::string& type) {
    return type == "oledll" || type == "control";
}

// The type library of a compiled ActiveX DLL project (ADR-0015); empty with
// `problem` when its public classes cannot have one.
std::string type_library_of(const std::filesystem::path& file,
                            const PreparedNative& prepared,
                            std::string& problem) {
    return wfc::activex::component_type_library(
        {prepared.project, file, project_setting(file, "Description"),
         project_setting(file, "CompatibleMode"),
         project_setting(file, "CompatibleEXE32"), prepared.compiled.constants,
         prepared.compiled.class_texts, prepared.compiled.callable,
         prepared.image.architecture != wfc::compiler::Architecture::x86,
         lower(project_setting(file, "Type")) == "control"},
        problem);
}

// `wfc check <project>`: compiles without running.
int check_project(const int argument_count, const char* const arguments[]) {
    auto prepared = std::make_unique<PreparedNative>();
    std::filesystem::path component;  // of an ActiveX DLL
    // The architecture the project's `WfcTarget=` names (--target wins).
    for (int i = 2; i < argument_count; ++i) {
        const std::filesystem::path file = arguments[i];
        wfc::Target named;
        if (file.extension() == ".vbp" &&
            wfc::parse_target(project_setting(file, "WfcTarget"), named)) {
            prepared->target = named.architecture;
        }
        if (file.extension() == ".vbp" &&
            is_component(lower(project_setting(file, "Type")))) {
            prepared->library = true;
            component = std::filesystem::absolute(file);
        }
    }
    const int failure = prepare_native(argument_count, arguments, 2, *prepared);
    if (failure == 0 && prepared->library) {
        std::string problem;
        if (type_library_of(component, *prepared, problem).empty()) {
            std::cerr << "wfc: error: " << problem << '\n';
            return 3;
        }
    }
    if (failure == 0) {
        std::cout << "ok\n";
    }
    return failure;
}

// A file of the runtime (the launcher, the libraries): beside the running
// wfc.exe, or in the bin folder of the installation. Empty when there is none.
std::filesystem::path runtime_file(const char* const name) {
    return wfc::cli::find_runtime_file(name);
}

// The value of a line `key=value` of the project (`WfcTarget=x86`), empty
// when it has none.
std::string project_setting(const std::filesystem::path& project,
                            const std::string_view key) {
    std::ifstream stream(project);
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.size() > key.size() && line[key.size()] == '=' &&
            line.rfind(key, 0) == 0) {
            auto value = line.substr(key.size() + 1U);
            if (value.size() >= 2U && value.front() == '"' &&
                value.back() == '"') {
                value = value.substr(1U, value.size() - 2U);
            }
            return value;
        }
    }
    return {};
}

// Whether the project lists a form (a `Form=` line) that it shows in
// windows: a project with `WfcTextUI=1` shows its forms on the text screen
// of the console (ADR-0012).
bool project_has_forms(const std::filesystem::path& project) {
    std::ifstream stream(project);
    std::string line;
    bool forms = false;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.rfind("Form=", 0) == 0) {
            forms = true;
        } else if (line.rfind("WfcTextUI=", 0) == 0 && line != "WfcTextUI=0") {
            return false;
        }
    }
    return forms;
}

// Whether a native Linux program can be made of the project (ADR-0016): says
// what it needs that does not exist there, and warns of what will fail when
// it is reached.
bool linux_can_have(const wfc::LinuxRequest& request) {
    const auto found = wfc::check_for_linux(request);
    for (const auto& warning : found.warnings) {
        std::cerr << "wfc: warning: " << warning << '\n';
    }
    if (!found.refusal.empty()) {
        std::cerr << "wfc: error: a Linux program cannot be made: "
                  << found.refusal << '\n';
        return false;
    }
    return true;
}

// Turns the Linux program at `file` into an AppImage of the same name.
bool wrap_appimage(const std::filesystem::path& file,
                   const std::filesystem::path& project,
                   const std::filesystem::path& runtime,
                   const wfc::Target& target, const bool terminal) {
    const auto architecture =
        std::string(wfc::compiler::architecture_name(target.architecture));
    const auto* const pin = wfc::appimage::runtime_pin(architecture);
    const auto read = [](const std::filesystem::path& path) {
        std::ifstream stream(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(stream),
                           std::istreambuf_iterator<char>());
    };
    const std::string head = runtime.empty() ? std::string{} : read(runtime);
    if (head.empty() || pin == nullptr) {
        std::cerr << "wfc: error: an AppImage starts with the AppImage "
                     "runtime, the file appimage-runtime beside the "
                  << wfc::target_name(target)
                  << " wfc, which was not found. WFC does not download it:\n"
                  << (pin == nullptr ? std::string{}
                                     : "  " + std::string(pin->url) +
                                           "\n  SHA-256 " + pin->sha256 + "\n");
        return false;
    }
    if (const auto found = wfc::elf::read(runtime);
        found.machine != architecture) {
        std::cerr << "wfc: error: " << runtime.string()
                  << " is not an AppImage runtime for " << architecture << '\n';
        return false;
    }
    if (wfc::appimage::sha256(head) != pin->sha256) {
        std::cerr << "wfc: warning: " << runtime.string()
                  << " is not the AppImage runtime WFC was tested with ("
                  << pin->url << ")\n";
    }
    wfc::appimage::Program program;
    program.file = read(file);
    program.name = file.filename().string();
    if (lower(file.extension().string()) == ".appimage") {
        program.name = file.stem().string();
    }
    program.title = project_setting(project, "Title");
    program.icon = wfc::appimage::icon_png(wfc::package::program_icon(project));
    program.terminal = terminal;
    const std::string bytes = wfc::appimage::make(head, program);
    // Rewritten in place, so it stays executable.
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.close();
    if (program.file.empty() || !out.good()) {
        std::cerr << "wfc: error: cannot write " << file.string() << '\n';
        return false;
    }
    return true;
}

// `wfc --build <project.vbp> -o <app.exe> [--gui|--fullscreen] [--native]`: a
// packaged program. With --native the project is compiled now and the program
// carries the machine code.
int build_package(const int argument_count, const char* const arguments[]) {
    std::filesystem::path project;
    std::filesystem::path output;
    std::vector<std::string> options;
    bool native = false;
    bool interpret = false;
    bool dynamic = false;
    bool bundle = false;
    bool console_only = false;
    bool manifest = false;  // --manifest: of an ActiveX DLL (ADR-0015)
    bool appimage = false;
    bool pdb = false;  // --pdb: a PDB beside the program (ADR-0013)
    // --target: win2000 (the small runtime, or an error), host (the runtime of
    // this wfc), x86, x64, arm64, linux-x64 or linux-arm64 (the full runtime
    // of that system and architecture: cross-compiling), or by default the
    // small runtime when it can be used.
    enum class Target { automatic, win2000, host };
    Target target = Target::automatic;
    std::optional<wfc::Target> named_target;
    // --runtime: the folder of the target's wfc.exe, wfcl.exe and wfcrt.dll.
    std::string runtime_folder;
    // Takes a --target or WfcTarget= value; false when it is none.
    const auto take_target = [&](const std::string_view value) {
        wfc::Target named;
        if (value == "win2000") {
            target = Target::win2000;
        } else if (value == "host") {
            target = Target::host;
        } else if (wfc::parse_target(std::string(value), named)) {
            target = Target::host;
            named_target = named;
        } else {
            return false;
        }
        return true;
    };
    for (int i = 2; i < argument_count; ++i) {
        const std::string_view argument = arguments[i];
        if (argument == "-o" && i + 1 < argument_count) {
            output = arguments[++i];
        } else if (argument == "--gui") {
            options.emplace_back("--gui");
        } else if (argument == "--fullscreen") {
            // The program scales its windows to fill the screen (and shows a
            // close button in the corner), as `wfc run --fullscreen` does.
            options.emplace_back("--gui");
            options.emplace_back("--fullscreen");
        } else if (argument == "--console") {
            console_only = true;
        } else if (argument == "--pdb") {
            pdb = true;
        } else if (argument == "--manifest") {
            manifest = true;
        } else if (argument == "--appimage") {
            appimage = true;
        } else if (argument == "--native") {
            native = true;
        } else if (argument == "--interpret") {
            interpret = true;
        } else if (argument == "--link" && i + 1 < argument_count) {
            dynamic = std::string_view(arguments[++i]) == "dynamic";
        } else if (argument == "--bundle") {
            bundle = true;
        } else if (argument == "--target" && i + 1 < argument_count) {
            const std::string_view value = arguments[++i];
            if (!take_target(value)) {
                std::cerr << "wfc: error: --target takes 'x86', 'x64', "
                             "'arm64', 'linux-x64', 'linux-arm64', 'win2000' "
                             "or 'host', not '"
                          << value << "'\n";
                return 2;
            }
        } else if (argument == "--runtime" && i + 1 < argument_count) {
            runtime_folder = std::filesystem::absolute(arguments[++i]).string();
        } else if (project.empty() && argument.rfind("-", 0) != 0) {
            project = arguments[i];
        } else {
            print_usage();
            return 2;
        }
    }
    if (project.empty() || output.empty()) {
        std::cerr << "usage: wfc --build <project.vbp> -o <app.exe> [--gui]\n";
        return 2;
    }
    // Compiling changes the directory to the project's: keep the paths valid.
    project = std::filesystem::absolute(project);
    output = std::filesystem::absolute(output);
    const auto type = lower(project_setting(project, "Type"));
    // An ActiveX DLL or control (ADR-0015): always machine code.
    const bool component = is_component(type);
    if (component && (interpret || target == Target::win2000 ||
                      std::find(options.begin(), options.end(),
                                "--fullscreen") != options.end())) {
        std::cerr << "wfc: error: an ActiveX DLL (Type=OleDll) or control "
                     "(Type=Control) is machine code that other programs "
                     "load; it cannot be combined with --interpret, "
                     "--fullscreen or --target win2000\n";
        return 2;
    }
    if (manifest && !component) {
        std::cerr << "wfc: error: --manifest is for ActiveX DLL and "
                     "control projects (Type=OleDll, Type=Control)\n";
        return 2;
    }
    native = native || component;
    // The project may name its architecture (`WfcTarget=x86`); --target wins.
    if (target == Target::automatic) {
        if (const auto value = project_setting(project, "WfcTarget");
            !value.empty() && !take_target(value)) {
            std::cerr << "wfc: error: WfcTarget=" << value
                      << " in the project: it takes 'x86', 'x64', 'arm64', "
                         "'linux-x64', 'linux-arm64', 'win2000' or 'host'\n";
            return 2;
        }
    }
    // Another architecture than this wfc's: cross-compiling.
    const auto host = wfc::host_target();
    const auto made_for = named_target.value_or(host);
    const bool cross = made_for != host;
    const bool for_linux = made_for.system == wfc::System::elf_linux;
    const std::string architecture_text = wfc::target_name(made_for);
    if (for_linux && target != Target::win2000 &&
        !linux_can_have({project, component, dynamic, pdb,
                         !options.empty() ||
                             (!console_only && project_has_forms(project))})) {
        return 3;
    }
    if (appimage && (!for_linux || target == Target::win2000)) {
        std::cerr << "wfc: error: --appimage is for Linux programs: add "
                     "--target linux-x64 or linux-arm64\n";
        return 2;
    }
    // A file of the runtime of the program's architecture.
    const auto target_file = [&](const char* const name) {
        return std::filesystem::path(wfc::cli::find_runtime_file(
            name, architecture_text, runtime_folder));
    };
    // A VB6 program is a Windows program, never a console one (measured: VB6
    // writes the Windows subsystem even for a project of one module), so a
    // project that has forms shows them in windows without being asked:
    // --console keeps the old headless, console program.
    if (!console_only && options.empty() &&
        (component || project_has_forms(project))) {
        options.emplace_back("--gui");
    }
    std::string problem;
    std::string type_library;  // of an ActiveX DLL
    std::vector<std::pair<std::string, std::string>> extra;
    // Windows 2000 and later: x86 machine code with the small runtime, written
    // in C (wfcw2k.exe), which needs no C++ runtime. Console programs only. It
    // is not the default (Windows 2000 support is deferred; wfc builds with
    // the current MSVC): `--target win2000` asks for it and reports why it
    // cannot be had, and WFC_TARGET=win2000 prefers it with the runtime of
    // this wfc as the fallback, with a note.
    const bool strict = target == Target::win2000;
    const bool compatible =
        !interpret && !dynamic && !bundle && options.empty();
    const bool preferred = target == Target::automatic && !component &&
                           environment_text("WFC_TARGET") == "win2000";
    if (strict && !compatible) {
        std::cerr << "wfc: error: --target win2000 makes a console "
                     "program of machine code; it cannot be combined "
                     "with --interpret, --link, --bundle or --gui\n";
        return 2;
    }
    if (strict || (preferred && compatible)) {
        const auto stub = runtime_file("wfcw2k.exe");
        const std::string project_text = project.string();
        const char* compile_arguments[] = {"wfc", project_text.c_str()};
        auto prepared = std::make_unique<PreparedNative>();
        prepared->target = wfc::compiler::Architecture::x86;
        prepared->quiet_compile = !strict;
        int failure = 0;
        if (stub.empty()) {
            if (strict) {
                std::cerr << "wfc: error: --target win2000 needs wfcw2k.exe "
                             "beside wfc.exe or in the bin folder of the "
                             "installation\n";
                return 1;
            }
            failure = -1;  // by default: the runtime of this wfc
        } else {
            std::error_code ignored;
            const auto directory = std::filesystem::current_path(ignored);
            failure = prepare_native(2, compile_arguments, 1, *prepared);
            std::filesystem::current_path(directory, ignored);
        }
        if (failure != 0 && strict) {
            return failure;
        }
        int missing = failure == 0 ? wfc::compiler::small_runtime_missing(
                                         prepared->image.services_used)
                                   : -1;
        std::string missing_feature =
            missing >= 0 ? wfc::compiler::small_runtime_feature(missing) : "";
        if (failure == 0 && missing < 0) {
            const std::string function =
                wfc::compiler::small_runtime_missing_function(
                    prepared->image.library_calls);
            if (!function.empty()) {
                missing =
                    static_cast<int>(wfc::compiler::ir::Service::variant_call);
                missing_feature =
                    "the library function " + function + " on Variants";
            }
        }
        if (failure == 0 && missing >= 0) {
            if (strict) {
                std::cerr << "wfc: error: the program uses " << missing_feature
                          << " (runtime service " << missing
                          << "), which the runtime for Windows 2000 does not "
                             "have yet\n";
                return 3;
            }
            std::cerr << "wfc: note: the program uses " << missing_feature
                      << ", which the runtime for Windows 2000 does not have "
                         "yet; it gets the full runtime (use --target host "
                         "to hide this note)\n";
        } else if (failure == 0) {
            extra.emplace_back("__wfc_native.bin",
                               wfc::compiler::serialize_image(prepared->image));
            if (!wfc::package::build(stub, project, output, options, problem,
                                     extra)) {
                std::cerr << problem << '\n';
                return 1;
            }
            return 0;
        }
    }
    // The program carries machine code unless --interpret asks for the
    // interpreter. A loaded project that cannot be compiled can fall back to
    // the interpreter unless --native requires machine code.
    if (native || !interpret) {
        const std::string project_text = project.string();
        const char* compile_arguments[] = {"wfc", project_text.c_str()};
        auto prepared = std::make_unique<PreparedNative>();
        prepared->quiet_compile = !native;
        prepared->library = component;
        if (cross) {
            prepared->target = made_for.architecture;
        }
        std::error_code ignored;
        const auto directory = std::filesystem::current_path(ignored);
        const int failure = prepare_native(2, compile_arguments, 1, *prepared);
        std::filesystem::current_path(directory, ignored);
        if (!prepared->project.ok || (failure != 0 && native)) {
            return failure;
        }
        if (component) {
            type_library = type_library_of(project, *prepared, problem);
            if (type_library.empty()) {
                std::cerr << "wfc: error: " << problem << '\n';
                return 3;
            }
        }
        native = failure == 0;
        if (!native && !prepared->compile_error.empty()) {
            // The program is built for the interpreter: say why, with the
            // place, so an error in the program is not missed (WFC Editor
            // shows it after Build).
            std::cerr << "wfc: warning: " << prepared->compile_error
                      << " (not compiled; the program runs in the "
                         "interpreter)\n";
        }
        if (native) {
            extra.emplace_back("__wfc_native.bin",
                               wfc::compiler::serialize_image(prepared->image));
            options.emplace_back("--native-image");
            options.emplace_back("@__wfc_native.bin");
            // The code also as a DLL of its own, which debuggers see as a
            // module (ADR-0013).
            std::optional<wfc::compiler::PdbIdentity> identity;
            if (pdb) {
                auto pdb_path = output;
                pdb_path.replace_extension(".pdb");
                identity = wfc::compiler::new_pdb_identity(pdb_path.string());
                const auto& loaded = prepared->project;
                const auto place = place_of(loaded, true);
                const auto written =
                    wfc::compiler::write_pdb(prepared->image, *identity, place);
                std::ofstream out(pdb_path, std::ios::binary | std::ios::trunc);
                out.write(written.data(),
                          static_cast<std::streamsize>(written.size()));
                if (written.empty() || !out.good()) {
                    std::cerr << "wfc: error: cannot write "
                              << pdb_path.string() << '\n';
                    return 1;
                }
            }
            // A Linux program maps its code itself (ADR-0016).
            auto dll = for_linux ? std::string{}
                                 : wfc::compiler::write_code_dll(
                                       prepared->image,
                                       identity ? &*identity : nullptr);
            if (!dll.empty()) {
                extra.emplace_back("__wfc_code.dll", std::move(dll));
                options.emplace_back("--native-code");
                options.emplace_back("@__wfc_code.dll");
            }
        }
    }
    // Static: the program is a copy of this wfc. Dynamic: a copy of the small
    // launcher, which loads the runtime library when it starts. For another
    // architecture: a copy of that architecture's wfc or launcher.
    // An ActiveX DLL is a copy of the runtime library (static), or of the
    // small wfccom.dll, which loads it (dynamic).
    auto image = wfc::package::running_image();
    if (component) {
        image = target_file(dynamic ? "wfccom.dll" : "wfcrt.dll");
        if (image.empty() || (dynamic && target_file("wfcrt.dll").empty())) {
            std::cerr << "wfc: error: an ActiveX DLL for " << architecture_text
                      << " needs the " << architecture_text << " wfcrt.dll"
                      << (dynamic ? " and wfccom.dll" : "")
                      << " beside wfc.exe, in the installation"
                      << (cross ? " (bin\\" + std::string(architecture_text) +
                                      ") or in --runtime <dir>"
                                : "")
                      << '\n';
            return 1;
        }
    } else if (dynamic) {
        image = target_file("wfcl.exe");
        if (image.empty() || target_file("wfcrt.dll").empty()) {
            if (cross) {
                std::cerr << "wfc: error: --link dynamic needs the "
                          << architecture_text
                          << " wfcl.exe and wfcrt.dll in --runtime <dir>, "
                             "in bin\\"
                          << architecture_text
                          << " or in lib\\wfcrt of the installation\n";
            } else {
                std::cerr << "wfc: error: --link dynamic needs wfcl.exe and "
                             "wfcrt.dll beside wfc.exe or in the bin folder "
                             "of the installation\n";
            }
            return 1;
        }
    } else if (cross) {
        const char* const runtime = wfc::runtime_program(made_for);
        image = target_file(runtime);
        if (image.empty()) {
            std::cerr << "wfc: error: a program for " << architecture_text
                      << " is a copy of the " << architecture_text << ' '
                      << runtime << ", which was not found: install WFC for "
                      << architecture_text << " beside this one (bin\\"
                      << architecture_text
                      << " of the installation) or name the folder that "
                         "holds it with --runtime <dir>\n";
            return 1;
        }
    }
    // A program of another architecture runs the image only when its runtime
    // is that architecture's, of this version (the entry table and the image
    // format belong to the version).
    const auto check_runtime = [&](const std::filesystem::path& file) {
        const auto windows_file = wfc::pe::read(file);
        const auto linux_file = wfc::elf::read(file);
        const std::string machine =
            !linux_file.machine.empty()
                ? "linux-" + linux_file.machine
                : wfc::pe::machine_name(windows_file.machine);
        if (machine != architecture_text) {
            std::cerr << "wfc: error: " << file.string() << " is not an "
                      << architecture_text << " program"
                      << (machine.empty() ? "" : " (it is " + machine + ")")
                      << '\n';
            return false;
        }
        const auto version = wfc::cli::runtime_file_version(file.string());
        if (version != wfc::version) {
            std::cerr << "wfc: error: " << file.string() << " is WFC "
                      << (version.empty() ? "of an unknown version" : version)
                      << "; this wfc writes programs with the runtime of its "
                         "own version, "
                      << wfc::version << '\n';
            return false;
        }
        return true;
    };
    if ((cross || component) &&
        (!check_runtime(image) ||
         (dynamic && !check_runtime(target_file("wfcrt.dll"))))) {
        return 1;
    }
    if (!wfc::package::build(image, project, output, options, problem, extra,
                             type_library)) {
        std::cerr << problem << '\n';
        return 1;
    }
    if (appimage) {
        const bool terminal =
            std::find(options.begin(), options.end(), "--gui") == options.end();
        if (!wrap_appimage(output, project, target_file("appimage-runtime"),
                           made_for, terminal)) {
            std::error_code ignored;
            std::filesystem::remove(output, ignored);
            return 1;
        }
    }
    if (manifest) {
        const auto text = wfc::activex::component_manifest(
            output, architecture_text.c_str(), problem);
        // Named like the assembly: `Shop.assembly.manifest` beside Shop.dll.
        auto file = output;
        file.replace_extension(".assembly.manifest");
        std::ofstream out(file, std::ios::binary | std::ios::trunc);
        out.write(text.data(), static_cast<std::streamsize>(text.size()));
        out.close();
        if (text.empty() || !out.good()) {
            std::cerr << "wfc: error: "
                      << (problem.empty() ? "cannot write " + file.string()
                                          : problem)
                      << '\n';
            return 1;
        }
    }
    // The libraries the program needs beside it: with --bundle the runtime of
    // a dynamic program, and always the control libraries its runtime loads
    // as DLLs (a static program is a copy of this wfc, or for another
    // architecture of that architecture's wfc, whose imports say).
    std::vector<std::string> imported;
    if ((cross || component) && !dynamic) {
        imported = wfc::pe::read(image).imports;
    }
    std::vector<const char*> bundled;
    if (dynamic && bundle) {
        bundled.push_back("wfcrt.dll");
    }
    for (const char* const dll :
         {"mscomctl.ocx", "mscomct2.ocx", "comdlg32.ocx", "mswinsck.ocx"}) {
        const bool loaded = cross || component
                                ? std::find(imported.begin(), imported.end(),
                                            dll) != imported.end()
                                : wfc::cli::library_is_loaded(dll);
        if ((dynamic && bundle) || loaded) {
            bundled.push_back(dll);
        }
    }
    if (!bundled.empty()) {
        std::error_code error;
        for (const char* name : bundled) {
            const auto library = target_file(name);
            if (library.empty()) {
                continue;
            }
            std::filesystem::copy_file(
                library, output.parent_path() / name,
                std::filesystem::copy_options::overwrite_existing, error);
            if (error) {
                std::cerr << "wfc: error: cannot copy " << name << ": "
                          << error.message() << '\n';
                return 1;
            }
        }
    }
    return 0;
}

// `wfc <project.vbp> [options]` compiles the project to machine code and runs
// it; `--interpret` runs the interpreter instead, and so does a project that
// cannot be compiled. Returns true when the native run happened (its exit code
// in `code`).
bool run_project_native_by_default(const int argument_count,
                                   const char* const arguments[], int& code) {
    bool project = false;
    for (int i = 1; i < argument_count; ++i) {
        const std::string_view argument = arguments[i];
        if (argument == "--interpret" || argument == "--serve" ||
            argument == "--server" || argument == "--register" ||
            argument == "--unregister" || argument == "--write-typelib" ||
            argument == "--native-image" || argument == "-Embedding" ||
            argument == "/Embedding") {
            return false;
        }
        if (std::filesystem::path(argument).extension() == ".vbp") {
            project = true;
        }
    }
    if (!project || std::string_view(arguments[1]).rfind("--", 0) == 0) {
        return false;
    }
    auto prepared = std::make_unique<PreparedNative>();
    prepared->quiet_compile = true;
    std::error_code ignored;
    const auto directory = std::filesystem::current_path(ignored);
    if (prepare_native(argument_count, arguments, 1, *prepared) != 0) {
        // The interpreter reports whatever is wrong, from where it started.
        std::filesystem::current_path(directory, ignored);
        return false;
    }
    std::string problem;
    code = wfc::compiler::run_native_image(prepared->image, problem,
                                           &prepared->setup);
    if (code == -1 && !problem.empty()) {
        // The program did not start (a form the runtime cannot load, ...):
        // the interpreter says what is wrong, from where it started.
        std::filesystem::current_path(directory, ignored);
        return false;
    }
    if (!problem.empty()) {
        std::cerr << problem << '\n';
        code = 2;
    }
    return true;
}

}  // namespace

namespace {

// The command line after the checks of the cli: build, native run, check,
// project run (compiled when it can be) or the interpreter.
// A stream buffer that hands what is written to a function (a native
// program's Print, as DAP output events).
class ForwardingBuffer final : public std::streambuf {
public:
    explicit ForwardingBuffer(std::function<void(std::string_view)> sink)
        : sink_(std::move(sink)) {}

protected:
    int_type overflow(const int_type ch) override {
        if (!traits_type::eq_int_type(ch, traits_type::eof())) {
            const char one = traits_type::to_char_type(ch);
            sink_(std::string_view(&one, 1));
        }
        return traits_type::not_eof(ch);
    }
    std::streamsize xsputn(const char* text,
                           const std::streamsize count) override {
        sink_(std::string_view(text, static_cast<std::size_t>(count)));
        return count;
    }

private:
    std::function<void(std::string_view)> sink_;
};

#if defined(__WINE__) || \
    (!defined(_WIN32) && !defined(__x86_64__) && !defined(__aarch64__))
#define WFC_NO_NATIVE_DEBUGGER 1
constexpr const char* kNoNativeDebugger =
    "this build of wfc does not debug machine code (a Linux build without "
    "Wine does, on x64 and ARM64); without --native it debugs the same "
    "program in its interpreter";
#endif

// `wfc debug --dap` with `"native": true` in the launch request: the program
// compiled to machine code, debugged through the protocol.
int debug_native_dap(const char* const program_name,
                     const std::string& program) {
#ifdef WFC_NO_NATIVE_DEBUGGER
    g_dap_connection->fail(g_dap_launch, kNoNativeDebugger);
    return 3;
#endif
    std::vector<const char*> arguments{program_name, program.c_str()};
    if (g_dap_launch["arguments"]["gui"].as_bool()) {
        arguments.push_back("--gui");  // its forms in windows
    }
    auto prepared = std::make_unique<PreparedNative>();
    if (const int failure = prepare_native(static_cast<int>(arguments.size()),
                                           arguments.data(), 1, *prepared);
        failure != 0) {
        g_dap_connection->fail(g_dap_launch, "the program does not compile");
        return failure;
    }
    wfc::debugger::DapServer server(prepared->project, *g_dap_connection,
                                    g_dap_launch);
    if (!server.configure()) {
        return 0;
    }
    wfc::debugger::NativeDebugger debugger(server, prepared->image,
                                           place_of(prepared->project, false));
    g_dap_connection->set_on_arrival([&debugger](const std::string& command) {
        if (command == "pause" || command == "setBreakpoints" ||
            command == "setFunctionBreakpoints" || command == "disconnect" ||
            command == "terminate") {
            debugger.interrupt();
        }
    });
    ForwardingBuffer forward(
        [&server](const std::string_view text) { server.native_output(text); });
    auto* const saved = std::cout.rdbuf(&forward);
    std::string problem;
    const int code = wfc::compiler::run_native_image(
        prepared->image, problem, &prepared->setup, {}, &debugger);
    std::cout.flush();
    std::cout.rdbuf(saved);
    g_dap_connection->set_on_arrival({});
    return server.finish_native(problem.empty() ? code : 2);
}

// `wfc debug --dap`: the program comes with the client's launch request.
int debug_adapter(const char* const program_name) {
    // The protocol counts bytes: no text-mode translation.
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
    // The protocol keeps its own stream on stdout, so a native program's
    // Print can be redirected into output events.
    static std::ostream protocol(std::cout.rdbuf());
    // The reader thread must not touch std::cout: a tied std::cin flushes it
    // before each read, and when the native run redirects std::cout during that
    // flush, the lock of stdout is never released and the session hangs.
    std::cin.tie(nullptr);
    static wfc::debugger::DapConnection connection(std::cin, protocol);
    connection.start();
    auto launch = wfc::debugger::dap_handshake(connection);
    if (!launch.has_value()) {
        return 0;
    }
    const auto program = (*launch)["arguments"]["program"].as_string();
    if (program.empty()) {
        connection.fail(*launch, "launch needs a program (a .vbp or .bas).");
        return 2;
    }
    g_dap_connection = &connection;
    g_dap_launch = std::move(*launch);
    if (g_dap_launch["arguments"]["native"].as_bool()) {
        return debug_native_dap(program_name, program);
    }
    std::vector<const char*> forwarded{program_name, program.c_str(),
                                       "--debug"};
    if (g_dap_launch["arguments"]["gui"].as_bool()) {
        forwarded.push_back("--gui");  // its forms in windows
    }
    return run(static_cast<int>(forwarded.size()), forwarded.data());
}

// `wfc debug --native` (ADR-0013): the program compiled to machine code
// runs in this process under the terminal debugger.
int debug_native(const int argument_count, const char* const arguments[]) {
#ifdef WFC_NO_NATIVE_DEBUGGER
    std::cerr << "wfc: error: " << kNoNativeDebugger << '\n';
    return 3;
#endif
    std::vector<const char*> forwarded;
    bool prompt = _isatty(_fileno(stdin)) != 0;
    for (int i = 0; i < argument_count; ++i) {
        const std::string_view argument = arguments[i];
        if (argument == "--prompt") {
            prompt = true;  // the terminal is on another machine (ADR-0017)
        } else if (argument != "--debug" && argument != "--native") {
            forwarded.push_back(arguments[i]);
        }
    }
    auto prepared = std::make_unique<PreparedNative>();
    if (const int failure = prepare_native(static_cast<int>(forwarded.size()),
                                           forwarded.data(), 1, *prepared);
        failure != 0) {
        return failure;
    }
    wfc::debugger::Terminal terminal(prepared->project, std::cin, std::cout,
                                     prompt);
    if (!terminal.wait_for_run()) {
        return 0;
    }
    wfc::debugger::NativeDebugger debugger(terminal, prepared->image,
                                           place_of(prepared->project, false));
    // What the program prints is seen while it runs, also through a pipe.
    std::cout << std::unitbuf;
    std::string problem;
    const int code = wfc::compiler::run_native_image(
        prepared->image, problem, &prepared->setup, {}, &debugger);
    std::cout.flush();
    if (!problem.empty()) {
        std::cerr << problem << '\n';
        return 2;
    }
    return terminal.finish_native(code);
}

int run_command(const int argument_count, const char* const arguments[]) {
    bool debug = false;
    bool native = false;
    for (int i = 1; i < argument_count; ++i) {
        const std::string_view argument = arguments[i];
        if (argument == "--dap") {
            return debug_adapter(arguments[0]);
        }
        debug = debug || argument == "--debug";
        native = native || argument == "--native";
    }
    if (debug && native) {
        return debug_native(argument_count, arguments);
    }
    if (argument_count >= 2 && std::string_view(arguments[1]) == "--build") {
        return build_package(argument_count, arguments);
    }
    if (argument_count >= 3 && std::string_view(arguments[1]) == "--check") {
        return check_project(argument_count, arguments);
    }
    if (argument_count >= 3 && std::string_view(arguments[1]) == "--native") {
        return run_native(argument_count, arguments, 2);
    }
    int native_code = 0;
    if (run_project_native_by_default(argument_count, arguments, native_code)) {
        return native_code;
    }
    std::vector<const char*> interpreted;
    for (int i = 0; i < argument_count; ++i) {
        if (std::string_view(arguments[i]) != "--interpret") {
            interpreted.push_back(arguments[i]);
        }
    }
    return run(static_cast<int>(interpreted.size()), interpreted.data());
}

}  // namespace

#ifdef WFC_RUNTIME_DLL
// The program of an ActiveX DLL, for the process that uses the DLL.
std::unique_ptr<wfc::compiler::NativeLibrary> wfc::activex::load_component(
    const std::wstring& file, std::string& problem) {
    const std::filesystem::path dll(file);
    const auto command = wfc::package::unpack(dll, problem);
    if (!problem.empty()) {
        return nullptr;
    }
    if (!command.has_value()) {
        problem = dll.string() + " carries no program";
        return nullptr;
    }
    std::vector<const char*> arguments{"wfc"};
    for (const auto& item : *command) {
        arguments.push_back(item.c_str());
    }
    PreparedNative prepared;
    prepared.library = true;
    prepared.in_host = true;
    if (prepare_native(static_cast<int>(arguments.size()), arguments.data(), 1,
                       prepared) != 0) {
        problem = "the program in " + dll.string() + " cannot be read";
        return nullptr;
    }
    return wfc::compiler::NativeLibrary::load(
        prepared.image, prepared.setup, prepared.code_dll,
        prepared.project.project_name, dll.string(), problem);
}

// The runtime library (wfcrt.dll) of programs linked dynamically: the
// launcher checks the version, then calls the entry point.
extern "C" __declspec(dllexport) const char* wfc_runtime_version() {
    return wfc::version.data();
}

extern "C" __declspec(dllexport) int wfc_entry(const int argument_count,
                                               const char* const arguments[]) {
#elif defined(_WIN32)
int main(const int argument_count, const char* const arguments[]) {
#else
namespace {
int linux_main(int argument_count, const char* const arguments[]);
}  // namespace

// The stack of the main thread is what the shell's limit says (often 8 MB).
// A program gets the 24 MB it has on Windows (see /STACK in CMakeLists.txt):
// a deep recursion of Visual Basic needs them.
int main(const int argument_count, const char* const arguments[]) {
    constexpr std::size_t kMainStack = 25165824;
    struct Call final {
        int count;
        const char* const* words;
        int code;
    } call{argument_count, arguments, 1};
    if (!wfc::detail::run_on_thread_with_stack(
            [](void* const raw) {
                auto& given = *static_cast<Call*>(raw);
                given.code = linux_main(given.count, given.words);
            },
            &call, kMainStack)) {
        std::cerr << "wfc: error: cannot start the program's thread\n";
    }
    return call.code;
}

namespace {
int linux_main(const int argument_count, const char* const arguments[]) {
#endif
    wfc::install_crash_report();
    wfc::elf::keep_version_marker();
    // A packaged program carries its project after the image.
    std::string problem;
    if (const auto command =
            wfc::package::unpack(wfc::package::running_image(), problem)) {
        if (!problem.empty()) {
            std::cerr << problem << '\n';
            return 2;
        }
        // Command$ is the program's own command line, as in VB6.
        wfc::use_process_command_line();
        wfc::set_program_image(wfc::package::running_image().string());
        std::vector<const char*> forwarded{arguments[0]};
        for (const auto& item : *command) {
            forwarded.push_back(item.c_str());
        }
        // The runtime's own options work on a packaged program too
        // (`--exit-after 3000`, `--screenshots dir`). Every other word is the
        // program's, which finds it in Command$.
        for (int i = 1; i < argument_count; ++i) {
            const std::string_view word = arguments[i];
            const bool with_value =
                word == "--exit-after" || word == "--ui-script" ||
                word == "--screenshots" || word == "--server-timeout" ||
                word == "--write-typelib";
            if (with_value && i + 1 < argument_count) {
                forwarded.push_back(arguments[i]);
                forwarded.push_back(arguments[++i]);
            } else if (word == "--gui" || word == "--text-ui" ||
                       word == "--fullscreen" || word == "--serve" ||
                       word == "--server" || word == "--register" ||
                       word == "--unregister") {
                forwarded.push_back(arguments[i]);
            }
        }
        for (const char* item : forwarded) {
            if (std::string_view(item) == "--native-image") {
                return run_native(static_cast<int>(forwarded.size()),
                                  forwarded.data(), 1);
            }
        }
        return run(static_cast<int>(forwarded.size()), forwarded.data());
    }
    std::vector<std::string> command_line(arguments,
                                          arguments + argument_count);
    // `wfc tool.vbp -- a "b c"`: what follows `--` is the program's own
    // command line (Command$), not wfc's.
    if (const auto split =
            std::find(command_line.begin() + (command_line.empty() ? 0 : 1),
                      command_line.end(), std::string("--"));
        split != command_line.end()) {
        std::string text;
        for (auto item = split + 1; item != command_line.end(); ++item) {
            if (!text.empty()) {
                text += ' ';
            }
            const bool quote = item->empty() ||
                               item->find_first_of(" \t") != std::string::npos;
            text += quote ? '"' + *item + '"' : *item;
        }
        wfc::set_program_command_line(std::move(text));
        command_line.erase(split, command_line.end());
    }
    if (const auto handled = wfc::cli::dispatch(command_line)) {
        return *handled;
    }
    std::vector<const char*> pointers;
    for (const auto& item : command_line) {
        pointers.push_back(item.c_str());
    }
    return run_command(static_cast<int>(pointers.size()), pointers.data());
}
#if !defined(_WIN32)
}  // namespace
#endif

namespace {

int run(const int argument_count, const char* const arguments[]) {
    if (argument_count == 2 && std::string_view(arguments[1]) == "--version") {
        std::cout << "wfc " << wfc::version << '\n';
        return 0;
    }

    // `wfc file.vbp` / `wfc a.bas b.cls ...` loads real VB6 project files.
    if (argument_count >= 2 &&
        std::string_view(arguments[1]).rfind("--", 0) != 0) {
        std::vector<std::filesystem::path> files;
        std::string ui_mode;
        bool fit_screen = false;
        std::string screenshot_directory;
        std::string serve;
        std::string typelib_path;
        std::string registration;  // "register" or "unregister"
        long server_timeout_ms = 600000;
        long exit_after_ms = 0;
        std::string ui_script_override;
        bool debug = false;
        bool prompt = false;
        for (int i = 1; i < argument_count; ++i) {
            if (std::string_view(arguments[i]) == "--debug") {
                debug = true;  // `wfc debug` (ADR-0013)
            } else if (std::string_view(arguments[i]) == "--prompt") {
                prompt = true;  // its terminal is elsewhere (ADR-0017)
            } else if (std::string_view(arguments[i]) == "--gui") {
                ui_mode = "win32";  // run forms in real windows
            } else if (std::string_view(arguments[i]) == "--text-ui") {
                ui_mode = "text";  // forms on the text screen (ADR-0012)
            } else if (std::string_view(arguments[i]) == "--fullscreen") {
                // Real windows, scaled to fill the screen.
                ui_mode = "win32";
                fit_screen = true;
            } else if (std::string_view(arguments[i]) == "-Embedding" ||
                       std::string_view(arguments[i]) == "/Embedding") {
                // COM started this process to serve a class.
                if (serve.empty()) {
                    serve = "server";
                }
            } else if (std::string_view(arguments[i]) == "--write-typelib" &&
                       i + 1 < argument_count) {
                serve = "typelib";
                typelib_path = arguments[++i];
            } else if (std::string_view(arguments[i]) == "--serve") {
                serve = "inproc";  // expose the project's classes in-process
            } else if (std::string_view(arguments[i]) == "--server") {
                serve = "server";  // serve other processes
            } else if (std::string_view(arguments[i]) == "--register") {
                registration = "register";
            } else if (std::string_view(arguments[i]) == "--unregister") {
                registration = "unregister";
            } else if (std::string_view(arguments[i]) == "--server-timeout" &&
                       i + 1 < argument_count) {
                server_timeout_ms = std::atol(arguments[++i]);
            } else if (std::string_view(arguments[i]) == "--exit-after" &&
                       i + 1 < argument_count) {
                exit_after_ms = std::atol(arguments[++i]);
            } else if (std::string_view(arguments[i]) == "--ui-script" &&
                       i + 1 < argument_count) {
                ui_script_override = arguments[++i];
            } else if (std::string_view(arguments[i]) == "--screenshots" &&
                       i + 1 < argument_count) {
                screenshot_directory = arguments[++i];  // PNG of each form
            } else {
                files.emplace_back(arguments[i]);
            }
        }
        // Paths the program or its options name must survive a change of
        // directory.
        const auto absolute_text = [](const std::string& text) {
            return text.empty() ? text
                                : std::filesystem::absolute(text).string();
        };
        ui_script_override = absolute_text(ui_script_override);
        screenshot_directory = absolute_text(screenshot_directory);
        typelib_path = absolute_text(typelib_path);
        if (!files.empty() && files.front().extension() == ".vbp") {
            for (auto& file : files) {
                file = std::filesystem::absolute(file);
            }
        }
        const auto project = wfc::load_project(files);
        if (!project.ok) {
            if (g_dap_connection != nullptr) {
                g_dap_connection->fail(g_dap_launch, project.error);
            }
            std::cerr << project.error << '\n';
            return 2;
        }
        std::vector<wfc::ClassModuleSource> project_classes;
        for (std::size_t i = 0; i < project.class_names.size(); ++i) {
            project_classes.push_back(wfc::ClassModuleSource{
                project.class_names[i], project.class_sources[i],
                project.class_form_texts[i],
                project.class_form_directories[i]});
        }
        if (!registration.empty()) {
            const auto served =
                wfc::served_classes(project.project_name, project_classes);
            std::string problem;
            const bool done =
                registration == "register"
                    ? wfc::register_server(
                          served,
                          std::filesystem::absolute(arguments[0]).string(),
                          std::filesystem::absolute(files.front()).string(),
                          problem)
                    : wfc::unregister_server(served, problem);
            if (!done) {
                std::cerr << problem << '\n';
                return 1;
            }
            for (const auto& entry : served) {
                std::cout << entry.progid << ' ' << entry.clsid << '\n';
            }
            return 0;
        }
        // A program starts in its own folder, as one run from the VB6 IDE does,
        // so relative paths such as `data` + a backslash + `phrases.txt` find
        // the program's own files. Every path was made absolute above. A built
        // program stays in the folder it was started in.
        if (!files.empty() && files.front().extension() == ".vbp" &&
            serve.empty() && wfc::program_image().empty()) {
            std::error_code ignored;
            std::filesystem::current_path(files.front().parent_path(), ignored);
        }
        // Running real project files: print numbers the way VB6 does.
        wfc::EvaluationOptions options;
        options.vb6_print_spacing = true;
        options.app_properties = project.app_properties;
        options.per_module_option_explicit = project.per_module_option_explicit;
        options.option_explicit_ranges = project.option_explicit_ranges;
        options.per_module_option_compare = project.per_module_option_compare;
        options.option_compare_text_ranges = project.option_compare_text_ranges;
        options.resource_file = project.resource_file;
        options.type_libraries = project.type_libraries;
        options.startup_form = project.startup_form;
        options.ui_script =
            ui_script_override.empty() ? project.ui_script : ui_script_override;
        options.exit_after_ms = exit_after_ms;
        options.ui_mode = ui_mode;
        if (project.text_ui && options.ui_mode.empty()) {
            options.ui_mode = "text";
        }
        if (const auto forced = environment_text("WFC_FULLSCREEN");
            !forced.empty() && forced != "0") {
            options.ui_mode = "win32";
            fit_screen = true;
        }
        if (!can_show(options.ui_mode, project)) {
            return 3;
        }
        options.fit_screen = fit_screen;
        options.fit_width = project.largest_form_width;
        options.fit_height = project.largest_form_height;
        options.fit_screen_size = environment_text("WFC_SCREEN");
        options.screenshot_directory = screenshot_directory;
        if (serve == "typelib") {
            std::cout << "LIBID "
                      << wfc::clsid_for_progid((project.project_name.empty()
                                                    ? std::string{"Project1"}
                                                    : project.project_name) +
                                               ".typelib")
                      << '\n';
        }
        options.serve = serve;
        options.typelib_path = typelib_path;
        options.project_name = project.project_name;
        options.server_timeout_ms = server_timeout_ms;
        if (debug && g_dap_connection != nullptr) {
            wfc::debugger::DapServer server(project, *g_dap_connection,
                                            g_dap_launch);
            if (!server.configure()) {
                return 0;
            }
            options.debug_hook = &server;
            const auto debugged = wfc::evaluate_program(
                project.module_source, project_classes, options);
            return server.finish(debugged);
        }
        if (debug) {
            wfc::debugger::Terminal terminal(
                project, std::cin, std::cout,
                prompt || _isatty(_fileno(stdin)) != 0);
            if (!terminal.wait_for_run()) {
                return 0;
            }
            options.debug_hook = &terminal;
            const auto debugged = wfc::evaluate_program(
                project.module_source, project_classes, options);
            return terminal.finish(debugged);
        }
        const auto result = wfc::evaluate_program(project.module_source,
                                                  project_classes, options);
        if (!result.debug_output.empty()) {
            std::cerr << result.debug_output;
        }
        if (!result.success) {
            if (!result.partial_output.empty()) {
                std::cout << result.partial_output << '\n';
                std::cout.flush();
            }
            std::cerr << project_location(project, result) << result.diagnostic
                      << '\n';
            if (result.vb_error_number != 0) {
                std::cerr << "Run-time error '" << result.vb_error_number
                          << "': " << result.vb_error_description << '\n';
            }
            return 1;
        }
        std::cout << result.output << '\n';
        return 0;
    }

    // `--class <Name> <source>` may repeat any number of times, supplying a
    // separate class module source alongside the standard module -- this
    // evaluator's stand-in for a real VB6 project's separate .cls files
    // (see wfc::ClassModuleSource). `--eval <source>` (the standard module)
    // is required exactly once, in any position relative to the `--class`
    // options.
    std::vector<wfc::ClassModuleSource> classes;
    const char* module_source = nullptr;
    int index = 1;
    while (index < argument_count) {
        const std::string_view argument = arguments[index];
        if (argument == "--class" && index + 2 < argument_count) {
            classes.push_back(wfc::ClassModuleSource{arguments[index + 1],
                                                     arguments[index + 2]});
            index += 3;
            continue;
        }
        if (argument == "--eval" && index + 1 < argument_count &&
            module_source == nullptr) {
            module_source = arguments[index + 1];
            index += 2;
            continue;
        }
        print_usage();
        return 2;
    }
    if (module_source == nullptr) {
        print_usage();
        return 2;
    }

    const auto evaluation = classes.empty()
                                ? wfc::evaluate_program(module_source)
                                : wfc::evaluate_program(module_source, classes);
    if (!evaluation.debug_output.empty()) {
        std::cerr << evaluation.debug_output;
    }
    if (!evaluation.success) {
        if (!evaluation.partial_output.empty()) {
            std::cout << evaluation.partial_output << '\n';
            std::cout.flush();
        }
        if (evaluation.error_line != 0) {
            std::cerr << "line " << evaluation.error_line << ", column "
                      << evaluation.error_column << ": ";
        }
        std::cerr << evaluation.diagnostic << '\n';
        if (evaluation.vb_error_number != 0) {
            std::cerr << "Run-time error '" << evaluation.vb_error_number
                      << "': " << evaluation.vb_error_description << '\n';
        }
        return 1;
    }

    std::cout << evaluation.output << '\n';
    return 0;
}

}  // namespace
