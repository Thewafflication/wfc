#include "channel.hpp"

#include <algorithm>
#include <cctype>
#include <optional>
#include <string_view>

namespace wfc::remote {

namespace {

constexpr std::size_t kHeaderLimit = 512;

enum class Header { incomplete, complete, malformed };

// The header at the start of `text`: how long it is and the length it names.
Header parse_header(const std::string_view text, std::size_t& size,
                    std::size_t& length) {
    std::size_t at = 0;
    std::optional<std::size_t> found;
    while (true) {
        const auto end = text.find("\r\n", at);
        if (end == std::string_view::npos) {
            return text.size() > kHeaderLimit ? Header::malformed
                                              : Header::incomplete;
        }
        const auto line = text.substr(at, end - at);
        at = end + 2U;
        if (at > kHeaderLimit) {
            return Header::malformed;
        }
        if (line.empty()) {
            if (!found.has_value()) {
                return Header::malformed;
            }
            size = at;
            length = *found;
            return Header::complete;
        }
        const auto colon = line.find(':');
        if (colon == std::string_view::npos) {
            return Header::malformed;
        }
        std::string name(line.substr(0, colon));
        std::transform(name.begin(), name.end(), name.begin(),
                       [](const unsigned char ch) {
                           return static_cast<char>(std::tolower(ch));
                       });
        if (name == "content-type") {
            continue;
        }
        auto digits = line.substr(colon + 1U);
        while (!digits.empty() && digits.front() == ' ') {
            digits.remove_prefix(1);
        }
        if (name != "content-length" || found.has_value() || digits.empty() ||
            digits.size() > 9U ||
            !std::all_of(digits.begin(), digits.end(), [](const char ch) {
                return ch >= '0' && ch <= '9';
            })) {
            return Header::malformed;
        }
        std::size_t value = 0;
        for (const char ch : digits) {
            value = value * 10U + static_cast<std::size_t>(ch - '0');
        }
        found = value;
    }
}

}  // namespace

Channel::Status Channel::read(Json& message, const Clock::time_point deadline) {
    while (true) {
        std::size_t header = 0;
        std::size_t length = 0;
        const auto state = parse_header(buffer_, header, length);
        if (state == Header::malformed) {
            return Status::malformed;
        }
        if (state == Header::complete) {
            if (length > limit_) {
                return Status::too_large;
            }
            if (buffer_.size() - header >= length) {
                auto parsed = Json::parse(
                    std::string_view(buffer_).substr(header, length));
                buffer_.erase(0, header + length);
                if (!parsed.has_value() ||
                    parsed->kind() != Json::Kind::object) {
                    return Status::malformed;
                }
                message = std::move(*parsed);
                return Status::message;
            }
        }
        switch (stream_.read(buffer_, deadline)) {
            case ReadStatus::data:
                break;
            case ReadStatus::closed:
                return Status::closed;
            case ReadStatus::timeout:
                return Status::timeout;
        }
    }
}

bool Channel::send(const Json& message) {
    const auto body = message.dump();
    const std::lock_guard lock(send_mutex_);
    return stream_.write("Content-Length: " + std::to_string(body.size()) +
                         "\r\n\r\n" + body);
}

bool Channel::event(const std::string& name, Json body) {
    auto message = Json::object();
    message.set("seq", 0);
    message.set("type", "event");
    message.set("event", name);
    message.set("body", std::move(body));
    return send(message);
}

bool Channel::respond(const Json& request, Json body) {
    auto message = Json::object();
    message.set("seq", 0);
    message.set("type", "response");
    message.set("request_seq", Json(request["seq"].as_integer()));
    message.set("success", true);
    message.set("command", request["command"].as_string());
    message.set("body", std::move(body));
    return send(message);
}

bool Channel::fail(const Json& request, const std::string& text) {
    auto message = Json::object();
    message.set("seq", 0);
    message.set("type", "response");
    message.set("request_seq", Json(request["seq"].as_integer()));
    message.set("success", false);
    message.set("command", request["command"].as_string());
    message.set("message", text);
    return send(message);
}

}  // namespace wfc::remote
