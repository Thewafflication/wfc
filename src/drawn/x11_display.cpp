// The X11 display of the drawn host (ADR-0016). The parts of Xlib it uses are
// declared here and loaded when a program shows its first form: neither the
// headers nor the library are needed to build, and a console program never
// loads it. Wayland desktops run it through XWayland.

#include <algorithm>
#include <array>
#include <cctype>
#include <chrono>
#include <cstring>
#include <deque>
#include <map>
#include <type_traits>
#include <vector>

#include "display.hpp"

#ifndef _WIN32
#include <dlfcn.h>
#include <poll.h>
#endif

namespace wfc::ui::drawn {

#ifdef _WIN32

std::unique_ptr<Display> open_x11_display() {
    return nullptr;
}

#else

namespace {

using Handle = void*;
using Id = unsigned long;

// Events as Xlib lays them out on 64-bit systems.
struct InputEvent {
    int type;
    unsigned long serial;
    int sent;
    Handle display;
    Id window;
    Id root;
    Id child;
    unsigned long time;
    int x;
    int y;
    int x_root;
    int y_root;
    unsigned state;
    unsigned detail;  // the key code or the button
    int same_screen;
};
struct MotionEvent {
    int type;
    unsigned long serial;
    int sent;
    Handle display;
    Id window;
    Id root;
    Id child;
    unsigned long time;
    int x;
    int y;
    int x_root;
    int y_root;
    unsigned state;
    char hint;
    int same_screen;
};
struct ConfigureEvent {
    int type;
    unsigned long serial;
    int sent;
    Handle display;
    Id event;
    Id window;
    int x;
    int y;
    int width;
    int height;
    int border;
    Id above;
    int override_redirect;
};
struct ClientEvent {
    int type;
    unsigned long serial;
    int sent;
    Handle display;
    Id window;
    Id message;
    int format;
    long data[5];
};
struct SelectionRequest {
    int type;
    unsigned long serial;
    int sent;
    Handle display;
    Id owner;
    Id requestor;
    Id selection;
    Id target;
    Id property;
    unsigned long time;
};
struct SelectionEvent {
    int type;
    unsigned long serial;
    int sent;
    Handle display;
    Id requestor;
    Id selection;
    Id target;
    Id property;
    unsigned long time;
};
struct PropertyEvent {
    int type;
    unsigned long serial;
    int sent;
    Handle display;
    Id window;
    Id atom;
    unsigned long time;
    int state;
};
union Event {
    int type;
    InputEvent input;
    MotionEvent motion;
    ConfigureEvent configure;
    ClientEvent client;
    SelectionRequest request;
    SelectionEvent selection;
    PropertyEvent property;
    long pad[24];
};
struct Attributes {
    unsigned long background_pixmap;
    unsigned long background_pixel;
    unsigned long border_pixmap;
    unsigned long border_pixel;
    int bit_gravity;
    int win_gravity;
    int backing_store;
    unsigned long backing_planes;
    unsigned long backing_pixel;
    int save_under;
    long event_mask;
    long do_not_propagate;
    int override_redirect;
    Id colormap;
    Id cursor;
};
struct SizeHints {
    long flags;
    int x;
    int y;
    int width;
    int height;
    int min_width;
    int min_height;
    int max_width;
    int max_height;
    int width_inc;
    int height_inc;
    int aspect[4];
    int base_width;
    int base_height;
    int win_gravity;
};
struct ClassHint {
    char* name;
    char* type;
};

constexpr long kEventMask = 0x1L         // keys pressed
                            | 0x2L       // and released
                            | 0x4L       // buttons
                            | 0x8L       //
                            | 0x40L      // moves
                            | 0x8000L    // exposure
                            | 0x20000L   // size and place
                            | 0x200000L  // focus
                            | 0x400000L  // properties (the state)
    ;

struct Library {
    Handle handle{nullptr};
    Handle (*XOpenDisplay)(const char*){};
    int (*XCloseDisplay)(Handle){};
    int (*XDefaultScreen)(Handle){};
    Id (*XRootWindow)(Handle, int){};
    Handle (*XDefaultVisual)(Handle, int){};
    int (*XDefaultDepth)(Handle, int){};
    int (*XDisplayWidth)(Handle, int){};
    int (*XDisplayHeight)(Handle, int){};
    Id (*XCreateWindow)(Handle, Id, int, int, unsigned, unsigned, unsigned, int,
                        unsigned, Handle, unsigned long, Attributes*){};
    int (*XDestroyWindow)(Handle, Id){};
    int (*XMapRaised)(Handle, Id){};
    int (*XUnmapWindow)(Handle, Id){};
    int (*XRaiseWindow)(Handle, Id){};
    int (*XMoveWindow)(Handle, Id, int, int){};
    int (*XResizeWindow)(Handle, Id, unsigned, unsigned){};
    int (*XIconifyWindow)(Handle, Id, int){};
    int (*XStoreName)(Handle, Id, const char*){};
    int (*XSetClassHint)(Handle, Id, ClassHint*){};
    void (*XSetWMNormalHints)(Handle, Id, SizeHints*){};
    int (*XSetTransientForHint)(Handle, Id, Id){};
    int (*XSetWMProtocols)(Handle, Id, Id*, int){};
    int (*XChangeProperty)(Handle, Id, Id, Id, int, int, const unsigned char*,
                           int){};
    int (*XGetWindowProperty)(Handle, Id, Id, long, long, int, Id, Id*, int*,
                              unsigned long*, unsigned long*,
                              unsigned char**){};
    int (*XDeleteProperty)(Handle, Id, Id){};
    int (*XSendEvent)(Handle, Id, int, long, Event*){};
    int (*XPending)(Handle){};
    int (*XNextEvent)(Handle, Event*){};
    Handle (*XCreateGC)(Handle, Id, unsigned long, Handle){};
    int (*XFreeGC)(Handle, Handle){};
    Handle (*XCreateImage)(Handle, Handle, unsigned, int, int, char*, unsigned,
                           unsigned, int, int){};
    int (*XPutImage)(Handle, Id, Handle, Handle, int, int, int, int, unsigned,
                     unsigned){};
    int (*XFlush)(Handle){};
    int (*XFree)(Handle){};
    int (*XBell)(Handle, int){};
    Id (*XInternAtom)(Handle, const char*, int){};
    int (*XLookupString)(InputEvent*, char*, int, unsigned long*, Handle){};
    int (*XConnectionNumber)(Handle){};
    int (*XTranslateCoordinates)(Handle, Id, Id, int, int, int*, int*, Id*){};
    int (*XGrabPointer)(Handle, Id, int, unsigned, int, int, Id, Id,
                        unsigned long){};
    int (*XUngrabPointer)(Handle, unsigned long){};
    Id (*XCreateFontCursor)(Handle, unsigned){};
    int (*XDefineCursor)(Handle, Id, Id){};
    int (*XUndefineCursor)(Handle, Id){};
    int (*XSetSelectionOwner)(Handle, Id, Id, unsigned long){};
    Id (*XGetSelectionOwner)(Handle, Id){};
    int (*XConvertSelection)(Handle, Id, Id, Id, Id, unsigned long){};
    int (*(*XSetErrorHandler)(int (*)(Handle, Handle)))(Handle, Handle){};
    int (*XkbSetDetectableAutoRepeat)(Handle, int, int*){};

