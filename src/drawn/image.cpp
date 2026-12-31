#include "image.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>

namespace wfc::ui::drawn {
namespace {

constexpr std::uint32_t kOpaque = 0xFF000000U;
constexpr int kLargest = 16384;  // of a side, in pixels

// The bytes of a file; those beyond its end are 0 and marked.
class Reader {
public:
    explicit Reader(const std::string& bytes) : bytes_(bytes) {}
    [[nodiscard]] std::uint32_t u8(const std::size_t at) const {
        if (at >= bytes_.size()) {
            short_ = true;
            return 0;
        }
        return static_cast<unsigned char>(bytes_[at]);
    }
    [[nodiscard]] std::uint32_t u16(const std::size_t at) const {
        return u8(at) | u8(at + 1U) << 8U;
    }
    [[nodiscard]] std::uint32_t u32(const std::size_t at) const {
        return u16(at) | u16(at + 2U) << 16U;
    }
    [[nodiscard]] std::uint32_t big16(const std::size_t at) const {
        return u8(at) << 8U | u8(at + 1U);
    }
    [[nodiscard]] std::size_t size() const { return bytes_.size(); }
    [[nodiscard]] bool is_short() const { return short_; }

private:
    const std::string& bytes_;
    mutable bool short_{false};
};

[[nodiscard]] bool fits(const int width, const int height) {
    return width > 0 && height > 0 && width <= kLargest && height <= kLargest;
}
[[nodiscard]] Image blank(const int width, const int height,
                          const std::uint32_t color) {
    return Image{
        width, height,
        std::vector<std::uint32_t>(
            static_cast<std::size_t>(width) * static_cast<std::size_t>(height),
            color)};
}
[[nodiscard]] std::uint32_t& at(Image& image, const int x, const int y) {
    return image.pixels[static_cast<std::size_t>(y) *
                            static_cast<std::size_t>(image.width) +
                        static_cast<std::size_t>(x)];
}

// ----- Bitmaps --------------------------------------------------------------

// The value of a field of a mask, spread over 8 bits.
[[nodiscard]] std::uint32_t field(const std::uint32_t value,
                                  const std::uint32_t mask) {
    if (mask == 0U) {
        return 0;
    }
    unsigned shift = 0;
    while ((mask >> shift & 1U) == 0U) {
        ++shift;
    }
    const std::uint32_t most = mask >> shift;
    return static_cast<std::uint32_t>(
        static_cast<std::uint64_t>((value & mask) >> shift) * 255U / most);
}

// A device-independent bitmap at `header`; `pixels` 0: right after its colors.
// `icon`: the height counts the picture and the mask below it.
[[nodiscard]] std::optional<Image> read_dib(const Reader& in,
                                            const std::size_t header,
                                            std::size_t pixels,
                                            const bool icon) {
    const std::uint32_t head = in.u32(header);
    const bool old = head == 12U;  // the header of OS/2
    if (!old && head < 40U) {
        return std::nullopt;
    }
    const int width = old ? static_cast<int>(in.u16(header + 4U))
                          : static_cast<int>(in.u32(header + 4U));
    int height = old ? static_cast<int>(in.u16(header + 6U))
                     : static_cast<int>(in.u32(header + 8U));
    const bool down = height < 0;
    if (height == INT32_MIN) {
        return std::nullopt;
    }
    height = std::abs(height);
    if (icon) {
        height /= 2;
    }
    const std::uint32_t bits = in.u16(header + (old ? 10U : 14U));
    const std::uint32_t packing = old ? 0U : in.u32(header + 16U);
    if (!fits(width, height) || packing > 3U ||
        (bits != 1U && bits != 4U && bits != 8U && bits != 16U && bits != 24U &&
         bits != 32U)) {
        return std::nullopt;
    }
    std::size_t colors = header + head;
    std::array<std::uint32_t, 3> masks{0xFF0000U, 0xFF00U, 0xFFU};
    if (bits == 16U) {
        masks = {0x7C00U, 0x3E0U, 0x1FU};
    }
    if (packing == 3U) {
        for (std::size_t i = 0; i < 3U; ++i) {
            masks[i] = in.u32(header + 40U + 4U * i);
        }
        if (head == 40U) {
            colors += 12U;
        }
    }
    std::vector<std::uint32_t> palette;
    if (bits <= 8U) {
        const std::uint32_t used = old ? 0U : in.u32(header + 32U);
        const std::uint32_t count =
            used == 0U || used > (1U << bits) ? 1U << bits : used;
        for (std::uint32_t i = 0; i < count; ++i) {
            const std::size_t entry = colors + i * (old ? 3U : 4U);
            palette.push_back(kOpaque | in.u8(entry + 2U) << 16U |
                              in.u8(entry + 1U) << 8U | in.u8(entry));
        }
        colors += count * (old ? 3U : 4U);
        palette.resize(256U, kOpaque);
    } else if (!old) {
        colors += in.u32(header + 32U) * std::size_t{4};
    }
    if (pixels == 0U) {
        pixels = colors;
    }
    Image image = blank(width, height, kOpaque);
    const auto row_of = [&](const int y) {
        return down ? y : height - 1 - y;
    };
    if (packing == 1U || packing == 2U) {  // runs of equal pixels
        int x = 0;
        int y = 0;
        std::size_t next = pixels;
        const auto put = [&](const std::uint32_t index) {
            if (x < width && y < height) {
                at(image, x, row_of(y)) = palette[index & 0xFFU];
            }
            ++x;
        };
        while (y < height && !in.is_short()) {
            const std::uint32_t count = in.u8(next);
            const std::uint32_t value = in.u8(next + 1U);
            next += 2U;
            if (count != 0U) {
                for (std::uint32_t i = 0; i < count; ++i) {
                    put(packing == 1U
                            ? value
                            : (i % 2U == 0U ? value >> 4U : value & 15U));
                }
            } else if (value == 0U) {
                x = 0;
                ++y;
            } else if (value == 1U) {
                break;
            } else if (value == 2U) {
                x += static_cast<int>(in.u8(next));
                y += static_cast<int>(in.u8(next + 1U));
                next += 2U;
            } else {
                for (std::uint32_t i = 0; i < value; ++i) {
                    const std::uint32_t both =
                        in.u8(next + (packing == 1U ? i : i / 2U));
                    put(packing == 1U
                            ? both
                            : (i % 2U == 0U ? both >> 4U : both & 15U));
                }
                const std::size_t taken =
                    packing == 1U ? value : (value + 1U) / 2U;
                next += taken + taken % 2U;
            }
        }
        return image;
    }
    const std::size_t stride =
        (static_cast<std::size_t>(width) * bits + 31U) / 32U * 4U;
    if (pixels > in.size() ||
        (in.size() - pixels) / stride < static_cast<std::size_t>(height)) {
        return std::nullopt;
    }
    bool any_alpha = false;
    for (int y = 0; y < height; ++y) {
        const std::size_t row = pixels + stride * static_cast<std::size_t>(y);
        for (int x = 0; x < width; ++x) {
            const auto i = static_cast<std::size_t>(x);
            std::uint32_t color = 0;
            if (bits <= 8U) {
                const std::size_t bit = i * bits;
                const std::uint32_t shift =
                    static_cast<std::uint32_t>(8U - bits - bit % 8U);
                color = palette[in.u8(row + bit / 8U) >> shift &
                                ((1U << bits) - 1U)];
            } else if (bits == 24U) {
                color = kOpaque | in.u8(row + 3U * i + 2U) << 16U |
                        in.u8(row + 3U * i + 1U) << 8U | in.u8(row + 3U * i);
            } else {
                const std::uint32_t value =
                    bits == 16U ? in.u16(row + 2U * i) : in.u32(row + 4U * i);
                color = kOpaque | field(value, masks[0]) << 16U |
                        field(value, masks[1]) << 8U | field(value, masks[2]);
                if (icon && bits == 32U) {
                    color = (color & ~kOpaque) | (value & kOpaque);
                    any_alpha = any_alpha || (value & kOpaque) != 0U;
                }
            }
            at(image, x, row_of(y)) = color;
        }
    }
    if (icon && !any_alpha) {
        // The mask: 1 lets the background through.
        const std::size_t mask =
            pixels + stride * static_cast<std::size_t>(height);
        const std::size_t mask_stride =
            (static_cast<std::size_t>(width) + 31U) / 32U * 4U;
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const auto i = static_cast<std::size_t>(x);
                const std::uint32_t byte = in.u8(
                    mask + mask_stride * static_cast<std::size_t>(y) + i / 8U);
                const bool clear = (byte >> (7U - i % 8U) & 1U) != 0U;
                std::uint32_t& pixel = at(image, x, row_of(y));
                pixel = clear ? 0U : pixel | kOpaque;
            }
        }
    }
    return image;
}

