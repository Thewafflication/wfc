// A picture in memory that the controls of the drawn host are painted on
// (ADR-0016). Internal to the WFC runtime; not part of the public API.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "image.hpp"
#include "typeface.hpp"

namespace wfc::ui::drawn {

struct Box {
    int left{0};
    int top{0};
    int right{0};  // one past the last pixel
    int bottom{0};
    [[nodiscard]] int width() const { return right - left; }
    [[nodiscard]] int height() const { return bottom - top; }
    [[nodiscard]] bool empty() const { return right <= left || bottom <= top; }
    [[nodiscard]] bool holds(const int x, const int y) const {
        return x >= left && x < right && y >= top && y < bottom;
    }
};
[[nodiscard]] Box common(const Box& a, const Box& b);

class Canvas {
public:
    Canvas(int width, int height, std::uint32_t color);
    [[nodiscard]] int width() const { return width_; }
    [[nodiscard]] int height() const { return height_; }
    [[nodiscard]] const std::vector<std::uint32_t>& pixels() const {
        return pixels_;
    }
    void clip(const Box& box) { clip_ = common(box, whole()); }
    [[nodiscard]] Box whole() const { return Box{0, 0, width_, height_}; }
    void set(int x, int y, std::uint32_t color);
    void fill(const Box& box, std::uint32_t color);
    void line(int x0, int y0, int x1, int y1, std::uint32_t color);
    // The two-pixel edge of Windows 95 controls.
    void edge(const Box& box, bool sunken);
    void rim(const Box& box, std::uint32_t upper, std::uint32_t lower);
    void text(int x, int y, const std::u32string& text, const Font& font,
              std::uint32_t color);
    void copy(const Canvas& from, int x, int y);
    // A part of a picture (in its pixels) drawn over a box, resampled to it.
    // Pixels of the color `clear` (0xRRGGBB) are left out.
    void draw(const Image& picture, const Box& box, double left, double top,
              double width, double height,
              std::optional<std::uint32_t> clear = std::nullopt);

private:
    int width_;
    int height_;
    std::vector<std::uint32_t> pixels_;
    Box clip_;
};

}  // namespace wfc::ui::drawn
