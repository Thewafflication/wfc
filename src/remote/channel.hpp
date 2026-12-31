// Messages of the Debug Adapter Protocol over a byte stream (ADR-0017): JSON
// with a `Content-Length` header, read strictly and with a size limit, since
// the other side of a socket is not trusted before it has shown its token.
#pragma once

#include <cstddef>
#include <mutex>
#include <string>

#include "../debugger/json.hpp"
#include "stream.hpp"

namespace wfc::remote {

using Json = debugger::Json;

class Channel final {
public:
    enum class Status { message, closed, timeout, malformed, too_large };

    Channel(Stream& stream, std::size_t limit)
        : stream_(stream), limit_(limit) {}

    // The next message. After `timeout` the call may be repeated: what has
    // arrived is kept. After the other failures the channel is of no use.
    // Any header besides Content-Length and Content-Type is malformed, so a
    // web page that sends an HTTP request to the port gets nowhere.
    [[nodiscard]] Status read(
        Json& message, Clock::time_point deadline = Clock::time_point::max());
    void set_limit(const std::size_t limit) { limit_ = limit; }

    // Any thread may send. False when the other side is gone.
    bool send(const Json& message);
    bool event(const std::string& name, Json body = Json::object());
    bool respond(const Json& request, Json body = Json::object());
    bool fail(const Json& request, const std::string& text);

private:
    Stream& stream_;
    std::size_t limit_;
    std::string buffer_;
    std::mutex send_mutex_;
};

}  // namespace wfc::remote
