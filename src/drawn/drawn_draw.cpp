// The drawing methods of forms and picture boxes in the drawn host: each has
// a picture of its own that keeps what the program drew.

#include <algorithm>
#include <cmath>

#include "drawn_host.hpp"
#include "drawn_look.hpp"

namespace wfc::ui {

using namespace drawn;

namespace {

constexpr double kTurn = 6.283185307179586;

// An ellipse about the middle of a box, filled and then outlined.
struct Ellipse {
    double cx{0};
    double cy{0};
    double rx{0};
    double ry{0};
};

void fill_ellipse(Canvas& canvas, const Ellipse& e, const std::uint32_t ink) {
    for (int y = static_cast<int>(std::ceil(e.cy - e.ry)); y <= e.cy + e.ry;
         ++y) {
        const double t = (y - e.cy) / std::max(e.ry, 0.5);
        const double half = e.rx * std::sqrt(std::max(0.0, 1.0 - t * t));
        canvas.fill(Box{static_cast<int>(std::lround(e.cx - half)), y,
                        static_cast<int>(std::lround(e.cx + half)) + 1, y + 1},
                    ink);
    }
}

void dot(Canvas& canvas, const double x, const double y, const int size,
         const std::uint32_t ink) {
    const int left = static_cast<int>(std::lround(x)) - size / 2;
    const int top = static_cast<int>(std::lround(y)) - size / 2;
    canvas.fill(Box{left, top, left + size, top + size}, ink);
}

void draw_ellipse(Canvas& canvas, const Ellipse& e, const double from,
                  const double to, const int size, const std::uint32_t ink) {
    const int steps = std::max(16, static_cast<int>((e.rx + e.ry) * 4));
    for (int i = 0; i <= steps; ++i) {
        const double angle = from + (to - from) * i / steps;
        dot(canvas, e.cx + e.rx * std::cos(angle),
            e.cy - e.ry * std::sin(angle), size, ink);
    }
}

void thick_line(Canvas& canvas, const int x1, const int y1, const int x2,
                const int y2, const int size, const std::uint32_t ink) {
    const bool flat = std::abs(x2 - x1) > std::abs(y2 - y1);
    for (int i = 0; i < size; ++i) {
        const int d = i - size / 2;
        canvas.line(x1 + (flat ? 0 : d), y1 + (flat ? d : 0),
                    x2 + (flat ? 0 : d), y2 + (flat ? d : 0), ink);
    }
}

void outline(Canvas& canvas, const Box& box, const int size,
             const std::uint32_t ink) {
    for (int i = 0; i < size; ++i) {
        const int d = i - size / 2;
        canvas.rim(
            Box{box.left + d, box.top + d, box.right - d, box.bottom - d}, ink,
            ink);
    }
}

// A rectangle with round corners of a radius.
void round_box(Canvas& canvas, const Box& box, const double rx, const double ry,
               const int size, const std::uint32_t ink,
               const std::optional<std::uint32_t> inside) {
    const int right = box.right - 1;
    const int bottom = box.bottom - 1;
    if (inside) {
        for (int y = box.top; y < box.bottom; ++y) {
            const double from = std::min(y - box.top, bottom - y);
            const double t = from < ry ? (ry - from) / ry : 0.0;
            const int cut = static_cast<int>(std::lround(
                rx * (1.0 - std::sqrt(std::max(0.0, 1.0 - t * t)))));
            canvas.fill(Box{box.left + cut, y, box.right - cut, y + 1},
                        *inside);
        }
    }
    if (size <= 0) {
        return;
    }
    const int dx = static_cast<int>(std::lround(rx));
    const int dy = static_cast<int>(std::lround(ry));
    thick_line(canvas, box.left + dx, box.top, right - dx, box.top, size, ink);
    thick_line(canvas, box.left + dx, bottom, right - dx, bottom, size, ink);
    thick_line(canvas, box.left, box.top + dy, box.left, bottom - dy, size,
               ink);
    thick_line(canvas, right, box.top + dy, right, bottom - dy, size, ink);
    draw_ellipse(canvas, {right - rx, box.top + ry, rx, ry}, 0, kTurn / 4, size,
                 ink);
    draw_ellipse(canvas, {box.left + rx, box.top + ry, rx, ry}, kTurn / 4,
                 kTurn / 2, size, ink);
    draw_ellipse(canvas, {box.left + rx, bottom - ry, rx, ry}, kTurn / 2,
                 kTurn * 3 / 4, size, ink);
    draw_ellipse(canvas, {right - rx, bottom - ry, rx, ry}, kTurn * 3 / 4,
                 kTurn, size, ink);
}

}  // namespace

// The picture of a form or picture box: it grows with the window and keeps
// what was drawn.
Canvas& DrawnHost::surface(Window& window) {
    const int width = std::clamp(px(window.bounds.width), 1, 16000);
    const int height = std::clamp(px(window.bounds.height), 1, 16000);
    if (window.surface == nullptr) {
        window.surface = std::make_unique<Canvas>(width, height, window.paper);
    } else if (window.surface->width() < width ||
               window.surface->height() < height) {
        auto larger = std::make_unique<Canvas>(
            std::max(width, window.surface->width()),
            std::max(height, window.surface->height()), window.paper);
        larger->copy(*window.surface, 0, 0);
        window.surface = std::move(larger);
    }
    return *window.surface;
}

void DrawnHost::draw(const WindowId window, const DrawOp& op) {
    Window* entry = find(window);
    if (entry == nullptr) {
        return;
    }
    Canvas& canvas = surface(*entry);
    const std::uint32_t color = rgb(op.color);
    const int size = std::max(op.draw_width, 1);
    const bool filled = op.fill_style != 1;
    if (op.kind == "cls") {
        entry->paper = color;
        canvas.fill(canvas.whole(), color);
    } else if (op.kind == "pset") {
        dot(canvas, px(op.x1), px(op.y1), size, color);
    } else if (op.kind == "line") {
        const int x1 = px(op.x1);
        const int y1 = px(op.y1);
        const int x2 = px(op.x2);
        const int y2 = px(op.y2);
        const Box box{std::min(x1, x2), std::min(y1, y2), std::max(x1, x2) + 1,
                      std::max(y1, y2) + 1};
        if (op.box && op.filled) {
            canvas.fill(box, color);
        } else if (op.box) {
            if (filled) {
                canvas.fill(box, rgb(op.fill_color));
            }
            outline(canvas, box, size, color);
        } else {
            thick_line(canvas, x1, y1, x2, y2, size, color);
        }
    } else if (op.kind == "circle") {
        const double rx = std::max(px(op.radius), 1);
        const double ry =
            std::max(static_cast<double>(std::lround(rx * op.aspect)), 1.0);
        const Ellipse ellipse{static_cast<double>(px(op.x1)),
                              static_cast<double>(px(op.y1)), rx, ry};
        if (filled && !op.arc) {
            fill_ellipse(canvas, ellipse, rgb(op.fill_color));
        }
        const double from = op.arc ? std::abs(op.start) : 0.0;
        double to = op.arc ? std::abs(op.end) : kTurn;
        if (to <= from) {
            to += kTurn;
        }
        draw_ellipse(canvas, ellipse, from, to, size, color);
    } else if (op.kind == "shape") {
        Box box{px(op.x1), px(op.y1), px(op.x1) + std::max(px(op.x2), 1),
                px(op.y1) + std::max(px(op.y2), 1)};
        const int type = static_cast<int>(op.radius);
        if (type == 1 || type == 3 || type == 5) {
            const int side = std::min(box.width(), box.height());
            box.right = box.left + side;
            box.bottom = box.top + side;
        }
        const int pen = op.draw_style == 5 ? 0 : size;
        const auto inside =
            filled ? std::optional{rgb(op.fill_color)} : std::nullopt;
        if (type == 2 || type == 3) {
            const double rx = (box.width() - 1) / 2.0;
            const double ry = (box.height() - 1) / 2.0;
            const Ellipse ellipse{box.left + rx, box.top + ry, rx, ry};
            if (inside) {
                fill_ellipse(canvas, ellipse, *inside);
            }
            if (pen > 0) {
                draw_ellipse(canvas, ellipse, 0, kTurn, pen, color);
            }
        } else if (type == 4 || type == 5) {
            round_box(canvas, box, box.width() / 8.0, box.height() / 8.0, pen,
                      color, inside);
        } else {
            if (inside) {
                canvas.fill(box, *inside);
            }
            outline(canvas, box, pen, color);
        }
    } else if (op.kind == "edge") {
        const Box box{px(op.x1), px(op.y1), px(op.x1) + std::max(px(op.x2), 1),
                      px(op.y1) + std::max(px(op.y2), 1)};
        draw_edge(canvas, box, op.flat ? Edge::line : Edge::sunken);
    } else if (op.kind == "picture") {
        const auto found = pictures_.find(op.picture);
        if (found == pictures_.end()) {
            return;
        }
        const Image& image = found->second.image;
        const Box box{px(op.x1), px(op.y1), px(op.x1) + std::max(px(op.x2), 1),
                      px(op.y1) + std::max(px(op.y2), 1)};
        if (op.has_source && op.source_width > 0 && op.source_height > 0) {
            canvas.draw(image, box, op.source_x / 15.0, op.source_y / 15.0,
                        op.source_width / 15.0, op.source_height / 15.0);
        } else {
            canvas.draw(image, box, 0, 0, image.width, image.height);
        }
    } else if (op.kind == "text") {
        const Font font = font_of(op.font);
        int y = px(op.y1);
        std::u32string line;
        for (const char32_t c : decode_utf8(op.text) + U"\n") {
            if (c == U'\n') {
                canvas.text(px(op.x1), y, line, font, color);
                line.clear();
                y += font.height();
            } else if (c != U'\r') {
                line.push_back(c);
            }
        }
    }
    changed(window);
}

long DrawnHost::load_picture(const std::string& bytes) {
    for (auto& [id, picture] : pictures_) {
        if (picture.bytes == bytes) {
            ++picture.uses;
            return id;
        }
    }
    auto image = decode_image(bytes);
    if (!image) {
        return 0;
    }
    const long id = next_picture_++;
    pictures_[id] = Picture{bytes, std::move(*image), 1};
    return id;
}

void DrawnHost::release_picture(const long id) {
    const auto found = pictures_.find(id);
    if (found != pictures_.end() && --found->second.uses <= 0) {
        pictures_.erase(found);
    }
}

// The surface as a .bmp file of 24 bits a pixel.
std::string DrawnHost::surface_image(const WindowId window) {
    Window* entry = find(window);
    if (entry == nullptr) {
        return {};
    }
    const Canvas& canvas = surface(*entry);
    const int width =
        std::min(canvas.width(), std::max(px(entry->bounds.width), 1));
    const int height =
        std::min(canvas.height(), std::max(px(entry->bounds.height), 1));
    std::string out;
    const auto put = [&](const std::uint32_t value, const int bytes) {
        for (int i = 0; i < bytes; ++i) {
            out.push_back(
                static_cast<char>(value >> (8U * unsigned(i)) & 255U));
        }
    };
    const auto stride = static_cast<std::uint32_t>((width * 3 + 3) / 4 * 4);
    const std::uint32_t size = stride * static_cast<std::uint32_t>(height);
    out += "BM";
    put(54U + size, 4);
    put(0, 4);
    put(54, 4);
    put(40, 4);
    put(static_cast<std::uint32_t>(width), 4);
    put(static_cast<std::uint32_t>(height), 4);
    put(1, 2);
    put(24, 2);
    put(0, 4);
    put(size, 4);
    put(3780, 4);  // 96 dots an inch, in dots a meter
    put(3780, 4);
    put(0, 4);
    put(0, 4);
    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            put(canvas.pixels()[static_cast<std::size_t>(y) *
                                    static_cast<std::size_t>(canvas.width()) +
                                static_cast<std::size_t>(x)],
                3);
        }
        out.append(stride - static_cast<std::uint32_t>(width) * 3U, '\0');
    }
    return out;
}

std::optional<long> DrawnHost::pixel(const WindowId window, const double x,
                                     const double y) const {
    const Window* entry = find(window);
    if (entry == nullptr || entry->surface == nullptr ||
        !entry->surface->whole().holds(px(x), px(y))) {
        return std::nullopt;
    }
    const std::uint32_t color =
        entry->surface
            ->pixels()[static_cast<std::size_t>(px(y)) *
                           static_cast<std::size_t>(entry->surface->width()) +
                       static_cast<std::size_t>(px(x))];
    return static_cast<long>(rgb(static_cast<long>(color)));
}

TextMetrics DrawnHost::measure_text(const WindowId window,
                                    const std::string& text,
                                    const FontSpec& spec) const {
    static_cast<void>(window);
    const Font font = font_of(spec);
    int widest = 0;
    int lines = 0;
    std::u32string line;
    for (const char32_t c : decode_utf8(text) + U"\n") {
        if (c == U'\n') {
            widest = std::max(widest, font.width(line));
            line.clear();
            ++lines;
        } else if (c != U'\r') {
            line.push_back(c);
        }
    }
    return TextMetrics{widest * 15.0, lines * font.height() * 15.0};
}

}  // namespace wfc::ui
