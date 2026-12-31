// A small JSON value for the Debug Adapter Protocol (ADR-0013): null, Boolean,
// number, string, array and object, parsed from and written to text.
#pragma once

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace wfc::debugger {

class Json final {
public:
    enum class Kind { null, boolean, number, string, array, object };

    Json() = default;
    Json(std::nullptr_t) {}
    Json(bool value) : kind_(Kind::boolean), boolean_(value) {}
    Json(int value) : kind_(Kind::number), number_(value) {}
    Json(long long value)
        : kind_(Kind::number), number_(static_cast<double>(value)) {}
    Json(std::size_t value)
        : kind_(Kind::number), number_(static_cast<double>(value)) {}
    Json(double value) : kind_(Kind::number), number_(value) {}
    Json(const char* value) : kind_(Kind::string), string_(value) {}
    Json(std::string value) : kind_(Kind::string), string_(std::move(value)) {}
    Json(std::string_view value) : kind_(Kind::string), string_(value) {}

    [[nodiscard]] static Json array() {
        Json value;
        value.kind_ = Kind::array;
        return value;
    }
    [[nodiscard]] static Json object() {
        Json value;
        value.kind_ = Kind::object;
        return value;
    }

    [[nodiscard]] Kind kind() const { return kind_; }
    [[nodiscard]] bool is_null() const { return kind_ == Kind::null; }
    [[nodiscard]] bool as_bool(bool fallback = false) const {
        return kind_ == Kind::boolean ? boolean_ : fallback;
    }
    [[nodiscard]] double as_number(double fallback = 0) const {
        return kind_ == Kind::number ? number_ : fallback;
    }
    [[nodiscard]] long long as_integer(long long fallback = 0) const {
        return kind_ == Kind::number ? static_cast<long long>(number_)
                                     : fallback;
    }
    [[nodiscard]] const std::string& as_string() const;
    [[nodiscard]] const std::vector<Json>& items() const;
    [[nodiscard]] std::size_t size() const;
    // The array's items and the object's members, to change them in place.
    [[nodiscard]] std::vector<Json>& items() { return items_; }
    [[nodiscard]] std::vector<std::pair<std::string, Json>>& members() {
        return members_;
    }

    // An object member (a null value when absent or not an object).
    [[nodiscard]] const Json& operator[](std::string_view key) const;
    // Sets an object member, in insertion order.
    Json& set(std::string key, Json value);
    Json& push(Json value);

    // Compact text, members in the order they were set.
    [[nodiscard]] std::string dump() const;
    // nullopt on malformed text.
    [[nodiscard]] static std::optional<Json> parse(std::string_view text);

private:
    Kind kind_{Kind::null};
    bool boolean_{};
    double number_{};
    std::string string_;
    std::vector<Json> items_;
    std::vector<std::pair<std::string, Json>> members_;
};

}  // namespace wfc::debugger
