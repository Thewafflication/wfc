// The files of a project on their way to another machine (ADR-0017): which
// ones a project needs, their names there, and what a name may look like.
#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace wfc::remote {

// A path as UTF-8 with forward slashes, as messages carry it, and back.
[[nodiscard]] std::string wire_text(const std::filesystem::path& path);
[[nodiscard]] std::filesystem::path wire_path(const std::string& text);

// Whether `name` may be written below the private folder: a relative path
// with forward slashes that means the same on Windows and on POSIX systems,
// without `..`, drive letters, streams or device names.
[[nodiscard]] bool safe_name(std::string_view name);

[[nodiscard]] std::string encode_base64(std::string_view data);
[[nodiscard]] std::optional<std::string> decode_base64(std::string_view text);

struct ProjectFile final {
    std::filesystem::path path;  // here, absolute
    std::string name;            // there, relative to the root
};

struct ProjectFiles final {
    // The folder that holds every file; names are relative to it.
    std::filesystem::path root;
    std::vector<ProjectFile> files;
    // The names of the programs, in the order they were given.
    std::vector<std::string> programs;
    // Members of the project that are not here (the other side reports the
    // ones that matter).
    std::vector<std::string> missing;
};

// The files of `programs` (a .vbp, or .bas and .cls files): the members of a
// project with their .frx (.ctx, ...) files and its resource file, and the
// files and folders of `more`, which are relative to the project's folder.
// False with `problem` set.
[[nodiscard]] bool project_files(
    const std::vector<std::filesystem::path>& programs,
    const std::vector<std::string>& more, ProjectFiles& result,
    std::string& problem);

// Paths of source files between the two sides.
class SourceMap final {
public:
    SourceMap() = default;
    // `root` is the local folder that names are relative to.
    SourceMap(std::filesystem::path root, std::vector<ProjectFile> files);

    [[nodiscard]] std::string to_wire(const std::string& local) const;
    [[nodiscard]] std::string to_local(const std::string& name) const;

private:
    std::filesystem::path root_;
    std::vector<ProjectFile> files_;
};

}  // namespace wfc::remote
