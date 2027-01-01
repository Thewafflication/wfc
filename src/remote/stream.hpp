// Byte streams of remote debugging (ADR-0017): a socket, the pipes of a
// child process, or the standard streams of this process.
#pragma once

#include <chrono>
#include <cstddef>
#include <string>
#include <string_view>

namespace wfc::remote {

using Clock = std::chrono::steady_clock;

enum class ReadStatus { data, closed, timeout };

class Stream {
public:
    Stream() = default;
    Stream(const Stream&) = delete;
    Stream& operator=(const Stream&) = delete;
    virtual ~Stream() = default;

    // Appends what arrives next to `data`, waiting for it until `deadline`.
    // A stream that cannot stop waiting (a pipe) ignores the deadline.
    [[nodiscard]] virtual ReadStatus read(std::string& data,
                                          Clock::time_point deadline) = 0;
    // Writes all of `data`; false when the other side is gone.
    [[nodiscard]] virtual bool write(std::string_view data) = 0;
};

// This process's standard input and output; `binary` without translation of
// line ends.
class StandardStream final : public Stream {
public:
    explicit StandardStream(bool binary);
    [[nodiscard]] ReadStatus read(std::string& data,
                                  Clock::time_point deadline) override;
    [[nodiscard]] bool write(std::string_view data) override;
};

}  // namespace wfc::remote
