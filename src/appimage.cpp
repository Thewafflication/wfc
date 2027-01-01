#include "appimage.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <map>

namespace wfc::appimage {
namespace {

constexpr std::uint32_t kBlock = 131072;
constexpr unsigned kBlockLog = 17;
constexpr std::size_t kMetadata = 8192;
constexpr std::uint32_t kStoredBlock = 1U << 24U;
constexpr std::uint64_t kNone = ~std::uint64_t{0};

void put(std::string& out, const std::uint64_t value, const int bytes) {
    for (int i = 0; i < bytes; ++i) {
        out.push_back(static_cast<char>((value >> (8 * i)) & 0xFFU));
    }
}
void put_big(std::string& out, const std::uint32_t value) {
    for (int shift = 24; shift >= 0; shift -= 8) {
        out.push_back(static_cast<char>((value >> shift) & 0xFFU));
    }
}

// Metadata: blocks of up to 8 KB, each behind a 16-bit size whose top bit
// says that it is stored.
class Metadata {
public:
    // Where the next byte goes: the block's place in the table and the
    // offset in it.
    [[nodiscard]] std::uint32_t block() const {
        return static_cast<std::uint32_t>(data_.size() / kMetadata *
                                          (kMetadata + 2U));
    }
    [[nodiscard]] std::uint32_t offset() const {
        return static_cast<std::uint32_t>(data_.size() % kMetadata);
    }
    void add(const std::string& bytes) { data_ += bytes; }
    [[nodiscard]] std::string blocks() const {
        std::string out;
        for (std::size_t at = 0; at < data_.size(); at += kMetadata) {
            const std::size_t size = std::min(kMetadata, data_.size() - at);
            put(out, size | 0x8000U, 2);
            out.append(data_, at, size);
        }
        return out;
    }

private:
    std::string data_;
};

struct Node {
    const Entry* entry{nullptr};
    std::string name;
    std::map<std::string, std::size_t> children;  // sorted, as required
    std::size_t parent{0};
    std::uint32_t number{0};
    std::uint32_t block{0};
    std::uint32_t offset{0};
    std::uint64_t start{0};
};

class Writer {
public:
    explicit Writer(const std::vector<Entry>& entries) : nodes_(1) {
        std::map<std::string, std::size_t> known{{"", 0U}};
        for (const Entry& entry : entries) {
            const auto slash = entry.path.rfind('/');
            const std::string folder =
                slash == std::string::npos ? "" : entry.path.substr(0, slash);
            const auto parent = known.find(folder);
            if (parent == known.end()) {
                continue;  // its folder is missing
            }
            Node node;
            node.entry = &entry;
            node.name = slash == std::string::npos
                            ? entry.path
                            : entry.path.substr(slash + 1U);
            node.parent = parent->second;
            const std::size_t index = nodes_.size();
            nodes_.push_back(std::move(node));
            nodes_[parent->second].children[nodes_.back().name] = index;
            known[entry.path] = index;
        }
        for (std::size_t i = 0; i < nodes_.size(); ++i) {
            nodes_[i].number = static_cast<std::uint32_t>(i + 1U);
        }
    }

