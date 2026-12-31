#include "elf_file.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <iterator>

#include "wfc/version.hpp"

namespace wfc::elf {
namespace {

constexpr std::string_view kMarkerName = "wfc-runtime-version";

// "<name>=<version>;" as one constant of the program, made here so that no
// other place of the file has the name followed by `=`.
constexpr auto kMarker = [] {
    std::array<char, kMarkerName.size() + version.size() + 3U> text{};
    std::size_t at = 0;
    for (const char c : kMarkerName) {
        text[at++] = c;
    }
    text[at++] = '=';
    for (const char c : version) {
        text[at++] = c;
    }
    text[at] = ';';
    return text;
}();

[[nodiscard]] std::string find_version(const std::string& bytes) {
    std::size_t at = 0;
    while ((at = bytes.find(kMarkerName, at)) != std::string::npos) {
        at += kMarkerName.size();
        if (at >= bytes.size() || bytes[at] != '=') {
            continue;
        }
        const auto end = bytes.find(';', at);
        if (end != std::string::npos && end - at <= 32U) {
            return bytes.substr(at + 1U, end - at - 1U);
        }
    }
    return {};
}

}  // namespace

FileInfo read(const std::filesystem::path& file) {
    FileInfo info;
    std::ifstream stream(file, std::ios::binary);
    std::array<char, 20> header{};
    stream.read(header.data(), static_cast<std::streamsize>(header.size()));
    const auto byte = [&header](const std::size_t at) {
        return static_cast<unsigned char>(header[at]);
    };
    // 0x7F "ELF", 64 bits, little endian.
    if (!stream.good() || byte(0) != 0x7FU || header[1] != 'E' ||
        header[2] != 'L' || header[3] != 'F' || byte(4) != 2U ||
        byte(5) != 1U) {
        return info;
    }
    info.ok = true;
    const unsigned machine = byte(18) | (byte(19) << 8U);
    info.machine = machine == 62U ? "x64" : machine == 183U ? "arm64" : "";
    stream.seekg(0);
    const std::string bytes((std::istreambuf_iterator<char>(stream)),
                            std::istreambuf_iterator<char>());
    info.version = find_version(bytes);
    return info;
}

void keep_version_marker() {
    // A volatile read: the linker must not drop the constant.
    static_cast<void>(*const_cast<const volatile char*>(kMarker.data()));
}

}  // namespace wfc::elf
