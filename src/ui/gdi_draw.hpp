// GDI drawing shared by the Win32 host (window surfaces) and the printer
// (REQ-0321): one DrawOp rendered on a device context. Internal to the WFC
// runtime; not part of the public API.

#ifndef WFC_UI_GDI_DRAW_HPP
#define WFC_UI_GDI_DRAW_HPP

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <ocidl.h>

#include <string>

#include "ui_host.hpp"

namespace wfc::ui {

// The font of `font` for a device with `dpi_y` pixels per inch vertically.
[[nodiscard]] HFONT gdi_font(const FontSpec& font, int dpi_y);

// A picture made from the bytes of an image file (a bitmap, icon, metafile,
// GIF or JPEG); nullptr when they are not one. The caller releases it.
[[nodiscard]] IPicture* gdi_load_picture(const std::string& bytes);

// Draws a "pset", "line", "circle", "shape", "picture" or "text" operation
// on `dc`, whose pixels are `dpi_x` by `dpi_y` to the inch. `picture` is the
// picture of a "picture" operation.
void gdi_draw(HDC dc, const DrawOp& operation, int dpi_x, int dpi_y,
              IPicture* picture);

}  // namespace wfc::ui

#endif  // _WIN32

#endif
