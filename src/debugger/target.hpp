// What a stopped program offers the debugger's front ends (ADR-0013): its
// values, its output and its windows, whether the interpreter runs it or it
// runs as native code.
#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "../interpreter/debug_hook.hpp"

namespace wfc::debugger {

struct Frame;

class Target {
public:
    Target() = default;
    Target(const Target&) = delete;
    Target& operator=(const Target&) = delete;
    virtual ~Target() = default;

    // An expression's value in `frame` (null: the innermost), as the
    // Immediate window shows it, and its type when asked; false with the
    // reason in `shown`.
    [[nodiscard]] virtual bool evaluate(std::string_view expression,
                                        std::string& shown, const Frame* frame,
                                        std::string* type = nullptr) = 0;
    // Runs one statement (`x = 5`) in `frame`; false with the reason.
    [[nodiscard]] virtual bool execute(std::string_view statement,
                                       std::string& message,
                                       const Frame* frame) = 0;
    [[nodiscard]] virtual std::vector<detail::DebugVariable> locals(
        const Frame& frame) = 0;
    [[nodiscard]] virtual std::vector<detail::DebugVariable> globals() = 0;
    // The fields or elements of `root`'s value reached through `steps`.
    [[nodiscard]] virtual std::vector<detail::DebugVariable> children(
        std::string_view root, const std::vector<std::string>& steps,
        const Frame* frame) = 0;
    // The program's output so far (`Print`, `Debug.Print`).
    [[nodiscard]] virtual std::string_view output() = 0;
    [[nodiscard]] virtual std::string_view debug_output() = 0;
    // Its forms are in windows that need painting while it is stopped.
    [[nodiscard]] virtual bool has_windows() = 0;
    virtual void repaint() = 0;
};

}  // namespace wfc::debugger
