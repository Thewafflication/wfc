// GDI drawing shared by the Win32 host and the printer (REQ-0321). Internal
// to the WFC runtime; not part of the public API.

#ifdef _WIN32

#include "gdi_draw.hpp"

#include <objbase.h>
#include <olectl.h>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace wfc::ui {
namespace {

[[nodiscard]] std::wstring widen(const std::string& text) {
    if (text.empty()) {
        return {};
    }
    const int length = MultiByteToWideChar(
        CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring wide(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                        wide.data(), length);
    return wide;
}

[[nodiscard]] COLORREF to_colorref(const long color) {
    // 0x00BBGGRR is already a COLORREF.
    return static_cast<COLORREF>(color & 0xFFFFFFL);
}

// An uncompressed 24- or 32-bit bitmap file (what Image and SavePicture
// make) becomes a picture by copying its pixels; nullptr for other data.
IPicture* picture_from_plain_bitmap(const std::string& bytes) {
    BITMAPFILEHEADER file{};
    BITMAPINFOHEADER header{};
    if (bytes.size() < sizeof(file) + sizeof(header)) {
        return nullptr;
    }
    std::memcpy(&file, bytes.data(), sizeof(file));
    std::memcpy(&header, bytes.data() + sizeof(file), sizeof(header));
    if (file.bfType != 0x4D42 || header.biSize != sizeof(header) ||
        header.biCompression != BI_RGB || header.biPlanes != 1 ||
        (header.biBitCount != 24 && header.biBitCount != 32) ||
        header.biClrUsed != 0 || header.biWidth <= 0 || header.biHeight == 0) {
        return nullptr;
    }
    const std::size_t stride =
        ((static_cast<std::size_t>(header.biWidth) * header.biBitCount + 31U) /
         32U) *
        4U;
    const std::size_t rows = static_cast<std::size_t>(
        header.biHeight < 0 ? -static_cast<long long>(header.biHeight)
                            : header.biHeight);
    const std::size_t size = stride * rows;
    if (file.bfOffBits < sizeof(file) + sizeof(header) ||
        file.bfOffBits > bytes.size() || bytes.size() - file.bfOffBits < size) {
        return nullptr;
    }
    BITMAPINFO info{};
    info.bmiHeader = header;
    void* pixels = nullptr;
    HBITMAP bitmap =
        CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    if (bitmap == nullptr) {
        return nullptr;
    }
    std::memcpy(pixels, bytes.data() + file.bfOffBits, size);
    PICTDESC description{};
    description.cbSizeofstruct = sizeof(description);
    description.picType = PICTYPE_BITMAP;
    description.bmp.hbitmap = bitmap;
    IPicture* picture = nullptr;
    if (FAILED(OleCreatePictureIndirect(&description, IID_IPicture, TRUE,
                                        reinterpret_cast<void**>(&picture))) ||
        picture == nullptr) {
        DeleteObject(bitmap);
        return nullptr;
    }
    return picture;
}

}  // namespace

HFONT gdi_font(const FontSpec& font, const int dpi_y) {
    const int height = -static_cast<int>(
        std::lround(font.size * static_cast<double>(dpi_y) / 72.0));
    return CreateFontW(height, 0, 0, 0, font.bold ? FW_BOLD : FW_NORMAL,
                       font.italic ? TRUE : FALSE,
                       font.underline ? TRUE : FALSE,
                       font.strikethrough ? TRUE : FALSE, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
                       DEFAULT_PITCH | FF_SWISS, widen(font.name).c_str());
}

IPicture* gdi_load_picture(const std::string& bytes) {
    if (IPicture* plain = picture_from_plain_bitmap(bytes)) {
        return plain;
    }
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes.size());
    if (memory == nullptr) {
        return nullptr;
    }
    void* locked = GlobalLock(memory);
    std::memcpy(locked, bytes.data(), bytes.size());
    GlobalUnlock(memory);
    IStream* stream = nullptr;
    if (FAILED(CreateStreamOnHGlobal(memory, TRUE, &stream))) {
        GlobalFree(memory);
        return nullptr;
    }
    IPicture* picture = nullptr;
    if (FAILED(OleLoadPicture(stream, static_cast<LONG>(bytes.size()), FALSE,
                              IID_IPicture,
                              reinterpret_cast<void**>(&picture)))) {
        picture = nullptr;
    }
    stream->Release();
    return picture;
}

