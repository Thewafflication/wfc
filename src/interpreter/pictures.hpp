// Picture objects (StdPicture) behind LoadPicture and the Picture properties
// of forms and controls (REQ-0291). Internal to the WFC evaluator; not part
// of the public API.

#ifndef WFC_INTERPRETER_PICTURES_HPP
#define WFC_INTERPRETER_PICTURES_HPP

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "interpreter.hpp"

namespace wfc::detail {

enum class PictureType : int {
    none = 0,
    bitmap = 1,
    metafile = 2,
    icon = 3,
    enhanced_metafile = 4,
};

// What the header of an image file says about it.
struct PictureInfo {
    PictureType type{PictureType::none};
    long width{0};   // HIMETRIC (0.01 mm)
    long height{0};  // HIMETRIC
};

// Reads the type and natural size of image data (BMP, ICO/CUR, GIF, JPEG,
// PNG, WMF, EMF); false when the data is not a picture.
[[nodiscard]] bool read_picture_header(const std::string& bytes,
                                       PictureInfo& info);

// A StdPicture: immutable image bytes plus their header information. An empty
// picture (no bytes) has handle 0 and type 0.
class PictureObject final : public NativeObject {
public:
    [[nodiscard]] bool is_picture() const override { return true; }
    PictureObject() = default;
    PictureObject(std::string image_bytes, const PictureInfo& header)
        : bytes(std::move(image_bytes)), info(header) {}
    PictureObject(const PictureObject&) = delete;
    PictureObject& operator=(const PictureObject&) = delete;
    // The host frees the decoded image with the last picture that uses it.
    ~PictureObject() override {
        if (release_host) {
            release_host();
        }
        release_ole();
    }

    [[nodiscard]] std::string type_name() const override { return "Picture"; }
    [[nodiscard]] bool has_member(const std::string& member) const override;
    [[nodiscard]] bool get(Interpreter& interpreter, const std::string& member,
                           std::vector<CallArgument>& arguments, Value& result,
                           NativeFailure& failure) override;
    [[nodiscard]] bool put(Interpreter& interpreter, const std::string& member,
                           std::vector<CallArgument>& arguments,
                           const Value& value, NativeFailure& failure) override;

    std::string bytes;
    PictureInfo info;
    // The picture's handle for programs: stable per object, 0 when empty.
    long handle{0};
    // The host's id for the decoded image (0 until first drawn), and what
    // gives it back to the host.
    long host_id{0};
    std::function<void()> release_host;
    // IPicture.KeepOriginalFormat of an empty picture (VB6 itself crashes
    // reading it; a picture with data answers through `ole`) and the
    // palette handle (always 0 here).
    bool keep_original{true};
    long palette{0};
    // The OLE picture made from `bytes` that answers the IPicture members
    // that draw (Render, SelectPicture, CurDC, SaveAsFile); made when first
    // needed.
    void* ole{};

private:
    void release_ole() noexcept;
};

// The picture an object value holds, or nullptr.
[[nodiscard]] PictureObject* picture_of(const Value& value);

// Wraps a picture as an object value.
[[nodiscard]] Value make_picture_value(std::string bytes,
                                       const PictureInfo& info);
[[nodiscard]] Value make_empty_picture_value();

// The pixels of a picture at a size, row by row from the top: the color as
// 0x00BBGGRR and whether it is part of the picture (an icon has a mask).
// False without Windows and for an empty picture.
[[nodiscard]] bool picture_pixels(PictureObject& picture, long width,
                                  long height,
                                  std::vector<std::uint32_t>& color,
                                  std::vector<bool>& opaque);
// A bitmap and an icon of such pixels.
[[nodiscard]] Value picture_from_pixels(
    long width, long height, const std::vector<std::uint32_t>& color);
[[nodiscard]] Value icon_from_pixels(long width, long height,
                                     const std::vector<std::uint32_t>& color,
                                     const std::vector<bool>& opaque);
// Puts the opaque pixels on a device context of the program.
void draw_pixels(long dc, long x, long y, long width, long height,
                 const std::vector<std::uint32_t>& color,
                 const std::vector<bool>& opaque);
[[nodiscard]] std::uint32_t system_highlight_color();

}  // namespace wfc::detail

#endif