    [[nodiscard]] std::string write() {
        std::string out(96, '\0');
        for (Node& node : nodes_) {
            if (node.entry != nullptr &&
                node.entry->kind == Entry::Kind::file) {
                node.start = out.size();
                out += node.entry->content;
            }
        }
        inode(0);
        const std::uint64_t inodes = out.size();
        out += inodes_.blocks();
        const std::uint64_t folders = out.size();
        out += folders_.blocks();
        // One owner: root. Its table is a metadata block and a pointer to it.
        const std::uint64_t owner = out.size();
        put(out, 4U | 0x8000U, 2);
        put(out, 0, 4);
        const std::uint64_t owners = out.size();
        put(out, owner, 8);
        const std::uint64_t used = out.size();
        out.resize((out.size() + 4095U) / 4096U * 4096U, '\0');

        std::string head;
        put(head, 0x73717368U, 4);
        put(head, nodes_.size(), 4);
        put(head, 0, 4);  // time
        put(head, kBlock, 4);
        put(head, 0, 4);  // fragments
        put(head, 1, 2);  // zlib, which nothing here uses
        put(head, kBlockLog, 2);
        // Inodes, data, fragments and owners are stored; no fragments, no
        // extended attributes.
        put(head, 0x1U | 0x2U | 0x8U | 0x10U | 0x200U | 0x800U, 2);
        put(head, 1, 2);  // owners
        put(head, 4, 2);
        put(head, 0, 2);
        put(head, std::uint64_t{nodes_[0].block} << 16U | nodes_[0].offset, 8);
        put(head, used, 8);
        put(head, owners, 8);
        put(head, kNone, 8);  // extended attributes
        put(head, inodes, 8);
        put(head, folders, 8);
        // No fragments: their table is empty, where it would be. (Squashfs
        // tools 4.5 does not take "none" here.)
        put(head, owner, 8);
        put(head, kNone, 8);  // exports
        out.replace(0, head.size(), head);
        return out;
    }

private:
    // Writes the inode of a node after those of its children, whose places
    // its folder listing names.
    void inode(const std::size_t index) {
        for (const auto& [name, child] : nodes_[index].children) {
            inode(child);
        }
        Node& node = nodes_[index];
        const bool folder =
            node.entry == nullptr || node.entry->kind == Entry::Kind::folder;
        std::string listing;
        const std::uint32_t listed_block = folders_.block();
        const std::uint32_t listed_offset = folders_.offset();
        if (folder) {
            listing = list(node);
            folders_.add(listing);
        }
        node.block = inodes_.block();
        node.offset = inodes_.offset();
        std::string out;
        const bool link = !folder && node.entry->kind == Entry::Kind::link;
        put(out, folder ? 1U : link ? 3U : 2U, 2);
        put(out,
            folder || link || node.entry->executable ? (link ? 0777U : 0755U)
                                                     : 0644U,
            2);
        put(out, 0, 4);  // owner and group
        put(out, 0, 4);  // time
        put(out, node.number, 4);
        if (folder) {
            const auto inner =
                std::count_if(node.children.begin(), node.children.end(),
                              [&](const auto& child) {
                                  return nodes_[child.second].entry->kind ==
                                         Entry::Kind::folder;
                              });
            put(out, listed_block, 4);
            put(out, static_cast<std::uint64_t>(inner) + 2U, 4);
            put(out, listing.size() + 3U, 2);
            put(out, listed_offset, 2);
            // The root's parent is one past the last inode.
            put(out,
                index == 0U ? nodes_.size() + 1U : nodes_[node.parent].number,
                4);
        } else if (link) {
            put(out, 1, 4);
            put(out, node.entry->content.size(), 4);
            out += node.entry->content;
        } else {
            const std::size_t size = node.entry->content.size();
            put(out, node.start, 4);
            put(out, 0xFFFFFFFFU, 4);  // no fragment
            put(out, 0, 4);
            put(out, size, 4);
            for (std::size_t at = 0; at < size; at += kBlock) {
                put(out,
                    std::min<std::size_t>(kBlock, size - at) | kStoredBlock, 4);
            }
        }
        inodes_.add(out);
    }

    // A folder's listing: runs of up to 256 names whose inodes share a
    // metadata block.
    [[nodiscard]] std::string list(const Node& node) const {
        std::string out;
        auto it = node.children.begin();
        while (it != node.children.end()) {
            const Node& first = nodes_[it->second];
            std::string names;
            std::uint32_t count = 0;
            for (; it != node.children.end() && count < 256U; ++it, ++count) {
                const Node& child = nodes_[it->second];
                const auto step = static_cast<std::int64_t>(child.number) -
                                  static_cast<std::int64_t>(first.number);
                if (child.block != first.block || step > 32767 ||
                    step < -32768) {
                    break;
                }
                put(names, child.offset, 2);
                put(names, static_cast<std::uint64_t>(step), 2);
                put(names,
                    child.entry->kind == Entry::Kind::folder ? 1U
                    : child.entry->kind == Entry::Kind::link ? 3U
                                                             : 2U,
                    2);
                put(names, child.name.size() - 1U, 2);
                names += child.name;
            }
            put(out, count - 1U, 4);
            put(out, first.block, 4);
            put(out, first.number, 4);
            out += names;
        }
        return out;
    }