// The picture of an icon file VB6 takes: 32 by 32 when there is one, with
// the most colors.
[[nodiscard]] std::optional<Image> read_icon(const Reader& in) {
    const std::uint32_t count = in.u16(4U);
    std::size_t best = 0;
    long best_rank = -1;
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::size_t entry = 6U + 16U * std::size_t{i};
        const std::size_t place = in.u32(entry + 12U);
        if (place + 40U > in.size() || in.u32(place) != 40U) {
            continue;  // a PNG picture, which VB6 does not know either
        }
        const long width = static_cast<long>(in.u8(entry));
        const long rank = 100000L - std::labs(width - 32L) * 100L +
                          static_cast<long>(in.u16(place + 14U));
        if (rank > best_rank) {
            best_rank = rank;
            best = place;
        }
    }
    return best == 0U ? std::nullopt : read_dib(in, best, 0U, true);
}

// ----- GIF ------------------------------------------------------------------

// The first picture of a GIF file.
[[nodiscard]] std::optional<Image> read_gif(const Reader& in) {
    const auto palette_at = [&](const std::size_t place,
                                const std::uint32_t flags) {
        std::vector<std::uint32_t> colors(256U, kOpaque);
        const std::size_t count = std::size_t{2} << (flags & 7U);
        for (std::size_t i = 0; i < count; ++i) {
            colors[i] = kOpaque | in.u8(place + 3U * i) << 16U |
                        in.u8(place + 3U * i + 1U) << 8U |
                        in.u8(place + 3U * i + 2U);
        }
        return colors;
    };
    const int width = static_cast<int>(in.u16(6U));
    const int height = static_cast<int>(in.u16(8U));
    if (!fits(width, height)) {
        return std::nullopt;
    }
    const std::uint32_t flags = in.u8(10U);
    std::size_t next = 13U;
    std::vector<std::uint32_t> colors(256U, kOpaque);
    if ((flags & 0x80U) != 0U) {
        colors = palette_at(next, flags);
        next += std::size_t{6} << (flags & 7U);
    }
    int clear_color = -1;
    while (!in.is_short()) {
        const std::uint32_t kind = in.u8(next++);
        if (kind == 0x21U) {  // an extension
            if (in.u8(next) == 0xF9U && (in.u8(next + 2U) & 1U) != 0U) {
                clear_color = static_cast<int>(in.u8(next + 5U));
            }
            ++next;
            while (const std::uint32_t size = in.u8(next)) {
                next += size + 1U;
            }
            ++next;
            continue;
        }
        if (kind != 0x2CU) {
            return std::nullopt;
        }
        break;
    }
    const int left = static_cast<int>(in.u16(next));
    const int top = static_cast<int>(in.u16(next + 2U));
    const int across = static_cast<int>(in.u16(next + 4U));
    const int down = static_cast<int>(in.u16(next + 6U));
    const std::uint32_t local = in.u8(next + 8U);
    next += 9U;
    if (!fits(across, down)) {
        return std::nullopt;
    }
    if ((local & 0x80U) != 0U) {
        colors = palette_at(next, local);
        next += std::size_t{6} << (local & 7U);
    }
    if (clear_color >= 0) {
        colors[static_cast<std::size_t>(clear_color)] = 0U;
    }
    const std::uint32_t root = in.u8(next++);
    if (root < 2U || root > 8U) {
        return std::nullopt;
    }
    std::string data;
    while (const std::uint32_t size = in.u8(next)) {
        for (std::uint32_t i = 1; i <= size; ++i) {
            data.push_back(static_cast<char>(in.u8(next + i)));
        }
        next += size + 1U;
        if (in.is_short()) {
            break;
        }
    }
    // LZW: each code is the string of another and one more byte.
    std::array<std::uint16_t, 4096> prefix{};
    std::array<std::uint8_t, 4096> suffix{};
    const std::uint32_t reset = 1U << root;
    std::uint32_t free_code = reset + 2U;
    std::uint32_t length = root + 1U;
    std::uint32_t previous = 0xFFFFU;
    std::uint8_t first = 0;
    std::uint32_t held = 0;
    std::uint32_t have = 0;
    std::vector<std::uint8_t> indexes;
    std::vector<std::uint8_t> stack;
    const std::size_t total =
        static_cast<std::size_t>(across) * static_cast<std::size_t>(down);
    for (const char c : data) {
        held |= static_cast<std::uint32_t>(static_cast<unsigned char>(c))
                << have;
        have += 8U;
        if (have < length) {
            continue;
        }
        const std::uint32_t code = held & ((1U << length) - 1U);
        held >>= length;
        have -= length;
        if (code == reset) {
            free_code = reset + 2U;
            length = root + 1U;
            previous = 0xFFFFU;
            continue;
        }
        if (code == reset + 1U || indexes.size() >= total) {
            break;
        }
        if (code > free_code || (previous == 0xFFFFU && code >= reset)) {
            break;  // broken: what there is so far is shown
        }
        std::uint32_t walk = code;
        stack.clear();
        if (code == free_code) {
            stack.push_back(first);
            walk = previous;
        }
        while (walk > reset + 1U) {
            stack.push_back(suffix[walk]);
            walk = prefix[walk];
        }
        first = static_cast<std::uint8_t>(walk);
        stack.push_back(first);
        indexes.insert(indexes.end(), stack.rbegin(), stack.rend());
        if (previous != 0xFFFFU && free_code < 4096U) {
            prefix[free_code] = static_cast<std::uint16_t>(previous);
            suffix[free_code] = first;
            ++free_code;
            if (free_code == (1U << length) && length < 12U) {
                ++length;
            }
        }
        previous = code;
    }
    indexes.resize(total, 0);
    Image image = blank(width, height, 0U);
    const bool laced = (local & 0x40U) != 0U;
    std::size_t source = 0;
    const auto put_row = [&](const int y) {
        for (int x = 0; x < across; ++x) {
            const std::uint8_t index = indexes[source++];
            if (left + x < width && top + y < height) {
                at(image, left + x, top + y) = colors[index];
            }
        }
    };
    static constexpr std::array<std::pair<int, int>, 4> kPasses{
        {{0, 8}, {4, 8}, {2, 4}, {1, 2}}};
    if (laced) {
        for (const auto& [start, step] : kPasses) {
            for (int y = start; y < down; y += step) {
                put_row(y);
            }
        }
    } else {
        for (int y = 0; y < down; ++y) {
            put_row(y);
        }
    }
    return image;
}

