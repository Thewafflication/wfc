// AppImages (ADR-0016): one file that holds a Linux program, its icon and its
// desktop entry in a SquashFS picture behind the AppImage runtime. Nothing
// but that runtime comes from outside; the picture is written here, on every
// system `wfc build` runs on. Internal to WFC; not part of the public API.

#ifndef WFC_APPIMAGE_HPP
#define WFC_APPIMAGE_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace wfc::appimage {

// A file, folder or symbolic link of a SquashFS picture. Folders come before
// what is in them; `path` is relative, with `/`.
struct Entry {
    enum class Kind { folder, file, link };
    Kind kind{Kind::file};
    std::string path;
    std::string content;  // the bytes of a file, the target of a link
    bool executable{false};
};

// A SquashFS 4.0 picture whose blocks are stored, not compressed; every file
// belongs to root and has the time 0, so equal input gives equal bytes.
[[nodiscard]] std::string squashfs(const std::vector<Entry>& entries);

// The largest image of an .ico file as a PNG file; empty when it has none
// that can be read.
[[nodiscard]] std::string icon_png(const std::string& ico);

struct Program {
    std::string file;      // the ELF program's bytes
    std::string name;      // its file name: "Setup"
    std::string title;     // the name menus show
    std::string icon;      // a PNG file; empty for a plain one
    bool terminal{false};  // a text program: it runs in a terminal
};

// The desktop entry of a program (freedesktop.org).
[[nodiscard]] std::string desktop_entry(const Program& program);

// The AppImage: the runtime's bytes and the picture.
[[nodiscard]] std::string make(const std::string& runtime,
                               const Program& program);

// The SHA-256 of `bytes` in lower-case hexadecimal digits.
[[nodiscard]] std::string sha256(const std::string& bytes);

// The AppImage runtime WFC was tested with, by architecture ("x64" or
// "arm64"): its official file and that file's SHA-256.
struct RuntimePin {
    const char* architecture;
    const char* url;
    const char* sha256;
};
[[nodiscard]] const RuntimePin* runtime_pin(const std::string& architecture);

}  // namespace wfc::appimage

#endif
