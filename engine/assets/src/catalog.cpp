#include <g2t/assets/catalog.hpp>

#include <yyjson.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <limits>
#include <memory>
#include <utility>

namespace g2t::assets {

namespace {

constexpr u64 kVersion = 2; // 2: collision is a list of boxes (C06)

constexpr std::array<Category, 5> kCategories = {
    Category::Plane, Category::Building, Category::Obstacle, Category::Scenery, Category::Pickup,
};

struct DocumentFree {
    void operator()(yyjson_doc* document) const noexcept { yyjson_doc_free(document); }
};
using Document = std::unique_ptr<yyjson_doc, DocumentFree>;

// Where a value sits in the file, for error messages: the entry, if any
// (`assets[2] "building.mid"`), then the field (`variants[0].bounds.min`).
struct Where {
    std::string entry;
    std::string field;

    [[nodiscard]] Where operator/(std::string_view key) const {
        return {entry, field.empty() ? std::string(key) : std::format("{}.{}", field, key)};
    }
    [[nodiscard]] Where operator[](usize index) const {
        return {entry, std::format("{}[{}]", field, index)};
    }
};

using Fail = std::unexpected<Error>;

[[nodiscard]] std::string_view kind_of(const yyjson_val* value) noexcept {
    switch (yyjson_get_type(value)) {
    case YYJSON_TYPE_NULL: return "null";
    case YYJSON_TYPE_BOOL: return "a boolean";
    case YYJSON_TYPE_NUM: return "a number";
    case YYJSON_TYPE_STR: return "a string";
    case YYJSON_TYPE_ARR: return "an array";
    case YYJSON_TYPE_OBJ: return "an object";
    default: return "nothing";
    }
}

class Reader {
public:
    explicit Reader(std::string_view source) noexcept : source_(source) {}

    template <typename... Args>
    [[nodiscard]] Fail fail(const Where& where, std::format_string<Args...> format,
                            Args&&... args) const {
        std::string message = std::string(source_);
        for (const std::string& part : {where.entry, where.field}) {
            if (!part.empty()) {
                message += ": ";
                message += part;
            }
        }
        message += ": ";
        message += std::format(format, std::forward<Args>(args)...);
        return Fail(Error{std::move(message)});
    }

    [[nodiscard]] std::expected<void, Error>
    only_fields(yyjson_val* object, const Where& where,
                std::span<const std::string_view> allowed) const {
        yyjson_obj_iter iterator = yyjson_obj_iter_with(object);
        while (const yyjson_val* key = yyjson_obj_iter_next(&iterator)) {
            const std::string_view name(yyjson_get_str(key), yyjson_get_len(key));
            if (std::ranges::find(allowed, name) == allowed.end()) {
                return fail(where / name, "unknown field");
            }
        }
        return {};
    }

    // A field that must be there. Null for an optional field that is not.
    [[nodiscard]] std::expected<yyjson_val*, Error> field(yyjson_val* object, std::string_view key,
                                                          const Where& where,
                                                          bool         required = true) const {
        yyjson_val* value = yyjson_obj_getn(object, key.data(), key.size());
        if (value == nullptr && required) {
            return fail(where / key, "missing");
        }
        return value;
    }

    [[nodiscard]] std::expected<yyjson_val*, Error> object(yyjson_val*  value,
                                                           const Where& where) const {
        if (!yyjson_is_obj(value)) {
            return fail(where, "expected an object, got {}", kind_of(value));
        }
        return value;
    }

    // A non-empty array.
    [[nodiscard]] std::expected<yyjson_val*, Error> array(yyjson_val*  value,
                                                          const Where& where) const {
        if (!yyjson_is_arr(value)) {
            return fail(where, "expected an array, got {}", kind_of(value));
        }
        if (yyjson_arr_size(value) == 0) {
            return fail(where, "empty array");
        }
        return value;
    }

