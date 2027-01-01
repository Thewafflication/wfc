// Colors and measures the parts of the drawn host share.
#pragma once

#include <cmath>
#include <cstdint>
#include <string>

#include "../ui/ui_host.hpp"
#include "canvas.hpp"
#include "text_area.hpp"

namespace wfc::ui::drawn {

// The classic controls in the colors of today's Windows, which are also what
// a program gets for its system colors.
inline constexpr std::uint32_t kFace = 0xF0F0F0;
inline constexpr std::uint32_t kField = 0xFFFFFF;
inline constexpr std::uint32_t kText = 0x000000;
inline constexpr std::uint32_t kGray = 0x6D6D6D;
inline constexpr std::uint32_t kShade = 0xA0A0A0;
inline constexpr std::uint32_t kLine = 0x646464;  // a flat edge
inline constexpr std::uint32_t kTrack = 0xE3E3E3;
inline constexpr std::uint32_t kChosen = 0x3399FF;
inline constexpr int kBar = 17;  // the breadth of a scroll bar
inline constexpr int kMenuRow = 20;

[[nodiscard]] inline int px(const double twips) {
    return static_cast<int>(std::lround(twips / 15.0));
}
// 0x00BBGGRR to 0x00RRGGBB, and back.
[[nodiscard]] inline std::uint32_t rgb(const long color) {
    const auto c = static_cast<std::uint32_t>(color);
    return (c & 0xFFU) << 16U | (c & 0xFF00U) | (c >> 16U & 0xFFU);
}

// A caption without its `&`; `access` is the place of the access key's
// letter, -1 for none.
struct Caption {
    std::u32string text;
    int access{-1};
};
[[nodiscard]] Caption caption_of(const std::string& text, bool mnemonic = true);
// Draws it with the letter underlined.
void draw_caption(Canvas& canvas, int x, int y, const Caption& caption,
                  const Font& font, std::uint32_t color);
// A triangle in a raised button: 0 up, 1 down, 2 left, 3 right.
void draw_arrow(Canvas& canvas, const Box& box, int direction, bool enabled);
void draw_check(Canvas& canvas, int x, int y, std::uint32_t color);
// Its thumb is `page` of `range` long and `at` of (range - page) along.
[[nodiscard]] Box scroll_thumb(const Box& bar, bool horizontal, double range,
                               double page, double at);
// The pixels an edge takes on each side, what is inside of it, and the edge.
[[nodiscard]] inline int edge_width(const Edge edge) {
    return edge == Edge::sunken ? 2 : edge == Edge::line ? 1 : 0;
}
[[nodiscard]] inline Box within(const Box& box, const Edge edge) {
    const int width = edge_width(edge);
    return Box{box.left + width, box.top + width, box.right - width,
               box.bottom - width};
}
void draw_edge(Canvas& canvas, const Box& box, Edge edge);
void draw_scroll(Canvas& canvas, const Box& bar, bool horizontal,
                 const Box& thumb, bool enabled);

[[nodiscard]] std::string png_of(const Canvas& canvas);

}  // namespace wfc::ui::drawn