// ----- JPEG -----------------------------------------------------------------

constexpr std::array<std::uint8_t, 64> kZigzag{
    0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,
    12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6,  7,  14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51,
    58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};

struct Huffman {
    std::array<int, 17> most{};   // the largest code of each length, or -1
    std::array<int, 17> shift{};  // from a code of a length to its value
    std::vector<std::uint8_t> values;
};

// Baseline and progressive JPEG, 8 bits a sample.
class Jpeg {
public:
    explicit Jpeg(const Reader& in) : in_(in) {}

    [[nodiscard]] std::optional<Image> read() {
        std::size_t next = 2U;
        while (next + 4U <= in_.size()) {
            if (in_.u8(next) != 0xFFU) {
                ++next;
                continue;
            }
            const std::uint32_t mark = in_.u8(next + 1U);
            if (mark == 0xFFU) {
                ++next;
                continue;
            }
            if (mark == 0xD9U) {
                break;
            }
            if (mark == 0U || mark == 1U || (mark >= 0xD0U && mark <= 0xD8U)) {
                next += 2U;
                continue;
            }
            const std::size_t length = in_.big16(next + 2U);
            const std::size_t body = next + 4U;
            const std::size_t end = next + 2U + length;
            if (length < 2U || end > in_.size()) {
                break;
            }
            bool good = true;
            if (mark == 0xDBU) {
                quantizers(body, end);
            } else if (mark == 0xC4U) {
                good = tables(body, end);
            } else if (mark == 0xC0U || mark == 0xC1U || mark == 0xC2U) {
                progressive_ = mark == 0xC2U;
                good = frame(body);
            } else if ((mark >= 0xC3U && mark <= 0xCFU) && mark != 0xC8U &&
                       mark != 0xCCU) {
                return std::nullopt;  // lossless or arithmetic coding
            } else if (mark == 0xDDU) {
                restart_ = in_.big16(body);
            } else if (mark == 0xEEU && length >= 14U) {
                adobe_ = static_cast<int>(in_.u8(body + 11U));
            } else if (mark == 0xDAU) {
                if (parts_.empty() || !scan(body)) {
                    return std::nullopt;
                }
                next = place_;
                continue;
            }
            if (!good) {
                return std::nullopt;
            }
            next = end;
        }
        return parts_.empty() || !scanned_ ? std::nullopt
                                           : std::optional{picture()};
    }

private:
    struct Part {
        std::uint32_t id{0};
        int across{1};
        int down{1};
        std::uint32_t quantizer{0};
        int columns{0};  // blocks that hold the picture
        int rows{0};
        int stride{0};  // blocks kept in a row
        std::vector<std::int16_t> blocks;
        std::uint32_t dc{0};
        std::uint32_t ac{0};
        int last{0};
        std::vector<std::uint8_t> samples;
    };

