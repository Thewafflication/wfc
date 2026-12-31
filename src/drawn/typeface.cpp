#include "typeface.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>

namespace wfc::ui::drawn {
namespace {

// Adds one straight edge to the signed areas of the cells it crosses; their
// running sum along a row is the coverage.
void add_edge(std::vector<float>& cells, const int width, const int height,
              double x0, double y0, double x1, double y1) {
    if (y0 == y1) {
        return;
    }
    const double sign = y0 < y1 ? 1.0 : -1.0;
    if (sign < 0) {
        std::swap(x0, x1);
        std::swap(y0, y1);
    }
    const double slope = (x1 - x0) / (y1 - y0);
    double x = x0;
    if (y0 < 0) {
        x -= y0 * slope;
    }
    const int last = std::min(height, static_cast<int>(std::ceil(y1)));
    for (int y = std::max(0, static_cast<int>(y0)); y < last; ++y) {
        const double part = std::min(y + 1.0, y1) - std::max<double>(y, y0);
        const double next = x + slope * part;
        const double area = part * sign;
        const double low = std::min(x, next);
        const double high = std::max(x, next);
        const double base = std::floor(low);
        const int first = static_cast<int>(base);
        const int end = static_cast<int>(std::ceil(high));
        const auto add = [&](const int column, const double value) {
            const int at = std::clamp(column, 0, width - 1);
            cells[static_cast<std::size_t>(y * width + at)] +=
                static_cast<float>(value);
        };
        if (end <= first + 1) {
            const double middle = 0.5 * (x + next) - base;
            add(first, area - area * middle);
            add(first + 1, area * middle);
        } else {
            const double s = 1.0 / (high - low);
            const double f0 = low - base;
            const double a0 = 0.5 * s * (1 - f0) * (1 - f0);
            const double f1 = high - end + 1.0;
            const double am = 0.5 * s * f1 * f1;
            add(first, area * a0);
            if (end == first + 2) {
                add(first + 1, area * (1 - a0 - am));
            } else {
                const double a1 = s * (1.5 - f0);
                add(first + 1, area * (a1 - a0));
                for (int c = first + 2; c < end - 1; ++c) {
                    add(c, area * s);
                }
                const double a2 = a1 + (end - first - 3) * s;
                add(end - 1, area * (1 - a2 - am));
            }
            add(end, area * am);
        }
        x = next;
    }
}

}  // namespace

unsigned Typeface::u16(const std::size_t at) const {
    return at + 2U <= data_.size()
               ? static_cast<unsigned>(data_[at] << 8U) | data_[at + 1U]
               : 0U;
}
int Typeface::i16(const std::size_t at) const {
    return static_cast<std::int16_t>(u16(at));
}
std::uint32_t Typeface::u32(const std::size_t at) const {
    return (static_cast<std::uint32_t>(u16(at)) << 16U) | u16(at + 2U);
}

std::shared_ptr<Typeface> Typeface::load(const std::string& path) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        return nullptr;
    }
    auto face = std::make_shared<Typeface>();
    face->data_.assign(std::istreambuf_iterator<char>(stream),
                       std::istreambuf_iterator<char>());
    std::map<std::uint32_t, std::size_t> tables;
    const unsigned count = face->u16(4);
    for (unsigned i = 0; i < count; ++i) {
        const std::size_t at = 12U + 16U * i;
        tables[face->u32(at)] = face->u32(at + 8U);
    }
    const auto table = [&](const char* name) {
        std::uint32_t tag = 0;
        for (int i = 0; i < 4; ++i) {
            tag = (tag << 8U) | static_cast<unsigned char>(name[i]);
        }
        const auto found = tables.find(tag);
        return found == tables.end() ? std::size_t{0} : found->second;
    };
    const auto head = table("head");
    const auto hhea = table("hhea");
    face->glyf_ = table("glyf");
    face->loca_ = table("loca");
    face->hmtx_ = table("hmtx");
    const auto cmap = table("cmap");
    if (head == 0U || hhea == 0U || face->glyf_ == 0U || cmap == 0U) {
        return nullptr;
    }
    face->units_ = std::max(1, static_cast<int>(face->u16(head + 18U)));
    face->long_loca_ = face->u16(head + 50U) != 0U;
    face->ascender_ = face->i16(hhea + 4U);
    face->descender_ = face->i16(hhea + 6U);
    face->metrics_ = face->u16(hhea + 34U);
    face->glyphs_ = face->u16(table("maxp") + 4U);
    const unsigned maps = face->u16(cmap + 2U);
    for (unsigned i = 0; i < maps; ++i) {
        const std::size_t entry = cmap + 4U + 8U * i;
        const std::size_t map = cmap + face->u32(entry + 4U);
        if (face->u16(map) == 4U) {
            face->cmap_ = map;
        }
    }
    return face->cmap_ != 0U ? face : nullptr;
}