    [[nodiscard]] bool load() {
        handle = dlopen("libX11.so.6", RTLD_NOW | RTLD_LOCAL);
        if (handle == nullptr) {
            return false;
        }
        bool all = true;
        const auto get = [&](auto& function, const char* const name) {
            void* const found = dlsym(handle, name);
            static_assert(sizeof(function) == sizeof(found));
            std::memcpy(&function, &found, sizeof(found));
            all = all && found != nullptr;
        };
#define WFC_X11(name) get(name, #name)
        WFC_X11(XOpenDisplay);
        WFC_X11(XCloseDisplay);
        WFC_X11(XDefaultScreen);
        WFC_X11(XRootWindow);
        WFC_X11(XDefaultVisual);
        WFC_X11(XDefaultDepth);
        WFC_X11(XDisplayWidth);
        WFC_X11(XDisplayHeight);
        WFC_X11(XCreateWindow);
        WFC_X11(XDestroyWindow);
        WFC_X11(XMapRaised);
        WFC_X11(XUnmapWindow);
        WFC_X11(XRaiseWindow);
        WFC_X11(XMoveWindow);
        WFC_X11(XResizeWindow);
        WFC_X11(XIconifyWindow);
        WFC_X11(XStoreName);
        WFC_X11(XSetClassHint);
        WFC_X11(XSetWMNormalHints);
        WFC_X11(XSetTransientForHint);
        WFC_X11(XSetWMProtocols);
        WFC_X11(XChangeProperty);
        WFC_X11(XGetWindowProperty);
        WFC_X11(XDeleteProperty);
        WFC_X11(XSendEvent);
        WFC_X11(XPending);
        WFC_X11(XNextEvent);
        WFC_X11(XCreateGC);
        WFC_X11(XFreeGC);
        WFC_X11(XCreateImage);
        WFC_X11(XPutImage);
        WFC_X11(XFlush);
        WFC_X11(XFree);
        WFC_X11(XBell);
        WFC_X11(XInternAtom);
        WFC_X11(XLookupString);
        WFC_X11(XConnectionNumber);
        WFC_X11(XTranslateCoordinates);
        WFC_X11(XGrabPointer);
        WFC_X11(XUngrabPointer);
        WFC_X11(XCreateFontCursor);
        WFC_X11(XDefineCursor);
        WFC_X11(XUndefineCursor);
        WFC_X11(XSetSelectionOwner);
        WFC_X11(XGetSelectionOwner);
        WFC_X11(XConvertSelection);
        WFC_X11(XSetErrorHandler);
        WFC_X11(XkbSetDetectableAutoRepeat);
#undef WFC_X11
        return all;
    }
};

// A request about a window that has just gone is no reason to end.
int ignore_error(Handle, Handle) {
    return 0;
}

[[nodiscard]] long shift_of(const unsigned state) {
    return ((state & 1U) != 0U ? 1L : 0L) | ((state & 4U) != 0U ? 2L : 0L) |
           ((state & 8U) != 0U ? 4L : 0L);
}
[[nodiscard]] int buttons_of(const unsigned state) {
    return ((state & 0x100U) != 0U ? 1 : 0) | ((state & 0x400U) != 0U ? 2 : 0) |
           ((state & 0x200U) != 0U ? 4 : 0);
}

// The virtual-key code of an X key symbol; 0 for none.
[[nodiscard]] long key_code(const unsigned long symbol) {
    if (symbol >= 'a' && symbol <= 'z') {
        return static_cast<long>(symbol - 'a' + 'A');
    }
    if ((symbol >= 'A' && symbol <= 'Z') || (symbol >= '0' && symbol <= '9') ||
        symbol == ' ') {
        return static_cast<long>(symbol);
    }
    if (symbol >= 0xFFBEU && symbol <= 0xFFD5U) {  // F1 to F24
        return static_cast<long>(symbol - 0xFFBEU) + 112;
    }
    if (symbol >= 0xFFB0U && symbol <= 0xFFB9U) {  // the keypad's digits
        return static_cast<long>(symbol - 0xFFB0U) + 96;
    }
    static constexpr std::array<std::pair<unsigned long, long>, 52> kKeys{{
        {0xFF08, 8},   {0xFF09, 9},   {0xFE20, 9},   {0xFF0D, 13},
        {0xFF8D, 13},  {0xFF13, 19},  {0xFF1B, 27},  {0xFF55, 33},
        {0xFF9A, 33},  {0xFF56, 34},  {0xFF9B, 34},  {0xFF57, 35},
        {0xFF9C, 35},  {0xFF50, 36},  {0xFF95, 36},  {0xFF51, 37},
        {0xFF96, 37},  {0xFF52, 38},  {0xFF97, 38},  {0xFF53, 39},
        {0xFF98, 39},  {0xFF54, 40},  {0xFF99, 40},  {0xFF61, 44},
        {0xFF63, 45},  {0xFF9E, 45},  {0xFFFF, 46},  {0xFF9F, 46},
        {0xFFE1, 16},  {0xFFE2, 16},  {0xFFE3, 17},  {0xFFE4, 17},
        {0xFFE9, 18},  {0xFFEA, 18},  {0xFFE5, 20},  {0xFF7F, 144},
        {0xFFAA, 106}, {0xFFAB, 107}, {0xFFAD, 109}, {0xFFAE, 110},
        {0xFFAF, 111}, {';', 186},    {'=', 187},    {',', 188},
        {'-', 189},    {'.', 190},    {'/', 191},    {'`', 192},
        {'[', 219},    {'\\', 220},   {']', 221},    {'\'', 222},
    }};
    const auto found =
        std::find_if(kKeys.begin(), kKeys.end(),
                     [&](const auto& key) { return key.first == symbol; });
    return found == kKeys.end() ? 0 : found->second;
}

// The character of a key symbol: Latin-1 directly, others as Unicode symbols
// or through the table of the keyboard sets in use.
[[nodiscard]] char32_t key_character(const unsigned long symbol) {
    if ((symbol >= 0x20U && symbol <= 0x7EU) ||
        (symbol >= 0xA0U && symbol <= 0xFFU)) {
        return static_cast<char32_t>(symbol);
    }
    if ((symbol & 0xFF000000U) == 0x01000000U) {
        return static_cast<char32_t>(symbol & 0x00FFFFFFU);
    }
    if (symbol == 0x20ACU) {
        return U'\u20AC';
    }
    if (symbol >= 0xFFAAU && symbol <= 0xFFB9U) {
        return static_cast<char32_t>(symbol - 0xFFAAU + '*');
    }
    return 0;
}

class X11Display final : public Display {
public:
    ~X11Display() override {
        if (display_ != nullptr) {
            x_.XCloseDisplay(display_);
        }
        // The library stays loaded: it may have handlers of its own.
    }

