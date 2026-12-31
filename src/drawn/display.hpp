// What the drawn host (ADR-0016) needs of a window system: windows that show
// a picture, their input, and the clipboard. X11 is one; tests have another.
// Internal to the WFC runtime; not part of the public API.
#pragma once

#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "canvas.hpp"
#include "image.hpp"

namespace wfc::ui::drawn {

using NativeId = unsigned long;

struct DisplayEvent {
    enum class Kind {
        press,
        release,
        move,
        wheel,  // `button`: 1 up, -1 down
        key,    // `code` and/or `character`
        key_up,
        close,
        paint,
        activate,
        resize,  // to `x` by `y` pixels
        moved,   // to `x`, `y` on the screen
        state,   // `x`: 0 normal, 1 minimized, 2 maximized
    };
    Kind kind{Kind::paint};
    NativeId window{0};
    int x{0};
    int y{0};
    int button{0};   // the one that changed: 1 left, 2 right, 4 middle
    int buttons{0};  // those held
    long shift{0};   // 1 Shift, 2 Ctrl, 4 Alt
    long code{0};    // a virtual-key code
    char32_t character{0};
};

struct WindowStyle {
    bool popup{false};       // a menu or a list: no frame, outside of the
                             // window manager
    bool takes_mouse{true};  // a popup that gets every click (not a tip)
    bool frame{true};
    bool resizable{true};
    bool taskbar{true};
    NativeId owner{0};  // a dialog stays on top of its owner
};

class Display {
public:
    Display() = default;
    Display(const Display&) = delete;
    Display& operator=(const Display&) = delete;
    virtual ~Display() = default;

    // `place`: where on the screen; without it the system decides.
    [[nodiscard]] virtual NativeId open(
        int width, int height, std::optional<std::pair<int, int>> place,
        const WindowStyle& style) = 0;
    virtual void close(NativeId window) = 0;
    virtual void show(NativeId window, bool visible) = 0;
    virtual void raise(NativeId window) = 0;
    virtual void size(NativeId window, int width, int height,
                      bool resizable) = 0;
    virtual void move(NativeId window, int x, int y) = 0;
    virtual void title(NativeId window, const std::string& text) = 0;
    // 0 normal, 1 minimized, 2 maximized.
    virtual void state(NativeId window, int state) = 0;
    virtual void present(NativeId window, const Canvas& picture) = 0;
    [[nodiscard]] virtual std::pair<int, int> origin(NativeId window) = 0;
    [[nodiscard]] virtual std::pair<int, int> screen_size() = 0;
    [[nodiscard]] virtual std::optional<DisplayEvent> next() = 0;
    // Until there may be an event, for at most `milliseconds`.
    virtual void wait(int milliseconds) = 0;
    virtual void beep() = 0;
    // The icon of a window; without one the system shows its own.
    virtual void icon(NativeId window, const Image& picture) = 0;
    // The pointer over a window, as VB's MousePointer numbers them.
    virtual void pointer(NativeId window, long shape) = 0;
    [[nodiscard]] virtual std::string clipboard() = 0;
    virtual void set_clipboard(const std::string& text) = 0;
};

// Null when there is no X server (or no libX11) to talk to.
[[nodiscard]] std::unique_ptr<Display> open_x11_display();

}  // namespace wfc::ui::drawn
