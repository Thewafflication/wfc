// TCP sockets of remote debugging (ADR-0017), over Winsock or the sockets of
// a POSIX system. (The Winsock control's layer in wfc-mswinsck has no POSIX
// half and follows the control's rules, so it is not used here.)
#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

#include "stream.hpp"

namespace wfc::remote {

using SocketHandle = std::intptr_t;

class Socket final : public Stream {
public:
    explicit Socket(SocketHandle handle);
    ~Socket() override;

    [[nodiscard]] ReadStatus read(std::string& data,
                                  Clock::time_point deadline) override;
    [[nodiscard]] bool write(std::string_view data) override;
    // Ends the connection; a read or write in another thread returns soon.
    void shut();
    // Says that nothing more is sent and waits a moment for the other side to
    // close, so that it can read the last message.
    void finish();

private:
    SocketHandle handle_;
    std::atomic<bool> shut_{false};
};

// `host:port`, `[v6]:port` or, with `default_host`, a port alone. False with
// `problem` set.
[[nodiscard]] bool parse_endpoint(std::string_view text,
                                  const std::string& default_host,
                                  std::string& host, std::string& port,
                                  std::string& problem);

// A connection to `host`; null with `problem` set.
[[nodiscard]] std::unique_ptr<Socket> connect_to(const std::string& host,
                                                 const std::string& port,
                                                 std::string& problem);

class Listener final {
public:
    Listener() = default;
    ~Listener();
    Listener(const Listener&) = delete;
    Listener& operator=(const Listener&) = delete;

    // Finds the address `host` names, without binding to it. `loopback()`
    // then says whether only this machine can reach it.
    [[nodiscard]] bool resolve(const std::string& host, const std::string& port,
                               std::string& problem);
    [[nodiscard]] bool loopback() const { return loopback_; }
    [[nodiscard]] bool listen(std::string& problem);
    // `127.0.0.1:4711`, with the port the system chose for port 0.
    [[nodiscard]] std::string address() const;
    // The next client; null when none came in the time.
    [[nodiscard]] std::unique_ptr<Socket> accept(
        std::chrono::milliseconds timeout);

private:
    std::string storage_;  // the socket address
    int family_{};
    bool loopback_{};
    SocketHandle handle_{-1};
};

}  // namespace wfc::remote