    [[nodiscard]] bool connect() {
        if (!x_.load()) {
            return false;
        }
        x_.XSetErrorHandler(&ignore_error);
        display_ = x_.XOpenDisplay(nullptr);
        if (display_ == nullptr) {
            return false;
        }
        screen_ = x_.XDefaultScreen(display_);
        root_ = x_.XRootWindow(display_, screen_);
        int supported = 0;
        x_.XkbSetDetectableAutoRepeat(display_, 1, &supported);
        // Only the usual screens of 8 bits a color are drawn on.
        const int depth = x_.XDefaultDepth(display_, screen_);
        return depth == 24 || depth == 32;
    }

    NativeId open(const int width, const int height,
                  const std::optional<std::pair<int, int>> place,
                  const WindowStyle& style) override {
        Attributes attributes{};
        attributes.event_mask = kEventMask;
        attributes.override_redirect = style.popup ? 1 : 0;
        // The event mask and override_redirect; no background, so that
        // nothing flashes before the picture is there.
        const unsigned long mask = 1UL << 11U | 1UL << 9U | 1UL << 0U;
        const Id window = x_.XCreateWindow(
            display_, root_, place ? place->first : 0,
            place ? place->second : 0, positive(width), positive(height), 0, 0,
            1, nullptr, mask, &attributes);
        std::string name = "wfc";
        ClassHint hint{name.data(), name.data()};
        x_.XSetClassHint(display_, window, &hint);
        Id protocol = atom("WM_DELETE_WINDOW");
        x_.XSetWMProtocols(display_, window, &protocol, 1);
        if (!style.popup) {
            // A menu keeps the focus where it is; a window without a frame
            // says so to the window manager.
            if (!style.frame) {
                const std::array<long, 5> motif{2, 0, 0, 0, 0};
                property(window, "_MOTIF_WM_HINTS", "_MOTIF_WM_HINTS",
                         motif.data(), motif.size());
            }
            if (style.owner != 0) {
                x_.XSetTransientForHint(display_, window, style.owner);
                const auto dialog =
                    static_cast<long>(atom("_NET_WM_WINDOW_TYPE_DIALOG"));
                property(window, "_NET_WM_WINDOW_TYPE", "ATOM", &dialog, 1);
            }
            if (!style.taskbar) {
                const auto skip =
                    static_cast<long>(atom("_NET_WM_STATE_SKIP_TASKBAR"));
                property(window, "_NET_WM_STATE", "ATOM", &skip, 1);
            }
        }
        windows_[window] = Shown{style.popup,
                                 style.takes_mouse,
                                 width,
                                 height,
                                 place.value_or(std::pair{0, 0}),
                                 place.has_value(),
                                 false,
                                 0};
        hints(window, style.resizable);
        return window;
    }

