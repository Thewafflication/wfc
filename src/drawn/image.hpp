// The picture files of VB6 programs read by WFC itself (ADR-0016): BMP, icons
// and cursors, GIF and JPEG. Internal to the WFC runtime; not part of the
// public API.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace wfc::ui::drawn {

struct Image {
    int width{0};
    int height{0};
    std::vector<std::uint32_t> pixels;  // 0xAARRGGBB
};

// Nothing for other kinds of files (metafiles) and for broken ones.
[[nodiscard]] std::optional<Image> decode_image(const std::string& bytes);

}  // namespace wfc::ui::drawn
