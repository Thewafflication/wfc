#include "pe_file.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <initializer_list>
#include <tuple>

namespace wfc::pe {
namespace {

// Reads parts of the file; a read past its end fails.
class Bytes final {
public:
    explicit Bytes(const std::filesystem::path& file)
        : stream_(file, std::ios::binary) {
        std::error_code error;
        size_ = std::filesystem::file_size(file, error);
        if (error) {
            size_ = 0;
        }
    }

    [[nodiscard]] bool at(const std::uint64_t offset, void* const into,
                          const std::size_t count) {
        if (!stream_.good() || offset > size_ || size_ - offset < count) {
            return false;
        }
        stream_.seekg(static_cast<std::streamoff>(offset));
        stream_.read(static_cast<char*>(into),
                     static_cast<std::streamsize>(count));
        return stream_.good();
    }

    [[nodiscard]] bool u16(const std::uint64_t offset, std::uint16_t& value) {
        unsigned char bytes[2]{};
        if (!at(offset, bytes, sizeof(bytes))) {
            return false;
        }
        value = static_cast<std::uint16_t>(bytes[0] | (bytes[1] << 8U));
        return true;
    }

    [[nodiscard]] bool u32(const std::uint64_t offset, std::uint32_t& value) {
        unsigned char bytes[4]{};
        if (!at(offset, bytes, sizeof(bytes))) {
            return false;
        }
        value = static_cast<std::uint32_t>(bytes[0]) |
                (static_cast<std::uint32_t>(bytes[1]) << 8U) |
                (static_cast<std::uint32_t>(bytes[2]) << 16U) |
                (static_cast<std::uint32_t>(bytes[3]) << 24U);
        return true;
    }

    // A NUL-terminated name of at most 260 characters.
    [[nodiscard]] std::string text(const std::uint64_t offset) {
        std::string result;
        for (std::uint64_t i = 0; i < 260U; ++i) {
            char c = 0;
            if (!at(offset + i, &c, 1U) || c == '\0') {
                break;
            }
            result.push_back(
                static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
        }
        return result;
    }

private:
    std::ifstream stream_;
    std::uint64_t size_{};
};

struct Section final {
    std::uint32_t address{};  // VirtualAddress
    std::uint32_t size{};     // the larger of VirtualSize and SizeOfRawData
    std::uint32_t raw{};      // PointerToRawData
};

}  // namespace

FileInfo read(const std::filesystem::path& file) {
    FileInfo info;
    Bytes bytes(file);
    std::uint16_t mz = 0;
    std::uint32_t pe = 0;
    std::uint32_t signature = 0;
    if (!bytes.u16(0, mz) || mz != 0x5A4DU || !bytes.u32(0x3C, pe) ||
        !bytes.u32(pe, signature) || signature != 0x00004550U) {
        return info;
    }
    const std::uint64_t header = pe + 4ULL;
    std::uint16_t sections = 0;
    std::uint16_t optional_size = 0;
    std::uint16_t magic = 0;
    if (!bytes.u16(header, info.machine) || !bytes.u16(header + 2U, sections) ||
        !bytes.u16(header + 16U, optional_size) ||
        !bytes.u16(header + 20U, magic)) {
        return info;
    }
    info.ok = true;
    const std::uint64_t optional = header + 20U;
    // The data directories: after 96 bytes of PE32, 112 of PE32+.
    const std::uint32_t directory_start = magic == 0x20BU ? 112U : 96U;
    const std::uint64_t directories = optional + directory_start;
    std::vector<Section> table;
    const std::uint64_t first = optional + optional_size;
    for (std::uint16_t i = 0; i < sections; ++i) {
        const std::uint64_t at = first + i * 40ULL;
        Section section;
        std::uint32_t virtual_size = 0;
        if (!bytes.u32(at + 8U, virtual_size) ||
            !bytes.u32(at + 12U, section.address) ||
            !bytes.u32(at + 16U, section.size) ||
            !bytes.u32(at + 20U, section.raw)) {
            return info;
        }
        section.size = std::max(section.size, virtual_size);
        table.push_back(section);
    }
    const auto offset_of = [&table](const std::uint32_t rva,
                                    std::uint64_t& offset) {
        for (const auto& section : table) {
            if (rva >= section.address &&
                rva - section.address < section.size) {
                offset = section.raw +
                         static_cast<std::uint64_t>(rva - section.address);
                return true;
            }
        }
        return false;
    };
    const auto add = [&info](std::string name) {
        if (!name.empty() && std::find(info.imports.begin(), info.imports.end(),
                                       name) == info.imports.end()) {
            info.imports.push_back(std::move(name));
        }
    };
    // Directory 1: the imports, 20 bytes each, the name's RVA at 12.
    // Directory 13: the delay-loaded ones, 32 bytes each, the name at 4.
    for (const auto& [index, size, name_at] :
         {std::tuple<unsigned, unsigned, unsigned>{1U, 20U, 12U},
          {13U, 32U, 4U}}) {
        std::uint32_t rva = 0;
        std::uint64_t offset = 0;
        if (optional_size < directory_start + 8U * (index + 1U) ||
            !bytes.u32(directories + 8ULL * index, rva) || rva == 0U ||
            !offset_of(rva, offset)) {
            continue;
        }
        for (unsigned n = 0; n < 4096U; ++n) {
            std::uint32_t name = 0;
            std::uint64_t name_offset = 0;
            if (!bytes.u32(
                    offset + static_cast<std::uint64_t>(n) * size + name_at,
                    name) ||
                name == 0U) {
                break;
            }
            if (offset_of(name, name_offset)) {
                add(bytes.text(name_offset));
            }
        }
    }
    return info;
}

std::string machine_name(const std::uint16_t machine) {
    switch (machine) {
        case 0x014CU:
            return "x86";
        case 0x8664U:
            return "x64";
        case 0xAA64U:
            return "arm64";
        default:
            return {};
    }
}

}  // namespace wfc::pe