    void close(const NativeId window) override {
        const auto found = windows_.find(window);
        const bool popup = found != windows_.end() && found->second.popup;
        windows_.erase(window);
        x_.XDestroyWindow(display_, window);
        if (popup) {
            grab();
        }
        x_.XFlush(display_);
    }

    void show(const NativeId window, const bool visible) override {
        auto& entry = windows_[window];
        entry.visible = visible;
        if (visible) {
            x_.XMapRaised(display_, window);
        } else {
            x_.XUnmapWindow(display_, window);
        }
        if (entry.popup) {
            grab();
        }
        x_.XFlush(display_);
    }

    void raise(const NativeId window) override {
        x_.XRaiseWindow(display_, window);
        const Id active = atom("_NET_ACTIVE_WINDOW");
        Event event{};
        event.client.type = 33;
        event.client.window = window;
        event.client.message = active;
        event.client.format = 32;
        event.client.data[0] = 1;
        x_.XSendEvent(display_, root_, 0, 0x180000L, &event);
        x_.XFlush(display_);
    }

    void size(const NativeId window, const int width, const int height,
              const bool resizable) override {
        auto& entry = windows_[window];
        entry.width = width;
        entry.height = height;
        hints(window, resizable);
        x_.XResizeWindow(display_, window, positive(width), positive(height));
        x_.XFlush(display_);
    }
    void move(const NativeId window, const int x, const int y) override {
        windows_[window].place = {x, y};
        windows_[window].placed = true;
        x_.XMoveWindow(display_, window, x, y);
        x_.XFlush(display_);
    }
    void title(const NativeId window, const std::string& text) override {
        x_.XStoreName(display_, window, text.c_str());
        x_.XChangeProperty(display_, window, atom("_NET_WM_NAME"),
                           atom("UTF8_STRING"), 8, 0,
                           reinterpret_cast<const unsigned char*>(text.data()),
                           static_cast<int>(text.size()));
        x_.XFlush(display_);
    }
    void state(const NativeId window, const int state) override {
        if (state == 1) {
            x_.XIconifyWindow(display_, window, screen_);
        } else {
            Event event{};
            event.client.type = 33;
            event.client.window = window;
            event.client.message = atom("_NET_WM_STATE");
            event.client.format = 32;
            event.client.data[0] = state == 2 ? 1 : 0;
            event.client.data[1] =
                static_cast<long>(atom("_NET_WM_STATE_MAXIMIZED_VERT"));
            event.client.data[2] =
                static_cast<long>(atom("_NET_WM_STATE_MAXIMIZED_HORZ"));
            event.client.data[3] = 1;
            x_.XSendEvent(display_, root_, 0, 0x180000L, &event);
        }
        x_.XFlush(display_);
    }

