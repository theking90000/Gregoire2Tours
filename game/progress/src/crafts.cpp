#include <g2t/progress/crafts.hpp>

#include "catalog_reader.hpp"
#include <yyjson.h>

#include <algorithm>
#include <cmath>
#include <format>
#include <initializer_list>
#include <numbers>
#include <utility>

namespace g2t::progress {
namespace {

using detail::is_id;
using detail::read_livery;
using detail::read_point;
using detail::ReadDoc;
using detail::text_of;
using detail::unknown_key;
using Fail = std::unexpected<std::string>;

// The Latest key of the first craft's livery: C15's, as old saves have it.
constexpr std::string_view kStandardLiveryKey = "livery";

// A list of points [[x, y, z]…], of `none` or `count` points.
[[nodiscard]] std::optional<std::string> read_points(const yyjson_val* craft, const char* key,
                                                     usize count, std::vector<Vec3>& out) {
    const yyjson_val* list = yyjson_obj_get(craft, key);
    if (!yyjson_is_arr(list) || (yyjson_arr_size(list) != 0 && yyjson_arr_size(list) != count)) {
        return std::format("{}: expected none or {} points [x, y, z]", key, count);
    }
    const yyjson_val* item = nullptr;
    yyjson_arr_iter   iterator;
    yyjson_arr_iter_init(list, &iterator);
    while ((item = yyjson_arr_iter_next(&iterator)) != nullptr) {
        const std::optional<Vec3> point = read_point(item);
        if (!point) {
            return std::format("{}: expected points [x, y, z]", key);
        }
        out.push_back(*point);
    }
    return std::nullopt;
}

enum class FieldKind : u8 { Point, OptionalPoint, OptionalAngles };

// The fields `keys` of `object`, each a vector [x, y, z].
[[nodiscard]] std::optional<std::string>
read_fields(const yyjson_val* object, std::initializer_list<std::pair<const char*, Vec3*>> keys,
            FieldKind kind = FieldKind::Point) {
    for (const auto& [key, out] : keys) {
        const auto* value = yyjson_obj_get(object, key);
        if (kind != FieldKind::Point && value == nullptr) {
            continue;
        }
        const std::optional<Vec3> point = read_point(value);
        if (!point || !std::isfinite(point->x) || !std::isfinite(point->y) ||
            !std::isfinite(point->z)) {
            return std::format("{}: expected [x, y, z]", key);
        }
        if (kind == FieldKind::OptionalAngles &&
            std::max({std::abs(point->x), std::abs(point->y), std::abs(point->z)}) > 180.0f) {
            return std::format("{}: expected angles between -180 and 180 degrees", key);
        }
        *out = *point;
    }
    return std::nullopt;
}

[[nodiscard]] std::optional<std::string> read_angle(const yyjson_val* object, const char* key,
                                                    f32& out) {
    if (const auto* angle = yyjson_obj_get(object, key)) {
        if (!yyjson_is_num(angle) || std::abs(yyjson_get_num(angle)) > 180.0) {
            return std::format("{}: expected an angle between -180 and 180 degrees", key);
        }
        out = static_cast<f32>(yyjson_get_num(angle));
    }
    return std::nullopt;
}

[[nodiscard]] std::expected<CraftPart, std::string> read_part(const yyjson_val* value,
                                                              usize             earlier) {
    if (!yyjson_is_obj(value)) {
        return Fail("expected an object");
    }
    constexpr std::array<std::string_view, 11> kFields = {
        "name", "at",    "pivot",  "axis",      "speed",     "swing",
        "fold", "slide", "parent", "jump_fold", "jump_slide"};
    if (const auto key = unknown_key(value, kFields)) {
        return Fail(std::format("unknown field \"{}\"", *key));
    }
    CraftPart         part;
    const yyjson_val* name = yyjson_obj_get(value, "name");
    if (!yyjson_is_str(name) || !is_id(text_of(name))) {
        return Fail("name: expected a word");
    }
    part.name = text_of(name);
    if (auto problem =
            read_fields(value, {{"at", &part.at}, {"pivot", &part.pivot}, {"axis", &part.axis}})) {
        return Fail(std::move(*problem));
    }
    if (std::abs(length(part.axis) - 1.0f) > 1e-3f) {
        return Fail("axis: expected a unit vector");
    }
    const yyjson_val* speed = yyjson_obj_get(value, "speed");
    if (!yyjson_is_num(speed)) {
        return Fail("speed: expected radians a second");
    }
    part.speed = static_cast<f32>(yyjson_get_num(speed));
    if (const auto* swing = yyjson_obj_get(value, "swing")) {
        if (!yyjson_is_num(swing) || std::abs(yyjson_get_num(swing)) > std::numbers::pi) {
            return Fail("swing: expected an angle between -pi and pi radians");
        }
        part.swing = static_cast<f32>(yyjson_get_num(swing));
    }
    if (auto problem = read_fields(value, {{"fold", &part.fold}, {"jump_fold", &part.jump_fold}},
                                   FieldKind::OptionalAngles)) {
        return Fail(std::move(*problem));
    }
    if (auto problem =
            read_fields(value, {{"slide", &part.slide}, {"jump_slide", &part.jump_slide}},
                        FieldKind::OptionalPoint)) {
        return Fail(std::move(*problem));
    }
    if (const auto* parent = yyjson_obj_get(value, "parent")) {
        if (!yyjson_is_uint(parent) || yyjson_get_uint(parent) > earlier) {
            return Fail("parent: expected zero or the one-based index of an earlier part");
        }
        part.parent = static_cast<u32>(yyjson_get_uint(parent));
    }
    return part;
}

// Its points and moving parts (decision 6), into `craft`.
[[nodiscard]] std::optional<std::string> read_rig(const yyjson_val* value, Craft& craft) {
    if (auto problem =
            read_fields(value, {{"centre", &craft.centre}, {"explosion", &craft.explosion}})) {
        return problem;
    }
    if (auto problem = read_points(value, "trails", kMaxCraftPoints, craft.trails)) {
        return problem;
    }
    if (auto problem = read_points(value, "nozzles", kMaxCraftPoints, craft.nozzles)) {
        return problem;
    }
    const yyjson_val* parts = yyjson_obj_get(value, "parts");
    if (!yyjson_is_arr(parts) || yyjson_arr_size(parts) > kMaxCraftParts) {
        return std::format("parts: expected a list of at most {} parts", kMaxCraftParts);
    }
    const yyjson_val* item = nullptr;
    yyjson_arr_iter   iterator;
    yyjson_arr_iter_init(parts, &iterator);
    while ((item = yyjson_arr_iter_next(&iterator)) != nullptr) {
        std::expected<CraftPart, std::string> part = read_part(item, craft.parts.size());
        if (!part) {
            return std::format("parts[{}]: {}", craft.parts.size(), part.error());
        }
        craft.parts.push_back(std::move(*part));
    }
    return std::nullopt;
}

// Its liveries (each with its parts' models), into `craft`.
[[nodiscard]] std::optional<std::string> read_liveries(const yyjson_val* value, Craft& craft) {
    const yyjson_val* liveries = yyjson_obj_get(value, "liveries");
    if (!yyjson_is_arr(liveries) || yyjson_arr_size(liveries) == 0) {
        return "liveries: expected a list of liveries";
    }
    const yyjson_val* item = nullptr;
    yyjson_arr_iter   iterator;
    yyjson_arr_iter_init(liveries, &iterator);
    while ((item = yyjson_arr_iter_next(&iterator)) != nullptr) {
        const usize       index = craft.liveries.size();
        const yyjson_val* lid   = yyjson_is_obj(item) ? yyjson_obj_get(item, "id") : nullptr;
        const std::string where = yyjson_is_str(lid)
                                      ? std::format("liveries[{}] \"{}\"", index, text_of(lid))
                                      : std::format("liveries[{}]", index);
        std::expected<Livery, std::string> livery = read_livery(item, craft.parts.size());
        if (!livery) {
            return std::format("{}: {}", where, livery.error());
        }
        if (craft.find(livery->id) != nullptr) {
            return std::format("{}: id: listed twice", where);
        }
        if (index == 0 && livery->price != 0) {
            return std::format("{}: price: the first livery comes with the craft, it must be free",
                               where);
        }
        craft.liveries.push_back(std::move(*livery));
    }
    return std::nullopt;
}

// One craft of the list (`first`: the standard one), or why not.
[[nodiscard]] std::expected<Craft, std::string> read_craft(const yyjson_val* value, bool first) {
    if (!yyjson_is_obj(value)) {
        return Fail("expected an object");
    }
    constexpr std::array<std::string_view, 14> kFields = {
        "id",    "name",     "price",       "centre",  "trails",     "explosion",  "nozzles",
        "parts", "liveries", "preview_yaw", "body_at", "duck_pitch", "duck_shift", "jump_turn",
    };
    if (const auto key = unknown_key(value, kFields)) {
        return Fail(std::format("unknown field \"{}\"", *key));
    }
    Craft             craft;
    const yyjson_val* id   = yyjson_obj_get(value, "id");
    const yyjson_val* name = yyjson_obj_get(value, "name");
    if (!yyjson_is_str(id) || !is_id(text_of(id))) {
        return Fail("id: expected an id (lowercase letters, digits, . - _)");
    }
    if (!yyjson_is_str(name) || yyjson_get_len(name) == 0) {
        return Fail("name: expected a word");
    }
    if (auto problem = read_angle(value, "preview_yaw", craft.preview_yaw)) {
        return Fail(std::move(*problem));
    }
    if (auto problem = read_angle(value, "duck_pitch", craft.duck_pitch)) {
        return Fail(std::move(*problem));
    }
    if (auto problem =
            read_fields(value, {{"body_at", &craft.body_at}, {"duck_shift", &craft.duck_shift}},
                        FieldKind::OptionalPoint)) {
        return Fail(std::move(*problem));
    }
    if (auto problem =
            read_fields(value, {{"jump_turn", &craft.jump_turn}}, FieldKind::OptionalAngles)) {
        return Fail(std::move(*problem));
    }
    craft.id                = text_of(id);
    craft.name              = text_of(name);
    craft.livery_key        = first ? std::string(kStandardLiveryKey)
                                    : std::format("{}.{}", kStandardLiveryKey, craft.id);
    const yyjson_val* price = yyjson_obj_get(value, "price");
    if (!yyjson_is_uint(price)) {
        return Fail("price: expected a whole number of coins");
    }
    craft.price = yyjson_get_uint(price);
    if (first && craft.price != 0) {
        return Fail("price: the first craft is flown by default, it must be free");
    }
    if (auto problem = read_rig(value, craft)) {
        return Fail(std::move(*problem));
    }
    if (auto problem = read_liveries(value, craft)) {
        return Fail(std::move(*problem));
    }
    return craft;
}

} // namespace

const Livery* Craft::find(std::string_view livery) const noexcept {
    const auto found = std::ranges::find(liveries, livery, &Livery::id);
    return found == liveries.end() ? nullptr : &*found;
}

std::optional<usize> Craft::index_of(std::string_view livery) const noexcept {
    const auto found = std::ranges::find(liveries, livery, &Livery::id);
    if (found == liveries.end()) {
        return std::nullopt;
    }
    return static_cast<usize>(found - liveries.begin());
}

std::expected<CraftCatalog, std::string> CraftCatalog::parse(std::string_view json,
                                                             std::string_view source) {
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
    constexpr std::array<std::string_view, 2> kFields = {"version", "crafts"};
    if (const auto key = unknown_key(root, kFields)) {
        return Fail(std::format("{}: unknown field \"{}\"", source, *key));
    }
    const yyjson_val* version = yyjson_obj_get(root, "version");
    if (!yyjson_is_uint(version) || yyjson_get_uint(version) != kCraftCatalogVersion) {
        return Fail(std::format("{}: version: expected {}", source, kCraftCatalogVersion));
    }
    const yyjson_val* list = yyjson_obj_get(root, "crafts");
    if (!yyjson_is_arr(list) || yyjson_arr_size(list) == 0) {
        return Fail(std::format("{}: crafts: expected a list of crafts", source));
    }
    CraftCatalog      catalog;
    const yyjson_val* item = nullptr;
    yyjson_arr_iter   iterator;
    yyjson_arr_iter_init(list, &iterator);
    while ((item = yyjson_arr_iter_next(&iterator)) != nullptr) {
        const usize       index = catalog.crafts_.size();
        const yyjson_val* id    = yyjson_is_obj(item) ? yyjson_obj_get(item, "id") : nullptr;
        const std::string where =
            yyjson_is_str(id) ? std::format("{}: crafts[{}] \"{}\"", source, index, text_of(id))
                              : std::format("{}: crafts[{}]", source, index);
        std::expected<Craft, std::string> craft = read_craft(item, index == 0);
        if (!craft) {
            return Fail(std::format("{}: {}", where, craft.error()));
        }
        if (catalog.find(craft->id) != nullptr) {
            return Fail(std::format("{}: id: listed twice", where));
        }
        for (const Livery& livery : craft->liveries) {
            if (catalog.craft_of(livery.id) != nullptr) {
                return Fail(std::format("{}: livery \"{}\": another craft's", where, livery.id));
            }
        }
        catalog.crafts_.push_back(std::move(*craft));
    }
    return catalog;
}

const Craft* CraftCatalog::find(std::string_view id) const noexcept {
    const auto found = std::ranges::find(crafts_, id, &Craft::id);
    return found == crafts_.end() ? nullptr : &*found;
}

std::optional<usize> CraftCatalog::index_of(std::string_view id) const noexcept {
    const auto found = std::ranges::find(crafts_, id, &Craft::id);
    if (found == crafts_.end()) {
        return std::nullopt;
    }
    return static_cast<usize>(found - crafts_.begin());
}

const Craft* CraftCatalog::craft_of(std::string_view livery) const noexcept {
    const auto found = std::ranges::find_if(
        crafts_, [&](const Craft& craft) { return craft.find(livery) != nullptr; });
    return found == crafts_.end() ? nullptr : &*found;
}

} // namespace g2t::progress
