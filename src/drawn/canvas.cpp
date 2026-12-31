#include "canvas.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>

namespace wfc::ui::drawn {
namespace {

constexpr std::uint32_t kWhite = 0xFFFFFF;
constexpr std::uint32_t kLight = 0xE3E3E3;
constexpr std::uint32_t kShadow = 0xA0A0A0;
constexpr std::uint32_t kDark = 0x696969;

[[nodiscard]] std::uint32_t mixed(const std::uint32_t under,
                                  const std::uint32_t over,
                                  const unsigned part) {
    std::uint32_t result = 0;
    for (int shift = 0; shift < 24; shift += 8) {
        const unsigned a = (under >> shift) & 0xFFU;
        const unsigned b = (over >> shift) & 0xFFU;
        result |= ((a * (255U - part) + b * part + 127U) / 255U) << shift;
    }
    return result;
}

}  // namespace

Box common(const Box& a, const Box& b) {
    return Box{std::max(a.left, b.left), std::max(a.top, b.top),
               std::min(a.right, b.right), std::min(a.bottom, b.bottom)};
}

Canvas::Canvas(const int width, const int height, const std::uint32_t color)
    : width_(std::max(width, 1)),
      height_(std::max(height, 1)),
      pixels_(
          static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_),
          color),
      clip_(whole()) {}

void Canvas::set(const int x, const int y, const std::uint32_t color) {
    if (clip_.holds(x, y)) {
        pixels_[static_cast<std::size_t>(y * width_ + x)] = color;
    }
}

void Canvas::fill(const Box& box, const std::uint32_t color) {
    const Box in = common(box, clip_);
    for (int y = in.top; y < in.bottom; ++y) {
        for (int x = in.left; x < in.right; ++x) {
            pixels_[static_cast<std::size_t>(y * width_ + x)] = color;
        }
    }
}

void Canvas::line(int x0, int y0, const int x1, const int y1,
                  const std::uint32_t color) {
    const int dx = std::abs(x1 - x0);
    const int dy = -std::abs(y1 - y0);
    const int sx = x0 < x1 ? 1 : -1;
    const int sy = y0 < y1 ? 1 : -1;
    int error = dx + dy;
    while (true) {
        set(x0, y0, color);
        if (x0 == x1 && y0 == y1) {
            return;
        }
        const int twice = 2 * error;
        if (twice >= dy) {
            error += dy;
            x0 += sx;
        }
        if (twice <= dx) {
            error += dx;
            y0 += sy;
        }
    }
}

void Canvas::rim(const Box& box, const std::uint32_t upper,
                 const std::uint32_t lower) {
    fill(Box{box.left, box.top, box.right - 1, box.top + 1}, upper);
    fill(Box{box.left, box.top, box.left + 1, box.bottom - 1}, upper);
    fill(Box{box.left, box.bottom - 1, box.right, box.bottom}, lower);
    fill(Box{box.right - 1, box.top, box.right, box.bottom}, lower);
}

void Canvas::edge(const Box& box, const bool sunken) {
    const Box inner{box.left + 1, box.top + 1, box.right - 1, box.bottom - 1};
    if (sunken) {
        rim(box, kShadow, kWhite);
        rim(inner, kDark, kLight);
    } else {
        rim(box, kWhite, kDark);
        rim(inner, kLight, kShadow);
    }
}