    void present(const NativeId window, const Canvas& picture) override {
        std::vector<std::uint32_t> pixels = picture.pixels();
        const auto width = positive(picture.width());
        const auto height = positive(picture.height());
        Handle const image = x_.XCreateImage(
            display_, x_.XDefaultVisual(display_, screen_),
            static_cast<unsigned>(x_.XDefaultDepth(display_, screen_)),
            2 /* ZPixmap */, 0, reinterpret_cast<char*>(pixels.data()), width,
            height, 32, 0);
        if (image == nullptr) {
            return;
        }
        Handle const context = x_.XCreateGC(display_, window, 0, nullptr);
        x_.XPutImage(display_, window, context, image, 0, 0, 0, 0, width,
                     height);
        x_.XFreeGC(display_, context);
        x_.XFree(image);  // the pixels are ours
        x_.XFlush(display_);
    }

    std::pair<int, int> origin(const NativeId window) override {
        int x = 0;
        int y = 0;
        Id child = 0;
        x_.XTranslateCoordinates(display_, window, root_, 0, 0, &x, &y, &child);
        return {x, y};
    }
    std::pair<int, int> screen_size() override {
        return {x_.XDisplayWidth(display_, screen_),
                x_.XDisplayHeight(display_, screen_)};
    }

    std::optional<DisplayEvent> next() override {
        while (ready_.empty() && x_.XPending(display_) > 0) {
            Event event{};
            x_.XNextEvent(display_, &event);
            translate(event);
        }
        if (ready_.empty()) {
            return std::nullopt;
        }
        DisplayEvent event = ready_.front();
        ready_.pop_front();
        return event;
    }
    void wait(const int milliseconds) override {
        if (ready_.empty() && x_.XPending(display_) == 0) {
            pollfd entry{x_.XConnectionNumber(display_), POLLIN, 0};
            static_cast<void>(poll(&entry, 1, std::max(milliseconds, 0)));
        }
    }
    void beep() override {
        x_.XBell(display_, 0);
        x_.XFlush(display_);
    }

