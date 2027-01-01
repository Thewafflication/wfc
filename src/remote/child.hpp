// The process that runs the debugged program for a remote client (ADR-0017),
// with its standard streams on pipes.
#pragma once

#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "stream.hpp"

namespace wfc::remote {

class Child {
public:
    Child() = default;
    Child(const Child&) = delete;
    Child& operator=(const Child&) = delete;
    // Ends the process when it still runs.
    virtual ~Child() = default;

    // Its standard output (read) and standard input (write).
    [[nodiscard]] virtual Stream& stream() = 0;
    // Its standard error output (read only).
    [[nodiscard]] virtual Stream& errors() = 0;
    virtual void close_input() = 0;
    // Its exit code; nullopt when it still runs after the time.
    [[nodiscard]] virtual std::optional<int> wait(
        std::chrono::milliseconds time) = 0;
    virtual void kill() = 0;
};

// Null with `problem` set.
[[nodiscard]] std::unique_ptr<Child> start_child(
    const std::vector<std::string>& command, std::string& problem);

}  // namespace wfc::remote
