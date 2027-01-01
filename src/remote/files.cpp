#include "files.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <iterator>
#include <sstream>

namespace wfc::remote {

namespace fs = std::filesystem;

namespace {

std::string lowered(std::string_view text) {
    std::string result(text);
    std::transform(result.begin(), result.end(), result.begin(),
                   [](const unsigned char ch) {
                       return static_cast<char>(std::tolower(ch));
                   });
    return result;
}

std::string trimmed(const std::string_view text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = text.find_last_not_of(" \t\r\n");
    return std::string(text.substr(first, last - first + 1U));
}

bool valid_utf8(const std::string_view text) {
    std::size_t follow = 0;
    for (const char ch : text) {
        const auto byte = static_cast<unsigned char>(ch);
        if (follow > 0) {
            if ((byte & 0xC0U) != 0x80U) {
                return false;
            }
            --follow;
        } else if (byte >= 0xF0U && byte < 0xF5U) {
            follow = 3;
        } else if (byte >= 0xE0U && byte < 0xF0U) {
            follow = 2;
        } else if (byte >= 0xC2U && byte < 0xE0U) {
            follow = 1;
        } else if (byte >= 0x80U) {
            return false;
        }
    }
    return follow == 0;
}

// Names Windows gives to devices, with any extension ("nul.txt").
bool device_name(const std::string_view part) {
    const auto stem = lowered(trimmed(part.substr(0, part.find('.'))));
    if (stem == "con" || stem == "prn" || stem == "aux" || stem == "nul" ||
        stem == "conin$" || stem == "conout$") {
        return true;
    }
    if (stem.rfind("com", 0) != 0 && stem.rfind("lpt", 0) != 0) {
        return false;
    }
    const auto number = stem.substr(3);
    return (number.size() == 1U && number[0] >= '0' && number[0] <= '9') ||
           number == "\xC2\xB9" || number == "\xC2\xB2" || number == "\xC2\xB3";
}

// The text of a project or form as UTF-8. Visual Basic 6 writes the ANSI code
// page: bytes that are not UTF-8 are read as Latin-1.
std::string read_text(const fs::path& path) {
    std::ifstream stream(path, std::ios::binary);
    std::string text{std::istreambuf_iterator<char>(stream),
                     std::istreambuf_iterator<char>()};
    if (valid_utf8(text)) {
        return text;
    }
    std::string converted;
    for (const char ch : text) {
        const auto byte = static_cast<unsigned char>(ch);
        if (byte < 0x80U) {
            converted += ch;
        } else {
            converted += static_cast<char>(0xC0U | (byte >> 6U));
            converted += static_cast<char>(0x80U | (byte & 0x3FU));
        }
    }
    return converted;
}

// The file `path` names. A project made on Windows need not spell its files
// as a case-sensitive file system has them, so other spellings are tried.
std::optional<fs::path> find_file(const fs::path& path) {
    std::error_code error;
    if (fs::exists(path, error)) {
        return path;
    }
    if (!path.has_parent_path() || path.parent_path() == path) {
        return std::nullopt;
    }
    const auto folder = find_file(path.parent_path());
    if (!folder.has_value()) {
        return std::nullopt;
    }
    const auto wanted = lowered(wire_text(path.filename()));
    for (fs::directory_iterator it(*folder, error), none; !error && it != none;
         it.increment(error)) {
        if (lowered(wire_text(it->path().filename())) == wanted) {
            return it->path();
        }
    }
    return std::nullopt;
}

fs::path full_path(const fs::path& path) {
    std::error_code error;
    const auto full = fs::absolute(path, error);
    return (error ? path : full).lexically_normal();
}

// The member files a project file names, as it spells them.
std::vector<std::string> members_of(const std::string& project) {
    std::vector<std::string> members;
    std::istringstream stream(project);
    std::string line;
    while (std::getline(stream, line)) {
        const auto equals = line.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        const auto key = lowered(trimmed(line.substr(0, equals)));
        auto value = trimmed(line.substr(equals + 1U));
        if (key == "module" || key == "class") {
            const auto semicolon = value.find(';');
            if (semicolon == std::string::npos) {
                continue;
            }
            value = trimmed(value.substr(semicolon + 1U));
        } else if (key != "form" && key != "usercontrol" &&
                   key != "userdocument" && key != "propertypage" &&
                   key != "designer" && key != "resfile32" &&
                   key != "relateddoc" && key != "wfcuiscript") {
            continue;
        }
        if (value.size() >= 2U && value.front() == '"' && value.back() == '"') {
            value = value.substr(1U, value.size() - 2U);
        }
        if (!value.empty()) {
            std::replace(value.begin(), value.end(), '\\', '/');
            members.push_back(std::move(value));
        }
    }
    return members;
}

// The files a form keeps its pictures in: `Picture = "Form1.frx":0000`.
std::vector<std::string> binaries_of(const std::string& form) {
    std::vector<std::string> names;
    std::size_t at = 0;
    while ((at = form.find("\":", at)) != std::string::npos) {
        const auto start =
            at == 0U ? std::string::npos : form.rfind('"', at - 1U);
        if (start != std::string::npos) {
            auto name = form.substr(start + 1U, at - start - 1U);
            const auto dot = name.rfind('.');
            const auto extension =
                dot == std::string::npos ? "" : lowered(name.substr(dot));
            const bool binary = extension == ".frx" || extension == ".ctx" ||
                                extension == ".pgx" || extension == ".dox" ||
                                extension == ".dsx";
            if (binary && name.find('\n') == std::string::npos) {
                std::replace(name.begin(), name.end(), '\\', '/');
                if (std::find(names.begin(), names.end(), name) ==
                    names.end()) {
                    names.push_back(std::move(name));
                }
            }
        }
        at += 2U;
    }
    return names;
}

// A file to send: where it is and the absolute path it is named by, which
// can differ in case.
struct Found final {
    fs::path file;
    fs::path named;
};

// The folder that holds both; empty when there is none (two drives).
fs::path common_folder(const fs::path& a, const fs::path& b) {
    fs::path common;
    auto left = a.begin();
    auto right = b.begin();
    while (left != a.end() && right != b.end() && *left == *right) {
        common /= *left++;
        ++right;
    }
    return common.has_root_directory() ? common : fs::path{};
}

}  // namespace

std::string wire_text(const fs::path& path) {
    const auto text = path.generic_u8string();
    return {text.begin(), text.end()};
}

fs::path wire_path(const std::string& text) {
    return fs::path(std::u8string(text.begin(), text.end()));
}

bool safe_name(const std::string_view name) {
    if (name.empty() || name.size() > 200U || !valid_utf8(name)) {
        return false;
    }
    std::size_t at = 0;
    while (at <= name.size()) {
        const auto end = std::min(name.find('/', at), name.size());
        const auto part = name.substr(at, end - at);
        at = end + 1U;
        const bool plain =
            std::none_of(part.begin(), part.end(), [](const char ch) {
                return static_cast<unsigned char>(ch) < 0x20U || ch == 0x7F ||
                       std::string_view("\\:*?\"<>|").find(ch) !=
                           std::string_view::npos;
            });
        // Windows drops dots and spaces at the end: "..." and ".. " are "..".
        if (part.empty() || !plain || part.back() == '.' ||
            part.back() == ' ' || device_name(part)) {
            return false;
        }
    }
    return true;
}

std::string encode_base64(const std::string_view data) {
    constexpr std::string_view kDigits =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string text;
    text.reserve((data.size() + 2U) / 3U * 4U);
    for (std::size_t i = 0; i < data.size(); i += 3U) {
        const auto left = std::min<std::size_t>(3U, data.size() - i);
        unsigned long bits = 0;
        for (std::size_t k = 0; k < 3U; ++k) {
            bits = (bits << 8U) |
                   (k < left ? static_cast<unsigned char>(data[i + k]) : 0U);
        }
        for (std::size_t k = 0; k < 4U; ++k) {
            text += k <= left ? kDigits[(bits >> (18U - 6U * k)) & 0x3FU] : '=';
        }
    }
    return text;
}

std::optional<std::string> decode_base64(const std::string_view text) {
    if (text.size() % 4U != 0U) {
        return std::nullopt;
    }
    std::string data;
    data.reserve(text.size() / 4U * 3U);
    unsigned long bits = 0;
    std::size_t padding = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char ch = text[i];
        unsigned long digit = 0;
        if (ch == '=' && i + 2U >= text.size()) {
            ++padding;
        } else if (padding > 0U) {
            return std::nullopt;
        } else if (ch >= 'A' && ch <= 'Z') {
            digit = static_cast<unsigned long>(ch - 'A');
        } else if (ch >= 'a' && ch <= 'z') {
            digit = static_cast<unsigned long>(ch - 'a') + 26U;
        } else if (ch >= '0' && ch <= '9') {
            digit = static_cast<unsigned long>(ch - '0') + 52U;
        } else if (ch == '+') {
            digit = 62U;
        } else if (ch == '/') {
            digit = 63U;
        } else {
            return std::nullopt;
        }
        bits = (bits << 6U) | digit;
        if (i % 4U == 3U) {
            for (std::size_t k = 0; k < 3U - padding; ++k) {
                data += static_cast<char>((bits >> (16U - 8U * k)) & 0xFFU);
            }
            bits = 0;
        }
    }
    return data;
}

