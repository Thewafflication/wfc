#include "pdb_writer.hpp"

#include <new>
#include <string>

#include "../interpreter/vb_value.hpp"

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
    kTpiHash = 12,
    kStreamCount = 13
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

// A CodeView numeric leaf: a small value as itself, a larger one tagged.
void numeric(Buffer& out, const std::uint64_t value) {
    if (value < 0x8000U) {
        out.u16(static_cast<std::uint16_t>(value));
    } else if (value <= 0xFFFFFFFFU) {
        out.u16(0x8004);  // LF_ULONG
        out.u32(static_cast<std::uint32_t>(value));
    } else {
        out.u16(0x800A);  // LF_UQUADWORD
        out.u32(static_cast<std::uint32_t>(value));
        out.u32(static_cast<std::uint32_t>(value >> 32U));
    }
}

// Pads a type record (or a member of a field list) to four bytes with the
// LF_PAD bytes readers skip.
void pad_leaf(Buffer& out) {
    while (out.size() % 4U != 0U) {
        out.u8(static_cast<std::uint8_t>(0xF0U | (4U - out.size() % 4U)));
    }
}

// Where the runtime's boxed Variant keeps its parts (ADR-0013): a box is
// `{ int32 refs; Value value; }`, and Value is a std::variant whose bytes
// this build of WFC (the runtime's own) lays out. The alternative's index
// is found by comparing two values that differ only in it.
struct VariantLayout final {
    std::uint64_t value{};  // where the Value starts in the box
    std::uint64_t index{};  // where its index lies in the box
    std::uint64_t size{};   // the box's size
    bool text{};            // std::string is the MSVC layout: 16 bytes of
                            // short text, then the size and the capacity
};

struct VariantBox final {
    std::int32_t refs;
    wfc::detail::Value value;
};

VariantLayout variant_layout() {
    using wfc::detail::Value;
    VariantLayout layout;
    layout.value = offsetof(VariantBox, value);
    layout.size = sizeof(VariantBox);
    alignas(Value) unsigned char first[sizeof(Value)] = {};
    alignas(Value) unsigned char second[sizeof(Value)] = {};
    auto* a = new (first) Value(wfc::detail::Empty{});
    auto* b = new (second) Value(wfc::detail::Null{});
    for (std::size_t i = 0; i < sizeof(Value); ++i) {
        if (first[i] != second[i]) {
            layout.index = layout.value + i;
            break;
        }
    }
    a->~Value();
    b->~Value();
#if defined(_MSC_VER)
    layout.text = sizeof(std::string) == 32U;
#endif
    return layout;
}

// The TPI records of the program's types (ADR-0013): the runtime's string
// block, the user-defined types, and the pointers and arrays of them.
class TypeTable final {
public:
    // `pointer_size` is 8 (x64, ARM64) or 4 (x86); `host` says the runtime
    // is this build's own, whose Variant box can be measured.
    TypeTable(const std::vector<ir::DebugRecord>& records,
              const std::vector<ir::DebugRecord>& classes,
              const std::uint32_t pointer_size, const bool host)
        : pointer_size_(pointer_size) {
        // Classes first as forward references, so a field may point to its
        // own class (debuggers find the definition by the name).
        for (const auto& item : classes) {
            class_refs_.push_back(item.opaque ? 0U : forward(item.name));
        }
        variant_pointer_ = host ? pointer_to(variant_struct())
                                : pointer_mode(0x0003);  // void*
        // struct VBString { int refs; int length; char text[260]; }: what a
        // String handle points to; the text ends with a NUL.
        constexpr std::uint64_t kShown = 260;
        const auto text = array_of(0x0070, kShown);  // T_RCHAR
        Buffer fields;
        member(fields, 0x0074, 0, "refs");
        member(fields, 0x0074, 4, "length");
        member(fields, text, 8, "text");
        string_struct_ = structure("VBString", 3, fields, 8U + kShown);
        string_pointer_ = pointer_to(string_struct_);
        for (const auto& record : records) {
            Buffer list;
            std::uint16_t count = 0;
            for (const auto& field : record.fields) {
                member(list, index_of(field.type, false),
                       static_cast<std::uint64_t>(field.offset), field.name);
                ++count;
            }
            structs_.push_back(
                structure(record.name, count, list,
                          static_cast<std::uint64_t>(record.size)));
            sizes_.push_back(record.size);
        }
        for (const auto& item : classes) {
            if (item.opaque) {
                continue;
            }
            Buffer list;
            std::uint16_t count = 1;
            member(list, array_of(0x0020, 24), 0, "header");  // the runtime's
            for (const auto& field : item.fields) {
                member(list, index_of(field.type, false),
                       static_cast<std::uint64_t>(field.offset), field.name);
                ++count;
            }
            static_cast<void>(structure(item.name, count, list,
                                        static_cast<std::uint64_t>(item.size)));
        }
    }