unsigned Typeface::index_of(const char32_t character) const {
    if (character > 0xFFFFU) {
        return 0U;
    }
    const unsigned segments = u16(cmap_ + 6U) / 2U;
    const std::size_t ends = cmap_ + 14U;
    const std::size_t starts = ends + 2U * segments + 2U;
    const std::size_t deltas = starts + 2U * segments;
    const std::size_t offsets = deltas + 2U * segments;
    for (unsigned i = 0; i < segments; ++i) {
        if (character > u16(ends + 2U * i)) {
            continue;
        }
        const unsigned start = u16(starts + 2U * i);
        if (character < start) {
            return 0U;
        }
        const unsigned offset = u16(offsets + 2U * i);
        const unsigned delta = u16(deltas + 2U * i);
        if (offset == 0U) {
            return (static_cast<unsigned>(character) + delta) & 0xFFFFU;
        }
        const unsigned found =
            u16(offsets + 2U * i + offset +
                2U * (static_cast<unsigned>(character) - start));
        return found == 0U ? 0U : (found + delta) & 0xFFFFU;
    }
    return 0U;
}

void Typeface::outline(const unsigned index, std::vector<Contour>& out,
                       const int depth) const {
    if (index >= glyphs_ || depth > 5) {
        return;
    }
    const auto place = [&](const unsigned i) {
        return long_loca_ ? static_cast<std::size_t>(u32(loca_ + 4U * i))
                          : static_cast<std::size_t>(u16(loca_ + 2U * i)) * 2U;
    };
    const std::size_t begin = place(index);
    if (begin == place(index + 1U)) {
        return;
    }
    std::size_t at = glyf_ + begin;
    const int contours = i16(at);
    at += 10U;
    if (contours < 0) {
        unsigned flags = 0;
        do {
            flags = u16(at);
            const unsigned part = u16(at + 2U);
            at += 4U;
            double dx = 0;
            double dy = 0;
            if ((flags & 1U) != 0U) {
                dx = i16(at);
                dy = i16(at + 2U);
                at += 4U;
            } else {
                dx = static_cast<std::int8_t>(data_[at]);
                dy = static_cast<std::int8_t>(data_[at + 1U]);
                at += 2U;
            }
            double a = 1;
            double b = 0;
            double c = 0;
            double d = 1;
            const auto f2 = [&](const std::size_t p) {
                return i16(p) / 16384.0;
            };
            if ((flags & 8U) != 0U) {
                a = d = f2(at);
                at += 2U;
            } else if ((flags & 0x40U) != 0U) {
                a = f2(at);
                d = f2(at + 2U);
                at += 4U;
            } else if ((flags & 0x80U) != 0U) {
                a = f2(at);
                b = f2(at + 2U);
                c = f2(at + 4U);
                d = f2(at + 6U);
                at += 8U;
            }
            std::vector<Contour> inner;
            outline(part, inner, depth + 1);
            for (auto& contour : inner) {
                for (auto& point : contour) {
                    const double x = point.x;
                    point.x = a * x + c * point.y + dx;
                    point.y = b * x + d * point.y + dy;
                }
                out.push_back(std::move(contour));
            }
        } while ((flags & 0x20U) != 0U);
        return;
    }
    std::vector<unsigned> ends;
    for (int i = 0; i < contours; ++i) {
        ends.push_back(u16(at));
        at += 2U;
    }
    at += 2U + u16(at);  // the instructions
    const unsigned total = ends.empty() ? 0U : ends.back() + 1U;
    std::vector<std::uint8_t> flags;
    while (flags.size() < total && at < data_.size()) {
        const std::uint8_t flag = data_[at++];
        flags.push_back(flag);
        if ((flag & 8U) != 0U && at < data_.size()) {
            for (int repeat = data_[at++]; repeat > 0; --repeat) {
                flags.push_back(flag);
            }
        }
    }
    flags.resize(total);
    std::vector<Point> points(total);
    const auto read = [&](const unsigned small, const unsigned same,
                          const auto member) {
        int value = 0;
        for (unsigned i = 0; i < total; ++i) {
            if ((flags[i] & small) != 0U) {
                const int step = at < data_.size() ? data_[at] : 0;
                ++at;
                value += (flags[i] & same) != 0U ? step : -step;
            } else if ((flags[i] & same) == 0U) {
                value += i16(at);
                at += 2U;
            }
            points[i].*member = value;
            points[i].on = (flags[i] & 1U) != 0U;
        }
    };
    read(2U, 16U, &Point::x);
    read(4U, 32U, &Point::y);
    unsigned from = 0;
    for (const unsigned end : ends) {
        if (end >= from && end < total) {
            out.emplace_back(points.begin() + from, points.begin() + end + 1);
        }
        from = end + 1U;
    }
}

