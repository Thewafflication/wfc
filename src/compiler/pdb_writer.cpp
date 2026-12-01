#include "pdb_writer.hpp"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <map>
#include <random>
#include <stdexcept>
#include <vector>

namespace wfc::compiler {

namespace {

constexpr std::uint32_t kBlockSize = 4096;
constexpr std::uint16_t kNoStream = 0xFFFF;

// Stream numbers of the PDB.
enum Stream : std::uint16_t {
    kOldDirectory = 0,
    kInfo = 1,
    kTpi = 2,
    kDbi = 3,
    kIpi = 4,
    kNames = 5,
    kGlobals = 6,
    kPublics = 7,
    kSymbols = 8,
    kModule = 9,
    kSectionHeaders = 10,
    kLinker = 11,
    kStreamCount = 12
};

class Buffer final {
public:
    void u8(const std::uint8_t value) {
        bytes_.push_back(static_cast<char>(value));
    }
    void u16(const std::uint16_t value) { raw(&value, sizeof(value)); }
    void u32(const std::uint32_t value) { raw(&value, sizeof(value)); }
    void raw(const void* data, const std::size_t size) {
        bytes_.append(static_cast<const char*>(data), size);
    }
    void text(const std::string& value) {
        bytes_ += value;
        bytes_.push_back('\0');
    }
    void align(const std::size_t to) {
        while (bytes_.size() % to != 0U) {
            bytes_.push_back('\0');
        }
    }
    void put32(const std::size_t at, const std::uint32_t value) {
        std::memcpy(bytes_.data() + at, &value, sizeof(value));
    }
    void put16(const std::size_t at, const std::uint16_t value) {
        std::memcpy(bytes_.data() + at, &value, sizeof(value));
    }
    [[nodiscard]] std::size_t size() const { return bytes_.size(); }
    [[nodiscard]] const std::string& bytes() const { return bytes_; }
    std::string& bytes() { return bytes_; }

private:
    std::string bytes_;
};

// The PDB's string hash (`HashStringV1`, `Hasher::lhashPbCb`).
std::uint32_t hash_v1(const std::string& text) {
    std::uint32_t result = 0;
    const auto size = text.size();
    std::size_t at = 0;
    for (; at + 4U <= size; at += 4U) {
        std::uint32_t value = 0;
        std::memcpy(&value, text.data() + at, 4U);
        result ^= value;
    }
    auto left = size - at;
    if (left >= 2U) {
        std::uint16_t value = 0;
        std::memcpy(&value, text.data() + at, 2U);
        result ^= value;
        at += 2U;
        left -= 2U;
    }
    if (left == 1U) {
        result ^= static_cast<std::uint8_t>(text[at]);
    }
    result |= 0x20202020U;
    result ^= result >> 11U;
    return result ^ (result >> 16U);
}

// The `/names` string table: offsets of the strings, and the stream.
class StringTable final {
public:
    StringTable() { buffer_.push_back('\0'); }

    std::uint32_t add(const std::string& text) {
        const auto found = offsets_.find(text);
        if (found != offsets_.end()) {
            return found->second;
        }
        const auto offset = static_cast<std::uint32_t>(buffer_.size());
        buffer_ += text;
        buffer_.push_back('\0');
        offsets_.emplace(text, offset);
        return offset;
    }