    std::vector<Node> nodes_;
    Metadata inodes_;
    Metadata folders_;
};

[[nodiscard]] unsigned at8(const std::string& bytes, const std::size_t at) {
    return at < bytes.size() ? static_cast<unsigned char>(bytes[at]) : 0U;
}
[[nodiscard]] std::uint32_t little(const std::string& bytes,
                                   const std::size_t at, const int count) {
    std::uint32_t value = 0;
    for (int i = count - 1; i >= 0; --i) {
        value = value << 8U | at8(bytes, at + static_cast<std::size_t>(i));
    }
    return value;
}

void chunk(std::string& out, const std::string& type, const std::string& data) {
    const std::string body = type + data;
    std::uint32_t crc = 0xFFFFFFFFU;
    for (const char c : body) {
        crc ^= static_cast<unsigned char>(c);
        for (int bit = 0; bit < 8; ++bit) {
            crc = crc >> 1U ^ ((crc & 1U) != 0U ? 0xEDB88320U : 0U);
        }
    }
    put_big(out, static_cast<std::uint32_t>(data.size()));
    out += body;
    put_big(out, ~crc);
}

// A PNG file of 32-bit pixels (red, green, blue, alpha), stored.
[[nodiscard]] std::string png(const std::uint32_t width,
                              const std::uint32_t height,
                              const std::string& pixels) {
    std::string raw;
    const std::size_t row = std::size_t{width} * 4U;
    for (std::size_t y = 0; y < height; ++y) {
        raw.push_back('\0');
        raw.append(pixels, y * row, row);
    }
    std::uint32_t a = 1;
    std::uint32_t b = 0;
    for (const char c : raw) {
        a = (a + static_cast<unsigned char>(c)) % 65521U;
        b = (b + a) % 65521U;
    }
    std::string packed = "\x78\x01";
    for (std::size_t at = 0; at < raw.size(); at += 65535U) {
        const std::size_t size = std::min<std::size_t>(65535U, raw.size() - at);
        packed.push_back(at + size == raw.size() ? '\1' : '\0');
        put(packed, size, 2);
        put(packed, size ^ 0xFFFFU, 2);
        packed.append(raw, at, size);
    }
    put_big(packed, b << 16U | a);
    std::string head;
    put_big(head, width);
    put_big(head, height);
    head += std::string("\x08\x06\0\0\0", 5);
    std::string out = "\x89PNG\r\n\x1a\n";
    chunk(out, "IHDR", head);
    chunk(out, "IDAT", packed);
    chunk(out, "IEND", {});
    return out;
}

// A plain window for a program without an icon.
[[nodiscard]] std::string plain_icon() {
    constexpr std::uint32_t kSize = 48;
    std::string pixels;
    for (std::uint32_t y = 0; y < kSize; ++y) {
        for (std::uint32_t x = 0; x < kSize; ++x) {
            const bool inside = x >= 4U && x < 44U && y >= 8U && y < 40U;
            const bool rim =
                inside && (x == 4U || x == 43U || y == 8U || y == 39U);
            const std::uint32_t color = !inside   ? 0x00000000U
                                        : rim     ? 0x404040FFU
                                        : y < 16U ? 0x000080FFU
                                                  : 0xC0C0C0FFU;
            put_big(pixels, color);
        }
    }
    return png(kSize, kSize, pixels);
}

// A value of a desktop entry: one line, backslashes doubled.
[[nodiscard]] std::string value(const std::string& text) {
    std::string out;
    for (const char c : text) {
        if (c == '\\') {
            out += "\\\\";
        } else if (static_cast<unsigned char>(c) >= 32U) {
            out.push_back(c);
        }
    }
    return out;
}

// The name of the icon and the desktop entry: letters, digits, `-` and `_`.
[[nodiscard]] std::string identifier(const std::string& name) {
    std::string out;
    for (const char c : name) {
        const bool plain = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                           (c >= '0' && c <= '9') || c == '-' || c == '_';
        out.push_back(plain ? c : '_');
    }
    return out.empty() ? "program" : out;
}

}  // namespace

std::string squashfs(const std::vector<Entry>& entries) {
    return Writer(entries).write();
}

std::string icon_png(const std::string& ico) {
    if (little(ico, 0, 2) != 0U || little(ico, 2, 2) != 1U) {
        return {};
    }
    // The largest image, and among equals the one with the most colors.
    std::size_t best = 0;
    std::uint32_t best_score = 0;
    const std::uint32_t count = little(ico, 4, 2);
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::size_t entry = 6U + 16U * std::size_t{i};
        const std::size_t start = little(ico, entry + 12U, 4);
        const std::size_t size = little(ico, entry + 8U, 4);
        if (start >= ico.size() || size > ico.size() - start || size < 40U) {
            continue;
        }
        const std::uint32_t width =
            at8(ico, entry) == 0U ? 256U : at8(ico, entry);
        const bool is_png = ico.compare(start, 4, "\x89PNG") == 0;
        const std::uint32_t depth = is_png ? 32U : little(ico, start + 14U, 2);
        const std::uint32_t score = width * 64U + depth;
        if (score > best_score) {
            best_score = score;
            best = entry;
        }
    }
    if (best == 0U) {
        return {};
    }
    const std::size_t start = little(ico, best + 12U, 4);
    const std::size_t size = little(ico, best + 8U, 4);
    if (ico.compare(start, 4, "\x89PNG") == 0) {
        return ico.substr(start, size);
    }
    const std::uint32_t head = little(ico, start, 4);
    const std::uint32_t width = little(ico, start + 4U, 4);
    const std::uint32_t height = little(ico, start + 8U, 4) / 2U;
    const std::uint32_t depth = little(ico, start + 14U, 2);
    const std::uint32_t packing = little(ico, start + 16U, 4);
    if (head < 40U || head > size || width == 0U || width > 1024U ||
        height == 0U || height > 1024U || packing != 0U ||
        (depth != 1U && depth != 4U && depth != 8U && depth != 24U &&
         depth != 32U)) {
        return {};
    }
    std::uint32_t colors = little(ico, start + 32U, 4);
    if (depth <= 8U && (colors == 0U || colors > (1U << depth))) {
        colors = 1U << depth;
    } else if (depth > 8U) {
        colors = 0;
    }
    const std::size_t palette = start + head;
    const std::size_t image = palette + 4U * std::size_t{colors};
    const std::size_t stride = (std::size_t{width} * depth + 31U) / 32U * 4U;
    const std::size_t mask = image + stride * height;
    const std::size_t mask_stride = (std::size_t{width} + 31U) / 32U * 4U;
    if (mask > start + size) {
        return {};
    }
    // 32-bit images have their own transparency, unless it is all zero.
    bool alpha = false;
    for (std::size_t at = image + 3U; depth == 32U && at < mask; at += 4U) {
        alpha = alpha || at8(ico, at) != 0U;
    }
    std::string pixels;
    for (std::uint32_t y = 0; y < height; ++y) {
        const std::size_t line = height - 1U - y;
        for (std::uint32_t x = 0; x < width; ++x) {
            std::size_t color = image + line * stride;
            if (depth >= 24U) {
                color += x * std::size_t{depth / 8U};
            } else {
                const std::size_t bit = x * std::size_t{depth};
                const unsigned index =
                    at8(ico, color + bit / 8U) >> (8U - depth - bit % 8U) &
                    ((1U << depth) - 1U);
                color = palette + 4U * std::size_t{index};
            }
            const std::size_t covered = mask + line * mask_stride + x / 8U;
            const bool hidden = covered < start + size &&
                                (at8(ico, covered) >> (7U - x % 8U) & 1U) != 0U;
            pixels.push_back(static_cast<char>(at8(ico, color + 2U)));
            pixels.push_back(static_cast<char>(at8(ico, color + 1U)));
            pixels.push_back(static_cast<char>(at8(ico, color)));
            pixels.push_back(static_cast<char>(alpha    ? at8(ico, color + 3U)
                                               : hidden ? 0U
                                                        : 255U));
        }
    }
    return png(width, height, pixels);
}