    // The type index of a variable of `type` (its address when
    // `by_reference`).
    std::uint32_t index_of(const ir::DebugType& type, const bool by_reference) {
        if (type.array) {
            // The handle to the runtime's array.
            return by_reference ? pointer_to(pointer_mode(0x0003))
                                : pointer_mode(0x0003);
        }
        std::uint32_t base = type.builtin;
        std::uint64_t size = builtin_size(type.builtin);
        if (type.string) {
            base = string_pointer_;
            size = 8;
        } else if (type.variant) {
            base = variant_pointer_;
            size = 8;
        } else if (type.object_class >= 0) {
            const auto item = static_cast<std::size_t>(type.object_class);
            base = item < class_refs_.size() && class_refs_[item] != 0U
                       ? pointer_to(class_refs_[item])
                       : pointer_mode(0x0003);
            size = 8;
        } else if (type.record >= 0) {
            const auto record = static_cast<std::size_t>(type.record);
            if (record < structs_.size()) {
                base = structs_[record];
                size = static_cast<std::uint64_t>(sizes_[record]);
            } else {
                base = pointer_mode(0x0003);  // not described: its address
                size = 8;
            }
        }
        if ((base & 0x0700U) == 0x0600U && base < 0x1000U) {
            base = pointer_mode(base & 0xFFU);  // a handle: this target's size
            size = pointer_size_;
        }
        if (type.count > 0) {
            base =
                array_of(base, size * static_cast<std::uint64_t>(type.count));
        }
        if (!by_reference) {
            return base;
        }
        if (base < 0x100U) {
            return pointer_mode(base);  // a pointer to a built-in type
        }
        return pointer_to(base);
    }

    // The TPI stream: its header and the records; `hash_stream` holds the
    // hashes (hash_stream()).
    [[nodiscard]] std::string stream(const std::uint16_t hash_stream) const {
        const auto count = static_cast<std::uint32_t>(hashes_.size());
        Buffer out;
        out.u32(20040203U);
        out.u32(56);
        out.u32(0x1000);
        out.u32(next_);
        out.u32(static_cast<std::uint32_t>(records_.size()));
        out.u16(hash_stream);
        out.u16(0xFFFF);  // no auxiliary hash stream
        out.u32(4);       // hash key size
        out.u32(kBuckets);
        out.u32(0);  // hash values: offset, length
        out.u32(count * 4U);
        out.u32(count * 4U);  // index offsets: offset, length
        out.u32(8);
        out.u32(count * 4U + 8U);  // hash adjusters: none
        out.u32(0);
        out.raw(records_.bytes().data(), records_.size());
        return out.bytes();
    }

    // The TPI hash stream: each record's hash (a structure's by its name, any
    // other record's by the CRC-32 of its bytes) and where the first record
    // lies.
    [[nodiscard]] std::string hash_stream() const {
        Buffer out;
        for (const auto hash : hashes_) {
            out.u32(hash % kBuckets);
        }
        out.u32(0x1000);
        out.u32(0);
        return out.bytes();
    }

private:
    // A pointer to the built-in type `type`: mode 6 (64-bit) or 4 (32-bit
    // near) in bits 8-10.
    [[nodiscard]] std::uint32_t pointer_mode(const std::uint32_t type) const {
        return (type & 0xFFU) | (pointer_size_ == 8U ? 0x0600U : 0x0400U);
    }

    static std::uint64_t builtin_size(const std::uint32_t type) {
        switch (type) {
            case 0x0020:
            case 0x0070:
                return 1;
            case 0x0011:
                return 2;
            case 0x0074:
                return 4;
            default:
                return 8;
        }
    }

    // CRC-32 (reflected 0xEDB88320) from 0 with no final complement, as
    // the reference implementation hashes type records.
    static std::uint32_t crc32(const std::string& bytes) {
        std::uint32_t crc = 0;
        for (const char ch : bytes) {
            crc ^= static_cast<std::uint8_t>(ch);
            for (int bit = 0; bit < 8; ++bit) {
                crc = (crc >> 1U) ^ (0xEDB88320U & (0U - (crc & 1U)));
            }
        }
        return crc;
    }