    void quantizers(std::size_t at, const std::size_t end) {
        while (at < end) {
            const std::uint32_t head = in_.u8(at++);
            const bool wide = head >> 4U != 0U;
            auto& table = quantizers_[head & 3U];
            for (const std::uint8_t place : kZigzag) {
                table[place] =
                    static_cast<int>(wide ? in_.big16(at) : in_.u8(at));
                at += wide ? 2U : 1U;
            }
        }
    }

    [[nodiscard]] bool tables(std::size_t at, const std::size_t end) {
        while (at + 17U <= end) {
            const std::uint32_t head = in_.u8(at);
            Huffman& table = huffman_[(head >> 4U & 1U) * 4U + (head & 3U)];
            table.values.clear();
            int code = 0;
            int count = 0;
            for (std::size_t length = 1; length <= 16U; ++length) {
                const int of_length = static_cast<int>(in_.u8(at + length));
                table.shift[length] = count - code;
                code += of_length;
                count += of_length;
                table.most[length] = of_length > 0 ? code - 1 : -1;
                code <<= 1;
            }
            at += 17U;
            if (count > 256) {
                return false;
            }
            for (int i = 0; i < count; ++i) {
                table.values.push_back(static_cast<std::uint8_t>(in_.u8(at++)));
            }
        }
        return true;
    }