std::string desktop_entry(const Program& program) {
    const std::string id = identifier(program.name);
    std::string exec;  // quoted, as the specification asks for
    for (const char c : program.name) {
        if (c == '"' || c == '`' || c == '$' || c == '\\') {
            exec.push_back('\\');
        }
        exec.push_back(c);
        if (c == '%') {
            exec.push_back('%');
        }
    }
    return "[Desktop Entry]\nType=Application\nName=" +
           value(program.title.empty() ? program.name : program.title) +
           "\nExec=" + value("\"" + exec + "\"") + " %F\nIcon=" + id +
           "\nTerminal=" + (program.terminal ? "true" : "false") +
           "\nCategories=Utility;\n";
}

std::string make(const std::string& runtime, const Program& program) {
    const std::string id = identifier(program.name);
    const std::string icon = program.icon.empty() ? plain_icon() : program.icon;
    using Kind = Entry::Kind;
    return runtime +
           squashfs({
               {Kind::link, ".DirIcon", id + ".png", false},
               {Kind::link, "AppRun", "usr/bin/" + program.name, false},
               {Kind::file, id + ".desktop", desktop_entry(program), false},
               {Kind::file, id + ".png", icon, false},
               {Kind::folder, "usr", {}, false},
               {Kind::folder, "usr/bin", {}, false},
               {Kind::file, "usr/bin/" + program.name, program.file, true},
           });
}

