#pragma once

#include <g2t/core/math/vec.hpp>
#include <g2t/progress/liveries.hpp>

#include <yyjson.h>

#include <algorithm>
#include <array>
#include <expected>
#include <format>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Reading the shop's catalogs (C15 liveries.json, C33 crafts.json): the
// same checks for both. Private to the module.
namespace g2t::progress::detail {

struct DocFree {
    void operator()(yyjson_doc* document) const noexcept { yyjson_doc_free(document); }
};
using ReadDoc = std::unique_ptr<yyjson_doc, DocFree>;

[[nodiscard]] inline std::string_view text_of(const yyjson_val* value) noexcept {
    return {yyjson_get_str(value), yyjson_get_len(value)};
}

// Only the given keys: a typo (`prise`) is refused, not ignored.
[[nodiscard]] inline std::optional<std::string_view>
unknown_key(const yyjson_val* object, std::span<const std::string_view> known) {
    yyjson_obj_iter iterator;
    yyjson_obj_iter_init(object, &iterator);
    while (const yyjson_val* key = yyjson_obj_iter_next(&iterator)) {
        const std::string_view name = text_of(key);
        if (std::ranges::find(known, name) == known.end()) {
            return name;
        }
    }
    return std::nullopt;
}

[[nodiscard]] inline std::optional<u32> hex_digit(char c) noexcept {
    if (c >= '0' && c <= '9') {
        return static_cast<u32>(c - '0');
    }
    if (c >= 'a' && c <= 'f') {
        return static_cast<u32>(c - 'a' + 10);
    }
    if (c >= 'A' && c <= 'F') {
        return static_cast<u32>(c - 'A' + 10);
    }
    return std::nullopt;
}

// "#RRGGBB" → 0xRRGGBB.
[[nodiscard]] inline std::optional<u32> hex_colour(const yyjson_val* value) noexcept {
    if (!yyjson_is_str(value)) {
        return std::nullopt;
    }
    const std::string_view text = text_of(value);
    if (text.size() != 7 || text[0] != '#') {
        return std::nullopt;
    }
    u32 colour = 0;
    for (const char c : text.substr(1)) {
        const std::optional<u32> digit = hex_digit(c);
        if (!digit) {
            return std::nullopt;
        }
        colour = colour * 16 + *digit;
    }
    return colour;
}

[[nodiscard]] inline bool is_id(std::string_view text) noexcept {
    return !text.empty() && std::ranges::all_of(text, [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_';
    });
}

// The models of a livery's `count` spinning parts (C33), into `out`.
[[nodiscard]] inline std::optional<std::string>
read_part_models(const yyjson_val* livery, usize count, std::vector<AssetId>& out) {
    const yyjson_val* list = yyjson_obj_get(livery, "parts");
    if (!yyjson_is_arr(list) || yyjson_arr_size(list) != count) {
        return std::format("parts: expected the models of its craft's {} parts", count);
    }
    const yyjson_val* item = nullptr;
    yyjson_arr_iter   iterator;
    yyjson_arr_iter_init(list, &iterator);
    while ((item = yyjson_arr_iter_next(&iterator)) != nullptr) {
        if (!yyjson_is_str(item) || !is_id(text_of(item))) {
            return "parts: expected catalog ids";
        }
        out.push_back(asset_id(text_of(item)));
    }
    return std::nullopt;
}

// One livery of the list, or why not ("name: expected a word"). With
// `parts` (crafts.json, C33), the models of its craft's spinning parts in
// it: a list of that many catalog ids.
[[nodiscard]] inline std::expected<Livery, std::string>
read_livery(const yyjson_val* value, std::optional<usize> parts = std::nullopt) {
    using Fail = std::unexpected<std::string>;
    if (!yyjson_is_obj(value)) {
        return Fail("expected an object");
    }
    constexpr std::array<std::string_view, 8> kFields = {
        "id", "name", "tier", "tier_name", "price", "model", "colors", "parts",
    };
    if (const auto key = unknown_key(value, std::span{kFields}.first(parts ? 8 : 7))) {
        return Fail(std::format("unknown field \"{}\"", *key));
    }
    Livery     livery;
    const auto word = [&](const char* key, std::string& out) -> std::optional<std::string> {
        const yyjson_val* field = yyjson_obj_get(value, key);
        if (!yyjson_is_str(field) || yyjson_get_len(field) == 0) {
            return std::format("{}: expected a word", key);
        }
        out = std::string(text_of(field));
        return std::nullopt;
    };
    for (const auto& [key, out] : {
             std::pair{"id", &livery.id},
             std::pair{"name", &livery.name},
             std::pair{"tier", &livery.tier},
             std::pair{"tier_name", &livery.tier_name},
             std::pair{"model", &livery.model},
         }) {
        if (auto problem = word(key, *out)) {
            return Fail(std::move(*problem));
        }
    }
    if (!is_id(livery.id)) {
        return Fail(
            std::format("id: \"{}\" is not an id (lowercase letters, digits, . - _)", livery.id));
    }
    if (!is_id(livery.model)) {
        return Fail(std::format("model: \"{}\" is not a catalog id", livery.model));
    }
    livery.model_id         = asset_id(livery.model);
    const yyjson_val* price = yyjson_obj_get(value, "price");
    if (!yyjson_is_uint(price)) {
        return Fail("price: expected a whole number of coins");
    }
    livery.price             = yyjson_get_uint(price);
    const yyjson_val* colors = yyjson_obj_get(value, "colors");
    if (!yyjson_is_obj(colors) || yyjson_obj_size(colors) != 3) {
        return Fail("colors: expected { main, accent, body }");
    }
    constexpr std::array<const char*, 3> kColours = {"main", "accent", "body"};
    for (usize i = 0; i < kColours.size(); ++i) {
        const std::optional<u32> colour = hex_colour(yyjson_obj_get(colors, kColours[i]));
        if (!colour) {
            return Fail(std::format("colors.{}: expected #RRGGBB", kColours[i]));
        }
        livery.colors[i] = *colour;
    }
    if (parts) {
        if (auto problem = read_part_models(value, *parts, livery.parts)) {
            return Fail(std::move(*problem));
        }
    }
    return livery;
}

// A point [x, y, z] in metres.
[[nodiscard]] inline std::optional<Vec3> read_point(const yyjson_val* value) noexcept {
    if (!yyjson_is_arr(value) || yyjson_arr_size(value) != 3) {
        return std::nullopt;
    }
    std::array<f32, 3> xyz{};
    for (usize i = 0; i < 3; ++i) {
        const yyjson_val* number = yyjson_arr_get(value, i);
        if (!yyjson_is_num(number)) {
            return std::nullopt;
        }
        xyz.at(i) = static_cast<f32>(yyjson_get_num(number));
    }
    return Vec3{xyz[0], xyz[1], xyz[2]};
}

} // namespace g2t::progress::detail
