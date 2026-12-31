#include "linux_check.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <optional>
#include <set>
#include <string_view>

#include "interpreter/host_path.hpp"
#include "interpreter/system_routines.hpp"

namespace wfc {
namespace {

[[nodiscard]] std::string lowered(std::string text) {
    for (char& c : text) {
        c = c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
    }
    return text;
}

[[nodiscard]] bool word_character(const char c) {
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
}

// The lines of a file: no line end, no blanks around.
[[nodiscard]] std::vector<std::string> lines_of(
    const std::filesystem::path& file) {
    std::ifstream stream(file);
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(stream, line)) {
        const auto first = line.find_first_not_of(" \t\r");
        const auto last = line.find_last_not_of(" \t\r");
        lines.push_back(first == std::string::npos
                            ? std::string{}
                            : line.substr(first, last - first + 1U));
    }
    return lines;
}

// The source files a project names, or the file itself when it is no project.
[[nodiscard]] std::vector<std::filesystem::path> sources_of(
    const std::filesystem::path& project) {
    if (lowered(project.extension().string()) != ".vbp") {
        return {project};
    }
    std::vector<std::filesystem::path> files;
    for (const auto& line : lines_of(project)) {
        const auto equals = line.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        const std::string key = lowered(line.substr(0, equals));
        if (key != "module" && key != "class" && key != "form" &&
            key != "usercontrol" && key != "propertypage") {
            continue;
        }
        // `Module=Name; file.bas`, `Form=file.frm`
        std::string name = line.substr(equals + 1U);
        if (const auto semicolon = name.find(';');
            semicolon != std::string::npos) {
            name.erase(0, semicolon + 1U);
        }
        name.erase(0, std::min(name.find_first_not_of(' '), name.size()));
        files.emplace_back(
            detail::host_path((project.parent_path() / name).string()));
    }
    return files;
}

// The text between quotes after `key` in a line without regard to case;
// nothing when the line has no such part.
[[nodiscard]] std::optional<std::string> quoted_after(
    const std::string& line, const std::string_view key) {
    const std::string small = lowered(line);
    for (auto at = small.find(key); at != std::string::npos;
         at = small.find(key, at + 1U)) {
        if (at != 0U && word_character(small[at - 1U])) {
            continue;
        }
        const auto open = line.find_first_not_of(" (", at + key.size());
        if (open == std::string::npos || line[open] != '"') {
            continue;
        }
        const auto close = line.find('"', open + 1U);
        if (close != std::string::npos) {
            return line.substr(open + 1U, close - open - 1U);
        }
    }
    return std::nullopt;
}

// Classes CreateObject makes without COM.
[[nodiscard]] bool own_class(const std::string& name) {
    static const std::set<std::string> own = {"scripting.dictionary",
                                              "scripting.filesystemobject",
                                              "vbscript.regexp",
                                              "vbscript.regexp.55",
                                              "adodb.connection",
                                              "adodb.command",
                                              "adodb.recordset",
                                              "stdole.stdfont",
                                              "stdfont",
                                              "stdole.stdpicture",
                                              "stdpicture"};
    return own.contains(name);
}

// `Declare Function X Lib "y" Alias "z"`, and CreateObject of a class by its
// name, as far as the text shows them.
void examine(const std::filesystem::path& file, std::set<std::string>& reported,
             std::vector<std::string>& warnings) {
    const auto lines = lines_of(file);
    for (std::size_t i = 0; i < lines.size(); ++i) {
        std::string line = lines[i];
        const std::size_t number = i + 1U;
        while (line.ends_with(" _") && i + 1U < lines.size()) {
            line.resize(line.size() - 1U);
            line += lines[++i];
        }
        if (line.empty() || line.front() == '\'') {
            continue;
        }
        const std::string place =
            file.filename().string() + ':' + std::to_string(number) + ": ";
        std::string small = lowered(line);
        for (const std::string_view access : {"private ", "public "}) {
            if (small.starts_with(access)) {
                small.erase(0, access.size());
            }
        }
        if (small.starts_with("declare ")) {
            const auto library = quoted_after(line, "lib");
            auto name = quoted_after(line, "alias");
            if (!library) {
                continue;
            }
            // `declare function name lib`
            std::string own_name;
            const auto word = small.find(' ', 8U);
            if (word != std::string::npos) {
                const std::string rest =
                    line.substr(line.size() - small.size() + word + 1U);
                own_name = rest.substr(0, rest.find_first_of(" ("));
            }
            const std::string routine = name.value_or(own_name);
            if (detail::find_system_routine(*library, routine) == nullptr &&
                !detail::emulates_win32_call(lowered(own_name)) &&
                !detail::emulates_win32_call(lowered(routine)) &&
                reported.insert(lowered(*library) + '!' + routine).second) {
                warnings.push_back(place + routine + " of " + *library +
                                   " does not exist on Linux; a call raises "
                                   "error 53 (File not found)");
            }
            continue;
        }
        if (const auto name = quoted_after(line, "createobject");
            name && !own_class(lowered(*name)) &&
            reported.insert(lowered(*name)).second) {
            warnings.push_back(place +
                               "there is no COM on Linux; "
                               "CreateObject(\"" +
                               *name +
                               "\") raises error 429 (ActiveX component "
                               "can't create object)");
        }
    }
}

// The ActiveX control file of `Object={GUID}#2.0#0; MSCOMCTL.OCX`.
[[nodiscard]] std::string control_file(const std::string& line) {
    const auto at = line.rfind(';');
    std::string file = lowered(
        line.substr(at == std::string::npos ? std::string_view("Object=").size()
                                            : at + 1U));
    file.erase(0, std::min(file.find_first_not_of(' '), file.size()));
    if (const auto folder = file.find_last_of("\\/");
        folder != std::string::npos) {
        file.erase(0, folder + 1U);
    }
    return file;
}

// The controls the window host draws (src/drawn), and those without a window.
[[nodiscard]] bool drawn_class(const std::string& name) {
    static const std::set<std::string> drawn = {"vb.form",
                                                "vb.mdiform",
                                                "vb.usercontrol",
                                                "vb.propertypage",
                                                "vb.menu",
                                                "vb.label",
                                                "vb.commandbutton",
                                                "vb.textbox",
                                                "vb.checkbox",
                                                "vb.optionbutton",
                                                "vb.frame",
                                                "vb.listbox",
                                                "vb.combobox",
                                                "vb.hscrollbar",
                                                "vb.vscrollbar",
                                                "vb.picturebox",
                                                "vb.image",
                                                "vb.shape",
                                                "vb.line",
                                                "vb.timer",
                                                "vb.drivelistbox",
                                                "vb.dirlistbox",
                                                "vb.filelistbox",
                                                "vb.data",
                                                "mscomdlg.commondialog",
                                                "mscomctllib.imagelist",
                                                "mscomctllib.toolbar",
                                                "mscomctllib.statusbar",
                                                "mscomctllib.tabstrip",
                                                "mscomctllib.treeview",
                                                "mscomctllib.listview",
                                                "mscomctllib.slider",
                                                "mscomctllib.progressbar",
                                                "mscomctllib.imagecombo",
                                                "mscomctl2.updown",
                                                "mscomctl2.monthview",
                                                "mscomctl2.dtpicker",
                                                "mscomctl2.flatscrollbar"};
    return drawn.contains(name);
}

// Why the forms of a project cannot be windows: the first control the window
// host does not draw. A class of the project's own (a UserControl) is no
// class of a library, whose names WFC knows.
[[nodiscard]] std::string undrawn_control(
    const std::filesystem::path& project) {
    for (const auto& file : sources_of(project)) {
        const auto lines = lines_of(file);
        for (std::size_t i = 0; i < lines.size(); ++i) {
            const std::string line = lowered(lines[i]);
            if (!line.starts_with("begin ")) {
                continue;
            }
            std::string name = line.substr(6U, line.find(' ', 6U) - 6U);
            // The controls of Visual Basic 5 are drawn as those of 6.
            if (name.starts_with("comctllib.") ||
                name.starts_with("comctl2.")) {
                name.insert(0U, "ms");
            }
            const bool library =
                name.starts_with("vb.") || name.starts_with("mscom");
            if (library && !drawn_class(name)) {
                const auto end = lines[i].find(' ', 6U);
                return file.filename().string() + ':' + std::to_string(i + 1U) +
                       ": WFC does not draw " + lines[i].substr(6U, end - 6U) +
                       " on Linux yet; WfcTextUI=1 in the project shows the "
                       "forms in the terminal, and --console makes a program "
                       "without windows";
            }
        }
    }
    return {};
}

}  // namespace