void gdi_draw(HDC dc, const DrawOp& operation, const int dpi_x, const int dpi_y,
              IPicture* picture) {
    const auto to_x = [&](const double twips) {
        return static_cast<int>(
            std::lround(twips * static_cast<double>(dpi_x) / 1440.0));
    };
    const auto to_y = [&](const double twips) {
        return static_cast<int>(
            std::lround(twips * static_cast<double>(dpi_y) / 1440.0));
    };
    const COLORREF color = to_colorref(operation.color);
    if (operation.kind == "pset") {
        SetPixelV(dc, to_x(operation.x1), to_y(operation.y1), color);
    } else if (operation.kind == "line") {
        const int x1 = to_x(operation.x1);
        const int y1 = to_y(operation.y1);
        const int x2 = to_x(operation.x2);
        const int y2 = to_y(operation.y2);
        if (operation.box && operation.filled) {
            HBRUSH brush = CreateSolidBrush(color);
            RECT area{std::min(x1, x2), std::min(y1, y2), std::max(x1, x2) + 1,
                      std::max(y1, y2) + 1};
            FillRect(dc, &area, brush);
            DeleteObject(brush);
        } else {
            HPEN pen = CreatePen(PS_SOLID, operation.draw_width, color);
            HGDIOBJ old_pen = SelectObject(dc, pen);
            if (operation.box) {
                // A box is filled with FillColor unless FillStyle is
                // transparent.
                HBRUSH box_fill =
                    operation.fill_style == 1
                        ? static_cast<HBRUSH>(GetStockObject(NULL_BRUSH))
                        : CreateSolidBrush(to_colorref(operation.fill_color));
                HGDIOBJ old_brush = SelectObject(dc, box_fill);
                Rectangle(dc, std::min(x1, x2), std::min(y1, y2),
                          std::max(x1, x2) + 1, std::max(y1, y2) + 1);
                SelectObject(dc, old_brush);
                if (operation.fill_style != 1) {
                    DeleteObject(box_fill);
                }
            } else {
                MoveToEx(dc, x1, y1, nullptr);
                LineTo(dc, x2, y2);
            }
            SelectObject(dc, old_pen);
            DeleteObject(pen);
        }
    } else if (operation.kind == "circle") {
        const int cx = to_x(operation.x1);
        const int cy = to_y(operation.y1);
        const int rx = std::max(to_x(operation.radius), 1);
        const int ry =
            std::max(static_cast<int>(std::lround(static_cast<double>(rx) *
                                                  operation.aspect)),
                     1);
        HPEN pen = CreatePen(PS_SOLID, operation.draw_width, color);
        HGDIOBJ old_pen = SelectObject(dc, pen);
        const bool fill_circle = operation.fill_style != 1 && !operation.arc;
        HBRUSH circle_fill =
            fill_circle ? CreateSolidBrush(to_colorref(operation.fill_color))
                        : static_cast<HBRUSH>(GetStockObject(NULL_BRUSH));
        HGDIOBJ old_brush = SelectObject(dc, circle_fill);
        if (operation.arc) {
            const double start = std::fabs(operation.start);
            const double end = std::fabs(operation.end);
            // GDI arcs run counter-clockwise from the start point to the
            // end point; both lie on the ellipse.
            Arc(dc, cx - rx, cy - ry, cx + rx, cy + ry,
                cx + static_cast<int>(std::lround(rx * std::cos(start))),
                cy - static_cast<int>(std::lround(ry * std::sin(start))),
                cx + static_cast<int>(std::lround(rx * std::cos(end))),
                cy - static_cast<int>(std::lround(ry * std::sin(end))));
        } else {
            Ellipse(dc, cx - rx, cy - ry, cx + rx, cy + ry);
        }
        SelectObject(dc, old_brush);
        if (fill_circle) {
            DeleteObject(circle_fill);
        }
        SelectObject(dc, old_pen);
        DeleteObject(pen);
    } else if (operation.kind == "shape") {
        const int left = to_x(operation.x1);
        const int top = to_y(operation.y1);
        int right = left + std::max(to_x(operation.x2), 1);
        int bottom = top + std::max(to_y(operation.y2), 1);
        const int type = static_cast<int>(operation.radius);
        if (type == 1 || type == 3 || type == 5) {  // square, circle, rounded
            const int side = std::min(right - left, bottom - top);
            right = left + side;
            bottom = top + side;
        }
        if (operation.draw_style == 5) {
            // With no pen GDI leaves out the last row and column.
            ++right;
            ++bottom;
        }
        HPEN pen = operation.draw_style == 5
                       ? static_cast<HPEN>(GetStockObject(NULL_PEN))
                       : CreatePen(PS_SOLID, operation.draw_width, color);
        HBRUSH brush =
            operation.fill_style == 1
                ? static_cast<HBRUSH>(GetStockObject(NULL_BRUSH))
                : CreateSolidBrush(to_colorref(operation.fill_color));
        HGDIOBJ old_pen = SelectObject(dc, pen);
        HGDIOBJ old_brush = SelectObject(dc, brush);
        if (type == 2 || type == 3) {
            Ellipse(dc, left, top, right, bottom);
        } else if (type == 4 || type == 5) {
            RoundRect(dc, left, top, right, bottom, (right - left) / 4,
                      (bottom - top) / 4);
        } else {
            Rectangle(dc, left, top, right, bottom);
        }
        SelectObject(dc, old_brush);
        SelectObject(dc, old_pen);
        if (operation.fill_style != 1) {
            DeleteObject(brush);
        }
        if (operation.draw_style != 5) {
            DeleteObject(pen);
        }
    } else if (operation.kind == "edge") {
        RECT area{to_x(operation.x1), to_y(operation.y1), 0, 0};
        area.right = area.left + std::max(to_x(operation.x2), 1);
        area.bottom = area.top + std::max(to_y(operation.y2), 1);
        if (operation.flat) {
            FrameRect(dc, &area, GetSysColorBrush(COLOR_WINDOWFRAME));
        } else {
            DrawEdge(dc, &area, EDGE_SUNKEN, BF_RECT);
        }
    } else if (operation.kind == "picture") {
        if (picture == nullptr) {
            return;
        }
        OLE_XSIZE_HIMETRIC width = 0;
        OLE_YSIZE_HIMETRIC height = 0;
        picture->get_Width(&width);
        picture->get_Height(&height);
        const int x = to_x(operation.x1);
        const int y = to_y(operation.y1);
        const int cx = std::max(to_x(operation.x2), 1);
        const int cy = std::max(to_y(operation.y2), 1);
        // A picture drawn at another size is resampled smoothly (the default
        // mode drops or ANDs pixels, which ruins detailed art).
        SetStretchBltMode(dc, HALFTONE);
        SetBrushOrgEx(dc, 0, 0, nullptr);
        if (operation.has_source && operation.source_width > 0 &&
            operation.source_height > 0) {
            // The source rectangle is in twips of the natural size.
            const double hm_per_twip = 2540.0 / 1440.0;
            const long sx = static_cast<long>(operation.source_x * hm_per_twip);
            const long sy = static_cast<long>(operation.source_y * hm_per_twip);
            const long sw =
                static_cast<long>(operation.source_width * hm_per_twip);
            const long sh =
                static_cast<long>(operation.source_height * hm_per_twip);
            picture->Render(dc, x, y, cx, cy, sx, height - sy, sw, -sh,
                            nullptr);
        } else {
            picture->Render(dc, x, y, cx, cy, 0, height, width, -height,
                            nullptr);
        }
    } else if (operation.kind == "text") {
        HFONT font = gdi_font(operation.font, dpi_y);
        HGDIOBJ old_font = SelectObject(dc, font);
        SetTextColor(dc, color);
        SetBkMode(dc, TRANSPARENT);
        const auto text = widen(operation.text);
        TextOutW(dc, to_x(operation.x1), to_y(operation.y1), text.c_str(),
                 static_cast<int>(text.size()));
        SelectObject(dc, old_font);
        DeleteObject(font);
    }
}

}  // namespace wfc::ui

#endif  // _WIN32
