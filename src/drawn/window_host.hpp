// The window host of a program on Linux (ADR-0016). Internal to the WFC
// runtime; not part of the public API.
#pragma once

#include <memory>

#include "../ui/ui_host.hpp"

namespace wfc::ui {

// Whether there is a display to show windows on.
[[nodiscard]] bool has_display();
// Null without one.
[[nodiscard]] std::unique_ptr<UiHost> make_window_host();

}  // namespace wfc::ui