    std::uint32_t add(const std::uint16_t kind, const Buffer& data,
                      const std::string& udt_name = {}) {
        Buffer body;
        body.u16(kind);
        body.raw(data.bytes().data(), data.size());
        while ((body.size() + 2U) % 4U != 0U) {
            body.u8(static_cast<std::uint8_t>(0xF0U |
                                              (4U - (body.size() + 2U) % 4U)));
        }
        Buffer whole;
        whole.u16(static_cast<std::uint16_t>(body.size()));
        whole.raw(body.bytes().data(), body.size());
        hashes_.push_back(udt_name.empty() ? crc32(whole.bytes())
                                           : hash_v1(udt_name));
        records_.raw(whole.bytes().data(), whole.size());
        return next_++;
    }

    // A forward reference to a structure defined later.
    std::uint32_t forward(const std::string& name) {
        Buffer data;
        data.u16(0);
        data.u16(0x0080);  // forward reference
        data.u32(0);
        data.u32(0);
        data.u32(0);
        numeric(data, 0);
        data.text(name);
        return add(0x1505, data);  // LF_STRUCTURE
    }

    // struct VBVariant: the box a Variant handle points to. `kind` says which
    // alternative it holds (an enum of the runtime's alternatives); the
    // scalar alternatives overlay one another where the value lies.
    std::uint32_t variant_struct() {
        const auto layout = variant_layout();
        static constexpr const char* kKinds[] = {
            "Long",    "String", "Boolean", "Double",  "Single",  "Currency",
            "Decimal", "Empty",  "Null",    "Integer", "Nothing", "Array",
            "Object",  "Date",   "Byte",    "Error"};
        Buffer enumerators;
        std::uint16_t kinds = 0;
        for (const char* kind : kKinds) {
            enumerators.u16(0x1502);  // LF_ENUMERATE
            enumerators.u16(3);
            numeric(enumerators, kinds++);
            enumerators.text(kind);
            pad_leaf(enumerators);
        }
        const auto list = add(0x1203, enumerators);
        Buffer data;
        data.u16(kinds);
        data.u16(0);
        data.u32(0x0020);  // underlying type: unsigned char
        data.u32(list);
        data.text("VBVariantKind");
        const auto kind_type = add(0x1507, data);  // LF_ENUM
        Buffer fields;
        std::uint16_t count = 0;
        const auto at = layout.value;
        member(fields, 0x0074, 0, "refs");
        member(fields, kind_type, layout.index, "kind");
        member(fields, 0x0074, at, "Long");
        member(fields, 0x0011, at, "Integer");
        member(fields, 0x0030, at, "Boolean");  // T_BOOL08
        member(fields, 0x0041, at, "Double");
        member(fields, 0x0040, at, "Single");
        member(fields, 0x0076, at, "Currency");  // scaled by 10000
        member(fields, 0x0041, at, "Date");
        member(fields, 0x0020, at, "Byte");
        member(fields, 0x0074, at, "Error");
        count = 11;
        if (layout.text) {
            member(fields, array_of(0x0070, 16), at, "String");
            member(fields, 0x0023, at + 16U, "StringLength");
            count += 2;
        }
        return structure("VBVariant", count, fields, layout.size);
    }

    static void member(Buffer& list, const std::uint32_t type,
                       const std::uint64_t offset, const std::string& name) {
        list.u16(0x150D);  // LF_MEMBER
        list.u16(3);       // public
        list.u32(type);
        numeric(list, offset);
        list.text(name);
        pad_leaf(list);
    }

    std::uint32_t structure(const std::string& name, const std::uint16_t count,
                            const Buffer& fields, const std::uint64_t size) {
        const auto list = add(0x1203, fields);  // LF_FIELDLIST
        Buffer data;
        data.u16(count);
        data.u16(0);  // properties
        data.u32(list);
        data.u32(0);  // derived from
        data.u32(0);  // vtable shape
        numeric(data, size);
        data.text(name);
        return add(0x1505, data, name);  // LF_STRUCTURE
    }

    std::uint32_t pointer_to(const std::uint32_t type) {
        const auto found = pointers_.find(type);
        if (found != pointers_.end()) {
            return found->second;
        }
        Buffer data;
        data.u32(type);
        // A 64-bit (CV_PTR_64) or 32-bit near (CV_PTR_NEAR32) pointer.
        data.u32((pointer_size_ == 8U ? 0x0CU : 0x0AU) |
                 (pointer_size_ << 13U));
        const auto index = add(0x1002, data);  // LF_POINTER
        pointers_.emplace(type, index);
        return index;
    }

