#include "window_host.hpp"

#include "display.hpp"
#include "drawn_host.hpp"

namespace wfc::ui {

bool has_display() {
    return drawn::open_x11_display() != nullptr;
}

std::unique_ptr<UiHost> make_window_host() {
    auto display = drawn::open_x11_display();
    if (display == nullptr) {
        return nullptr;
    }
    return std::make_unique<DrawnHost>(std::move(display));
}

}  // namespace wfc::ui