LinuxFindings check_for_linux(const LinuxRequest& request) {
    LinuxFindings found;
    if (request.component) {
        found.refusal = "an ActiveX DLL (Type=OleDll) is a Windows COM server";
    } else if (request.dynamic) {
        found.refusal =
            "--link dynamic loads wfcrt.dll; a Linux program always holds its "
            "runtime (--link static)";
    } else if (request.pdb) {
        found.refusal = "--pdb is for the debuggers of Windows";
    } else if (request.windows) {
        found.refusal = undrawn_control(request.project);
    }
    if (!found.refusal.empty()) {
        return found;
    }
    for (const auto& line : lines_of(request.project)) {
        if (!line.starts_with("Object=")) {
            continue;
        }
        const std::string file = control_file(line);
        // The controls WFC has of its own.
        static const std::set<std::string> own = {
            "mscomctl.ocx", "comctl32.ocx", "mscomct2.ocx", "comct232.ocx",
            "comdlg32.ocx"};
        if (file == "mswinsck.ocx") {
            found.refusal =
                "it uses the Winsock control (mswinsck.ocx), which WFC does "
                "not have on Linux yet";
            return found;
        }
        if (!own.contains(file)) {
            found.refusal = "it uses the ActiveX control " + file +
                            ", which exists for Windows only";
            return found;
        }
    }
    std::set<std::string> reported;
    for (const auto& file : sources_of(request.project)) {
        examine(file, reported, found.warnings);
    }
    return found;
}

}  // namespace wfc