    [[nodiscard]] bool frame(const std::size_t at) {
        height_ = static_cast<int>(in_.big16(at + 1U));
        width_ = static_cast<int>(in_.big16(at + 3U));
        const std::uint32_t count = in_.u8(at + 5U);
        if (in_.u8(at) != 8U || !fits(width_, height_) || !parts_.empty() ||
            (count != 1U && count != 3U && count != 4U)) {
            return false;
        }
        for (std::uint32_t i = 0; i < count; ++i) {
            const std::size_t entry = at + 6U + 3U * std::size_t{i};
            Part part;
            part.id = in_.u8(entry);
            part.across = static_cast<int>(in_.u8(entry + 1U) >> 4U);
            part.down = static_cast<int>(in_.u8(entry + 1U) & 15U);
            part.quantizer = in_.u8(entry + 2U) & 3U;
            if (part.across < 1 || part.across > 4 || part.down < 1 ||
                part.down > 4) {
                return false;
            }
            across_ = std::max(across_, part.across);
            down_ = std::max(down_, part.down);
            parts_.push_back(std::move(part));
        }
        units_x_ = (width_ + 8 * across_ - 1) / (8 * across_);
        units_y_ = (height_ + 8 * down_ - 1) / (8 * down_);
        for (Part& part : parts_) {
            const int wide = (width_ * part.across + across_ - 1) / across_;
            const int high = (height_ * part.down + down_ - 1) / down_;
            part.columns = (wide + 7) / 8;
            part.rows = (high + 7) / 8;
            part.stride = units_x_ * part.across;
            part.blocks.assign(
                static_cast<std::size_t>(part.stride) *
                    static_cast<std::size_t>(units_y_ * part.down) * 64U,
                0);
        }
        return true;
    }

    // ----- The bits of a scan.

    [[nodiscard]] int bit() {
        if (have_ == 0) {
            std::uint32_t byte = place_ < in_.size() ? in_.u8(place_) : 0xFFU;
            if (place_ >= in_.size()) {
                byte = 0;
            } else if (byte == 0xFFU) {
                if (place_ + 1U < in_.size() && in_.u8(place_ + 1U) == 0U) {
                    place_ += 2U;
                } else {
                    byte = 0;  // a mark: the data has ended
                }
            } else {
                ++place_;
            }
            held_ = byte;
            have_ = 8;
        }
        --have_;
        return static_cast<int>(held_ >> static_cast<unsigned>(have_) & 1U);
    }
    [[nodiscard]] int bits(const int count) {
        int value = 0;
        for (int i = 0; i < count; ++i) {
            value = value << 1 | bit();
        }
        return value;
    }
    // A number of `count` bits whose upper half is positive.
    [[nodiscard]] int number(const int count) {
        if (count == 0) {
            return 0;
        }
        const int value = bits(count);
        return value < 1 << (count - 1) ? value - (1 << count) + 1 : value;
    }
    [[nodiscard]] int symbol(const Huffman& table) {
        int code = 0;
        for (std::size_t length = 1; length <= 16U; ++length) {
            code = code << 1 | bit();
            if (table.most[length] >= 0 && code <= table.most[length]) {
                const auto index =
                    static_cast<std::size_t>(code + table.shift[length]);
                return index < table.values.size() ? table.values[index] : 0;
            }
        }
        return 0;
    }

