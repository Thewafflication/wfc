#include "window_host.hpp"

#include "display.hpp"
#include "drawn_host.hpp"

namespace wfc::ui {

namespace {
// The connection has_display made, until the host takes it. Closing it and
// connecting again could fail: an X server may reset when its last client
// leaves.
std::unique_ptr<drawn::Display>& found_display() {
    static std::unique_ptr<drawn::Display> display;
    return display;
}
}  // namespace

bool has_display() {
    auto& display = found_display();
    if (display == nullptr) {
        display = drawn::open_x11_display();
    }
    return display != nullptr;
}

std::unique_ptr<UiHost> make_window_host() {
    if (!has_display()) {
        return nullptr;
    }
    return std::make_unique<DrawnHost>(std::move(found_display()));
}

}  // namespace wfc::ui