    [[nodiscard]] std::string stream() const {
        Buffer out;
        out.u32(0xEFFEEFFEU);  // signature
        out.u32(1);            // hash version
        // The strings, padded so the hash table after them is aligned.
        std::string strings = buffer_;
        while (strings.size() % 4U != 0U) {
            strings.push_back('\0');
        }
        out.u32(static_cast<std::uint32_t>(strings.size()));
        out.raw(strings.data(), strings.size());
        const auto count = static_cast<std::uint32_t>(offsets_.size());
        const std::uint32_t buckets = std::max<std::uint32_t>(1, count * 2U);
        std::vector<std::uint32_t> table(buckets, 0);
        for (const auto& [text, offset] : offsets_) {
            auto index = hash_v1(text) % buckets;
            while (table[index] != 0U) {
                index = (index + 1U) % buckets;
            }
            table[index] = offset;
        }
        out.u32(buckets);
        for (const auto entry : table) {
            out.u32(entry);
        }
        out.u32(count);
        return out.bytes();
    }

private:
    std::string buffer_;
    std::map<std::string, std::uint32_t> offsets_;
};

// A global symbol hash (GSIHashHeader, the hash records, the bitmap of the
// non-empty buckets and their starts) over symbols of the symbol record
// stream: each is its name and its offset in that stream.
std::string gsi_hash(
    const std::vector<std::pair<std::string, std::uint32_t>>& symbols) {
    constexpr std::uint32_t kBuckets = 4096;  // IPHR_HASH
    std::vector<std::vector<std::uint32_t>> buckets(kBuckets + 1U);
    for (const auto& [name, offset] : symbols) {
        buckets[hash_v1(name) % kBuckets].push_back(offset);
    }
    Buffer records;
    Buffer starts;
    std::vector<std::uint32_t> bitmap((kBuckets + 1U + 31U) / 32U, 0);
    std::uint32_t count = 0;
    for (std::uint32_t bucket = 0; bucket <= kBuckets; ++bucket) {
        if (buckets[bucket].empty()) {
            continue;
        }
        bitmap[bucket / 32U] |= 1U << (bucket % 32U);
        // Each start counts in the 12-byte records of the reader's memory.
        starts.u32(count * 12U);
        for (const auto offset : buckets[bucket]) {
            records.u32(offset + 1U);
            records.u32(1);  // reference count
            ++count;
        }
    }
    Buffer out;
    out.u32(0xFFFFFFFFU);              // version signature
    out.u32(0xEFFE0000U + 19990810U);  // version
    out.u32(static_cast<std::uint32_t>(records.size()));
    out.u32(static_cast<std::uint32_t>(bitmap.size() * 4U + starts.size()));
    out.raw(records.bytes().data(), records.size());
    for (const auto word : bitmap) {
        out.u32(word);
    }
    out.raw(starts.bytes().data(), starts.size());
    return out.bytes();
}

// A symbol record: its length, its kind, the data, padded to 4.
void record(Buffer& out, const std::uint16_t kind, const Buffer& data) {
    Buffer body;
    body.u16(kind);
    body.raw(data.bytes().data(), data.size());
    // The record with its length field is a multiple of four bytes.
    while ((body.size() + 2U) % 4U != 0U) {
        body.u8(0);
    }
    out.u16(static_cast<std::uint16_t>(body.size()));
    out.raw(body.bytes().data(), body.size());
}

// The data of an S_COMPILE3 record: the language (CV_CFL_C 0, CV_CFL_LINK
// 7), AMD64, and WFC as the compiler.
Buffer compile_record(const std::uint32_t language) {
    Buffer data;
    data.u32(language);
    data.u16(0xD0);  // CV_CFL_AMD64
    for (int i = 0; i < 8; ++i) {
        data.u16(i == 0 || i == 4 ? 1 : 0);  // front end and back end 1.0
    }
    data.text("wfc");
    return data;
}

// The MSF container of the streams.
std::string write_msf(const std::vector<std::string>& streams) {
    const auto blocks_of = [](const std::size_t size) {
        return static_cast<std::uint32_t>((size + kBlockSize - 1U) /
                                          kBlockSize);
    };
    // Blocks 0 (super block), 1 and 2 (free block maps); then the streams,
    // the directory and the block map.
    std::uint32_t next = 3;
    std::vector<std::vector<std::uint32_t>> stream_blocks;
    for (const auto& stream : streams) {
        std::vector<std::uint32_t> blocks;
        for (std::uint32_t i = 0; i < blocks_of(stream.size()); ++i) {
            blocks.push_back(next++);
        }
        stream_blocks.push_back(std::move(blocks));
    }
    Buffer directory;
    directory.u32(static_cast<std::uint32_t>(streams.size()));
    for (const auto& stream : streams) {
        directory.u32(static_cast<std::uint32_t>(stream.size()));
    }
    for (const auto& blocks : stream_blocks) {
        for (const auto block : blocks) {
            directory.u32(block);
        }
    }
    std::vector<std::uint32_t> directory_blocks;
    for (std::uint32_t i = 0; i < blocks_of(directory.size()); ++i) {
        directory_blocks.push_back(next++);
    }
    const std::uint32_t block_map = next++;
    const std::uint32_t total = next;
    if (total > kBlockSize * 8U || directory_blocks.size() * 4U > kBlockSize) {
        throw std::runtime_error("the program is too large for its PDB");
    }
    std::string file(static_cast<std::size_t>(total) * kBlockSize, '\0');
    const auto block_at = [&](const std::uint32_t block) {
        return file.data() + static_cast<std::size_t>(block) * kBlockSize;
    };
    static constexpr char kMagic[] =
        "Microsoft C/C++ MSF 7.00\r\n\x1a"
        "DS\0\0";
    std::memcpy(block_at(0), kMagic, 32);
    const std::uint32_t super[] = {
        kBlockSize, 1, total, static_cast<std::uint32_t>(directory.size()), 0,
        block_map};
    std::memcpy(block_at(0) + 32, super, sizeof(super));
    // Free block maps: a set bit is a free block.
    for (const std::uint32_t map : {1U, 2U}) {
        auto* bits = reinterpret_cast<std::uint8_t*>(block_at(map));
        for (std::uint32_t block = total; block < kBlockSize * 8U; ++block) {
            bits[block / 8U] = static_cast<std::uint8_t>(bits[block / 8U] |
                                                         (1U << (block % 8U)));
        }
    }
    for (std::size_t s = 0; s < streams.size(); ++s) {
        for (std::size_t b = 0; b < stream_blocks[s].size(); ++b) {
            const auto from = b * kBlockSize;
            const auto size =
                std::min<std::size_t>(kBlockSize, streams[s].size() - from);
            std::memcpy(block_at(stream_blocks[s][b]), streams[s].data() + from,
                        size);
        }
    }
    for (std::size_t b = 0; b < directory_blocks.size(); ++b) {
        const auto from = b * kBlockSize;
        const auto size =
            std::min<std::size_t>(kBlockSize, directory.size() - from);
        std::memcpy(block_at(directory_blocks[b]),
                    directory.bytes().data() + from, size);
        std::memcpy(block_at(block_map) + 4U * b, &directory_blocks[b], 4U);
    }
    return file;
}

}  // namespace

PdbIdentity new_pdb_identity(const std::string& path) {
    PdbIdentity identity;
    std::random_device device;
    std::mt19937 generator(
        device() ^
        static_cast<std::uint32_t>(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    for (auto& value : identity.guid) {
        value = static_cast<std::uint8_t>(generator());
    }
    identity.age = 1;
    identity.path = path;
    return identity;
}

std::string write_pdb(const NativeImage& image, const PdbIdentity& identity,
                      const PlaceOfLine& place) {
    const std::string dll = write_code_dll(image, &identity);
    if (dll.size() < 0x200U) {
        return {};
    }
    // The DLL's one section header (after the PE header and optional header).
    constexpr std::size_t kSectionHeader = 0x40 + 4 + 20 + 240;
    std::uint32_t section_size = 0;
    std::memcpy(&section_size, dll.data() + kSectionHeader + 8U, 4U);
    std::uint32_t characteristics = 0;
    std::memcpy(&characteristics, dll.data() + kSectionHeader + 36U, 4U);

    StringTable names;
    // The module stream: symbols, then the C13 line information.
    Buffer symbols;
    symbols.u32(4);  // CV_SIGNATURE_C13
    {
        Buffer data;
        data.u32(0);
        data.text("wfc");
        record(symbols, 0x1101, data);               // S_OBJNAME
        record(symbols, 0x113C, compile_record(0));  // S_COMPILE3: C
    }
    struct FileEntry {
        std::uint32_t name;
        std::uint32_t checksum_offset;
    };
    std::map<std::string, FileEntry> files;
    Buffer checksums;
    Buffer lines;
    const auto section_offset = [](const std::size_t image_offset) {
        // Offsets in the section are offsets in the image: the image is the
        // start of the section.
        return static_cast<std::uint32_t>(image_offset);
    };
    struct Procedure {
        std::string name;
        std::uint32_t offset;  // in the section
        std::uint32_t symbol;  // its S_GPROC32 in the module stream
    };
    std::vector<Procedure> procedures;
    for (const auto& function : image.functions) {
        // S_GPROC32 ... S_END, with the end's offset patched in.
        const std::string name =
            function.spelling.empty()
                ? function.name
                : (function.module.empty()
                       ? function.spelling
                       : function.module + "." + function.spelling);
        const auto size =
            static_cast<std::uint32_t>(function.end - function.start);
        Buffer data;
        data.u32(0);  // parent
        const auto end_at = symbols.size() + 4U + data.size();
        data.u32(0);  // end (patched)
        data.u32(0);  // next
        data.u32(size);
        data.u32(std::min<std::uint32_t>(11, size));  // after the prologue
        data.u32(size);
        data.u32(0);  // function type: none yet
        data.u32(section_offset(function.start));
        data.u16(1);  // section
        data.u8(0);   // flags
        data.text(name);
        procedures.push_back({name, section_offset(function.start),
                              static_cast<std::uint32_t>(symbols.size())});
        record(symbols, 0x1110, data);  // S_GPROC32
        for (const auto& local : function.locals) {
            Buffer variable;
            variable.u32(static_cast<std::uint32_t>(local.frame_offset));
            variable.u32(local.codeview_type);
            variable.u16(334);  // CV_AMD64_RBP
            variable.text(local.name);
            record(symbols, 0x1111, variable);  // S_REGREL32
        }
        symbols.put32(end_at, static_cast<std::uint32_t>(symbols.size()));
        record(symbols, 0x0006, Buffer{});  // S_END

        // The line table of the function, against its file.
        if (function.lines.empty()) {
            continue;
        }
        std::string file;
        std::vector<std::pair<std::uint32_t, std::uint32_t>> entries;
        for (const auto& entry : function.lines) {
            const auto where = place(function.module, entry.line);
            if (where.file.empty() || where.line == 0) {
                continue;
            }
            if (file.empty()) {
                file = where.file;
            }
            if (where.file == file) {
                entries.emplace_back(entry.offset, where.line);
            }
        }
        if (entries.empty()) {
            continue;
        }
        auto known = files.find(file);
        if (known == files.end()) {
            FileEntry added{names.add(file),
                            static_cast<std::uint32_t>(checksums.size())};
            checksums.u32(added.name);
            checksums.u8(0);  // checksum size
            checksums.u8(0);  // checksum kind: none
            checksums.align(4);
            known = files.emplace(file, added).first;
        }
        Buffer block;
        block.u32(section_offset(function.start));
        block.u16(1);  // section
        block.u16(0);  // flags
        block.u32(size);
        block.u32(known->second.checksum_offset);
        block.u32(static_cast<std::uint32_t>(entries.size()));
        block.u32(static_cast<std::uint32_t>(12U + 8U * entries.size()));
        for (const auto& [offset, line] : entries) {
            block.u32(offset);
            block.u32((line & 0xFFFFFFU) | 0x80000000U);  // a statement
        }
        lines.u32(0xF2);  // DEBUG_S_LINES
        lines.u32(static_cast<std::uint32_t>(block.size()));
        lines.raw(block.bytes().data(), block.size());
        lines.align(4);
    }
    const auto symbol_bytes = static_cast<std::uint32_t>(symbols.size());
    Buffer module = symbols;
    Buffer c13;
    if (checksums.size() != 0U) {
        c13.u32(0xF4);  // DEBUG_S_FILECHKSMS
        c13.u32(static_cast<std::uint32_t>(checksums.size()));
        c13.raw(checksums.bytes().data(), checksums.size());
        c13.align(4);
    }
    c13.raw(lines.bytes().data(), lines.size());
    module.raw(c13.bytes().data(), c13.size());
    module.u32(0);  // global references: none

    // The `* Linker *` module: DIA maps RVAs to sections through its
    // S_SECTION records.
    Buffer linker;
    linker.u32(4);
    {
        Buffer data;
        data.u32(0);
        data.text("* Linker *");
        record(linker, 0x1101, data);               // S_OBJNAME
        record(linker, 0x113C, compile_record(7));  // S_COMPILE3: LINK
        Buffer section;
        section.u16(1);  // section number
        section.u8(12);  // alignment 4096 (log 2)
        section.u8(0);
        section.u32(kCodeDllImageRva);
        section.u32(section_size);
        section.u32(characteristics);
        section.text(".wfc");
        record(linker, 0x1136, section);  // S_SECTION
    }
    linker.u32(0);  // global references: none

    // DBI substreams.
    Buffer modules;
    {
        modules.u32(0);  // unused
        // Section contribution of the module.
        modules.u16(1);
        modules.u16(0);
        modules.u32(0);
        modules.u32(section_size);
        modules.u32(characteristics);
        modules.u16(0);
        modules.u16(0);
        modules.u32(0);
        modules.u32(0);
        modules.u16(0);  // flags
        modules.u16(kModule);
        modules.u32(symbol_bytes);
        modules.u32(0);  // C11 lines
        modules.u32(static_cast<std::uint32_t>(c13.size()));
        modules.u16(static_cast<std::uint16_t>(files.size()));
        modules.u16(0);
        modules.u32(0);
        modules.u32(0);
        modules.u32(0);
        modules.text("wfc");
        modules.text("wfc");
        modules.align(4);
        // The linker module: no code of its own.
        modules.u32(0);
        modules.u16(0xFFFF);  // section: none
        modules.u16(0);
        modules.u32(0);
        modules.u32(0xFFFFFFFFU);
        modules.u32(0);
        modules.u16(0xFFFF);
        modules.u16(0);
        modules.u32(0);
        modules.u32(0);
        modules.u16(0);
        modules.u16(kLinker);
        modules.u32(static_cast<std::uint32_t>(linker.size()) - 4U);
        modules.u32(0);
        modules.u32(0);
        modules.u16(0);
        modules.u16(0);
        modules.u32(0);
        modules.u32(0);
        modules.u32(0);
        modules.text("* Linker *");
        modules.text("");
        modules.align(4);
    }
    Buffer contributions;
    contributions.u32(0xEFFE0000U + 19970605U);
    contributions.u16(1);
    contributions.u16(0);
    contributions.u32(0);
    contributions.u32(section_size);
    contributions.u32(characteristics);
    contributions.u16(0);
    contributions.u16(0);
    contributions.u32(0);
    contributions.u32(0);
    Buffer section_map;
    section_map.u16(2);
    section_map.u16(2);
    section_map.u16(0x010F);  // read, write, execute, 32-bit, selector
    section_map.u16(0);
    section_map.u16(0);
    section_map.u16(1);
    section_map.u16(0xFFFF);
    section_map.u16(0xFFFF);
    section_map.u32(0);
    section_map.u32(section_size);
    section_map.u16(0x0208);  // 32-bit, absolute address
    section_map.u16(0);
    section_map.u16(0);
    section_map.u16(0);  // frame 0: the absolute entry, as MSVC writes it
    section_map.u16(0xFFFF);
    section_map.u16(0xFFFF);
    section_map.u32(0);
    section_map.u32(0xFFFFFFFFU);
    Buffer source_info;
    {
        source_info.u16(2);  // modules
        source_info.u16(static_cast<std::uint16_t>(files.size()));
        source_info.u16(0);  // where each module's files start
        source_info.u16(static_cast<std::uint16_t>(files.size()));
        source_info.u16(static_cast<std::uint16_t>(files.size()));  // counts
        source_info.u16(0);
        std::string buffer;
        std::vector<std::pair<std::uint32_t, std::string>> ordered;
        for (const auto& [file, entry] : files) {
            ordered.emplace_back(entry.checksum_offset, file);
        }
        std::sort(ordered.begin(), ordered.end());
        for (const auto& item : ordered) {
            source_info.u32(static_cast<std::uint32_t>(buffer.size()));
            buffer += item.second;
            buffer.push_back('\0');
        }
        source_info.raw(buffer.data(), buffer.size());
        source_info.align(4);
    }
    const std::string ec_names = StringTable{}.stream();
    Buffer optional;
    for (int i = 0; i < 11; ++i) {
        optional.u16(i == 5 ? static_cast<std::uint16_t>(kSectionHeaders)
                            : kNoStream);
    }
    Buffer dbi;
    dbi.u32(0xFFFFFFFFU);  // version signature
    dbi.u32(19990903U);
    dbi.u32(identity.age);
    dbi.u16(kGlobals);
    dbi.u16(0x8E00);  // new version format, 14.0
    dbi.u16(kPublics);
    dbi.u16(0);
    dbi.u16(kSymbols);
    dbi.u16(0);
    dbi.u32(static_cast<std::uint32_t>(modules.size()));
    dbi.u32(static_cast<std::uint32_t>(contributions.size()));
    dbi.u32(static_cast<std::uint32_t>(section_map.size()));
    dbi.u32(static_cast<std::uint32_t>(source_info.size()));
    dbi.u32(0);  // type server map
    dbi.u32(0);
    dbi.u32(static_cast<std::uint32_t>(optional.size()));
    dbi.u32(static_cast<std::uint32_t>(ec_names.size()));
    dbi.u16(0);       // flags
    dbi.u16(0x8664);  // AMD64
    dbi.u32(0);
    dbi.raw(modules.bytes().data(), modules.size());
    dbi.raw(contributions.bytes().data(), contributions.size());
    dbi.raw(section_map.bytes().data(), section_map.size());
    dbi.raw(source_info.bytes().data(), source_info.size());
    dbi.raw(ec_names.data(), ec_names.size());
    dbi.raw(optional.bytes().data(), optional.size());

    const auto type_stream = [] {
        Buffer out;
        out.u32(20040203U);
        out.u32(56);
        out.u32(0x1000);
        out.u32(0x1000);
        out.u32(0);
        out.u16(kNoStream);
        out.u16(kNoStream);
        out.u32(4);
        out.u32(0x3FFFF);
        for (int i = 0; i < 6; ++i) {
            out.u32(0);
        }
        return out.bytes();
    };

    Buffer info;
    info.u32(20000404U);
    info.u32(static_cast<std::uint32_t>(std::chrono::system_clock::to_time_t(
        std::chrono::system_clock::now())));
    info.u32(identity.age);
    info.raw(identity.guid.data(), identity.guid.size());
    // Named streams: "/names".
    info.u32(7);
    info.text("/names");
    // A hash table of capacity 8 with the one entry in the bucket of its
    // name's hash (truncated to 16 bits, as the reference implementation
    // does), so the reader finds it with free buckets to spare.
    constexpr std::uint32_t kCapacity = 8;
    const auto bucket =
        static_cast<std::uint16_t>(hash_v1("/names")) % kCapacity;
    info.u32(1);  // size
    info.u32(kCapacity);
    info.u32(1);  // present words
    info.u32(1U << bucket);
    info.u32(0);  // deleted words
    info.u32(0);  // key: offset of "/names"
    info.u32(kNames);
    info.u32(0);
    info.u32(20140508U);  // feature: VC140

    // The symbol record stream: an S_PUB32 (publics) and an S_PROCREF
    // (globals) for each procedure, so debuggers find them by name.
    Buffer records;
    std::vector<std::pair<std::string, std::uint32_t>> public_symbols;
    std::vector<std::pair<std::string, std::uint32_t>> global_symbols;
    std::vector<std::pair<std::uint32_t, std::uint32_t>> by_address;
    for (const auto& procedure : procedures) {
        Buffer data;
        data.u32(2);  // CV_PUBSYMFLAGS: a function
        data.u32(procedure.offset);
        data.u16(1);
        data.text(procedure.name);
        const auto at = static_cast<std::uint32_t>(records.size());
        record(records, 0x110E, data);  // S_PUB32
        public_symbols.emplace_back(procedure.name, at);
        by_address.emplace_back(procedure.offset, at);
    }
    for (const auto& procedure : procedures) {
        Buffer data;
        data.u32(0);  // checksum of the name: not used
        data.u32(procedure.symbol);
        data.u16(1);  // the module, from 1
        data.text(procedure.name);
        const auto at = static_cast<std::uint32_t>(records.size());
        record(records, 0x1125, data);  // S_PROCREF
        global_symbols.emplace_back(procedure.name, at);
    }
    std::sort(by_address.begin(), by_address.end());
    const std::string globals = gsi_hash(global_symbols);
    const std::string public_hash = gsi_hash(public_symbols);
    Buffer publics;
    publics.u32(static_cast<std::uint32_t>(public_hash.size()));
    publics.u32(static_cast<std::uint32_t>(by_address.size() * 4U));
    publics.u32(0);  // thunks
    publics.u32(0);
    publics.u16(0);
    publics.u16(0);
    publics.u32(0);
    publics.u32(0);  // sections
    publics.raw(public_hash.data(), public_hash.size());
    for (const auto& item : by_address) {
        publics.u32(item.second);
    }

    std::vector<std::string> streams(kStreamCount);
    streams[kInfo] = info.bytes();
    streams[kTpi] = type_stream();
    streams[kDbi] = dbi.bytes();
    streams[kIpi] = type_stream();
    streams[kNames] = names.stream();
    streams[kGlobals] = globals;
    streams[kSymbols] = records.bytes();
    streams[kPublics] = publics.bytes();
    streams[kModule] = module.bytes();
    streams[kSectionHeaders] = dll.substr(kSectionHeader, 40);
    streams[kLinker] = linker.bytes();
    return write_msf(streams);
}

}  // namespace wfc::compiler
