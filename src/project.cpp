#include "wfc/project.hpp"
#include <cstdint>

#include "interpreter/host_path.hpp"
#include "module_linker.hpp"
#include "ui/frm_parser.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <sstream>
#include <string_view>

namespace wfc {
namespace {

[[nodiscard]] std::string lowered(const std::string_view text) {
    std::string result;
    for (const char c : text) {
        result.push_back(
            static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    return result;
}

[[nodiscard]] std::string trimmed(const std::string_view text) {
    std::size_t first = 0;
    std::size_t last = text.size();
    while (first < last &&
           std::isspace(static_cast<unsigned char>(text[first])) != 0) {
        ++first;
    }
    while (last > first &&
           std::isspace(static_cast<unsigned char>(text[last - 1])) != 0) {
        --last;
    }
    return std::string(text.substr(first, last - first));
}

[[nodiscard]] bool is_valid_utf8(const std::string_view text) {
    std::size_t i = 0;
    while (i < text.size()) {
        const auto lead = static_cast<unsigned char>(text[i]);
        std::size_t length = lead < 0x80U                      ? 1U
                             : (lead >= 0xC2U && lead < 0xE0U) ? 2U
                             : (lead >= 0xE0U && lead < 0xF0U) ? 3U
                             : (lead >= 0xF0U && lead < 0xF5U) ? 4U
                                                               : 0U;
        if (length == 0U || i + length > text.size()) {
            return false;
        }
        for (std::size_t k = 1; k < length; ++k) {
            if ((static_cast<unsigned char>(text[i + k]) & 0xC0U) != 0x80U) {
                return false;
            }
        }
        i += length;
    }
    return true;
}

// Windows-1252 bytes to UTF-8 (the 0x80-0x9F block maps to its typographic
// characters).
[[nodiscard]] std::string ansi_to_utf8(const std::string_view text) {
    static constexpr std::uint16_t table[32] = {
        0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
        0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D, 0x017D, 0x008F,
        0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
        0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x009D, 0x017E, 0x0178};
    std::string result;
    result.reserve(text.size());
    for (const char character : text) {
        const auto byte = static_cast<unsigned char>(character);
        if (byte < 0x80U) {
            result.push_back(character);
            continue;
        }
        const unsigned code = byte <= 0x9FU ? table[byte - 0x80U] : byte;
        if (code < 0x800U) {
            result.push_back(static_cast<char>(0xC0U | (code >> 6U)));
            result.push_back(static_cast<char>(0x80U | (code & 0x3FU)));
        } else {
            result.push_back(static_cast<char>(0xE0U | (code >> 12U)));
            result.push_back(static_cast<char>(0x80U | ((code >> 6U) & 0x3FU)));
            result.push_back(static_cast<char>(0x80U | (code & 0x3FU)));
        }
    }
    return result;
}

[[nodiscard]] bool read_file(const std::filesystem::path& path,
                             std::string& out) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        return false;
    }
    out.assign(std::istreambuf_iterator<char>(stream),
               std::istreambuf_iterator<char>());
    // A byte order mark from an editor: UTF-8 is dropped, UTF-16 is decoded.
    if (out.size() >= 3U && static_cast<unsigned char>(out[0]) == 0xEFU &&
        static_cast<unsigned char>(out[1]) == 0xBBU &&
        static_cast<unsigned char>(out[2]) == 0xBFU) {
        out.erase(0U, 3U);
    } else if (out.size() >= 2U &&
               ((static_cast<unsigned char>(out[0]) == 0xFFU &&
                 static_cast<unsigned char>(out[1]) == 0xFEU) ||
                (static_cast<unsigned char>(out[0]) == 0xFEU &&
                 static_cast<unsigned char>(out[1]) == 0xFFU))) {
        const bool big_endian = static_cast<unsigned char>(out[0]) == 0xFEU;
        std::string utf8;
        for (std::size_t i = 2U; i + 1U < out.size(); i += 2U) {
            const auto low =
                static_cast<unsigned char>(out[i + (big_endian ? 1U : 0U)]);
            const auto high =
                static_cast<unsigned char>(out[i + (big_endian ? 0U : 1U)]);
            unsigned code = static_cast<unsigned>(low) |
                            (static_cast<unsigned>(high) << 8U);
            if (code >= 0xD800U && code < 0xDC00U && i + 3U < out.size()) {
                const auto low2 = static_cast<unsigned char>(
                    out[i + 2U + (big_endian ? 1U : 0U)]);
                const auto high2 = static_cast<unsigned char>(
                    out[i + 2U + (big_endian ? 0U : 1U)]);
                const unsigned second = static_cast<unsigned>(low2) |
                                        (static_cast<unsigned>(high2) << 8U);
                if (second >= 0xDC00U && second < 0xE000U) {
                    code = 0x10000U + ((code - 0xD800U) << 10U) +
                           (second - 0xDC00U);
                    i += 2U;
                }
            }
            if (code < 0x80U) {
                utf8.push_back(static_cast<char>(code));
            } else if (code < 0x800U) {
                utf8.push_back(static_cast<char>(0xC0U | (code >> 6U)));
                utf8.push_back(static_cast<char>(0x80U | (code & 0x3FU)));
            } else if (code < 0x10000U) {
                utf8.push_back(static_cast<char>(0xE0U | (code >> 12U)));
                utf8.push_back(
                    static_cast<char>(0x80U | ((code >> 6U) & 0x3FU)));
                utf8.push_back(static_cast<char>(0x80U | (code & 0x3FU)));
            } else {
                utf8.push_back(static_cast<char>(0xF0U | (code >> 18U)));
                utf8.push_back(
                    static_cast<char>(0x80U | ((code >> 12U) & 0x3FU)));
                utf8.push_back(
                    static_cast<char>(0x80U | ((code >> 6U) & 0x3FU)));
                utf8.push_back(static_cast<char>(0x80U | (code & 0x3FU)));
            }
        }
        out = std::move(utf8);
    }
    if (!is_valid_utf8(out)) {
        out = ansi_to_utf8(out);  // classic VB6 source files are Windows-1252
    }
    return true;
}

// Blanks VERSION / BEGIN..END / Attribute lines; returns the VB_Name if any.
// In the code of a UserControl, `UserControl` is the control itself:
// `UserControl.Width` becomes `Me.Width`, padded so that columns stay. Text,
// comments, types (`As UserControl`) and members are left alone.
void name_user_control_me(std::string& code) {
    constexpr std::string_view kWord = "usercontrol";
    const auto lower = [&](const std::size_t at) {
        return static_cast<char>(
            std::tolower(static_cast<unsigned char>(code[at])));
    };
    const auto part_of_name = [&](const std::size_t at) {
        return at < code.size() &&
               (std::isalnum(static_cast<unsigned char>(code[at])) != 0 ||
                code[at] == '_');
    };
    const auto word_at = [&](const std::size_t at,
                             const std::string_view word) {
        if (at + word.size() > code.size() || part_of_name(at + word.size()) ||
            (at > 0U && part_of_name(at - 1U))) {
            return false;
        }
        for (std::size_t i = 0; i < word.size(); ++i) {
            if (lower(at + i) != word[i]) {
                return false;
            }
        }
        return true;
    };
    bool quoted = false;
    bool comment = false;
    bool after_as = false;  // the next word is a type
    for (std::size_t i = 0; i < code.size(); ++i) {
        const char c = code[i];
        if (c == '\n') {
            quoted = false;
            comment = false;
        } else if (comment) {
            continue;
        } else if (c == '"') {
            quoted = !quoted;
        } else if (!quoted && (c == '\'' || word_at(i, "rem"))) {
            comment = true;
        } else if (!quoted && part_of_name(i) &&
                   (i == 0U || !part_of_name(i - 1U))) {
            // `Is UserControl.Parent` names the control; without a member it
            // is the type of a TypeOf.
            const std::size_t end = i + kWord.size();
            const bool type =
                after_as && (end >= code.size() || code[end] != '.');
            if (word_at(i, kWord) && !type &&
                (i == 0U || (code[i - 1U] != '.' && code[i - 1U] != '!'))) {
                code.replace(i, kWord.size(), "         Me");
                i += kWord.size() - 1U;
            }
            after_as =
                word_at(i, "as") || word_at(i, "new") || word_at(i, "is");
        }
    }
}

[[nodiscard]] std::string strip_file_header(std::string& text,
                                            const bool keep_vb_name = false) {
    std::string name;
    std::string result;
    std::istringstream stream(text);
    std::string line;
    bool in_begin_block = false;
    // VERSION and BEGIN..END only form the file header before any code; a
    // later `Version = 1` or `Begin = 2` is an ordinary statement.
    bool in_header = true;
    while (std::getline(stream, line)) {
        const bool had_cr = !line.empty() && line.back() == '\r';
        std::string body = had_cr ? line.substr(0, line.size() - 1) : line;
        const std::string lower = lowered(trimmed(body));
        bool blank = false;
        if (in_begin_block) {
            blank = true;
            if (lower == "end") {
                in_begin_block = false;
            }
        } else if (in_header && lower.rfind("version ", 0) == 0 &&
                   lower.size() > 8U &&
                   std::isdigit(static_cast<unsigned char>(lower[8])) != 0) {
            blank = true;
        } else if (in_header &&
                   (lower == "begin" || lower.rfind("begin ", 0) == 0) &&
                   lower.find('=') == std::string::npos) {
            blank = true;
            in_begin_block = true;
        } else if (lower.rfind("attribute ", 0) == 0) {
            // Keep `Attribute X.VB_UserMemId = 0`: the evaluator reads it as
            // the class's default member.
            blank = lower.find("vb_usermemid") == std::string::npos &&
                    lower.find("vb_varusermemid") == std::string::npos &&
                    lower.find("vb_predeclaredid") == std::string::npos &&
                    lower.find("vb_exposed") == std::string::npos &&
                    lower.find("vb_creatable") == std::string::npos &&
                    lower.find("vb_globalnamespace") == std::string::npos &&
                    !(keep_vb_name && lower.rfind("attribute vb_name", 0) == 0);
            if (lower.rfind("attribute vb_name", 0) == 0) {
                const auto first = body.find('"');
                const auto last = body.rfind('"');
                if (first != std::string::npos && last > first) {
                    name = body.substr(first + 1, last - first - 1);
                }
            }
        }
        if (!blank && !lower.empty() && lower.front() != '\'' &&
            lower.rfind("attribute ", 0) != 0 && lower.rfind("rem", 0) != 0) {
            in_header = false;
        }
        if (blank) {
            body.clear();
        }
        result += body;
        result += had_cr ? "\r\n" : "\n";
    }
    text = std::move(result);
    return name;
}

[[nodiscard]] bool declares_sub_main(const std::string& text) {
    std::istringstream stream(text);
    std::string line;
    while (std::getline(stream, line)) {
        std::string lower = lowered(trimmed(line));
        for (const char* prefix : {"public ", "private ", "friend "}) {
            if (lower.rfind(prefix, 0) == 0) {
                lower = trimmed(lower.substr(std::string_view(prefix).size()));
            }
        }
        if (lower.rfind("sub main", 0) == 0 &&
            (lower.size() == 8 || lower[8] == '(' || lower[8] == ' ')) {
            return true;
        }
    }
    return false;
}

// The `App` property a lower-cased .vbp key feeds, or empty.
[[nodiscard]] std::string app_property_for(const std::string& key) {
    static const std::map<std::string, std::string> keys = {
        {"title", "title"},
        {"exename32", "exename"},
        {"majorver", "major"},
        {"minorver", "minor"},
        {"revisionver", "revision"},
        {"versioncompanyname", "companyname"},
        {"versionproductname", "productname"},
        {"versionfiledescription", "filedescription"},
        {"versioncomments", "comments"},
        {"versionlegalcopyright", "legalcopyright"},
        {"versionlegaltrademarks", "legaltrademarks"}};
    const auto found = keys.find(key);
    return found == keys.end() ? std::string{} : found->second;
}

// The file a project in `directory` calls `text`.
[[nodiscard]] std::filesystem::path file_in(
    const std::filesystem::path& directory, std::string text) {
    std::replace(text.begin(), text.end(), '\\', '/');
    const auto file = directory / std::filesystem::path(text);
#ifdef _WIN32
    return file;
#else
    return detail::host_path(file.string());
#endif
}

}  // namespace

LoadedProject load_project(const std::vector<std::filesystem::path>& paths) {
    LoadedProject project;
    const auto fail = [&](std::string message) {
        project.ok = false;
        project.error = std::move(message);
        return project;
    };
    std::vector<std::filesystem::path> modules;
    std::vector<std::string> module_declared_names;
    std::vector<std::pair<std::string, std::filesystem::path>> classes;
    bool startup_sub_main = true;
    std::vector<std::filesystem::path> form_files;

    for (const auto& path : paths) {
        const std::string extension = lowered(path.extension().string());
        if (extension == ".vbp") {
            std::string text;
            if (!read_file(path, text)) {
                return fail("cannot read project file: " + path.string());
            }
            const auto directory = path.has_parent_path()
                                       ? path.parent_path()
                                       : std::filesystem::path(".");
            {
                // `App.Path` is the project's folder.
                std::error_code absolute_error;
                auto folder =
                    std::filesystem::absolute(directory, absolute_error);
                if (!absolute_error) {
                    project.app_properties["path"] =
                        folder.lexically_normal().string();
                    while (project.app_properties["path"].size() > 3U &&
                           (project.app_properties["path"].back() == '\\' ||
                            project.app_properties["path"].back() == '/')) {
                        project.app_properties["path"].pop_back();
                    }
                }
            }
            std::istringstream stream(text);
            std::string line;
            while (std::getline(stream, line)) {
                line = trimmed(line);
                const auto equals = line.find('=');
                if (equals == std::string::npos) {
                    continue;
                }
                const std::string key =
                    lowered(trimmed(line.substr(0, equals)));
                std::string value = trimmed(line.substr(equals + 1));
                if (key == "module" || key == "class") {
                    const auto semicolon = value.find(';');
                    if (semicolon == std::string::npos) {
                        return fail("malformed " + key + " entry: " + line);
                    }
                    const std::string name =
                        trimmed(value.substr(0, semicolon));
                    const auto file = file_in(
                        directory, trimmed(value.substr(semicolon + 1)));
                    if (key == "module") {
                        modules.push_back(file);
                        module_declared_names.push_back(name);
                    } else {
                        classes.emplace_back(name, file);
                    }
                } else if (key == "name") {
                    if (value.size() >= 2U && value.front() == '"' &&
                        value.back() == '"') {
                        value = value.substr(1, value.size() - 2U);
                    }
                    project.project_name = value;
                } else if (key == "form" || key == "usercontrol") {
                    form_files.push_back(file_in(directory, value));
                } else if (key == "wfctextui") {
                    project.text_ui = value != "0";
                } else if (key == "wfcuiscript") {
                    project.ui_script = (file_in(directory, value)).string();
                } else if (key == "userdocument") {
                    // ActiveX Documents are deferred beyond 1.0.
                    return fail("UserDocument is not supported by WFC 1.0: " +
                                line);
                } else if (key == "propertypage" || key == "designer") {
                    return fail("unsupported project item (visual designer): " +
                                line);
                } else if (const auto app_key = app_property_for(key);
                           !app_key.empty()) {
                    if (value.size() >= 2U && value.front() == '"' &&
                        value.back() == '"') {
                        value = value.substr(1, value.size() - 2U);
                    }
                    project.app_properties[app_key] = value;
                } else if (key == "object") {
                    // `{GUID}#major.minor#flags; file` -- an ActiveX control
                    // library the forms use.
                    const auto brace = value.find('{');
                    const auto close = value.find('}');
                    if (brace != std::string::npos &&
                        close != std::string::npos && close > brace) {
                        const auto hash = value.find('#', close);
                        const auto second = hash == std::string::npos
                                                ? hash
                                                : value.find('#', hash + 1U);
                        std::string spec =
                            value.substr(brace, close - brace + 1U);
                        spec += '#';
                        if (hash != std::string::npos) {
                            spec += value.substr(
                                hash + 1U,
                                (second == std::string::npos ? value.size()
                                                             : second) -
                                    hash - 1U);
                        }
                        spec += "#";
                        project.type_libraries.push_back(std::move(spec));
                    }
                } else if (key == "reference") {
                    // `*\G{GUID}#major.minor#lcid#path#description`
                    const auto brace = value.find('{');
                    const auto close = value.find('}');
                    if (brace != std::string::npos &&
                        close != std::string::npos && close > brace) {
                        std::vector<std::string> parts;
                        std::string part;
                        for (const char c : value) {
                            if (c == '#') {
                                parts.push_back(part);
                                part.clear();
                            } else {
                                part.push_back(c);
                            }
                        }
                        parts.push_back(part);
                        std::string spec =
                            value.substr(brace, close - brace + 1U);
                        spec += '#';
                        spec += parts.size() > 1U ? parts[1] : std::string{};
                        spec += '#';
                        if (parts.size() > 3U && !parts[3].empty()) {
                            spec += (file_in(directory, parts[3])).string();
                        }
                        project.type_libraries.push_back(std::move(spec));
                    }
                } else if (key == "resfile32") {
                    if (value.size() >= 2U && value.front() == '"' &&
                        value.back() == '"') {
                        value = value.substr(1, value.size() - 2U);
                    }
                    project.resource_file =
                        (file_in(directory, value)).string();
                } else if (key == "startup") {
                    if (!value.empty() && value.front() == '"') {
                        value = value.substr(
                            1, value.size() >= 2 ? value.size() - 2 : 0);
                    }
                    startup_sub_main =
                        lowered(value) == "sub main" || value.empty();
                    if (!startup_sub_main && lowered(value) != "(none)") {
                        project.startup_form = value;
                    }
                }
            }
        } else if (extension == ".bas") {
            modules.push_back(path);
            module_declared_names.emplace_back();
        } else if (extension == ".cls") {
            classes.emplace_back(std::string{}, path);
        } else {
            return fail("unsupported file type: " + path.string());
        }
    }

    bool has_main = false;
    std::vector<std::string> module_texts;
    std::vector<std::string> module_names;
    for (std::size_t index = 0; index < modules.size(); ++index) {
        const auto& module_path = modules[index];
        std::string text;
        if (!read_file(module_path, text)) {
            return fail("cannot read module: " + module_path.string());
        }
        std::string name = strip_file_header(text, /*keep_vb_name=*/true);
        if (name.empty()) {
            name = module_declared_names[index];
        }
        if (name.empty()) {
            name = module_path.stem().string();
        }
        has_main = has_main || declares_sub_main(text);
        module_texts.push_back(std::move(text));
        module_names.push_back(std::move(name));
    }
    std::vector<std::string> class_texts;
    for (std::size_t index = 0; index < classes.size();) {
        const auto& [declared_name, class_path] = classes[index];
        std::string text;
        if (!read_file(class_path, text)) {
            // The Win_Dialogs classes are supplied by WFC itself (over its
            // native dialogs) when the project's copy is not at hand.
            const std::string lowered_name = lowered(declared_name);
            if (lowered_name == "colordialog" || lowered_name == "fontdialog" ||
                lowered_name == "openfiledialog" ||
                lowered_name == "savefiledialog") {
                classes.erase(classes.begin() +
                              static_cast<std::ptrdiff_t>(index));
                continue;
            }
            return fail("cannot read class: " + class_path.string());
        }
        class_texts.push_back(std::move(text));
        ++index;
    }
    // Modules keep separate namespaces and one merged Option header.
    std::vector<bool> explicit_modules;
    std::vector<bool> text_modules;
    project.module_source =
        detail::link_modules(module_texts, module_names, class_texts,
                             explicit_modules, text_modules);
    project.per_module_option_compare = modules.size() >= 2U;
    project.per_module_option_explicit = modules.size() >= 2U;
    for (std::size_t index = 0; index < modules.size(); ++index) {
        project.module_spans.push_back(LoadedProject::ModuleSpan{
            modules[index].string(), static_cast<std::size_t>(std::count(
                                         project.module_source.begin(),
                                         project.module_source.end(), '\n')) +
                                         1U});
        const auto range_begin = project.module_source.size();
        project.module_source += module_texts[index];
        if (explicit_modules[index]) {
            project.option_explicit_ranges.emplace_back(
                range_begin, project.module_source.size());
        }
        if (text_modules[index]) {
            const auto lines_before = static_cast<std::size_t>(
                std::count(project.module_source.begin(),
                           project.module_source.begin() +
                               static_cast<std::ptrdiff_t>(range_begin),
                           '\n'));
            const auto lines_after = static_cast<std::size_t>(
                std::count(project.module_source.begin(),
                           project.module_source.end(), '\n'));
            project.option_compare_text_ranges.emplace_back(
                range_begin, project.module_source.size());
            project.option_compare_text_lines.emplace_back(lines_before + 1U,
                                                           lines_after + 1U);
        }
        project.module_source += "\n";
    }
    std::size_t class_index = 0;
    for (const auto& [declared_name, class_path] : classes) {
        std::string text = std::move(class_texts[class_index++]);
        std::string name = strip_file_header(text);
        if (!declared_name.empty()) {
            name = declared_name;
        }
        if (name.empty()) {
            name = class_path.stem().string();
        }
        project.class_names.push_back(std::move(name));
        project.class_sources.push_back(std::move(text));
        project.class_files.push_back(class_path.string());
        project.class_form_texts.emplace_back();
        project.class_form_directories.emplace_back();
    }
    for (const auto& form_path : form_files) {
        std::string form_text;
        if (!read_file(form_path, form_text)) {
            return fail("cannot read form: " + form_path.string());
        }
        const auto parsed = ui::parse_frm(form_text);
        if (!parsed.ok) {
            return fail(form_path.string() + ":" +
                        std::to_string(parsed.error_line) + ": " +
                        parsed.error);
        }
        const auto size_of = [&](const char* client, const char* outer) {
            const auto* property = parsed.root.find(client);
            if (property == nullptr) {
                property = parsed.root.find(outer);
            }
            return property == nullptr ? 0.0
                                       : std::atof(property->value.c_str());
        };
        project.largest_form_width = std::max(project.largest_form_width,
                                              size_of("ClientWidth", "Width"));
        project.largest_form_height = std::max(
            project.largest_form_height, size_of("ClientHeight", "Height"));
        std::string code = parsed.code;
        static_cast<void>(strip_file_header(code));
        if (parsed.root.type == "VB.UserControl") {
            name_user_control_me(code);
        }
        project.class_names.push_back(parsed.name);
        project.class_sources.push_back(std::move(code));
        for (const auto& library : parsed.objects) {
            const std::string spec = library + "#";
            if (std::find(project.type_libraries.begin(),
                          project.type_libraries.end(),
                          spec) == project.type_libraries.end()) {
                project.type_libraries.push_back(spec);
            }
        }
        project.class_files.push_back(form_path.string());
        project.class_form_texts.push_back(std::move(form_text));
        const auto parent = form_path.has_parent_path()
                                ? form_path.parent_path()
                                : std::filesystem::path(".");
        project.class_form_directories.push_back(parent.string());
    }
    if (startup_sub_main && has_main) {
        project.module_source += "Call Main\n";
    }
    if (project.module_source.empty() && form_files.empty() &&
        project.class_names.empty()) {
        return fail("project has no standard module to run");
    }
    project.ok = true;
    return project;
}

}  // namespace wfc