    // A non-empty string.
    [[nodiscard]] std::expected<std::string_view, Error> string(yyjson_val*  value,
                                                                const Where& where) const {
        if (!yyjson_is_str(value)) {
            return fail(where, "expected a string, got {}", kind_of(value));
        }
        const std::string_view text(yyjson_get_str(value), yyjson_get_len(value));
        if (text.empty()) {
            return fail(where, "empty string");
        }
        return text;
    }

    // A file of the asset root: a relative .glb path with `/` separators
    // that stays inside the root.
    [[nodiscard]] std::expected<std::string_view, Error> model_path(yyjson_val*  value,
                                                                    const Where& where) const {
        auto path = string(value, where);
        if (!path) {
            return path;
        }
        const std::string_view p = *path;
        if (p.starts_with('/') || p.contains('\\') || p.contains(':') || p == ".." ||
            p.starts_with("../") || p.contains("/../") || p.ends_with("/..")) {
            return fail(where, "\"{}\" must be a relative path inside the asset folder, with /", p);
        }
        if (!p.ends_with(".glb")) {
            return fail(where, "\"{}\" is not a .glb file", p);
        }
        return path;
    }

    [[nodiscard]] std::expected<bool, Error> boolean(yyjson_val* value, const Where& where) const {
        if (!yyjson_is_bool(value)) {
            return fail(where, "expected true or false, got {}", kind_of(value));
        }
        return yyjson_get_bool(value);
    }

    [[nodiscard]] std::expected<Vec3, Error> vec3(yyjson_val* value, const Where& where) const {
        if (!yyjson_is_arr(value) || yyjson_arr_size(value) != 3) {
            return fail(where, "expected 3 numbers");
        }
        std::array<f32, 3> xyz{};
        for (usize i = 0; i < 3; ++i) {
            const yyjson_val* number = yyjson_arr_get(value, i);
            if (!yyjson_is_num(number)) {
                return fail(where, "expected 3 numbers");
            }
            xyz[i] = static_cast<f32>(yyjson_get_num(number));
        }
        return Vec3{xyz[0], xyz[1], xyz[2]};
    }

    // {"min": [x, y, z], "max": [x, y, z]}, min <= max on every axis.
    [[nodiscard]] std::expected<Box, Error> box(yyjson_val* value, const Where& where) const {
        constexpr std::array<std::string_view, 2> kFields = {"min", "max"};
        if (auto checked = object(value, where); !checked) {
            return Fail(std::move(checked.error()));
        }
        if (auto checked = only_fields(value, where, kFields); !checked) {
            return Fail(std::move(checked.error()));
        }
        auto min_field = field(value, "min", where);
        if (!min_field) {
            return Fail(std::move(min_field.error()));
        }
        auto max_field = field(value, "max", where);
        if (!max_field) {
            return Fail(std::move(max_field.error()));
        }
        auto min = vec3(*min_field, where / "min");
        if (!min) {
            return Fail(std::move(min.error()));
        }
        auto max = vec3(*max_field, where / "max");
        if (!max) {
            return Fail(std::move(max.error()));
        }
        const Box result{.min = *min, .max = *max};
        if (result.is_empty()) {
            return fail(where, "min is greater than max");
        }
        return result;
    }

    [[nodiscard]] std::expected<u32, Error> count(yyjson_val* value, const Where& where) const {
        if (!yyjson_is_uint(value)) { // a positive integer
            return fail(where, "expected a whole number");
        }
        const u64 number = yyjson_get_uint(value);
        if (number == 0 || number > std::numeric_limits<u32>::max()) {
            return fail(where, "{} is out of range", number);
        }
        return static_cast<u32>(number);
    }