const Typeface::Glyph& Typeface::glyph(const char32_t character,
                                       const int pixels) {
    const auto key = std::make_pair(character, pixels);
    if (const auto known = cache_.find(key); known != cache_.end()) {
        return known->second;
    }
    Glyph result;
    std::vector<Contour> contours;
    outline(index_of(character), contours, 0);
    const double scale = static_cast<double>(pixels) / units_;
    double left = 1e9;
    double right = -1e9;
    double low = 1e9;
    double high = -1e9;
    for (auto& contour : contours) {
        for (auto& point : contour) {
            point.x *= scale;
            point.y *= scale;
            left = std::min(left, point.x);
            right = std::max(right, point.x);
            low = std::min(low, point.y);
            high = std::max(high, point.y);
        }
    }
    if (left <= right) {
        result.left = static_cast<int>(std::floor(left));
        result.top = static_cast<int>(std::ceil(high));
        result.width = static_cast<int>(std::ceil(right)) - result.left + 2;
        result.height = result.top - static_cast<int>(std::floor(low)) + 1;
        std::vector<float> cells(
            static_cast<std::size_t>(result.width * result.height), 0.0F);
        const auto edge = [&](const Point& a, const Point& b) {
            add_edge(cells, result.width, result.height, a.x - result.left,
                     result.top - a.y, b.x - result.left, result.top - b.y);
        };
        for (const auto& contour : contours) {
            const std::size_t n = contour.size();
            if (n < 2U) {
                continue;
            }
            const auto half = [](const Point& a, const Point& b) {
                return Point{(a.x + b.x) / 2, (a.y + b.y) / 2, true};
            };
            std::size_t start = 0;
            while (start < n && !contour[start].on) {
                ++start;
            }
            Point current =
                start < n ? contour[start] : half(contour[0], contour[n - 1U]);
            if (start == n) {
                start = n - 1U;
            }
            const Point first = current;
            for (std::size_t i = 1; i <= n; ++i) {
                const Point& point = contour[(start + i) % n];
                if (point.on) {
                    edge(current, point);
                    current = point;
                    continue;
                }
                const Point& after = contour[(start + i + 1U) % n];
                const Point end = i == n     ? first
                                  : after.on ? after
                                             : half(point, after);
                constexpr int kSteps = 6;
                Point previous = current;
                for (int step = 1; step <= kSteps; ++step) {
                    const double t = static_cast<double>(step) / kSteps;
                    const double u = 1 - t;
                    const Point next{
                        u * u * current.x + 2 * u * t * point.x + t * t * end.x,
                        u * u * current.y + 2 * u * t * point.y + t * t * end.y,
                        true};
                    edge(previous, next);
                    previous = next;
                }
                current = end;
            }
            edge(current, first);
        }
        result.coverage.resize(cells.size());
        for (int y = 0; y < result.height; ++y) {
            float sum = 0;
            for (int x = 0; x < result.width; ++x) {
                const auto at = static_cast<std::size_t>(y * result.width + x);
                sum += cells[at];
                result.coverage[at] = static_cast<std::uint8_t>(
                    std::min(255.0F, std::abs(sum) * 255.0F + 0.5F));
            }
        }
    }
    return cache_.emplace(key, std::move(result)).first->second;
}