    [[nodiscard]] bool scan(const std::size_t at) {
        const std::uint32_t count = in_.u8(at);
        std::vector<Part*> parts;
        for (std::uint32_t i = 0; i < count; ++i) {
            const std::uint32_t id = in_.u8(at + 1U + 2U * std::size_t{i});
            const std::uint32_t use = in_.u8(at + 2U + 2U * std::size_t{i});
            for (Part& part : parts_) {
                if (part.id == id) {
                    part.dc = use >> 4U & 3U;
                    part.ac = 4U + (use & 3U);
                    parts.push_back(&part);
                    break;
                }
            }
        }
        const std::size_t rest = at + 1U + 2U * std::size_t{count};
        from_ = static_cast<int>(in_.u8(rest));
        to_ = std::min(static_cast<int>(in_.u8(rest + 1U)), 63);
        high_ = static_cast<int>(in_.u8(rest + 2U) >> 4U);
        low_ = static_cast<int>(in_.u8(rest + 2U) & 15U);
        if (parts.size() != count || parts.empty() || low_ > 13) {
            return false;
        }
        if (!progressive_) {
            from_ = 0;
            to_ = 63;
            high_ = 0;
            low_ = 0;
        }
        place_ = rest + 3U;
        have_ = 0;
        run_ = 0;
        for (Part* const part : parts) {
            part->last = 0;
        }
        scanned_ = true;
        const bool alone = parts.size() == 1U;
        const int across = alone ? parts[0]->columns : units_x_;
        const int down = alone ? parts[0]->rows : units_y_;
        std::uint32_t left = restart_;
        for (int y = 0; y < down; ++y) {
            for (int x = 0; x < across; ++x) {
                if (restart_ != 0U && left == 0U) {
                    if (!restarted(parts)) {
                        return true;  // cut short: what there is, is shown
                    }
                    left = restart_;
                }
                --left;
                if (alone) {
                    block(*parts[0], x, y);
                    continue;
                }
                for (Part* const part : parts) {
                    for (int v = 0; v < part->down; ++v) {
                        for (int h = 0; h < part->across; ++h) {
                            block(*part, x * part->across + h,
                                  y * part->down + v);
                        }
                    }
                }
            }
        }
        return true;
    }

    // Goes on after the next restart mark.
    [[nodiscard]] bool restarted(const std::vector<Part*>& parts) {
        while (place_ + 1U < in_.size()) {
            if (in_.u8(place_) == 0xFFU) {
                const std::uint32_t mark = in_.u8(place_ + 1U);
                if (mark >= 0xD0U && mark <= 0xD7U) {
                    place_ += 2U;
                    have_ = 0;
                    run_ = 0;
                    for (Part* const part : parts) {
                        part->last = 0;
                    }
                    return true;
                }
                if (mark != 0U && mark != 0xFFU) {
                    return false;
                }
            }
            ++place_;
        }
        return false;
    }

    void block(Part& part, const int x, const int y) {
        std::int16_t* const out =
            part.blocks.data() + (static_cast<std::size_t>(y) *
                                      static_cast<std::size_t>(part.stride) +
                                  static_cast<std::size_t>(x)) *
                                     64U;
        const Huffman& ac = huffman_[part.ac];
        const auto put = [&](const int k, const int value) {
            out[kZigzag[static_cast<std::size_t>(k)]] =
                static_cast<std::int16_t>(value);
        };
        int k = from_;
        if (k == 0) {
            if (high_ == 0) {
                const int size = symbol(huffman_[part.dc]) & 15;
                part.last += number(size);
                put(0, part.last * (1 << low_));
            } else if (bit() != 0) {
                out[0] = static_cast<std::int16_t>(out[0] | 1 << low_);
            }
            if (progressive_) {
                return;  // the others have scans of their own
            }
            k = 1;
        }
        if (high_ != 0) {
            refine(out, ac, k);
            return;
        }
        if (run_ > 0) {
            --run_;
            return;
        }
        while (k <= to_) {
            const int both = symbol(ac);
            const int zeros = both >> 4;
            const int size = both & 15;
            if (size == 0) {
                if (zeros == 15) {
                    k += 16;
                    continue;
                }
                if (progressive_) {
                    run_ = (1 << zeros) + bits(zeros) - 1;
                }
                return;
            }
            k += zeros;
            const int value = number(size) * (1 << low_);
            if (k <= 63) {
                put(k, value);
            }
            ++k;
        }
    }

