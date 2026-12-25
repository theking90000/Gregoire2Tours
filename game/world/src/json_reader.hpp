#pragma once

// Reading the world's JSON files (segments.json, difficulty.json, the
// biomes' ambiances) with yyjson, with readable errors: the file, where in
// it, what is wrong.
// Private to the world module.

#include <g2t/world/segment.hpp>

#include <yyjson.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <expected>
#include <format>
#include <initializer_list>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace g2t::world::json {

struct DocumentFree {
    void operator()(yyjson_doc* document) const noexcept { yyjson_doc_free(document); }
};
using Document = std::unique_ptr<yyjson_doc, DocumentFree>;

using Fail = std::unexpected<Error>;

[[nodiscard]] inline Fail failure(std::string message) {
    return Fail(Error{std::move(message)});
}

[[nodiscard]] inline std::string_view text_of(const yyjson_val* value) noexcept {
    return {yyjson_get_str(value), yyjson_get_len(value)};
}

// Reads the file's values; the first problem met is kept, with where it
// was: `segments.json: segments[3] "slalom": difficulty: ...`.
class Reader {
public:
    explicit Reader(std::string_view source) : source_(source) {}

    template <typename... Args>
    bool fail(std::string_view where, std::format_string<Args...> format, Args&&... args) {
        if (!error_) {
            error_ = std::format("{}: {}: {}", source_, where,
                                 std::format(format, std::forward<Args>(args)...));
        }
        return false;
    }

    [[nodiscard]] const yyjson_val* field(const yyjson_val* object, std::string_view where,
                                          std::string_view key) {
        const yyjson_val* value = yyjson_obj_getn(object, key.data(), key.size());
        if (value == nullptr) {
            fail(where, "{} is missing", key);
        }
        return value;
    }

    [[nodiscard]] std::optional<f32> number(const yyjson_val* object, std::string_view where,
                                            std::string_view key, f64 min, f64 max) {
        const yyjson_val* value = field(object, where, key);
        if (value == nullptr) {
            return std::nullopt;
        }
        if (!yyjson_is_num(value)) {
            fail(where, "{}: expected a number", key);
            return std::nullopt;
        }
        const f64 number = yyjson_get_num(value);
        if (std::isnan(number) || number < min || number > max) {
            fail(where, "{}: {} is out of range [{}, {}]", key, number, min, max);
            return std::nullopt;
        }
        return static_cast<f32>(number);
    }

    [[nodiscard]] std::optional<std::string> string(const yyjson_val* object,
                                                    std::string_view where, std::string_view key) {
        const yyjson_val* value = field(object, where, key);
        if (value == nullptr) {
            return std::nullopt;
        }
        if (!yyjson_is_str(value) || yyjson_get_len(value) == 0) {
            fail(where, "{}: expected a non-empty string", key);
            return std::nullopt;
        }
        return std::string(text_of(value));
    }

    [[nodiscard]] std::optional<std::vector<std::string>>
    strings(const yyjson_val* object, std::string_view where, std::string_view key) {
        const yyjson_val* value = field(object, where, key);
        if (value == nullptr) {
            return std::nullopt;
        }
        if (!yyjson_is_arr(value)) {
            fail(where, "{}: expected an array of strings", key);
            return std::nullopt;
        }
        std::vector<std::string> result;
        usize                    index = 0;
        usize                    count = 0;
        const yyjson_val*        item  = nullptr;
        yyjson_arr_foreach(value, index, count, item) {
            if (!yyjson_is_str(item)) {
                fail(where, "{}: expected an array of strings", key);
                return std::nullopt;
            }
            result.emplace_back(text_of(item));
        }
        return result;
    }

    // One of `names`, as its index.
    template <usize N>
    [[nodiscard]] std::optional<usize> choice(const yyjson_val* object, std::string_view where,
                                              std::string_view                       key,
                                              const std::array<std::string_view, N>& names) {
        const std::optional<std::string> text = string(object, where, key);
        if (!text) {
            return std::nullopt;
        }
        for (usize i = 0; i < N; ++i) {
            if (names.at(i) == *text) {
                return i;
            }
        }
        fail(where, "{}: unknown value \"{}\"", key, *text);
        return std::nullopt;
    }

    // An object whose keys are all among `keys` (a typo is an error, not a
    // value silently left at its default).
    bool only(const yyjson_val* object, std::string_view where,
              std::initializer_list<std::string_view> keys) {
        if (!yyjson_is_obj(object)) {
            return fail(where, "expected an object");
        }
        usize             index = 0;
        usize             count = 0;
        const yyjson_val* key   = nullptr;
        const yyjson_val* value = nullptr;
        yyjson_obj_foreach(object, index, count, key, value) {
            const auto name = text_of(key);
            if (yyjson_obj_getn(object, name.data(), name.size()) != value) {
                return fail(where, "duplicate key \"{}\"", name);
            }
            if (std::ranges::find(keys, name) == keys.end()) {
                return fail(where, "unknown key \"{}\"", text_of(key));
            }
        }
        return true;
    }

    [[nodiscard]] bool  failed() const noexcept { return error_.has_value(); }
    [[nodiscard]] Error error() const { return {error_.value_or(std::string(source_))}; }

private:
    std::string_view           source_;
    std::optional<std::string> error_;
};

} // namespace g2t::world::json
