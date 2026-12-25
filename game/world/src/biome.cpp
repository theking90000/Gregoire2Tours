#include <g2t/core/random.hpp>
#include <g2t/world/biome.hpp>

#include "json_reader.hpp"

#include <algorithm>
#include <format>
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

} // namespace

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
                      "segments", "ambiances"})) {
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
    biome.name       = *name;
    const auto field = [&](const char* key, std::string_view fallback) -> std::string {
        if (yyjson_obj_get(root, key) == nullptr) {
            return std::string(fallback);
        }
        const auto value = reader.string(root, "the file", key);
        if (!value || !is_data_name(*value)) {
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