    // One more bit for the numbers of earlier scans, and new ones between.
    void refine(std::int16_t* const out, const Huffman& ac, int k) {
        const int step = 1 << low_;
        const auto better = [&](std::int16_t& value) {
            if (bit() != 0 && (value & step) == 0) {
                value = static_cast<std::int16_t>(value +
                                                  (value > 0 ? step : -step));
            }
        };
        if (run_ == 0) {
            while (k <= to_) {
                const int both = symbol(ac);
                int zeros = both >> 4;
                int value = 0;
                if ((both & 15) == 0) {
                    if (zeros < 15) {
                        run_ = (1 << zeros) + bits(zeros);
                        break;
                    }
                } else {
                    value = bit() != 0 ? step : -step;
                }
                while (k <= to_) {
                    std::int16_t& place =
                        out[kZigzag[static_cast<std::size_t>(k++)]];
                    if (place != 0) {
                        better(place);
                    } else if (zeros-- == 0) {
                        place = static_cast<std::int16_t>(value);
                        break;
                    }
                }
            }
        }
        if (run_ > 0) {
            for (; k <= to_; ++k) {
                std::int16_t& place = out[kZigzag[static_cast<std::size_t>(k)]];
                if (place != 0) {
                    better(place);
                }
            }
            --run_;
        }
    }

    // ----- From the numbers to the picture.

    void transform(Part& part) const {
        // cos((2x + 1) u pi / 16) / 2, with 1 / sqrt(2) for u = 0
        static constexpr std::array<float, 8> kCosine{
            0.35355339F, 0.49039264F, 0.46193977F, 0.41573481F,
            0.35355339F, 0.27778512F, 0.19134172F, 0.09754516F};
        static const auto basis = [] {
            std::array<std::array<float, 8>, 8> all{};
            for (std::size_t x = 0; x < 8U; ++x) {
                for (std::size_t u = 0; u < 8U; ++u) {
                    if (u == 0U) {
                        all[x][u] = kCosine[0];
                        continue;
                    }
                    // The angle in sixteenths of pi, folded into 0..8.
                    std::size_t angle = (2U * x + 1U) * u % 32U;
                    if (angle > 16U) {
                        angle = 32U - angle;
                    }
                    const bool minus = angle > 8U;
                    if (minus) {
                        angle = 16U - angle;
                    }
                    const float size = angle == 8U   ? 0.0F
                                       : angle == 0U ? 0.5F
                                                     : kCosine[angle];
                    all[x][u] = minus ? -size : size;
                }
            }
            return all;
        }();
        const auto& scale = quantizers_[part.quantizer];
        const std::size_t width = static_cast<std::size_t>(part.stride) * 8U;
        const std::size_t count = part.blocks.size() / 64U;
        part.samples.assign(count * 64U, 0);
        for (std::size_t index = 0; index < count; ++index) {
            const std::int16_t* const block = &part.blocks[index * 64U];
            std::array<float, 64> half{};
            for (std::size_t row = 0; row < 8U; ++row) {
                for (std::size_t x = 0; x < 8U; ++x) {
                    float sum = 0;
                    for (std::size_t u = 0; u < 8U; ++u) {
                        const int value = block[row * 8U + u];
                        if (value != 0) {
                            sum +=
                                basis[x][u] *
                                static_cast<float>(value * scale[row * 8U + u]);
                        }
                    }
                    half[row * 8U + x] = sum;
                }
            }
            const std::size_t stride = static_cast<std::size_t>(part.stride);
            const std::size_t corner =
                index / stride * 8U * width + index % stride * 8U;
            for (std::size_t y = 0; y < 8U; ++y) {
                for (std::size_t x = 0; x < 8U; ++x) {
                    float sum = 128.5F;
                    for (std::size_t v = 0; v < 8U; ++v) {
                        sum += basis[y][v] * half[v * 8U + x];
                    }
                    part.samples[corner + y * width + x] =
                        static_cast<std::uint8_t>(
                            std::clamp(sum, 0.0F, 255.0F));
                }
            }
        }
    }

