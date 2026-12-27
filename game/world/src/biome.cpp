#include <g2t/core/random.hpp>
#include <g2t/world/biome.hpp>

#include "json_reader.hpp"

#include <algorithm>
#include <format>
#include <span>
#include <string>

namespace g2t::world {

namespace {

constexpr u64 kVersion = 1;
// Weights are relative; past this, a typo.
constexpr f64 kMaxWeight = 1000.0;
// The salt of the ambiance's draw: a number of its own, so that the world's
// draws (world.cpp's salts) are not shifted.
constexpr u64 kAmbianceSalt = 0xA3B1'A3CE'0000'0016ull;

using json::Document;
using json::Fail;
using json::failure;
using json::Reader;

constexpr usize kMaxLayers = 16;
// One large ground tile on either side. The three-second crossing
// must still be in the world's ring while its banks are on screen.
constexpr f32 kBankReach = 240.0f;

[[nodiscard]] bool valid_id(std::string_view name) noexcept {
    return name.size() <= 64 && is_data_name(name);
}

bool read_pieces(Reader& reader, const yyjson_val* object, PieceModels& pieces) {
    if (!yyjson_is_obj(object) || yyjson_obj_size(object) == 0) {
        return reader.fail("pieces", "expected model names by role");
    }
    usize             index = 0;
    usize             count = 0;
    const yyjson_val* key   = nullptr;
    const yyjson_val* value = nullptr;
    yyjson_obj_foreach(object, index, count, key, value) {
        const auto name  = json::text_of(key);
        const auto roles = std::span(kPieceRoles);
        const auto role  = std::ranges::find(roles, name, &PieceRole::name);
        if (role == roles.end() || yyjson_obj_getn(object, name.data(), name.size()) != value) {
            return reader.fail("pieces", "unknown or duplicate role '{}'", name);
        }
        if (!yyjson_is_str(value) || !valid_id(json::text_of(value))) {
            return reader.fail("pieces", "invalid model for '{}'", name);
        }
        pieces.*role->field = asset_id(json::text_of(value));
    }
    return true;
}

bool read_edge(Reader& reader, const yyjson_val* edge, BiomeScene& scene) {
    if (scene.layers.empty()) {
        return reader.fail("edge", "requires ground layers");
    }
    if (!reader.only(edge, "edge", {"model", "x", "y", "spacing", "count"})) {
        return false;
    }
    const auto  model = reader.string(edge, "edge", "model");
    const auto  x     = reader.number(edge, "edge", "x", -2000, 2000);
    const auto  y     = reader.number(edge, "edge", "y", -500, 0);
    const auto  step  = reader.number(edge, "edge", "spacing", 60, 500);
    const auto* count = reader.field(edge, "edge", "count");
    if (!model || !valid_id(*model) || !x || !y || !step) {
        return reader.fail("edge", "invalid model");
    }
    if (!yyjson_is_uint(count) || yyjson_get_uint(count) == 0 || yyjson_get_uint(count) > 8) {
        return reader.fail("edge", "count must be 1 to 8");
    }
    const auto copies = static_cast<u32>(yyjson_get_uint(count));
    if (*x + static_cast<f32>(copies - 1) * *step > 2000.0f) {
        return reader.fail("edge", "last copy is outside the scenery");
    }
    scene.edge =
        DecorEdge{.model = asset_id(*model), .x = *x, .y = *y, .spacing = *step, .count = copies};
    return true;
}

bool read_layer(Reader& reader, const yyjson_val* item, std::string_view where, DecorLayer& layer) {
    const auto model = reader.string(item, where, "model");
    if (!model || !valid_id(*model)) {
        return reader.fail(where, "invalid model");
    }
    layer.model = asset_id(*model);
    layer.x     = reader.number(item, where, "x", -2000, 2000).value_or(0);
    layer.y     = reader.number(item, where, "y", -500, 500).value_or(0);
    if (const auto* turn = yyjson_obj_get(item, "turn")) {
        if (!yyjson_is_uint(turn) || yyjson_get_uint(turn) > 3) {
            return reader.fail(where, "turn must be 0 to 3 quarter turns");
        }
        layer.turn = static_cast<sim::QuarterTurn>(yyjson_get_uint(turn));
    }
    if (const auto* variant = yyjson_obj_get(item, "variant")) {
        if (!yyjson_is_uint(variant) || yyjson_get_uint(variant) >= 32) {
            return reader.fail(where, "variant must be 0 to 31");
        }
        layer.variant = static_cast<u32>(yyjson_get_uint(variant));
    }
    return !reader.failed();
}

bool read_layers(Reader& reader, const yyjson_val* list, std::string_view key, BiomeScene& scene) {
    if (!yyjson_is_arr(list) || yyjson_arr_size(list) == 0 || yyjson_arr_size(list) > kMaxLayers) {
        return reader.fail(key, "expected 1 to {} layers", kMaxLayers);
    }
    usize             index = 0;
    usize             count = 0;
    const yyjson_val* item  = nullptr;
    yyjson_arr_foreach(list, index, count, item) {
        const auto where    = std::format("{}[{}]", key, index);
        const bool crossing = key == "crossing";
        const bool valid =
            crossing
                ? reader.only(item, where, {"model", "x", "y", "z", "scale", "turn", "variant"})
                : reader.only(item, where,
                              {"model", "x", "y", "spacing", "phase", "chance", "turn", "variant",
                               "setback"});
        DecorLayer layer;
        if (!valid || !read_layer(reader, item, where, layer)) {
            return false;
        }
        if (crossing) {
            const auto z     = reader.number(item, where, "z", 0, kBankReach);
            const auto scale = yyjson_obj_get(item, "scale") != nullptr
                                   ? reader.number(item, where, "scale", 0.1, 1.0)
                                   : std::optional{1.0f};
            if (!z || !scale) {
                return false;
            }
            scene.crossing.push_back({.model    = layer.model,
                                      .variant  = layer.variant.value_or(0),
                                      .position = {layer.x, layer.y, *z},
                                      .turn     = layer.turn,
                                      .scale    = *scale});
            continue;
        }
        layer.spacing = reader.number(item, where, "spacing", 60, 2000).value_or(0);
        layer.phase   = reader.number(item, where, "phase", 0, 2000).value_or(0);
        if (yyjson_obj_get(item, "chance") != nullptr) {
            layer.chance = reader.number(item, where, "chance", 0, 1).value_or(0);
            if (layer.chance <= 0) {
                return reader.fail(where, "chance must be positive");
            }
        }
        if (yyjson_obj_get(item, "setback") != nullptr) {
            if (key != "layers" || index == 0) {
                return reader.fail(where, "setback requires a side layer");
            }
            layer.setback = reader.number(item, where, "setback", 0, kBankReach).value_or(0);
        }
        if (reader.failed()) {
            return false;
        }
        (key == "departure" ? scene.departure : scene.layers).push_back(layer);
    }
    return true;
}

bool read_point(Reader& reader, const yyjson_val* object, std::string_view where,
                std::string_view key, Vec3& out) {
    const auto* point = reader.field(object, where, key);
    const auto  path  = std::format("{}.{}", where, key);
    if (!reader.only(point, path, {"x", "y", "z"})) {
        return false;
    }
    out = {reader.number(point, path, "x", -500, 500).value_or(0),
           reader.number(point, path, "y", -500, 500).value_or(0),
           reader.number(point, path, "z", -500, 500).value_or(0)};
    return !reader.failed();
}

bool read_rotors(Reader& reader, const yyjson_val* list, BiomeScene& scene) {
    if (!yyjson_is_arr(list) || yyjson_arr_size(list) == 0 || yyjson_arr_size(list) > kMaxLayers) {
        return reader.fail("rotors", "expected 1 to {} attachments", kMaxLayers);
    }
    usize             index = 0;
    usize             count = 0;
    const yyjson_val* item  = nullptr;
    yyjson_arr_foreach(list, index, count, item) {
        const auto where = std::format("rotors[{}]", index);
        if (!reader.only(item, where, {"parent", "variant", "model", "at", "pivot", "speed"})) {
            return false;
        }
        const auto  parent  = reader.string(item, where, "parent");
        const auto  model   = reader.string(item, where, "model");
        const auto* variant = reader.field(item, where, "variant");
        if (!parent || !model || !valid_id(*parent) || !valid_id(*model) || *parent == *model) {
            return reader.fail(where, "expected distinct parent and rotor model names");
        }
        if (!yyjson_is_uint(variant) || yyjson_get_uint(variant) >= 32) {
            return reader.fail(where, "variant must be 0 to 31");
        }
        Rotor rotor{.parent  = asset_id(*parent),
                    .variant = static_cast<u32>(yyjson_get_uint(variant)),
                    .model   = asset_id(*model)};
        if (scene.rotor(rotor.parent, rotor.variant) != nullptr) {
            return reader.fail(where, "duplicate rotor for this parent variant");
        }
        rotor.speed = reader.number(item, where, "speed", -10, 10).value_or(0);
        if (rotor.speed == 0) {
            return reader.fail(where, "speed cannot be zero");
        }
        if (!read_point(reader, item, where, "at", rotor.at) ||
            !read_point(reader, item, where, "pivot", rotor.pivot)) {
            return false;
        }
        scene.rotors.push_back(rotor);
    }
    return true;
}

bool read_scene(Reader& reader, const yyjson_val* root, BiomeScene& scene) {
    if (const auto* pieces = yyjson_obj_get(root, "pieces");
        pieces != nullptr && !read_pieces(reader, pieces, scene.pieces)) {
        return false;
    }
    for (const auto* key : {"layers", "departure", "crossing"}) {
        if (const auto* list = yyjson_obj_get(root, key);
            list != nullptr && !read_layers(reader, list, key, scene)) {
            return false;
        }
    }
    if (scene.layers.empty() != scene.departure.empty()) {
        return reader.fail("layers", "layers and departure must be supplied together");
    }
    if (yyjson_obj_get(root, "waterLevel") != nullptr) {
        if (scene.layers.empty()) {
            return reader.fail("waterLevel", "water requires tiled ground");
        }
        scene.water_level = reader.number(root, "the file", "waterLevel", -10, 0);
        if (!scene.water_level) {
            return false;
        }
    }
    if (const auto* rotors = yyjson_obj_get(root, "rotors");
        rotors != nullptr && !read_rotors(reader, rotors, scene)) {
        return false;
    }
    if (const auto* edge = yyjson_obj_get(root, "edge");
        edge != nullptr && !read_edge(reader, edge, scene)) {
        return false;
    }
    return true;
}

} // namespace

const Rotor* BiomeScene::rotor(AssetId parent, u32 variant) const noexcept {
    for (const Rotor& item : rotors) {
        if (item.parent == parent && item.variant == variant) {
            return &item;
        }
    }
    return nullptr;
}

std::expected<std::optional<SegmentIndex>, Error>
Biome::opening_segment(const SegmentLibrary& library) const {
    if (opening.empty()) {
        return std::nullopt;
    }
    const auto index = library.find(opening);
    if (!index) {
        return Fail(index.error());
    }
    const Segment& segment = library[*index];
    if (!segment.in_biome(name) && !segment.in_biome(segments)) {
        return failure(std::format("{}: opening '{}' belongs to another biome", name, opening));
    }
    return *index;
}

bool is_data_name(std::string_view name) noexcept {
    return !name.empty() && name.front() != '.' && std::ranges::all_of(name, [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '.';
    });
}

std::expected<BiomeList, Error> read_biomes(std::string_view json, std::string_view source) {
    Reader         reader(source);
    const Document document(yyjson_read(json.data(), json.size(), YYJSON_READ_NOFLAG));
    if (!document) {
        return failure(std::format("{}: not valid JSON", source));
    }
    const yyjson_val* root = yyjson_doc_get_root(document.get());
    if (!reader.only(root, "the file", {"biomes", "tests"})) {
        return Fail(reader.error());
    }
    auto playable = reader.strings(root, "the file", "biomes");
    auto tests    = reader.strings(root, "the file", "tests");
    if (!playable || !tests) {
        return Fail(reader.error());
    }
    if (playable->empty()) {
        return failure(std::format("{}: expected a playable biome", source));
    }
    for (const auto* group : {&*playable, &*tests}) {
        for (const auto& name : *group) {
            if (!is_data_name(name) ||
                std::ranges::count(*playable, name) + std::ranges::count(*tests, name) != 1) {
                return failure(std::format("{}: invalid or duplicate biome '{}'", source, name));
            }
        }
    }
    return BiomeList{.playable = std::move(*playable), .tests = std::move(*tests)};
}

std::expected<Biome, Error> read_biome(std::string_view json, std::string_view source) {
    Reader         reader(source);
    const Document document(yyjson_read(json.data(), json.size(), YYJSON_READ_NOFLAG));
    if (!document) {
        return failure(std::format("{}: not valid JSON", source));
    }
    const yyjson_val* root = yyjson_doc_get_root(document.get());
    if (!reader.only(root, "the file",
                     {"version", "biome", "description", "opening", "models", "music", "runway",
                      "runwayLift", "segments", "ambiances", "pieces", "layers", "departure",
                      "edge", "rotors", "waterLevel", "crossing"})) {
        return Fail(reader.error());
    }
    const std::optional<f32> version = reader.number(root, "version", "version", 0, 1e9);
    if (!version) {
        return Fail(reader.error());
    }
    if (static_cast<u64>(*version) != kVersion) {
        return failure(
            std::format("{}: version {} (this game reads version {})", source, *version, kVersion));
    }
    Biome                            biome;
    const std::optional<std::string> name = reader.string(root, "the file", "biome");
    if (!name) {
        return Fail(reader.error());
    }
    if (!valid_id(*name)) {
        return failure(std::format("{}: invalid biome name", source));
    }
    if (!read_scene(reader, root, biome.scene)) {
        return Fail(reader.error());
    }
    if (yyjson_obj_get(root, "runwayLift") != nullptr) {
        biome.runway_lift = reader.number(root, "the file", "runwayLift", 0, 100).value_or(0);
    }
    biome.name       = *name;
    const auto field = [&](const char* key, std::string_view fallback) -> std::string {
        if (yyjson_obj_get(root, key) == nullptr) {
            return std::string(fallback);
        }
        const auto value = reader.string(root, "the file", key);
        if (!value || !valid_id(*value)) {
            reader.fail("the file", "invalid {}", key);
            return {};
        }
        return *value;
    };
    biome.segments = field("segments", *name);
    biome.opening  = field("opening", "");
    biome.models   = field("models", *name);
    biome.runway   = asset_id(field("runway", "runway.cimes"));
    biome.music    = asset_id(field("music", "music.race"));
    if (reader.failed()) {
        return Fail(reader.error());
    }
    if (yyjson_obj_get(root, "description") != nullptr &&
        !reader.string(root, "the file", "description")) {
        return Fail(reader.error());
    }
    const yyjson_val* list = reader.field(root, "the file", "ambiances");
    if (list == nullptr) {
        return Fail(reader.error());
    }
    if (!yyjson_is_arr(list) || yyjson_arr_size(list) == 0) {
        return failure(std::format("{}: ambiances: expected a list of at least one ambiance "
                                   "({{ \"name\": \"cimes-golden\", \"weight\": 1 }})",
                                   source));
    }
    usize             index = 0;
    usize             count = 0;
    const yyjson_val* item  = nullptr;
    yyjson_arr_foreach(list, index, count, item) {
        const std::string where = std::format("ambiances[{}]", index);
        if (!reader.only(item, where, {"name", "weight"})) {
            return Fail(reader.error());
        }
        const std::optional<std::string> ambiance = reader.string(item, where, "name");
        const std::optional<f32> weight = reader.number(item, where, "weight", 0.0, kMaxWeight);
        if (!ambiance || !weight) {
            return Fail(reader.error());
        }
        if (!is_data_name(*ambiance)) {
            return failure(std::format("{}: {}: name: \"{}\" is not a file name (lowercase "
                                       "letters, digits, '-' and '.')",
                                       source, where, *ambiance));
        }
        if (!(*weight > 0.0f)) {
            return failure(std::format("{}: {}: weight: must be more than 0", source, where));
        }
        if (std::ranges::any_of(biome.ambiances, [&](const BiomeAmbiance& other) {
                return other.name == *ambiance;
            })) {
            return failure(std::format("{}: {}: \"{}\" is listed twice", source, where, *ambiance));
        }
        biome.ambiances.push_back({.name = *ambiance, .weight = *weight});
    }
    return biome;
}

usize pick_ambiance(const Biome& biome, u64 seed) noexcept {
    f32 total = 0.0f;
    for (const BiomeAmbiance& ambiance : biome.ambiances) {
        total += ambiance.weight;
    }
    Random random(mix64(seed, kAmbianceSalt));
    f32    left = random.unit() * total;
    for (usize i = 0; i < biome.ambiances.size(); ++i) {
        left -= biome.ambiances[i].weight;
        if (left < 0.0f) {
            return i;
        }
    }
    return biome.ambiances.empty() ? 0 : biome.ambiances.size() - 1;
}

} // namespace g2t::world
