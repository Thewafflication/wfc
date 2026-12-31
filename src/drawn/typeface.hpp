// TrueType fonts read and drawn by WFC itself (ADR-0016): no font library is
// needed. Internal to the WFC runtime; not part of the public API.
#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace wfc::ui::drawn {

// One TrueType font file: outlines filled with exact coverage.
class Typeface {
public:
    struct Glyph {
        int left{0};
        int top{0};  // above the base line
        int width{0};
        int height{0};
        std::vector<std::uint8_t> coverage;
    };
    [[nodiscard]] static std::shared_ptr<Typeface> load(
        const std::string& path);
    [[nodiscard]] const Glyph& glyph(char32_t character, int pixels);
    // In 1/64 pixels.
    [[nodiscard]] int advance(char32_t character, int pixels) const;
    [[nodiscard]] int ascent(int pixels) const;
    [[nodiscard]] int descent(int pixels) const;

private:
    struct Point {
        double x{0};
        double y{0};
        bool on{true};
    };
    using Contour = std::vector<Point>;
    [[nodiscard]] unsigned u16(std::size_t at) const;
    [[nodiscard]] int i16(std::size_t at) const;
    [[nodiscard]] std::uint32_t u32(std::size_t at) const;
    [[nodiscard]] unsigned index_of(char32_t character) const;
    void outline(unsigned index, std::vector<Contour>& out, int depth) const;

    std::vector<std::uint8_t> data_;
    std::size_t cmap_{0};
    std::size_t glyf_{0};
    std::size_t loca_{0};
    std::size_t hmtx_{0};
    unsigned glyphs_{0};
    unsigned metrics_{0};
    int units_{1000};
    int ascender_{0};
    int descender_{0};
    bool long_loca_{false};
    std::map<std::pair<char32_t, int>, Glyph> cache_;
};

struct Font {
    std::shared_ptr<Typeface> face;
    int pixels{11};
    bool bold{false};
    bool underline{false};
    bool strikethrough{false};
    [[nodiscard]] int advance(char32_t c) const;
    [[nodiscard]] int width(const std::u32string& text) const;
    [[nodiscard]] int height() const;
};

// The font of the system that comes closest to a VB font name; the same face
// for the same request. Null only when the system has no TrueType font.
[[nodiscard]] Font find_font(const std::string& name, double points, bool bold,
                             bool italic, bool underline, bool strikethrough);

// The names of the fonts of the system that find_font finds by their name.
[[nodiscard]] std::vector<std::string> installed_fonts();

}  // namespace wfc::ui::drawn
