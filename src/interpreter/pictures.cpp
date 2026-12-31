// Picture objects (StdPicture), header parsing, LoadPicture and SavePicture
// (REQ-0291). Internal to the WFC evaluator; not part of the public API.

#include "pictures.hpp"

#include "host_path.hpp"

#ifdef _WIN32
#include "../ui/gdi_draw.hpp"
#endif

#include <atomic>
#include <cstdint>
#include <fstream>
#include <iterator>

namespace wfc::detail {
namespace {

[[nodiscard]] std::uint32_t le32(const std::string& data,
                                 const std::size_t at) {
    std::uint32_t value = 0;
    for (std::size_t i = 0; i < 4U && at + i < data.size(); ++i) {
        value |=
            static_cast<std::uint32_t>(static_cast<unsigned char>(data[at + i]))
            << (8U * i);
    }
    return value;
}

[[nodiscard]] std::uint32_t le16(const std::string& data,
                                 const std::size_t at) {
    std::uint32_t value = 0;
    for (std::size_t i = 0; i < 2U && at + i < data.size(); ++i) {
        value |=
            static_cast<std::uint32_t>(static_cast<unsigned char>(data[at + i]))
            << (8U * i);
    }
    return value;
}

[[nodiscard]] std::uint32_t be16(const std::string& data,
                                 const std::size_t at) {
    return at + 1U < data.size() ? (static_cast<std::uint32_t>(
                                        static_cast<unsigned char>(data[at]))
                                    << 8U) |
                                       static_cast<unsigned char>(data[at + 1U])
                                 : 0U;
}

[[nodiscard]] std::uint32_t be32(const std::string& data,
                                 const std::size_t at) {
    return (be16(data, at) << 16U) | be16(data, at + 2U);
}

// Pixels at the screen's 96 dpi as HIMETRIC.
[[nodiscard]] long himetric(const std::uint32_t pixels) {
    return static_cast<long>(
        (static_cast<std::uint64_t>(pixels) * 2540U + 48U) / 96U);
}

[[nodiscard]] unsigned char byte_at(const std::string& data,
                                    const std::size_t at) {
    return static_cast<unsigned char>(data[at]);
}

// A GIF may carry the size a program lays it out at in a comment
// ("wfc:size=WxH", pixels at 96 dpi), so that a sprite drawn with more
// pixels keeps its place in the layout and is only resampled.
[[nodiscard]] bool gif_design_size(const std::string& bytes,
                                   std::uint32_t& width,
                                   std::uint32_t& height) {
    std::size_t at = 13;
    if (bytes.size() > 10U && (byte_at(bytes, 10) & 0x80U) != 0U) {
        at += 3U * (1U << ((byte_at(bytes, 10) & 7U) + 1U));
    }
    while (at + 2U < bytes.size() && byte_at(bytes, at) == 0x21U) {
        const auto label = byte_at(bytes, at + 1U);
        std::size_t cursor = at + 2U;
        std::string text;
        while (cursor < bytes.size() && byte_at(bytes, cursor) != 0U) {
            const std::size_t length = byte_at(bytes, cursor);
            text.append(bytes, cursor + 1U, length);
            cursor += 1U + length;
        }
        if (label == 0xFEU && text.compare(0, 9, "wfc:size=") == 0) {
            std::uint32_t values[2] = {0, 0};
            int index = 0;
            for (std::size_t i = 9; i < text.size() && index < 2; ++i) {
                if (text[i] >= '0' && text[i] <= '9') {
                    values[index] = values[index] * 10U +
                                    static_cast<std::uint32_t>(text[i] - '0');
                } else {
                    ++index;
                }
            }
            if (values[0] > 0U && values[1] > 0U) {
                width = values[0];
                height = values[1];
                return true;
            }
        }
        at = cursor + 1U;
    }
    return false;
}

}  // namespace

bool read_picture_header(const std::string& bytes, PictureInfo& info) {
    info = PictureInfo{};
    if (bytes.size() < 14U) {
        return false;
    }
    if (bytes[0] == 'B' && bytes[1] == 'M') {
        // BITMAPFILEHEADER, then a BITMAPCOREHEADER or BITMAPINFOHEADER.
        const std::uint32_t header_size = le32(bytes, 14);
        std::uint32_t width = 0;
        std::uint32_t height = 0;
        if (header_size == 12U) {
            width = le16(bytes, 18);
            height = le16(bytes, 20);
        } else if (header_size >= 40U && bytes.size() >= 26U) {
            width = le32(bytes, 18);
            const auto signed_height =
                static_cast<std::int32_t>(le32(bytes, 22));
            height = static_cast<std::uint32_t>(
                signed_height < 0 ? -signed_height : signed_height);
        } else {
            return false;
        }
        long wide = himetric(width);
        long high = himetric(height);
        if (header_size >= 40U && bytes.size() >= 54U &&
            le32(bytes, 50) == 0x57464321U && le32(bytes, 38) != 0U &&
            le32(bytes, 42) != 0U) {
            // A picture of a surface made by the host keeps the resolution of
            // the window it was taken from.
            wide = static_cast<long>(static_cast<std::uint64_t>(width) *
                                     100000U / le32(bytes, 38));
            high = static_cast<long>(static_cast<std::uint64_t>(height) *
                                     100000U / le32(bytes, 42));
        }
        info = PictureInfo{PictureType::bitmap, wide, high};
        return width != 0U && height != 0U;
    }
    if (byte_at(bytes, 0) == 0 && byte_at(bytes, 1) == 0 &&
        (byte_at(bytes, 2) == 1 || byte_at(bytes, 2) == 2) &&
        byte_at(bytes, 3) == 0 && le16(bytes, 4) >= 1U && bytes.size() >= 22U) {
        const std::uint32_t width =
            byte_at(bytes, 6) == 0 ? 256U : byte_at(bytes, 6);
        const std::uint32_t height =
            byte_at(bytes, 7) == 0 ? 256U : byte_at(bytes, 7);
        info =
            PictureInfo{PictureType::icon, himetric(width), himetric(height)};
        return true;
    }
    if (bytes.compare(0, 4, "GIF8") == 0) {
        std::uint32_t design_width = le16(bytes, 6);
        std::uint32_t design_height = le16(bytes, 8);
        static_cast<void>(gif_design_size(bytes, design_width, design_height));
        info = PictureInfo{PictureType::bitmap, himetric(design_width),
                           himetric(design_height)};
        return true;
    }
    if (byte_at(bytes, 0) == 0xFFU && byte_at(bytes, 1) == 0xD8U) {
        std::size_t at = 2;
        while (at + 9U < bytes.size()) {
            if (byte_at(bytes, at) != 0xFFU) {
                ++at;
                continue;
            }
            const auto marker = byte_at(bytes, at + 1U);
            if (marker == 0xD8U || marker == 0x01U ||
                (marker >= 0xD0U && marker <= 0xD7U) || marker == 0xFFU) {
                ++at;
                continue;
            }
            if (marker >= 0xC0U && marker <= 0xCFU && marker != 0xC4U &&
                marker != 0xC8U && marker != 0xCCU) {
                info = PictureInfo{PictureType::bitmap,
                                   himetric(be16(bytes, at + 7U)),
                                   himetric(be16(bytes, at + 5U))};
                return true;
            }
            at += 2U + be16(bytes, at + 2U);
        }
        return false;
    }
    if (byte_at(bytes, 0) == 0x89U && bytes.compare(1, 3, "PNG") == 0 &&
        bytes.size() >= 24U) {
        info = PictureInfo{PictureType::bitmap, himetric(be32(bytes, 16)),
                           himetric(be32(bytes, 20))};
        return true;
    }
    if (le32(bytes, 0) == 0x9AC6CDD7U && bytes.size() >= 22U) {
        // Placeable WMF: bounding box in metafile units, units per inch.
        const auto left = static_cast<std::int16_t>(le16(bytes, 6));
        const auto top = static_cast<std::int16_t>(le16(bytes, 8));
        const auto right = static_cast<std::int16_t>(le16(bytes, 10));
        const auto bottom = static_cast<std::int16_t>(le16(bytes, 12));
        const long inch =
            le16(bytes, 14) != 0U ? static_cast<long>(le16(bytes, 14)) : 1440L;
        info = PictureInfo{PictureType::metafile,
                           static_cast<long>((right - left) * 2540L / inch),
                           static_cast<long>((bottom - top) * 2540L / inch)};
        return true;
    }
    if (bytes.size() >= 88U && le32(bytes, 0) == 1U &&
        le32(bytes, 40) == 0x464D4520U) {
        // EMF: the frame rectangle is in 0.01 mm.
        info = PictureInfo{
            PictureType::enhanced_metafile,
            static_cast<long>(static_cast<std::int32_t>(le32(bytes, 32)) -
                              static_cast<std::int32_t>(le32(bytes, 24))),
            static_cast<long>(static_cast<std::int32_t>(le32(bytes, 36)) -
                              static_cast<std::int32_t>(le32(bytes, 28)))};
        return true;
    }
    return false;
}

bool PictureObject::has_member(const std::string& member) const {
    return member == "handle" || member == "type" || member == "width" ||
           member == "height" || member == "hpal" || member == "render" ||
           member == "keeporiginalformat" || member == "attributes" ||
           member == "curdc" || member == "picturechanged" ||
           member == "selectpicture" || member == "sethdc" ||
           member == "saveasfile" || member == "_default";
}

void PictureObject::release_ole() noexcept {
#ifdef _WIN32
    if (ole != nullptr) {
        static_cast<IPicture*>(ole)->Release();
        ole = nullptr;
    }
#endif
}

namespace {

constexpr Integer kInvalidPointer = static_cast<Integer>(0x80004003U);

[[nodiscard]] long long whole_number(const CallArgument& argument) {
    return is_number(argument.value)
               ? static_cast<long long>(as_double(argument.value))
               : 0LL;
}

#ifdef _WIN32
// The OLE picture of `picture`, made from its bytes when first needed;
// nullptr for an empty picture.
[[nodiscard]] IPicture* ole_picture(PictureObject& picture) {
    if (picture.ole == nullptr && !picture.bytes.empty()) {
        picture.ole = ui::gdi_load_picture(picture.bytes);
    }
    return static_cast<IPicture*>(picture.ole);
}

// A handle as a program holds it (a Long) and back.
[[nodiscard]] Integer handle_value(const void* handle) {
    return static_cast<Integer>(reinterpret_cast<std::intptr_t>(handle));
}

[[nodiscard]] HDC dc_of(const CallArgument& argument) {
    return reinterpret_cast<HDC>(static_cast<std::intptr_t>(
        static_cast<Integer>(whole_number(argument))));
}

[[nodiscard]] bool succeeded(const HRESULT result, NativeFailure& failure) {
    if (SUCCEEDED(result)) {
        return true;
    }
    failure = NativeFailure{static_cast<Integer>(result), "Automation error"};
    return false;
}

void write_back(CallArgument& argument, const Integer value) {
    if (argument.byref_target != nullptr) {
        *argument.byref_target = Value{value};
    }
}
#endif

}  // namespace

bool PictureObject::get(Interpreter&, const std::string& member,
                        std::vector<CallArgument>& arguments, Value& result,
                        NativeFailure& failure) {
#ifdef _WIN32
    IPicture* const picture =
        member == "render" || member == "selectpicture" || member == "curdc" ||
                member == "keeporiginalformat" || member == "picturechanged" ||
                member == "saveasfile"
            ? ole_picture(*this)
            : nullptr;
    if (picture != nullptr) {
        // IPicture.Render hdc, x, y, cx, cy, xSrc, ySrc, cxSrc, cySrc,
        // prcWBounds draws on a device context of the program.
        if (member == "render") {
            if (arguments.size() < 9U) {
                failure = NativeFailure{450,
                                        "Wrong number of arguments or "
                                        "invalid property assignment"};
                return true;
            }
            long long a[9];
            for (std::size_t i = 0; i < 9U; ++i) {
                a[i] = whole_number(arguments[i]);
            }
            static_cast<void>(succeeded(
                picture->Render(dc_of(arguments[0]), static_cast<LONG>(a[1]),
                                static_cast<LONG>(a[2]),
                                static_cast<LONG>(a[3]),
                                static_cast<LONG>(a[4]),
                                static_cast<OLE_XPOS_HIMETRIC>(a[5]),
                                static_cast<OLE_YPOS_HIMETRIC>(a[6]),
                                static_cast<OLE_XSIZE_HIMETRIC>(a[7]),
                                static_cast<OLE_YSIZE_HIMETRIC>(a[8]), nullptr),
                failure));
            result = Value{Empty{}};
            return true;
        }
        // IPicture.SelectPicture hdcIn, phdcOut, phbmpOut
        if (member == "selectpicture") {
            if (arguments.size() != 3U) {
                failure = NativeFailure{450,
                                        "Wrong number of arguments or "
                                        "invalid property assignment"};
                return true;
            }
            HDC previous = nullptr;
            OLE_HANDLE bitmap = 0;
            if (succeeded(picture->SelectPicture(dc_of(arguments[0]), &previous,
                                                 &bitmap),
                          failure)) {
                write_back(arguments[1], handle_value(previous));
                write_back(arguments[2], static_cast<Integer>(bitmap));
            }
            result = Value{Empty{}};
            return true;
        }
        if (member == "curdc") {
            HDC dc = nullptr;
            static_cast<void>(succeeded(picture->get_CurDC(&dc), failure));
            result = Value{handle_value(dc)};
            return true;
        }
        if (member == "keeporiginalformat") {
            BOOL keep = FALSE;
            static_cast<void>(
                succeeded(picture->get_KeepOriginalFormat(&keep), failure));
            result = Value{keep != FALSE};
            return true;
        }
        if (member == "picturechanged") {
            static_cast<void>(succeeded(picture->PictureChanged(), failure));
            result = Value{Empty{}};
            return true;
        }
    }
#endif
    if (member == "saveasfile") {
        // IPicture.SaveAsFile pstm, fSaveMemCopy, pcbSize: pstm is the
        // address of an IStream, which only a 32-bit program can hold in a
        // Long.
        const long long stream =
            arguments.empty() ? 0 : whole_number(arguments[0]);
#ifdef _WIN32
        if constexpr (sizeof(void*) == 4U) {
            if (stream != 0 && arguments.size() == 3U &&
                ole_picture(*this) != nullptr) {
                LONG size = 0;
                if (succeeded(
                        static_cast<IPicture*>(ole)->SaveAsFile(
                            reinterpret_cast<IStream*>(
                                static_cast<std::intptr_t>(stream)),
                            whole_number(arguments[1]) != 0 ? TRUE : FALSE,
                            &size),
                        failure)) {
                    write_back(arguments[2], static_cast<Integer>(size));
                }
                result = Value{Empty{}};
                return true;
            }
        }
#endif
        static_cast<void>(stream);
        failure = NativeFailure{kInvalidPointer, "Automation error"};
        return true;
    }
    if (member == "sethdc" || member == "selectpicture") {
        // SetHdc is listed by the type library but is not in the IPicture
        // vtable (VB6 itself crashes on it): nothing to do. An empty
        // picture selects nothing.
        result = Value{Empty{}};
        return true;
    }
    if (member == "handle" || member == "_default") {
        result = Value{static_cast<Integer>(handle)};
#ifdef _WIN32
        // The GDI handle of the OLE picture, which a program can hand to
        // the API (SelectObject, DrawIconEx), as in VB6.
        if (!bytes.empty()) {
            if (IPicture* const decoded = ole_picture(*this)) {
                OLE_HANDLE real = 0;
                if (SUCCEEDED(decoded->get_Handle(&real)) && real != 0) {
                    result = Value{static_cast<Integer>(real)};
                }
            }
        }
#endif
    } else if (member == "type") {
        result = Value{static_cast<Int16>(info.type)};
    } else if (member == "width") {
        result = Value{static_cast<Integer>(info.width)};
    } else if (member == "height") {
        result = Value{static_cast<Integer>(info.height)};
    } else if (member == "hpal") {
        result = Value{static_cast<Integer>(palette)};
    } else if (member == "keeporiginalformat") {
        result = Value{keep_original};
    } else if (member == "attributes") {
        // PICTURE_SCALABLE (1) for metafiles, PICTURE_TRANSPARENT (2) for
        // icons.
        result = Value{static_cast<Integer>(
            static_cast<int>(info.type) == 2 || static_cast<int>(info.type) == 4
                ? 1
            : static_cast<int>(info.type) == 3 ? 2
                                               : 0)};
    } else if (member == "curdc") {
        result = Value{Integer{0}};  // never selected into a device context
    } else if (member == "picturechanged" || member == "render") {
        result = Value{Empty{}};  // drawing happens through PaintPicture
    } else {
        return false;
    }
    return true;
}

bool PictureObject::put(Interpreter&, const std::string& member,
                        std::vector<CallArgument>&, const Value& value,
                        NativeFailure& failure) {
    if (!has_member(member)) {
        return false;
    }
    if (member == "keeporiginalformat") {
        keep_original = std::holds_alternative<bool>(value)
                            ? std::get<bool>(value)
                            : is_number(value) && as_double(value) != 0.0;
#ifdef _WIN32
        if (IPicture* const picture = ole_picture(*this)) {
            // A picture made from a file refuses (E_FAIL), as in VB6.
            static_cast<void>(succeeded(
                picture->put_KeepOriginalFormat(keep_original ? TRUE : FALSE),
                failure));
            BOOL keep = FALSE;
            if (SUCCEEDED(picture->get_KeepOriginalFormat(&keep))) {
                keep_original = keep != FALSE;
            }
        }
#endif
        return true;
    }
    if (member == "hpal") {
        palette = is_number(value) ? static_cast<long>(as_double(value)) : 0;
        return true;
    }
    failure = NativeFailure{383, "Property is read-only"};
    return true;
}

PictureObject* picture_of(const Value& value) {
    const auto* holder = std::get_if<ObjectInstance>(&value);
    if (holder == nullptr || holder->data == nullptr) {
        return nullptr;
    }
    return dynamic_cast<PictureObject*>(holder->data->native.get());
}

namespace {

std::atomic<long> next_handle{0x1001};

}  // namespace

Value make_picture_value(std::string bytes, const PictureInfo& info) {
    auto object = std::make_shared<PictureObject>(std::move(bytes), info);
    object->handle = next_handle.fetch_add(4);
    auto data = std::make_shared<InstanceData>();
    data->class_name = "wfcnative";
    data->native = std::move(object);
    return Value{ObjectInstance{std::move(data)}};
}

namespace {

void append_number(std::string& bytes, const std::size_t size,
                   const std::uint32_t value) {
    for (std::size_t i = 0; i < size; ++i) {
        bytes.push_back(static_cast<char>((value >> (8U * i)) & 0xFFU));
    }
}

// The header of a bitmap with 32 bits for each pixel.
void append_bitmap_header(std::string& bytes, const long width,
                          const long height, const std::uint32_t size) {
    append_number(bytes, 4, 40);
    append_number(bytes, 4, static_cast<std::uint32_t>(width));
    append_number(bytes, 4, static_cast<std::uint32_t>(height));
    append_number(bytes, 2, 1);
    append_number(bytes, 2, 32);
    append_number(bytes, 4, 0);
    append_number(bytes, 4, size);
    for (int i = 0; i < 4; ++i) {
        append_number(bytes, 4, 0);
    }
}

[[nodiscard]] Value picture_of_file(std::string bytes) {
    PictureInfo info;
    return read_picture_header(bytes, info)
               ? make_picture_value(std::move(bytes), info)
               : make_empty_picture_value();
}

// A color as a pixel of a bitmap file (blue first), and back.
[[nodiscard]] constexpr std::uint32_t swap_red_blue(const std::uint32_t color) {
    return ((color & 0xFFU) << 16U) | (color & 0xFF00U) |
           ((color >> 16U) & 0xFFU);
}

}  // namespace

bool picture_pixels(PictureObject& picture, const long width, const long height,
                    std::vector<std::uint32_t>& color,
                    std::vector<bool>& opaque) {
#ifdef _WIN32
    IPicture* const source = ole_picture(picture);
    if (source == nullptr || width <= 0 || height <= 0 || width > 4096 ||
        height > 4096) {
        return false;
    }
    OLE_XSIZE_HIMETRIC wide = 0;
    OLE_YSIZE_HIMETRIC high = 0;
    BITMAPINFO header{};
    header.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    header.bmiHeader.biWidth = width;
    header.bmiHeader.biHeight = -height;
    header.bmiHeader.biPlanes = 1;
    header.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    const HDC dc = CreateCompatibleDC(nullptr);
    const HBITMAP bitmap =
        CreateDIBSection(dc, &header, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (bitmap == nullptr || FAILED(source->get_Width(&wide)) ||
        FAILED(source->get_Height(&high))) {
        if (bitmap != nullptr) {
            DeleteObject(bitmap);
        }
        DeleteDC(dc);
        return false;
    }
    const auto old = SelectObject(dc, bitmap);
    const auto count = static_cast<std::size_t>(width * height);
    // A pixel that shows what is behind it is not part of the picture.
    const auto on = [&](const int background) {
        const RECT all{0, 0, static_cast<LONG>(width),
                       static_cast<LONG>(height)};
        FillRect(dc, &all, static_cast<HBRUSH>(GetStockObject(background)));
        static_cast<void>(source->Render(dc, 0, 0, width, height, 0, high, wide,
                                         -high, nullptr));
        GdiFlush();
        const auto* pixels = static_cast<const std::uint32_t*>(bits);
        std::vector<std::uint32_t> result(count);
        for (std::size_t i = 0; i < count; ++i) {
            result[i] = swap_red_blue(pixels[i]);
        }
        return result;
    };
    color = on(BLACK_BRUSH);
    const auto white = on(WHITE_BRUSH);
    opaque.assign(count, true);
    for (std::size_t i = 0; i < count; ++i) {
        opaque[i] = color[i] == white[i];
    }
    SelectObject(dc, old);
    DeleteObject(bitmap);
    DeleteDC(dc);
    return true;
#else
    static_cast<void>(picture);
    static_cast<void>(width);
    static_cast<void>(height);
    static_cast<void>(color);
    static_cast<void>(opaque);
    return false;
#endif
}

Value picture_from_pixels(const long width, const long height,
                          const std::vector<std::uint32_t>& color) {
    const auto size = static_cast<std::uint32_t>(color.size() * 4U);
    std::string bytes = "BM";
    append_number(bytes, 4, 54U + size);
    append_number(bytes, 4, 0);
    append_number(bytes, 4, 54);
    append_bitmap_header(bytes, width, height, size);
    for (long y = height; y-- > 0;) {
        for (long x = 0; x < width; ++x) {
            append_number(
                bytes, 4,
                swap_red_blue(color[static_cast<std::size_t>(y * width + x)]));
        }
    }
    return picture_of_file(std::move(bytes));
}

Value icon_from_pixels(const long width, const long height,
                       const std::vector<std::uint32_t>& color,
                       const std::vector<bool>& opaque) {
    // The colors and then the mask, whose rows are whole 32-bit words.
    const auto row = static_cast<std::uint32_t>((width + 31) / 32 * 4);
    const auto size = static_cast<std::uint32_t>(color.size() * 4U) +
                      row * static_cast<std::uint32_t>(height);
    std::string bytes;
    append_number(bytes, 2, 0);
    append_number(bytes, 2, 1);
    append_number(bytes, 2, 1);
    append_number(bytes, 1,
                  width < 256 ? static_cast<std::uint32_t>(width) : 0);
    append_number(bytes, 1,
                  height < 256 ? static_cast<std::uint32_t>(height) : 0);
    append_number(bytes, 2, 0);
    append_number(bytes, 2, 1);
    append_number(bytes, 2, 32);
    append_number(bytes, 4, 40U + size);
    append_number(bytes, 4, 22);
    append_bitmap_header(bytes, width, height * 2, size);
    for (long y = height; y-- > 0;) {
        for (long x = 0; x < width; ++x) {
            const auto i = static_cast<std::size_t>(y * width + x);
            append_number(
                bytes, 4,
                opaque[i] ? swap_red_blue(color[i]) | 0xFF000000U : 0U);
        }
    }
    for (long y = height; y-- > 0;) {
        std::string bits(row, '\0');
        for (long x = 0; x < width; ++x) {
            if (!opaque[static_cast<std::size_t>(y * width + x)]) {
                auto& byte = bits[static_cast<std::size_t>(x / 8)];
                byte = static_cast<char>(static_cast<unsigned char>(byte) |
                                         (0x80U >> (x % 8)));
            }
        }
        bytes += bits;
    }
    return picture_of_file(std::move(bytes));
}

void draw_pixels(const long dc, const long x, const long y, const long width,
                 const long height, const std::vector<std::uint32_t>& color,
                 const std::vector<bool>& opaque) {
#ifdef _WIN32
    const HDC target = reinterpret_cast<HDC>(static_cast<std::intptr_t>(dc));
    BITMAPINFO header{};
    header.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    header.bmiHeader.biHeight = -1;
    header.bmiHeader.biPlanes = 1;
    header.bmiHeader.biBitCount = 32;
    std::vector<std::uint32_t> run;
    for (long line = 0; line < height; ++line) {
        for (long column = 0; column < width;) {
            run.clear();
            while (column < width &&
                   opaque[static_cast<std::size_t>(line * width + column)]) {
                run.push_back(swap_red_blue(
                    color[static_cast<std::size_t>(line * width + column)]));
                ++column;
            }
            if (run.empty()) {
                ++column;
                continue;
            }
            const auto length = static_cast<long>(run.size());
            header.bmiHeader.biWidth = length;
            SetDIBitsToDevice(target, x + column - length, y + line,
                              static_cast<DWORD>(length), 1, 0, 0, 0, 1,
                              run.data(), &header, DIB_RGB_COLORS);
        }
    }
#else
    static_cast<void>(dc);
    static_cast<void>(x);
    static_cast<void>(y);
    static_cast<void>(width);
    static_cast<void>(height);
    static_cast<void>(color);
    static_cast<void>(opaque);
#endif
}

std::uint32_t system_highlight_color() {
#ifdef _WIN32
    return GetSysColor(COLOR_HIGHLIGHT);
#else
    return 0xD77800U;
#endif
}

Value make_empty_picture_value() {
    auto data = std::make_shared<InstanceData>();
    data->class_name = "wfcnative";
    data->native = std::make_shared<PictureObject>();
    return Value{ObjectInstance{std::move(data)}};
}

std::optional<Value> Interpreter::load_picture_builtin(
    const std::vector<Value>& arguments, const std::size_t offset) {
    if (arguments.size() > 5U) {
        set_error("WFC0072", "function received the wrong number of arguments",
                  offset);
        return std::nullopt;
    }
    if (!execute_ || arguments.empty()) {
        return make_empty_picture_value();  // LoadPicture() clears
    }
    if (std::holds_alternative<Empty>(arguments[0])) {
        return make_empty_picture_value();
    }
    const auto* path = std::get_if<std::string>(&arguments[0]);
    if (path == nullptr) {
        set_error("WFC0073", "Type mismatch", offset);
        return std::nullopt;
    }
    if (path->empty()) {
        return make_empty_picture_value();  // LoadPicture("") clears
    }
    std::ifstream stream(host_path(*path), std::ios::binary);
    if (!stream) {
        static_cast<void>(raise_runtime(53, "File not found", offset));
        return std::nullopt;
    }
    std::string bytes((std::istreambuf_iterator<char>(stream)),
                      std::istreambuf_iterator<char>());
    PictureInfo info;
    if (!read_picture_header(bytes, info)) {
        static_cast<void>(raise_runtime(481, "Invalid picture", offset));
        return std::nullopt;
    }
    return make_picture_value(std::move(bytes), info);
}

bool Interpreter::parse_savepicture_statement(const std::size_t offset) {
    skip_horizontal_whitespace();
    auto picture = parse_expression();
    if (!picture.has_value()) {
        return false;
    }
    skip_horizontal_whitespace();
    if (!consume(',')) {
        set_error("WFC0005", "expected ','", offset_);
        return false;
    }
    skip_horizontal_whitespace();
    auto path = parse_expression();
    if (!path.has_value()) {
        return false;
    }
    if (!execute_) {
        return true;
    }
    const PictureObject* object = picture_of(*picture);
    const auto* name = std::get_if<std::string>(&*path);
    if (object == nullptr || name == nullptr) {
        set_error("WFC0073", "Type mismatch", offset);
        return false;
    }
    std::ofstream out(host_path(*name), std::ios::binary | std::ios::trunc);
    if (!out) {
        static_cast<void>(raise_runtime(75, "Path/File access error", offset));
        return false;
    }
    out.write(object->bytes.data(),
              static_cast<std::streamsize>(object->bytes.size()));
    return true;
}

}  // namespace wfc::detail