    void icon(const NativeId window, const Image& picture) override {
        // Its size and then its pixels, each in a long.
        std::vector<long> values{picture.width, picture.height};
        values.insert(values.end(), picture.pixels.begin(),
                      picture.pixels.end());
        property(window, "_NET_WM_ICON", "CARDINAL", values.data(),
                 values.size());
        x_.XFlush(display_);
    }
    void pointer(const NativeId window, const long shape) override {
        // The shapes of X's cursor font for VB's MousePointer values.
        static constexpr std::array<int, 16> kShapes{
            -1, 68,  34,  152, 68, 52,  136, 116,
            14, 108, 114, 150, 0,  150, 92,  52};
        const int wanted = shape >= 0 && shape < 16
                               ? kShapes[static_cast<std::size_t>(shape)]
                               : -1;
        if (wanted < 0) {
            x_.XUndefineCursor(display_, window);
        } else {
            auto& cursor = cursors_[wanted];
            if (cursor == 0) {
                cursor = x_.XCreateFontCursor(display_,
                                              static_cast<unsigned>(wanted));
            }
            x_.XDefineCursor(display_, window, cursor);
        }
        x_.XFlush(display_);
    }

    std::string clipboard() override {
        const Id owner = x_.XGetSelectionOwner(display_, atom("CLIPBOARD"));
        if (owner == 0 || windows_.empty()) {
            return owner == 0 ? copied_ : std::string{};
        }
        if (windows_.count(owner) != 0U) {
            return copied_;
        }
        const Id window = windows_.begin()->first;
        const Id into = atom("WFC_CLIPBOARD");
        x_.XDeleteProperty(display_, window, into);
        x_.XConvertSelection(display_, atom("CLIPBOARD"), atom("UTF8_STRING"),
                             into, window, 0);
        x_.XFlush(display_);
        // The owner answers; one that hangs is given half a second.
        answered_ = 0;
        const auto end =
            std::chrono::steady_clock::now() + std::chrono::milliseconds(500);
        while (answered_ == 0 && std::chrono::steady_clock::now() < end) {
            if (x_.XPending(display_) > 0) {
                Event event{};
                x_.XNextEvent(display_, &event);
                translate(event);
            } else {
                pollfd entry{x_.XConnectionNumber(display_), POLLIN, 0};
                static_cast<void>(poll(&entry, 1, 50));
            }
        }
        if (answered_ != 1) {
            return {};
        }
        Id type = 0;
        int format = 0;
        unsigned long count = 0;
        unsigned long left = 0;
        unsigned char* data = nullptr;
        x_.XGetWindowProperty(display_, window, into, 0, 4 << 20, 1, 0, &type,
                              &format, &count, &left, &data);
        std::string text;
        if (data != nullptr) {
            if (format == 8 && type != atom("INCR")) {
                text.assign(reinterpret_cast<const char*>(data), count);
            }
            x_.XFree(data);
        }
        return text;
    }
    void set_clipboard(const std::string& text) override {
        copied_ = text;
        if (!windows_.empty()) {
            // A form owns it, not a menu that is about to go.
            const auto form = std::find_if(
                windows_.begin(), windows_.end(),
                [](const auto& entry) { return !entry.second.popup; });
            if (form != windows_.end()) {
                x_.XSetSelectionOwner(display_, atom("CLIPBOARD"), form->first,
                                      0);
                x_.XFlush(display_);
            }
        }
    }

private:
    struct Shown {
        bool popup{false};
        bool takes_mouse{true};
        int width{0};
        int height{0};
        std::pair<int, int> place;
        bool placed{false};
        bool visible{false};
        int state{0};
    };