void Canvas::text(int x, const int y, const std::u32string& text,
                  const Font& font, const std::uint32_t color) {
    if (font.face == nullptr) {
        return;
    }
    const int base = y + font.face->ascent(font.pixels);
    const int begin = x;
    for (const char32_t c : text) {
        const auto& glyph = font.face->glyph(c, font.pixels);
        for (int pass = 0; pass < (font.bold ? 2 : 1); ++pass) {
            for (int row = 0; row < glyph.height; ++row) {
                for (int column = 0; column < glyph.width; ++column) {
                    const unsigned part =
                        glyph.coverage[static_cast<std::size_t>(
                            row * glyph.width + column)];
                    const int px = x + glyph.left + column + pass;
                    const int py = base - glyph.top + row;
                    if (part != 0U && clip_.holds(px, py)) {
                        auto& pixel =
                            pixels_[static_cast<std::size_t>(py * width_ + px)];
                        // Small dark text needs some weight.
                        pixel = mixed(pixel, color,
                                      std::min(255U, part + part / 3U));
                    }
                }
            }
        }
        x += (font.face->advance(c, font.pixels) + 32) / 64 +
             (font.bold ? 1 : 0);
    }
    if (font.underline) {
        fill(Box{begin, base + 1, x, base + 2}, color);
    }
    if (font.strikethrough) {
        const int middle = base - font.pixels * 3 / 10;
        fill(Box{begin, middle, x, middle + 1}, color);
    }
}

void Canvas::copy(const Canvas& from, const int x, const int y) {
    for (int row = 0; row < from.height_; ++row) {
        for (int column = 0; column < from.width_; ++column) {
            set(x + column, y + row,
                from.pixels_[static_cast<std::size_t>(row * from.width_ +
                                                      column)]);
        }
    }
}

void Canvas::draw(const Image& picture, const Box& box, const double left,
                  const double top, const double width, const double height,
                  const std::optional<std::uint32_t> clear) {
    if (box.empty() || picture.width < 1 || picture.height < 1) {
        return;
    }
    // Each pixel is the mean of the part of the picture it covers.
    const double across = width / box.width();
    const double down = height / box.height();
    const Box area = common(box, clip_);
    for (int y = area.top; y < area.bottom; ++y) {
        const double from_y = top + (y - box.top) * down;
        const int first_y = std::max(static_cast<int>(std::floor(from_y)), 0);
        const int last_y = std::min(
            static_cast<int>(std::ceil(from_y + down - 1e-6)), picture.height);
        for (int x = area.left; x < area.right; ++x) {
            const double from_x = left + (x - box.left) * across;
            const int first_x =
                std::max(static_cast<int>(std::floor(from_x)), 0);
            const int last_x =
                std::min(static_cast<int>(std::ceil(from_x + across - 1e-6)),
                         picture.width);
            double all = 0;
            std::array<double, 4> sum{};  // alpha, red, green, blue
            for (int v = first_y; v < last_y; ++v) {
                const double high = std::min(v + 1.0, from_y + down) -
                                    std::max(static_cast<double>(v), from_y);
                for (int u = first_x; u < last_x; ++u) {
                    const double share =
                        high * (std::min(u + 1.0, from_x + across) -
                                std::max(static_cast<double>(u), from_x));
                    const std::uint32_t c =
                        picture.pixels[static_cast<std::size_t>(v) *
                                           static_cast<std::size_t>(
                                               picture.width) +
                                       static_cast<std::size_t>(u)];
                    all += share;
                    if (clear && (c & 0xFFFFFFU) == *clear) {
                        continue;
                    }
                    const double alpha = share * (c >> 24U) / 255.0;
                    sum[0] += alpha;
                    sum[1] += alpha * (c >> 16U & 0xFFU);
                    sum[2] += alpha * (c >> 8U & 0xFFU);
                    sum[3] += alpha * (c & 0xFFU);
                }
            }
            if (all <= 0 || sum[0] <= 0) {
                continue;
            }
            std::uint32_t& out = pixels_[static_cast<std::size_t>(y) *
                                             static_cast<std::size_t>(width_) +
                                         static_cast<std::size_t>(x)];
            const double rest = 1.0 - sum[0] / all;
            const auto mix = [&](const std::size_t at, const unsigned shift) {
                return static_cast<std::uint32_t>(std::clamp(
                           sum[at] / all + rest * (out >> shift & 0xFFU) + 0.5,
                           0.0, 255.0))
                       << shift;
            };
            out = mix(1, 16U) | mix(2, 8U) | mix(3, 0U);
        }
    }
}

}  // namespace wfc::ui::drawn