int Typeface::advance(const char32_t character, const int pixels) const {
    const unsigned index =
        std::min(index_of(character), metrics_ > 0U ? metrics_ - 1U : 0U);
    return static_cast<int>(u16(hmtx_ + 4U * index)) * pixels * 64 / units_;
}
int Typeface::ascent(const int pixels) const {
    return (ascender_ * pixels + units_ - 1) / units_;
}
int Typeface::descent(const int pixels) const {
    return (-descender_ * pixels + units_ - 1) / units_;
}

int Font::width(const std::u32string& text) const {
    int total = 0;
    for (const char32_t c : face != nullptr ? text : std::u32string{}) {
        // Whole pixels, as GDI sets text.
        total += (face->advance(c, pixels) + 32) / 64 + (bold ? 1 : 0);
    }
    return total;
}
int Font::advance(const char32_t c) const {
    return face == nullptr
               ? 0
               : (face->advance(c, pixels) + 32) / 64 + (bold ? 1 : 0);
}
int Font::height() const {
    return face == nullptr ? pixels
                           : face->ascent(pixels) + face->descent(pixels);
}

namespace {

[[nodiscard]] std::string lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](const char c) {
        return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    });
    return text;
}

// The TrueType files of the system: lower-case file name -> path.
[[nodiscard]] const std::map<std::string, std::string>& font_files() {
    static const std::map<std::string, std::string> files = [] {
        namespace fs = std::filesystem;
        std::map<std::string, std::string> found;
        std::vector<fs::path> folders{
            "/usr/share/fonts", "/usr/local/share/fonts", "/run/host/fonts"};
        if (const char* const home = std::getenv("HOME"); home != nullptr) {
            folders.push_back(fs::path(home) / ".fonts");
            folders.push_back(fs::path(home) / ".local/share/fonts");
        }
        for (const auto& folder : folders) {
            std::error_code error;
            fs::recursive_directory_iterator it(
                folder, fs::directory_options::skip_permission_denied, error);
            const fs::recursive_directory_iterator end;
            while (!error && it != end) {
                if (lower(it->path().extension().string()) == ".ttf") {
                    found.emplace(lower(it->path().filename().string()),
                                  it->path().string());
                }
                it.increment(error);
            }
        }
        return found;
    }();
    return files;
}