    [[nodiscard]] static unsigned positive(const int size) {
        return static_cast<unsigned>(std::clamp(size, 1, 32000));
    }
    [[nodiscard]] Id atom(const char* const name) {
        auto& known = atoms_[name];
        if (known == 0) {
            known = x_.XInternAtom(display_, name, 0);
        }
        return known;
    }
    void property(const Id window, const char* const name,
                  const char* const type, const long* const values,
                  const std::size_t count) {
        x_.XChangeProperty(display_, window, atom(name), atom(type), 32, 0,
                           reinterpret_cast<const unsigned char*>(values),
                           static_cast<int>(count));
    }
    void hints(const Id window, const bool resizable) {
        const auto& entry = windows_[window];
        SizeHints hints{};
        if (entry.placed) {
            hints.flags |= 1L << 0U | 1L << 2U;
            hints.x = entry.place.first;
            hints.y = entry.place.second;
        }
        if (!resizable) {
            hints.flags |= 1L << 4U | 1L << 5U;
            hints.min_width = hints.max_width = std::max(entry.width, 1);
            hints.min_height = hints.max_height = std::max(entry.height, 1);
        }
        x_.XSetWMNormalHints(display_, window, &hints);
    }
    // While a menu or list is open it gets every click, also those outside.
    void grab() {
        for (const auto& [window, entry] : windows_) {
            if (entry.popup && entry.takes_mouse && entry.visible) {
                x_.XGrabPointer(display_, window, 1, 0x4U | 0x8U | 0x40U, 1, 1,
                                0, 0, 0);
                return;
            }
        }
        x_.XUngrabPointer(display_, 0);
    }

    // Minimized or maximized, as the window manager says.
    [[nodiscard]] int state_of(const Id window) {
        Id type = 0;
        int format = 0;
        unsigned long count = 0;
        unsigned long left = 0;
        unsigned char* data = nullptr;
        x_.XGetWindowProperty(display_, window, atom("_NET_WM_STATE"), 0, 64, 0,
                              4 /* XA_ATOM */, &type, &format, &count, &left,
                              &data);
        bool hidden = false;
        int sides = 0;
        if (data != nullptr) {
            std::vector<Id> atoms(format == 32 ? count : 0U);
            if (!atoms.empty()) {
                std::memcpy(atoms.data(), data, atoms.size() * sizeof(Id));
            }
            x_.XFree(data);
            for (const Id entry : atoms) {
                hidden = hidden || entry == atom("_NET_WM_STATE_HIDDEN");
                sides += entry == atom("_NET_WM_STATE_MAXIMIZED_VERT") ||
                                 entry == atom("_NET_WM_STATE_MAXIMIZED_HORZ")
                             ? 1
                             : 0;
            }
        }
        return hidden ? 1 : sides == 2 ? 2 : 0;
    }

