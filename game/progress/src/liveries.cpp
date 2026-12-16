#include <g2t/progress/liveries.hpp>

#include <yyjson.h>

#include <algorithm>
#include <format>
#include <memory>
#include <utility>

namespace g2t::progress {
namespace {

struct DocFree {
    void operator()(yyjson_doc* document) const noexcept { yyjson_doc_free(document); }
};
using ReadDoc = std::unique_ptr<yyjson_doc, DocFree>;

[[nodiscard]] std::string_view text_of(const yyjson_val* value) noexcept {
    return {yyjson_get_str(value), yyjson_get_len(value)};
}

// Only the given keys: a typo (`prise`) is refused, not ignored.
[[nodiscard]] std::optional<std::string_view> unknown_key(const yyjson_val*                 object,
                                                          std::span<const std::string_view> known) {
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

[[nodiscard]] std::optional<u32> hex_digit(char c) noexcept {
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
[[nodiscard]] std::optional<u32> hex_colour(const yyjson_val* value) noexcept {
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

[[nodiscard]] bool is_id(std::string_view text) noexcept {
    return !text.empty() && std::ranges::all_of(text, [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_';
    });
}

// One livery of the list, or why not ("name: expected a word").
[[nodiscard]] std::expected<Livery, std::string> read_livery(yyjson_val* value) {
    using Fail = std::unexpected<std::string>;
    if (!yyjson_is_obj(value)) {
        return Fail("expected an object");
    }
    constexpr std::array<std::string_view, 7> kFields = {
        "id", "name", "tier", "tier_name", "price", "model", "colors",
    };
    if (const auto key = unknown_key(value, kFields)) {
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
    return livery;
}

} // namespace

std::expected<LiveryCatalog, std::string> LiveryCatalog::parse(std::string_view json,
                                                               std::string_view source) {
    using Fail = std::unexpected<std::string>;
    yyjson_read_err error{};
    // Not read in place: yyjson only takes a mutable pointer.
    const ReadDoc doc{yyjson_read_opts(const_cast<char*>(json.data()), // NOLINT
                                       json.size(), YYJSON_READ_NOFLAG, nullptr, &error)};
    if (!doc) {
        return Fail(std::format("{}: invalid JSON ({})", source, error.msg));
    }
    const yyjson_val* root = yyjson_doc_get_root(doc.get());
    if (!yyjson_is_obj(root)) {
        return Fail(std::format("{}: expected an object", source));
    }
    constexpr std::array<std::string_view, 2> kFields = {"version", "liveries"};
    if (const auto key = unknown_key(root, kFields)) {
        return Fail(std::format("{}: unknown field \"{}\"", source, *key));
    }
    const yyjson_val* version = yyjson_obj_get(root, "version");
    if (!yyjson_is_uint(version) || yyjson_get_uint(version) != kLiveryCatalogVersion) {
        return Fail(std::format("{}: version: expected {}", source, kLiveryCatalogVersion));
    }
    const yyjson_val* list = yyjson_obj_get(root, "liveries");
    if (!yyjson_is_arr(list) || yyjson_arr_size(list) == 0) {
        return Fail(std::format("{}: liveries: expected a list of liveries", source));
    }
    LiveryCatalog   catalog;
    usize           index = 0;
    yyjson_val*     item  = nullptr;
    yyjson_arr_iter iterator;
    yyjson_arr_iter_init(list, &iterator);
    while ((item = yyjson_arr_iter_next(&iterator)) != nullptr) {
        const yyjson_val* id = yyjson_is_obj(item) ? yyjson_obj_get(item, "id") : nullptr;
        const std::string where =
            yyjson_is_str(id) ? std::format("{}: liveries[{}] \"{}\"", source, index, text_of(id))
                              : std::format("{}: liveries[{}]", source, index);
        std::expected<Livery, std::string> livery = read_livery(item);
        if (!livery) {
            return Fail(std::format("{}: {}", where, livery.error()));
        }
        if (catalog.find(livery->id) != nullptr) {
            return Fail(std::format("{}: id: listed twice", where));
        }
        if (index == 0 && livery->price != 0) {
            return Fail(std::format("{}: price: the first livery is worn by default, it must be "
                                    "free",
                                    where));
        }
        catalog.liveries_.push_back(std::move(*livery));
        ++index;
    }
    return catalog;
}

const Livery* LiveryCatalog::find(std::string_view id) const noexcept {
    const auto found = std::ranges::find(liveries_, id, &Livery::id);
    return found == liveries_.end() ? nullptr : &*found;
}

std::optional<usize> LiveryCatalog::index_of(std::string_view id) const noexcept {
    const auto found = std::ranges::find(liveries_, id, &Livery::id);
    if (found == liveries_.end()) {
        return std::nullopt;
    }
    return static_cast<usize>(found - liveries_.begin());
}

} // namespace g2t::progress
