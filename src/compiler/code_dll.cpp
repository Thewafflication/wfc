#include "code_dll.hpp"

#include <cstring>

namespace wfc::compiler {

namespace {

constexpr std::uint32_t kFileAlignment = 0x200;
constexpr std::uint32_t kSectionAlignment = 0x1000;
constexpr std::uint32_t kHeadersSize = 0x200;
constexpr std::uint32_t kPeOffset = 0x40;

std::uint32_t align(const std::uint32_t value, const std::uint32_t to) {
    return (value + to - 1U) & ~(to - 1U);
}

void put16(std::string& out, const std::size_t at, const std::uint16_t value) {
    std::memcpy(out.data() + at, &value, sizeof(value));
}

void put32(std::string& out, const std::size_t at, const std::uint32_t value) {
    std::memcpy(out.data() + at, &value, sizeof(value));
}

void put64(std::string& out, const std::size_t at, const std::uint64_t value) {
    std::memcpy(out.data() + at, &value, sizeof(value));
}

void append32(std::string& out, const std::uint32_t value) {
    out.append(reinterpret_cast<const char*>(&value), sizeof(value));
}

void pad4(std::string& out) {
    while (out.size() % 4U != 0U) {
        out.push_back('\0');
    }
}

}  // namespace

std::string write_code_dll(const NativeImage& image, const PdbIdentity* pdb) {
    const bool arm64 = image.architecture == Architecture::arm64;
    const bool x86 = image.architecture == Architecture::x86;
    // PE32+ for x64 and ARM64, PE32 for x86.
    const bool x64 = image.architecture == Architecture::x64 || arm64;
    // The section: the image, the exception directory (x64: begin, end,
    // unwind info; ARM64: begin, .xdata; x86 unwinds by the EBP chain), the
    // debug directory.
    std::string section(image.bytes.begin(), image.bytes.end());
    pad4(section);
    const auto exception_at = static_cast<std::uint32_t>(section.size());
    const int fields = arm64 ? 2 : 3;
    for (std::size_t i = 0; !x86 && i < image.unwind_count; ++i) {
        const auto* entry = image.bytes.data() + image.unwind_table +
                            4U * static_cast<std::size_t>(fields) * i;
        for (int field = 0; field < fields; ++field) {
            std::uint32_t value = 0;
            std::memcpy(&value, entry + 4 * field, sizeof(value));
            append32(section, value + kCodeDllImageRva);
        }
    }
    const auto exception_size =
        static_cast<std::uint32_t>(section.size()) - exception_at;
    std::uint32_t debug_at = 0;
    if (pdb != nullptr) {
        pad4(section);
        debug_at = static_cast<std::uint32_t>(section.size());
        section.append(28U, '\0');  // IMAGE_DEBUG_DIRECTORY
        const auto record_at = static_cast<std::uint32_t>(section.size());
        section += "RSDS";
        section.append(reinterpret_cast<const char*>(pdb->guid.data()),
                       pdb->guid.size());
        append32(section, pdb->age);
        section += pdb->path;
        section.push_back('\0');
        const auto record_size =
            static_cast<std::uint32_t>(section.size()) - record_at;
        put32(section, debug_at + 12U, 2U);  // IMAGE_DEBUG_TYPE_CODEVIEW
        put32(section, debug_at + 16U, record_size);
        put32(section, debug_at + 20U, kCodeDllImageRva + record_at);
        put32(section, debug_at + 24U, kHeadersSize + record_at);
    }
    const auto virtual_size = static_cast<std::uint32_t>(section.size());
    const auto raw_size = align(virtual_size, kFileAlignment);
    section.resize(raw_size, '\0');

    std::string out(kHeadersSize, '\0');
    // DOS header: `MZ` and where the PE header is.
    out[0] = 'M';
    out[1] = 'Z';
    put32(out, 0x3C, kPeOffset);
    // PE signature and file header.
    out[kPeOffset] = 'P';
    out[kPeOffset + 1U] = 'E';
    const std::size_t file = kPeOffset + 4U;
    const std::uint16_t optional_size = x64 ? 240 : 224;
    put16(out, file + 0,
          arm64 ? 0xAA64
          : x64 ? 0x8664
                : 0x014C);    // ARM64, AMD64, I386
    put16(out, file + 2, 1);  // one section
    put16(out, file + 16, optional_size);
    // EXECUTABLE_IMAGE | DLL, and LARGE_ADDRESS_AWARE (x64) or 32BIT_MACHINE.
    put16(out, file + 18, x64 ? 0x2022 : 0x2102);
    // The optional header: PE32+ (x64) or PE32 (x86).
    const std::size_t optional = file + 20U;
    put16(out, optional + 0, x64 ? 0x20B : 0x10B);
    out[optional + 2] = 14;                       // linker version
    put32(out, optional + 4, raw_size);           // SizeOfCode
    put32(out, optional + 16, 0);                 // no entry point
    put32(out, optional + 20, kCodeDllImageRva);  // BaseOfCode
    if (x64) {
        put64(out, optional + 24, 0x180000000ULL);  // ImageBase
    } else {
        put32(out, optional + 24, kCodeDllImageRva);  // BaseOfData
        put32(out, optional + 28, 0x10000000U);       // ImageBase
    }
    put32(out, optional + 32, kSectionAlignment);
    put32(out, optional + 36, kFileAlignment);
    put16(out, optional + 40, 6);  // OS version 6.0
    put16(out, optional + 48, 6);  // subsystem version 6.0
    put32(out, optional + 56,
          kCodeDllImageRva + align(virtual_size, kSectionAlignment));
    put32(out, optional + 60, kHeadersSize);
    put16(out, optional + 68, 2);  // IMAGE_SUBSYSTEM_WINDOWS_GUI
    // DYNAMIC_BASE | NX_COMPAT (and HIGH_ENTROPY_VA on x64): position-
    // independent code with nothing to relocate; no GUARD_CF.
    put16(out, optional + 70, x64 ? 0x0160 : 0x0140);
    std::size_t directories = 0;
    if (x64) {
        put64(out, optional + 72, 0x100000);  // stack reserve
        put64(out, optional + 80, 0x1000);    // stack commit
        put64(out, optional + 88, 0x100000);  // heap reserve
        put64(out, optional + 96, 0x1000);    // heap commit
        put32(out, optional + 108, 16);       // data directories
        directories = optional + 112U;
    } else {
        put32(out, optional + 72, 0x100000);
        put32(out, optional + 76, 0x1000);
        put32(out, optional + 80, 0x100000);
        put32(out, optional + 84, 0x1000);
        put32(out, optional + 92, 16);
        directories = optional + 96U;
    }
    if (exception_size != 0U) {
        put32(out, directories + 3U * 8U, kCodeDllImageRva + exception_at);
        put32(out, directories + 3U * 8U + 4U, exception_size);
    }
    if (pdb != nullptr) {
        put32(out, directories + 6U * 8U, kCodeDllImageRva + debug_at);
        put32(out, directories + 6U * 8U + 4U, 28U);
    }
    // The section header.
    const std::size_t header = optional + optional_size;
    std::memcpy(out.data() + header, ".wfc", 4);
    put32(out, header + 8, virtual_size);
    put32(out, header + 12, kCodeDllImageRva);
    put32(out, header + 16, raw_size);
    put32(out, header + 20, kHeadersSize);
    // CODE | INITIALIZED_DATA | EXECUTE | READ | WRITE: the loader fills the
    // entry table at the image's start.
    put32(out, header + 36, 0xE0000060U);
    return out + section;
}

}  // namespace wfc::compiler