bool project_files(const std::vector<fs::path>& programs,
                   const std::vector<std::string>& more, ProjectFiles& result,
                   std::string& problem) {
    std::vector<Found> found;
    const auto add = [&](const fs::path& named) {
        const auto file = find_file(named);
        std::error_code error;
        if (!file.has_value() || !fs::is_regular_file(*file, error)) {
            result.missing.push_back(wire_text(named));
            return false;
        }
        const bool known =
            std::any_of(found.begin(), found.end(),
                        [&](const Found& item) { return item.file == *file; });
        if (!known) {
            found.push_back({*file, named});
        }
        return true;
    };
    std::vector<fs::path> named_programs;
    for (const auto& program : programs) {
        const auto path = full_path(program);
        const auto directory = path.parent_path();
        if (!add(path)) {
            problem = "cannot open '" + program.string() + "'";
            return false;
        }
        named_programs.push_back(path);
        if (lowered(wire_text(path.extension())) != ".vbp") {
            continue;
        }
        for (const auto& member : members_of(read_text(path))) {
            const auto file =
                (directory / wire_path(member)).lexically_normal();
            if (!add(file)) {
                continue;
            }
            for (const auto& name :
                 binaries_of(read_text(find_file(file).value_or(file)))) {
                add((file.parent_path() / wire_path(name)).lexically_normal());
            }
        }
    }
    const auto folder = named_programs.front().parent_path();
    for (const auto& item : more) {
        const auto path = full_path(folder / fs::path(item)).lexically_normal();
        std::error_code error;
        if (!fs::is_directory(path, error)) {
            if (!add(path)) {
                problem = "cannot open '" + item + "'";
                return false;
            }
            continue;
        }
        for (fs::recursive_directory_iterator it(path, error), none;
             !error && it != none; it.increment(error)) {
            if (it->path().filename() == ".git") {
                it.disable_recursion_pending();
            } else if (it->is_regular_file(error)) {
                add(it->path().lexically_normal());
            }
        }
    }

    result.root = folder;
    for (const auto& item : found) {
        result.root = common_folder(result.root, item.named.parent_path());
        if (result.root.empty()) {
            problem = "'" + item.named.string() +
                      "' is on another drive than the project";
            return false;
        }
    }
    for (const auto& item : found) {
        auto name = wire_text(item.named.lexically_relative(result.root));
        if (!safe_name(name)) {
            problem = "the name '" + name +
                      "' cannot be used on every system; rename the file";
            return false;
        }
        result.files.push_back({item.file, std::move(name)});
    }
    for (const auto& program : named_programs) {
        result.programs.push_back(
            wire_text(program.lexically_relative(result.root)));
    }
    return true;
}

SourceMap::SourceMap(fs::path root, std::vector<ProjectFile> files)
    : root_(std::move(root)), files_(std::move(files)) {}

std::string SourceMap::to_wire(const std::string& local) const {
    const auto path = wire_path(local).lexically_normal();
    if (root_.empty() || !path.is_absolute()) {
        return local;
    }
    std::error_code error;
    for (const auto& file : files_) {
        if (file.path == path || fs::equivalent(file.path, path, error)) {
            return file.name;
        }
    }
    const auto relative = path.lexically_relative(root_);
    return relative.empty() ? local : wire_text(relative);
}

std::string SourceMap::to_local(const std::string& name) const {
    const auto path = wire_path(name);
    // An absolute path of either system is no name of a project file.
    if (root_.empty() || path.is_absolute() || path.has_root_directory() ||
        (name.size() > 1U && name[1] == ':')) {
        return name;
    }
    const auto wanted = lowered(name);
    for (const auto& file : files_) {
        if (lowered(file.name) == wanted) {
            const auto text = file.path.u8string();
            return {text.begin(), text.end()};
        }
    }
    const auto text =
        (root_ / path).lexically_normal().make_preferred().u8string();
    return {text.begin(), text.end()};
}

}  // namespace wfc::remote