    void translate(Event& event) {
        using Kind = DisplayEvent::Kind;
        DisplayEvent out;
        out.window = event.input.window;
        switch (event.type) {
            case 2:    // KeyPress
            case 3: {  // KeyRelease
                std::array<char, 16> ignored{};
                unsigned long symbol = 0;
                InputEvent key = event.input;
                key.state &= ~4U;  // the letter, not the control character
                x_.XLookupString(&key, ignored.data(),
                                 static_cast<int>(ignored.size()), &symbol,
                                 nullptr);
                unsigned long plain = 0;
                key.state = event.input.state & 0x10U;  // Num Lock alone
                x_.XLookupString(&key, ignored.data(),
                                 static_cast<int>(ignored.size()), &plain,
                                 nullptr);
                out.kind = event.type == 2 ? Kind::key : Kind::key_up;
                out.shift = shift_of(event.input.state);
                out.code = key_code(plain);
                if (out.code == 0) {
                    out.code = key_code(symbol);
                }
                out.character = key_character(symbol);
                ready_.push_back(out);
                return;
            }
            case 4:    // ButtonPress
            case 5: {  // ButtonRelease
                const unsigned button = event.input.detail;
                out.x = event.input.x;
                out.y = event.input.y;
                out.shift = shift_of(event.input.state);
                out.buttons = buttons_of(event.input.state);
                if (button == 4U || button == 5U) {
                    if (event.type == 4) {
                        out.kind = Kind::wheel;
                        out.button = button == 4U ? 1 : -1;
                        ready_.push_back(out);
                    }
                    return;
                }
                if (button > 3U) {
                    return;
                }
                out.kind = event.type == 4 ? Kind::press : Kind::release;
                out.button = button == 1U ? 1 : button == 3U ? 2 : 4;
                ready_.push_back(out);
                return;
            }
            case 6:  // MotionNotify
                out.kind = Kind::move;
                out.x = event.motion.x;
                out.y = event.motion.y;
                out.shift = shift_of(event.motion.state);
                out.buttons = buttons_of(event.motion.state);
                if (!ready_.empty() && ready_.back().kind == Kind::move &&
                    ready_.back().window == out.window) {
                    ready_.back() = out;  // only the last of a run counts
                } else {
                    ready_.push_back(out);
                }
                return;
            case 9:  // FocusIn
                out.kind = Kind::activate;
                ready_.push_back(out);
                return;
            case 12:  // Expose
                out.kind = Kind::paint;
                ready_.push_back(out);
                return;
            case 22: {  // ConfigureNotify
                const auto found = windows_.find(event.configure.window);
                if (found == windows_.end() || found->second.popup) {
                    return;
                }
                Shown& entry = found->second;
                out.window = event.configure.window;
                if (event.configure.width != entry.width ||
                    event.configure.height != entry.height) {
                    entry.width = event.configure.width;
                    entry.height = event.configure.height;
                    out.kind = Kind::resize;
                    out.x = entry.width;
                    out.y = entry.height;
                    ready_.push_back(out);
                }
                if (event.configure.sent != 0) {
                    out.kind = Kind::moved;
                    out.x = event.configure.x;
                    out.y = event.configure.y;
                    ready_.push_back(out);
                }
                return;
            }
            case 28: {  // PropertyNotify
                const auto found = windows_.find(event.property.window);
                if (event.property.atom != atom("_NET_WM_STATE") ||
                    found == windows_.end() || found->second.popup) {
                    return;
                }
                const int state = state_of(event.property.window);
                if (state != found->second.state) {
                    found->second.state = state;
                    out.window = event.property.window;
                    out.kind = Kind::state;
                    out.x = state;
                    ready_.push_back(out);
                }
                return;
            }
            case 30: {  // SelectionRequest: another program pastes
                const SelectionRequest& ask = event.request;
                Event answer{};
                answer.selection.type = 31;
                answer.selection.requestor = ask.requestor;
                answer.selection.selection = ask.selection;
                answer.selection.target = ask.target;
                answer.selection.time = ask.time;
                const Id place = ask.property != 0 ? ask.property : ask.target;
                if (ask.target == atom("TARGETS")) {
                    const std::array<long, 2> targets{
                        static_cast<long>(atom("TARGETS")),
                        static_cast<long>(atom("UTF8_STRING"))};
                    x_.XChangeProperty(
                        display_, ask.requestor, place, atom("ATOM"), 32, 0,
                        reinterpret_cast<const unsigned char*>(targets.data()),
                        static_cast<int>(targets.size()));
                    answer.selection.property = place;
                } else if (ask.target == atom("UTF8_STRING") ||
                           ask.target == atom("STRING")) {
                    x_.XChangeProperty(
                        display_, ask.requestor, place, ask.target, 8, 0,
                        reinterpret_cast<const unsigned char*>(copied_.data()),
                        static_cast<int>(copied_.size()));
                    answer.selection.property = place;
                }
                x_.XSendEvent(display_, ask.requestor, 0, 0, &answer);
                x_.XFlush(display_);
                return;
            }
            case 31:  // SelectionNotify
                answered_ = event.selection.property != 0 ? 1 : 2;
                return;
            case 33:  // ClientMessage
                if (static_cast<Id>(event.client.data[0]) ==
                    atom("WM_DELETE_WINDOW")) {
                    out.kind = Kind::close;
                    ready_.push_back(out);
                }
                return;
            default:
                return;
        }
    }

    Library x_;
    Handle display_{nullptr};
    int screen_{0};
    Id root_{0};
    std::map<std::string, Id> atoms_;
    std::map<int, Id> cursors_;
    std::map<NativeId, Shown> windows_;
    std::deque<DisplayEvent> ready_;
    std::string copied_;
    int answered_{0};
};

}  // namespace

std::unique_ptr<Display> open_x11_display() {
    auto display = std::make_unique<X11Display>();
    if (!display->connect()) {
        return nullptr;
    }
    return display;
}

#endif

}  // namespace wfc::ui::drawn