// The family in the name table of a font file, when it is ASCII.
[[nodiscard]] std::string family_name(const std::string& path) {
    std::ifstream stream(path, std::ios::binary);
    const auto bytes = [&](const std::uint32_t at, const std::size_t count) {
        std::string data(count, '\0');
        stream.clear();
        stream.seekg(static_cast<std::streamoff>(at));
        stream.read(data.data(), static_cast<std::streamsize>(count));
        return data;
    };
    const auto number = [](const std::string& data, const std::size_t at,
                           const int size) {
        std::uint32_t value = 0;
        for (int i = 0; i < size; ++i) {
            value = (value << 8U) | static_cast<unsigned char>(
                                        data[at + static_cast<std::size_t>(i)]);
        }
        return value;
    };
    const std::uint32_t tables = number(bytes(4, 2), 0, 2);
    for (std::uint32_t i = 0; i < std::min(tables, 64U); ++i) {
        const std::string entry = bytes(12U + 16U * i, 16);
        if (!entry.starts_with("name")) {
            continue;
        }
        const std::uint32_t start = number(entry, 8, 4);
        const std::string head = bytes(start, 6);
        const std::uint32_t names = std::min(number(head, 2, 2), 1000U);
        for (std::uint32_t n = 0; n < names; ++n) {
            const std::string record = bytes(start + 6U + 12U * n, 12);
            // The Windows entry of the family, in UTF-16.
            if (number(record, 0, 2) != 3U || number(record, 6, 2) != 1U) {
                continue;
            }
            const std::string wide =
                bytes(start + number(head, 4, 2) + number(record, 10, 2),
                      number(record, 8, 2));
            std::string name;
            for (std::size_t c = 0; c + 1U < wide.size(); c += 2U) {
                if (wide[c] != 0 ||
                    static_cast<unsigned char>(wide[c + 1U]) >= 0x80U) {
                    return {};
                }
                name.push_back(wide[c + 1U]);
            }
            return name;
        }
    }
    return {};
}

// The files to try for a font, best first, without the style ending, and by
// how much their letters are made smaller to fit the widths VB6 had.
struct Family {
    const char* regular;
    const char* bold;
    const char* italic;
    const char* bold_italic;
    double scale;
};
constexpr Family kSans[] = {
    {"arial.ttf", "arialbd.ttf", "ariali.ttf", "arialbi.ttf", 1.0},
    {"liberationsans-regular.ttf", "liberationsans-bold.ttf",
     "liberationsans-italic.ttf", "liberationsans-bolditalic.ttf", 1.0},
    {"arimo-regular.ttf", "arimo-bold.ttf", "arimo-italic.ttf",
     "arimo-bolditalic.ttf", 1.0},
    {"dejavusans.ttf", "dejavusans-bold.ttf", "dejavusans-oblique.ttf",
     "dejavusans-boldoblique.ttf", 0.9},
    {"notosans-regular.ttf", "notosans-bold.ttf", "notosans-italic.ttf",
     "notosans-bolditalic.ttf", 0.95},
    {"freesans.ttf", "freesansbold.ttf", "freesansoblique.ttf",
     "freesansboldoblique.ttf", 1.0},
};
constexpr Family kSerif[] = {
    {"times.ttf", "timesbd.ttf", "timesi.ttf", "timesbi.ttf", 1.0},
    {"liberationserif-regular.ttf", "liberationserif-bold.ttf",
     "liberationserif-italic.ttf", "liberationserif-bolditalic.ttf", 1.0},
    {"tinos-regular.ttf", "tinos-bold.ttf", "tinos-italic.ttf",
     "tinos-bolditalic.ttf", 1.0},
    {"dejavuserif.ttf", "dejavuserif-bold.ttf", "dejavuserif-italic.ttf",
     "dejavuserif-bolditalic.ttf", 0.88},
    {"notoserif-regular.ttf", "notoserif-bold.ttf", "notoserif-italic.ttf",
     "notoserif-bolditalic.ttf", 0.9},
};
constexpr Family kFixed[] = {
    {"cour.ttf", "courbd.ttf", "couri.ttf", "courbi.ttf", 1.0},
    {"liberationmono-regular.ttf", "liberationmono-bold.ttf",
     "liberationmono-italic.ttf", "liberationmono-bolditalic.ttf", 1.0},
    {"cousine-regular.ttf", "cousine-bold.ttf", "cousine-italic.ttf",
     "cousine-bolditalic.ttf", 1.0},
    {"dejavusansmono.ttf", "dejavusansmono-bold.ttf",
     "dejavusansmono-oblique.ttf", "dejavusansmono-boldoblique.ttf", 1.0},
    {"notosansmono-regular.ttf", "notosansmono-bold.ttf", nullptr, nullptr,
     1.0},
};