    [[nodiscard]] std::expected<Category, Error> category(yyjson_val*  value,
                                                          const Where& where) const {
        auto text = string(value, where);
        if (!text) {
            return Fail(std::move(text.error()));
        }
        for (const Category category : kCategories) {
            if (name(category) == *text) {
                return category;
            }
        }
        return fail(
            where,
            "unknown category \"{}\" (expected plane, building, obstacle, scenery or pickup)",
            *text);
    }

private:
    std::string_view source_;
};

// Ids read well in a log and in code: lowercase words joined by `.`, `-`
// or `_`, like "building.mid" or "obstacle.crane-tall".
[[nodiscard]] bool is_valid_name(std::string_view name) noexcept {
    const auto is_word = [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'); };
    const auto is_separator = [](char c) { return c == '.' || c == '-' || c == '_'; };
    if (name.empty() || !is_word(name.front()) || !is_word(name.back())) {
        return false;
    }
    for (usize i = 0; i < name.size(); ++i) {
        const char c = name[i];
        if (is_separator(c) ? is_separator(name[i - 1]) : !is_word(c)) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] std::expected<Model, Error> read_model(const Reader& reader, yyjson_val* value,
                                                     const Where& where) {
    constexpr std::array<std::string_view, 5> kFields = {
        "file", "silhouette", "bounds", "collision", "triangles",
    };
    if (auto checked = reader.object(value, where); !checked) {
        return Fail(std::move(checked.error()));
    }
    if (auto checked = reader.only_fields(value, where, kFields); !checked) {
        return Fail(std::move(checked.error()));
    }

    Model model;
    {
        auto file = reader.field(value, "file", where).and_then([&](yyjson_val* v) {
            return reader.model_path(v, where / "file");
        });
        if (!file) {
            return Fail(std::move(file.error()));
        }
        model.file = *file;
    }
    {
        auto silhouette = reader.field(value, "silhouette", where).and_then([&](yyjson_val* v) {
            return reader.string(v, where / "silhouette");
        });
        if (!silhouette) {
            return Fail(std::move(silhouette.error()));
        }
        model.silhouette = *silhouette;
    }
    {
        auto bounds = reader.field(value, "bounds", where).and_then([&](yyjson_val* v) {
            return reader.box(v, where / "bounds");
        });
        if (!bounds) {
            return Fail(std::move(bounds.error()));
        }
        model.bounds = *bounds;
    }
    {
        auto collision = reader.field(value, "collision", where, false);
        if (!collision) {
            return Fail(std::move(collision.error()));
        }
        if (*collision == nullptr) {
            model.collision.push_back(model.bounds);
        } else {
            auto boxes = reader.array(*collision, where / "collision");
            if (!boxes) {
                return Fail(std::move(boxes.error()));
            }
            if (yyjson_arr_size(*boxes) > kMaxCollisionBoxes) {
                return reader.fail(where / "collision", "more than {} boxes", kMaxCollisionBoxes);
            }
            yyjson_arr_iter iterator = yyjson_arr_iter_with(*boxes);
            while (yyjson_val* item = yyjson_arr_iter_next(&iterator)) {
                auto box = reader.box(item, (where / "collision")[model.collision.size()]);
                if (!box) {
                    return Fail(std::move(box.error()));
                }
                model.collision.push_back(*box);
            }
        }
    }
    {
        auto triangles = reader.field(value, "triangles", where).and_then([&](yyjson_val* v) {
            return reader.count(v, where / "triangles");
        });
        if (!triangles) {
            return Fail(std::move(triangles.error()));
        }
        model.triangles = *triangles;
    }
    return model;
}

// An optional true or false, false when absent.
[[nodiscard]] std::expected<bool, Error> read_flag(const Reader& reader, yyjson_val* value,
                                                   std::string_view key, const Where& where) {
    auto field = reader.field(value, key, where, false);
    if (!field) {
        return Fail(std::move(field.error()));
    }
    if (*field == nullptr) {
        return false;
    }
    return reader.boolean(*field, where / key);
}

[[nodiscard]] std::expected<Entry, Error> read_entry(const Reader& reader, yyjson_val* value,
                                                     Where where) {
    constexpr std::array<std::string_view, 6> kFields = {
        "id", "category", "essential", "on_demand", "biomes", "variants",
    };
    if (auto checked = reader.object(value, where); !checked) {
        return Fail(std::move(checked.error()));
    }

    Entry entry;
    {
        auto name = reader.field(value, "id", where).and_then([&](yyjson_val* v) {
            return reader.string(v, where / "id");
        });
        if (!name) {
            return Fail(std::move(name.error()));
        }
        if (!is_valid_name(*name)) {
            return reader.fail(where / "id",
                               "\"{}\" is not a valid id (lowercase letters and digits, "
                               "separated by . - or _)",
                               *name);
        }
        entry.name = *name;
        entry.id   = asset_id(entry.name);
        // From now on, messages name the entry.
        where = {.entry = std::format("{} \"{}\"", where.field, entry.name), .field = {}};
    }
    if (auto checked = reader.only_fields(value, where, kFields); !checked) {
        return Fail(std::move(checked.error()));
    }
    {
        auto category = reader.field(value, "category", where).and_then([&](yyjson_val* v) {
            return reader.category(v, where / "category");
        });
        if (!category) {
            return Fail(std::move(category.error()));
        }
        entry.category = *category;
    }
    {
        // Loaded at startup, or only when the game asks for it (C15): both
        // optional, false by default, never both.
        auto essential = read_flag(reader, value, "essential", where);
        if (!essential) {
            return Fail(std::move(essential.error()));
        }
        auto on_demand = read_flag(reader, value, "on_demand", where);
        if (!on_demand) {
            return Fail(std::move(on_demand.error()));
        }
        entry.essential = *essential;
        entry.on_demand = *on_demand;
        if (entry.essential && entry.on_demand) {
            return reader.fail(where / "on_demand",
                               "an essential model is loaded at startup, not on demand");
        }
    }
    {
        // The biomes it belongs to (C16): optional, every biome by default.
        auto biomes = reader.field(value, "biomes", where, false);
        if (!biomes) {
            return Fail(std::move(biomes.error()));
        }
        if (*biomes != nullptr) {
            auto list = reader.array(*biomes, where / "biomes");
            if (!list) {
                return Fail(std::move(list.error()));
            }
            entry.biomes.clear();
            yyjson_arr_iter iterator = yyjson_arr_iter_with(*list);
            while (yyjson_val* item = yyjson_arr_iter_next(&iterator)) {
                auto biome = reader.string(item, (where / "biomes")[entry.biomes.size()]);
                if (!biome) {
                    return Fail(std::move(biome.error()));
                }
                entry.biomes.emplace_back(*biome);
            }
        }
    }
    {
        auto variants = reader.field(value, "variants", where).and_then([&](yyjson_val* v) {
            return reader.array(v, where / "variants");
        });
        if (!variants) {
            return Fail(std::move(variants.error()));
        }
        yyjson_arr_iter iterator = yyjson_arr_iter_with(*variants);
        while (yyjson_val* variant = yyjson_arr_iter_next(&iterator)) {
            auto model = read_model(reader, variant, (where / "variants")[entry.variants.size()]);
            if (!model) {
                return Fail(std::move(model.error()));
            }
            entry.variants.push_back(std::move(*model));
        }
    }
    return entry;
}

// 1-based line and column of a byte offset, like an editor shows them.
struct TextPosition {
    usize line   = 1;
    usize column = 1;
};

[[nodiscard]] TextPosition position_of(std::string_view text, usize offset) noexcept {
    TextPosition position;
    for (const char c : text.substr(0, std::min(offset, text.size()))) {
        if (c == '\n') {
            ++position.line;
            position.column = 1;
        } else {
            ++position.column;
        }
    }
    return position;
}

} // namespace

std::string_view name(Category category) noexcept {
    switch (category) {
    case Category::Plane: return "plane";
    case Category::Building: return "building";
    case Category::Obstacle: return "obstacle";
    case Category::Scenery: return "scenery";
    case Category::Pickup: return "pickup";
    }
    return "?";
}

std::expected<Catalog, Error> Catalog::parse(std::string_view json, std::string_view source) {
    const Reader reader(source);

    yyjson_read_err error{};
    // yyjson only writes to its input with YYJSON_READ_INSITU.
    const Document document(yyjson_read_opts(const_cast<char*>(json.data()), // NOLINT
                                             json.size(), YYJSON_READ_NOFLAG, nullptr, &error));
    if (!document) {
        const TextPosition at = position_of(json, error.pos);
        return Fail(Error{
            std::format("{}:{}:{}: invalid JSON ({})", source, at.line, at.column,
                        error.msg != nullptr ? error.msg : "unreadable"),
        });
    }

    constexpr std::array<std::string_view, 3> kFields = {"version", "silhouettes", "assets"};
    yyjson_val* const                         root    = yyjson_doc_get_root(document.get());
    const Where                               top;
    if (auto checked = reader.object(root, {.entry = "top level", .field = {}}); !checked) {
        return Fail(std::move(checked.error()));
    }
    if (auto checked = reader.only_fields(root, top, kFields); !checked) {
        return Fail(std::move(checked.error()));
    }

    auto version = reader.field(root, "version", top);
    if (!version) {
        return Fail(std::move(version.error()));
    }
    if (!yyjson_is_uint(*version) || yyjson_get_uint(*version) != kVersion) {
        return reader.fail(top / "version", "unsupported version (this game reads version {})",
                           kVersion);
    }

    Catalog catalog;
    {
        auto silhouettes = reader.field(root, "silhouettes", top).and_then([&](yyjson_val* v) {
            return reader.model_path(v, top / "silhouettes");
        });
        if (!silhouettes) {
            return Fail(std::move(silhouettes.error()));
        }
        catalog.silhouettes_ = *silhouettes;
    }

    auto assets = reader.field(root, "assets", top).and_then([&](yyjson_val* v) {
        return reader.array(v, top / "assets");
    });
    if (!assets) {
        return Fail(std::move(assets.error()));
    }
    yyjson_arr_iter iterator = yyjson_arr_iter_with(*assets);
    while (yyjson_val* value = yyjson_arr_iter_next(&iterator)) {
        const usize index = catalog.entries_.size();
        auto        entry = read_entry(reader, value, (top / "assets")[index]);
        if (!entry) {
            return Fail(std::move(entry.error()));
        }
        catalog.entries_.push_back(std::move(*entry));
        catalog.by_id_.push_back(
            {.id = catalog.entries_.back().id, .entry = static_cast<u32>(index)});
    }

    std::ranges::sort(catalog.by_id_, {}, &Index::id);
    for (usize i = 1; i < catalog.by_id_.size(); ++i) {
        const Index& a = catalog.by_id_[i - 1];
        const Index& b = catalog.by_id_[i];
        if (a.id != b.id) {
            continue;
        }
        const usize  first  = std::min(a.entry, b.entry);
        const usize  second = std::max(a.entry, b.entry);
        const Entry& later  = catalog.entries_[second];
        const Entry& former = catalog.entries_[first];
        const Where  where{
            .entry = std::format("assets[{}] \"{}\"", second, later.name),
            .field = "id",
        };
        if (later.name == former.name) {
            return reader.fail(where, "duplicate id, already used by assets[{}]", first);
        }
        return reader.fail(where, "same AssetId as \"{}\" (assets[{}]): rename one of them",
                           former.name, first);
    }
    return catalog;
}

const Entry* Catalog::find(AssetId id) const noexcept {
    const auto found = std::ranges::lower_bound(by_id_, id, {}, &Index::id);
    if (found == by_id_.end() || found->id != id) {
        return nullptr;
    }
    return &entries_[found->entry];
}

} // namespace g2t::assets