    [[nodiscard]] Image picture() {
        for (Part& part : parts_) {
            transform(part);
        }
        Image image = blank(width_, height_, kOpaque);
        const auto sample = [&](const Part& part, const int x, const int y) {
            // Between the samples of a coarser part it goes smoothly.
            const float fx = (static_cast<float>(x) + 0.5F) *
                                 static_cast<float>(part.across) /
                                 static_cast<float>(across_) -
                             0.5F;
            const float fy = (static_cast<float>(y) + 0.5F) *
                                 static_cast<float>(part.down) /
                                 static_cast<float>(down_) -
                             0.5F;
            const int right = part.columns * 8 - 1;
            const int bottom = part.rows * 8 - 1;
            const int x0 = std::clamp(static_cast<int>(fx), 0, right);
            const int y0 = std::clamp(static_cast<int>(fy), 0, bottom);
            const int x1 = std::min(x0 + 1, right);
            const int y1 = std::min(y0 + 1, bottom);
            const float ax =
                std::clamp(fx - static_cast<float>(x0), 0.0F, 1.0F);
            const float ay =
                std::clamp(fy - static_cast<float>(y0), 0.0F, 1.0F);
            const auto get = [&](const int column, const int row) {
                return static_cast<float>(
                    part.samples[static_cast<std::size_t>(row) *
                                     static_cast<std::size_t>(part.stride) *
                                     8U +
                                 static_cast<std::size_t>(column)]);
            };
            return (get(x0, y0) * (1 - ax) + get(x1, y0) * ax) * (1 - ay) +
                   (get(x0, y1) * (1 - ax) + get(x1, y1) * ax) * ay;
        };
        const auto byte = [](const float value) {
            return static_cast<std::uint32_t>(
                std::clamp(value + 0.5F, 0.0F, 255.0F));
        };
        const bool plain =
            parts_.size() == 3U &&
            (adobe_ == 0 || (adobe_ < 0 && parts_[0].id == 'R' &&
                             parts_[1].id == 'G' && parts_[2].id == 'B'));
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                const float a = sample(parts_[0], x, y);
                std::uint32_t& out = at(image, x, y);
                if (parts_.size() == 1U) {
                    out = kOpaque | byte(a) * 0x10101U;
                    continue;
                }
                const float b = sample(parts_[1], x, y);
                const float c = sample(parts_[2], x, y);
                float red = a;
                float green = b;
                float blue = c;
                if (!plain && (parts_.size() == 3U || adobe_ == 2)) {
                    red = a + 1.402F * (c - 128);
                    green = a - 0.344136F * (b - 128) - 0.714136F * (c - 128);
                    blue = a + 1.772F * (b - 128);
                }
                if (parts_.size() == 4U) {
                    // Cyan, magenta, yellow and black, as Adobe writes them:
                    // 255 is no ink.
                    const float black = sample(parts_[3], x, y) / 255.0F;
                    red *= black;
                    green *= black;
                    blue *= black;
                }
                out =
                    kOpaque | byte(red) << 16U | byte(green) << 8U | byte(blue);
            }
        }
        return image;
    }

    const Reader& in_;
    std::array<std::array<int, 64>, 4> quantizers_{};
    std::array<Huffman, 8> huffman_{};
    std::vector<Part> parts_;
    bool progressive_{false};
    bool scanned_{false};
    int adobe_{-1};
    int width_{0};
    int height_{0};
    int across_{1};
    int down_{1};
    int units_x_{0};
    int units_y_{0};
    std::uint32_t restart_{0};
    std::size_t place_{0};
    std::uint32_t held_{0};
    int have_{0};
    int run_{0};  // blocks still to skip
    int from_{0};
    int to_{63};
    int high_{0};
    int low_{0};
};

}  // namespace

std::optional<Image> decode_image(const std::string& bytes) {
    const Reader in(bytes);
    if (bytes.size() < 16U) {
        return std::nullopt;
    }
    if (bytes.starts_with("BM")) {
        return read_dib(in, 14U, in.u32(10U), false);
    }
    if (bytes.starts_with("GIF8")) {
        return read_gif(in);
    }
    if (in.u8(0U) == 0xFFU && in.u8(1U) == 0xD8U) {
        return Jpeg(in).read();
    }
    if (in.u16(0U) == 0U && (in.u16(2U) == 1U || in.u16(2U) == 2U)) {
        return read_icon(in);
    }
    return std::nullopt;
}

}  // namespace wfc::ui::drawn