[[nodiscard]] std::shared_ptr<Typeface> open_font(const std::string& file) {
    static std::map<std::string, std::shared_ptr<Typeface>> open;
    const auto known = open.find(file);
    if (known != open.end()) {
        return known->second;
    }
    const auto& files = font_files();
    const auto found = files.find(file);
    auto face = found == files.end() ? nullptr : Typeface::load(found->second);
    open.emplace(file, face);
    return face;
}

}  // namespace

Font find_font(const std::string& name, const double points, const bool bold,
               const bool italic, const bool underline,
               const bool strikethrough) {
    Font font;
    font.underline = underline;
    font.strikethrough = strikethrough;
    const double height = points * 96.0 / 72.0;
    const auto size = [&](const double scale) {
        font.pixels =
            std::max(4, static_cast<int>(std::lround(height * scale)));
    };
    const std::string wanted = lower(name);
    const auto has = [&](const char* part) {
        return wanted.find(part) != std::string::npos;
    };
    // The very font, when a file has its name: "Comic Neue" -> comicneue.
    std::string file;
    for (const char c : wanted) {
        if (c != ' ') {
            file.push_back(c);
        }
    }
    for (const char* const ending : {".ttf", "-regular.ttf"}) {
        if ((font.face = open_font(file + ending)) != nullptr) {
            const std::string styled =
                file + (bold && italic ? "-bolditalic.ttf"
                        : bold         ? "-bold.ttf"
                        : italic       ? "-italic.ttf"
                                       : ending);
            if (auto face = open_font(styled); face != nullptr) {
                font.face = std::move(face);
            } else {
                font.bold = bold;
            }
            size(1.0);
            return font;
        }
    }
    const auto search = [&](const auto& families) {
        for (const Family& family : families) {
            const auto regular = open_font(family.regular);
            if (regular == nullptr) {
                continue;
            }
            const char* const styled = bold && italic ? family.bold_italic
                                       : bold         ? family.bold
                                       : italic       ? family.italic
                                                      : nullptr;
            const auto face = styled != nullptr ? open_font(styled) : nullptr;
            font.face = face != nullptr ? face : regular;
            font.bold = bold && face == nullptr;
            size(family.scale);
            return true;
        }
        return false;
    };
    const bool fixed = has("courier") || has("fixed") || has("terminal") ||
                       has("consol") || has("mono") || has("lucida con");
    const bool serif =
        !has("sans") && (has("times") || has("serif") || has("roman") ||
                         has("georgia") || has("garamond") || has("palatino"));
    if ((fixed && search(kFixed)) || (serif && search(kSerif)) ||
        search(kSans) || search(kSerif) || search(kFixed)) {
        return font;
    }
    for (const auto& [any, path] : font_files()) {
        if ((font.face = open_font(any)) != nullptr) {
            size(1.0);
            return font;
        }
    }
    return font;
}

std::vector<std::string> installed_fonts() {
    static const std::vector<std::string> names = [] {
        std::vector<std::string> found;
        for (const auto& [file, path] : font_files()) {
            std::string base = file.substr(0, file.size() - 4U);
            if (base.ends_with("-regular")) {
                base.resize(base.size() - 8U);
            }
            const std::string family = family_name(path);
            std::string key = lower(family);
            std::erase(key, ' ');
            if (!family.empty() && key == base) {
                found.push_back(family);
            }
        }
        std::sort(found.begin(), found.end());
        found.erase(std::unique(found.begin(), found.end()), found.end());
        return found;
    }();
    return names;
}

}  // namespace wfc::ui::drawn