    std::uint32_t array_of(const std::uint32_t element,
                           const std::uint64_t bytes) {
        const auto key = std::make_pair(element, bytes);
        const auto found = arrays_.find(key);
        if (found != arrays_.end()) {
            return found->second;
        }
        Buffer data;
        data.u32(element);
        data.u32(pointer_size_ == 8U ? 0x0023U : 0x0022U);  // T_UQUAD/T_ULONG
        numeric(data, bytes);
        data.text("");
        const auto index = add(0x1503, data);  // LF_ARRAY
        arrays_.emplace(key, index);
        return index;
    }

    static constexpr std::uint32_t kBuckets = 0x3FFFF;
    Buffer records_;
    std::vector<std::uint32_t> hashes_;
    std::uint32_t next_{0x1000};
    std::uint32_t string_struct_{};
    std::uint32_t string_pointer_{};
    std::uint32_t variant_pointer_{};
    std::uint32_t pointer_size_{8};
    std::vector<std::uint32_t> class_refs_;  // 0 for an opaque class
    std::vector<std::uint32_t> structs_;
    std::vector<std::int64_t> sizes_;
    std::map<std::uint32_t, std::uint32_t> pointers_;
    std::map<std::pair<std::uint32_t, std::uint64_t>, std::uint32_t> arrays_;
};

// The data of an S_COMPILE3 record: the language (CV_CFL_C 0, CV_CFL_LINK
// 7), AMD64, and WFC as the compiler.
Buffer compile_record(const std::uint32_t language,
                      const std::uint16_t machine) {
    Buffer data;
    data.u32(language);
    data.u16(machine);  // CV_CFL_AMD64, CV_CFL_80386 or CV_CFL_ARM64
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
    // The DLL's one section header, after its PE and optional headers.
    std::uint16_t optional_size = 0;
    std::memcpy(&optional_size, dll.data() + 0x40 + 4 + 16, 2U);
    const std::size_t kSectionHeader = 0x40U + 4U + 20U + optional_size;
    const bool x86 = image.architecture == Architecture::x86;
    const bool arm64 = image.architecture == Architecture::arm64;
    const std::uint16_t cv_machine = x86 ? 0x03 : arm64 ? 0xF6 : 0xD0;
    // EBP, x29 (FP) or RBP.
    const std::uint16_t frame_register = x86 ? 22 : arm64 ? 79 : 334;
    std::uint32_t section_size = 0;
    std::memcpy(&section_size, dll.data() + kSectionHeader + 8U, 4U);
    std::uint32_t characteristics = 0;
    std::memcpy(&characteristics, dll.data() + kSectionHeader + 36U, 4U);

    StringTable names;
    TypeTable types(image.records, image.object_types, x86 ? 4U : 8U,
                    image.architecture == host_architecture());
    // The module stream: symbols, then the C13 line information.
    Buffer symbols;
    symbols.u32(4);  // CV_SIGNATURE_C13
    {
        Buffer data;
        data.u32(0);
        data.text("wfc");
        record(symbols, 0x1101, data);                           // S_OBJNAME
        record(symbols, 0x113C, compile_record(0, cv_machine));  // C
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
        // The body starts where the second line does (after the prologue).
        data.u32(function.lines.size() > 1U ? function.lines[1].offset : 0U);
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
            variable.u32(types.index_of(local.type, local.by_reference));
            variable.u16(frame_register);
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
        record(linker, 0x1101, data);                           // S_OBJNAME
        record(linker, 0x113C, compile_record(7, cv_machine));  // LINK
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
    dbi.u16(0);                                       // flags
    dbi.u16(x86 ? 0x014C : arm64 ? 0xAA64 : 0x8664);  // I386, ARM64, AMD64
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
    for (const auto& global : image.globals) {
        Buffer data;
        data.u32(types.index_of(global.type, false));
        data.u32(static_cast<std::uint32_t>(global.offset));
        data.u16(1);
        data.text(global.name);
        const auto at = static_cast<std::uint32_t>(records.size());
        record(records, 0x110D, data);  // S_GDATA32
        global_symbols.emplace_back(global.name, at);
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
    streams[kTpi] = types.stream(kTpiHash);
    streams[kTpiHash] = types.hash_stream();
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
