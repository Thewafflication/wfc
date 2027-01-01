#include "drawn_look.hpp"

#include <algorithm>
#include <cstddef>

namespace wfc::ui::drawn {
namespace {

void put32(std::string& out, const std::uint32_t value) {
    for (unsigned shift = 32; shift > 0U; shift -= 8U) {
        out.push_back(static_cast<char>(value >> (shift - 8U) & 0xFFU));
    }
}

}  // namespace

Caption caption_of(const std::string& text, const bool mnemonic) {
    Caption out;
    const std::u32string all = decode_utf8(text);
    for (std::size_t i = 0; i < all.size(); ++i) {
        if (mnemonic && all[i] == U'&' && i + 1U < all.size()) {
            ++i;
            if (all[i] != U'&') {
                out.access = static_cast<int>(out.text.size());
            }
        }
        out.text.push_back(all[i]);
    }
    return out;
}

void draw_caption(Canvas& canvas, const int x, const int y,
                  const Caption& caption, const Font& font,
                  const std::uint32_t color) {
    canvas.text(x, y, caption.text, font, color);
    if (caption.access >= 0 && font.face != nullptr) {
        const auto at = static_cast<std::size_t>(caption.access);
        const int from = x + font.width(caption.text.substr(0, at));
        const int to = from + font.width(caption.text.substr(at, 1));
        const int base = y + font.face->ascent(font.pixels) + 1;
        canvas.fill(Box{from, base, to, base + 1}, color);
    }
}

void draw_arrow(Canvas& canvas, const Box& box, const int direction,
                const bool enabled) {
    canvas.fill(box, kFace);
    canvas.edge(box, false);
    const int cx = (box.left + box.right) / 2 - 1;
    const int cy = (box.top + box.bottom) / 2 - 1;
    const std::uint32_t ink = enabled ? kText : kShade;
    const int size = std::clamp(std::min(box.width(), box.height()) / 4, 2, 4);
    for (int i = 0; i < size; ++i) {
        const int along = direction % 2 == 0 ? i - 1 : size - 2 - i;
        if (direction < 2) {
            canvas.fill(Box{cx - i, cy + along, cx + i + 1, cy + along + 1},
                        ink);
        } else {
            canvas.fill(Box{cx + along, cy - i, cx + along + 1, cy + i + 1},
                        ink);
        }
    }
}

void draw_check(Canvas& canvas, const int x, const int y,
                const std::uint32_t color) {
    for (int i = 0; i < 7; ++i) {
        const int top = y + (i < 2 ? 2 + i : 6 - i);
        canvas.fill(Box{x + i, top, x + i + 1, top + 3}, color);
    }
}

Box scroll_thumb(const Box& bar, const bool horizontal, const double range,
                 const double page, const double at) {
    const int length = horizontal ? bar.width() : bar.height();
    const int end = std::min(kBar, length / 2);
    const int room = length - 2 * end;
    if (room < 9 || range <= 0) {
        return Box{};
    }
    const int size = std::clamp(
        static_cast<int>(room * std::clamp(page / range, 0.0, 1.0)), 9, room);
    const double most = std::max(range - page, 1e-9);
    const int from =
        end + static_cast<int>(
                  std::lround((room - size) * std::clamp(at / most, 0.0, 1.0)));
    return horizontal ? Box{bar.left + from, bar.top, bar.left + from + size,
                            bar.bottom}
                      : Box{bar.left, bar.top + from, bar.right,
                            bar.top + from + size};
}

void draw_edge(Canvas& canvas, const Box& box, const Edge edge) {
    if (edge == Edge::sunken) {
        canvas.edge(box, true);
    } else if (edge == Edge::line) {
        canvas.rim(box, kLine, kLine);
    }
}

void draw_scroll(Canvas& canvas, const Box& bar, const bool horizontal,
                 const Box& thumb, const bool enabled) {
    canvas.fill(bar, kTrack);
    const int end =
        std::min(kBar, (horizontal ? bar.width() : bar.height()) / 2);
    if (horizontal) {
        draw_arrow(canvas, Box{bar.left, bar.top, bar.left + end, bar.bottom},
                   2, enabled);
        draw_arrow(canvas, Box{bar.right - end, bar.top, bar.right, bar.bottom},
                   3, enabled);
    } else {
        draw_arrow(canvas, Box{bar.left, bar.top, bar.right, bar.top + end}, 0,
                   enabled);
        draw_arrow(canvas,
                   Box{bar.left, bar.bottom - end, bar.right, bar.bottom}, 1,
                   enabled);
    }
    if (enabled && !thumb.empty()) {
        canvas.fill(thumb, kFace);
        canvas.edge(thumb, false);
    }
}

// A PNG file whose picture is stored, not compressed.
std::string png_of(const Canvas& canvas) {
    const auto chunk = [](const std::string& type, const std::string& data) {
        const std::string body = type + data;
        std::uint32_t crc = 0xFFFFFFFFU;
        for (const char c : body) {
            crc ^= static_cast<unsigned char>(c);
            for (int bit = 0; bit < 8; ++bit) {
                crc = (crc >> 1U) ^ ((crc & 1U) != 0U ? 0xEDB88320U : 0U);
            }
        }
        std::string out;
        put32(out, static_cast<std::uint32_t>(data.size()));
        out += body;
        put32(out, ~crc);
        return out;
    };
    std::string raw;
    std::size_t at = 0;
    for (int y = 0; y < canvas.height(); ++y) {
        raw.push_back('\0');
        for (int x = 0; x < canvas.width(); ++x) {
            const std::uint32_t c = canvas.pixels()[at++];
            raw.push_back(static_cast<char>(c >> 16U & 0xFFU));
            raw.push_back(static_cast<char>(c >> 8U & 0xFFU));
            raw.push_back(static_cast<char>(c & 0xFFU));
        }
    }
    std::uint32_t a = 1;
    std::uint32_t b = 0;
    for (const char c : raw) {
        a = (a + static_cast<unsigned char>(c)) % 65521U;
        b = (b + a) % 65521U;
    }
    std::string packed = "\x78\x01";
    for (std::size_t i = 0; i < raw.size(); i += 65535U) {
        const std::size_t n = std::min<std::size_t>(65535U, raw.size() - i);
        packed.push_back(i + n == raw.size() ? '\1' : '\0');
        packed.push_back(static_cast<char>(n & 0xFFU));
        packed.push_back(static_cast<char>(n >> 8U));
        packed.push_back(static_cast<char>(~n & 0xFFU));
        packed.push_back(static_cast<char>(~n >> 8U & 0xFFU));
        packed.append(raw, i, n);
    }
    put32(packed, b << 16U | a);
    std::string head;
    put32(head, static_cast<std::uint32_t>(canvas.width()));
    put32(head, static_cast<std::uint32_t>(canvas.height()));
    head += std::string("\x08\x02\0\0\0", 5);
    return "\x89PNG\r\n\x1a\n" + chunk("IHDR", head) + chunk("IDAT", packed) +
           chunk("IEND", {});
}

}  // namespace wfc::ui::drawn