std::string sha256(const std::string& bytes) {
    // The first 32 bits of the fractional parts of the cube roots of the
    // first 64 primes (FIPS 180-4).
    static constexpr std::array<std::uint32_t, 64> kRound{
        0x428a2f98U, 0x71374491U, 0xb5c0fbcfU, 0xe9b5dba5U, 0x3956c25bU,
        0x59f111f1U, 0x923f82a4U, 0xab1c5ed5U, 0xd807aa98U, 0x12835b01U,
        0x243185beU, 0x550c7dc3U, 0x72be5d74U, 0x80deb1feU, 0x9bdc06a7U,
        0xc19bf174U, 0xe49b69c1U, 0xefbe4786U, 0x0fc19dc6U, 0x240ca1ccU,
        0x2de92c6fU, 0x4a7484aaU, 0x5cb0a9dcU, 0x76f988daU, 0x983e5152U,
        0xa831c66dU, 0xb00327c8U, 0xbf597fc7U, 0xc6e00bf3U, 0xd5a79147U,
        0x06ca6351U, 0x14292967U, 0x27b70a85U, 0x2e1b2138U, 0x4d2c6dfcU,
        0x53380d13U, 0x650a7354U, 0x766a0abbU, 0x81c2c92eU, 0x92722c85U,
        0xa2bfe8a1U, 0xa81a664bU, 0xc24b8b70U, 0xc76c51a3U, 0xd192e819U,
        0xd6990624U, 0xf40e3585U, 0x106aa070U, 0x19a4c116U, 0x1e376c08U,
        0x2748774cU, 0x34b0bcb5U, 0x391c0cb3U, 0x4ed8aa4aU, 0x5b9cca4fU,
        0x682e6ff3U, 0x748f82eeU, 0x78a5636fU, 0x84c87814U, 0x8cc70208U,
        0x90befffaU, 0xa4506cebU, 0xbef9a3f7U, 0xc67178f2U};
    std::array<std::uint32_t, 8> state{0x6a09e667U, 0xbb67ae85U, 0x3c6ef372U,
                                       0xa54ff53aU, 0x510e527fU, 0x9b05688cU,
                                       0x1f83d9abU, 0x5be0cd19U};
    std::string data = bytes;
    data.push_back('\x80');
    data.resize((data.size() + 8U + 63U) / 64U * 64U - 8U, '\0');
    const std::uint64_t bits = std::uint64_t{bytes.size()} * 8U;
    put_big(data, static_cast<std::uint32_t>(bits >> 32U));
    put_big(data, static_cast<std::uint32_t>(bits));
    const auto turn = [](const std::uint32_t v, const unsigned n) {
        return v >> n | v << (32U - n);
    };
    for (std::size_t block = 0; block < data.size(); block += 64U) {
        std::array<std::uint32_t, 64> w{};
        for (std::size_t i = 0; i < 16U; ++i) {
            const std::size_t at = block + 4U * i;
            w[i] = at8(data, at) << 24U | at8(data, at + 1U) << 16U |
                   at8(data, at + 2U) << 8U | at8(data, at + 3U);
        }
        for (std::size_t i = 16; i < 64U; ++i) {
            const std::uint32_t a = w[i - 15U];
            const std::uint32_t b = w[i - 2U];
            w[i] = w[i - 16U] + (turn(a, 7) ^ turn(a, 18) ^ a >> 3U) +
                   w[i - 7U] + (turn(b, 17) ^ turn(b, 19) ^ b >> 10U);
        }
        auto s = state;
        for (std::size_t i = 0; i < 64U; ++i) {
            const std::uint32_t one =
                s[7] + (turn(s[4], 6) ^ turn(s[4], 11) ^ turn(s[4], 25)) +
                ((s[4] & s[5]) ^ (~s[4] & s[6])) + kRound[i] + w[i];
            const std::uint32_t two =
                (turn(s[0], 2) ^ turn(s[0], 13) ^ turn(s[0], 22)) +
                ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2]));
            s = {one + two, s[0], s[1], s[2], s[3] + one, s[4], s[5], s[6]};
        }
        for (std::size_t i = 0; i < 8U; ++i) {
            state[i] += s[i];
        }
    }
    std::string out;
    for (const std::uint32_t part : state) {
        for (int shift = 28; shift >= 0; shift -= 4) {
            out.push_back("0123456789abcdef"[part >> shift & 0xFU]);
        }
    }
    return out;
}

const RuntimePin* runtime_pin(const std::string& architecture) {
    static constexpr std::array<RuntimePin, 2> kPins{{
        {"x64",
         "https://github.com/AppImage/type2-runtime/releases/download/"
         "20251108/runtime-x86_64",
         "2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d"},
        {"arm64",
         "https://github.com/AppImage/type2-runtime/releases/download/"
         "20251108/runtime-aarch64",
         "00cbdfcf917cc6c0ff6d3347d59e0ca1f7f45a6df1a428a0d6d8a78664d87444"},
    }};
    const auto found =
        std::find_if(kPins.begin(), kPins.end(), [&](const RuntimePin& pin) {
            return architecture == pin.architecture;
        });
    return found == kPins.end() ? nullptr : &*found;
}

}  // namespace wfc::appimage
