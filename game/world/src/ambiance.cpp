#include <g2t/world/ambiance.hpp>

#include "json_reader.hpp"

#include <array>
#include <charconv>
#include <format>
#include <memory>
#include <optional>
#include <string>

namespace g2t::world {

namespace {

constexpr u64 kVersion = 1;

// Generous bounds: a value out of them is a typo, not a tuning.
constexpr f64 kMaxIntensity = 8.0;
constexpr f64 kMaxExposure  = 8.0;
// The world is drawn up to the fog's end: past this, the instances of a
// frame would overflow the draw list (view::SceneView::kMaxInstances).
constexpr f64 kMaxFogEnd = 2000.0;

using json::Document;
using json::Fail;
using json::failure;
using json::Reader;

// `key`'s colour, written "#RRGGBB" (sRGB, as a colour picker shows it).
[[nodiscard]] std::optional<u32> read_color(Reader& reader, const yyjson_val* object,
                                            std::string_view where, std::string_view key) {
    const std::optional<std::string> text = reader.string(object, where, key);
    if (!text) {
        return std::nullopt;
    }
    if (text->size() == 7 && text->front() == '#') {
        const std::string_view digits = std::string_view(*text).substr(1);
        const char* const      last   = std::to_address(digits.end());
        u32                    color  = 0;
        const auto [end, error] = std::from_chars(std::to_address(digits.begin()), last, color, 16);
        if (error == std::errc{} && end == last) {
            return color;
        }
    }
    reader.fail(where, "{}: \"{}\" is not a colour (#RRGGBB, sRGB)", key, *text);
    return std::nullopt;
}

// A light: { "color": "#RRGGBB", "intensity": 0.6 }.
[[nodiscard]] std::optional<AmbianceLight>
read_light(Reader& reader, const yyjson_val* object, std::string_view where, std::string_view key) {
    const yyjson_val* value = reader.field(object, where, key);
    if (value == nullptr) {
        return std::nullopt;
    }
    const std::string at = std::format("{}.{}", where, key);
    if (!reader.only(value, at, {"color", "intensity"})) {
        return std::nullopt;
    }
    const std::optional<u32> color     = read_color(reader, value, at, "color");
    const std::optional<f32> intensity = reader.number(value, at, "intensity", 0.0, kMaxIntensity);
    if (!color || !intensity) {
        return std::nullopt;
    }
    return AmbianceLight{.color = *color, .intensity = *intensity};
}

// The direction towards the sun: [x, y, z], any length but 0 (y up, the
// flight towards +z, +x on the player's left).
[[nodiscard]] std::optional<Vec3> read_direction(Reader& reader, const yyjson_val* object,
                                                 std::string_view where, std::string_view key) {
    const yyjson_val* value = reader.field(object, where, key);
    if (value == nullptr) {
        return std::nullopt;
    }
    if (!yyjson_is_arr(value) || yyjson_arr_size(value) != 3) {
        reader.fail(where, "{}: expected 3 numbers [x, y, z]", key);
        return std::nullopt;
    }
    std::array<f32, 3> xyz{};
    for (usize i = 0; i < xyz.size(); ++i) {
        const yyjson_val* item = yyjson_arr_get(value, i);
        if (!yyjson_is_num(item)) {
            reader.fail(where, "{}: expected 3 numbers [x, y, z]", key);
            return std::nullopt;
        }
        xyz.at(i) = static_cast<f32>(yyjson_get_num(item));
    }
    const Vec3 direction{xyz[0], xyz[1], xyz[2]};
    if (!(length(direction) > 1e-3f)) {
        reader.fail(where, "{}: [{}, {}, {}] has no direction", key, direction.x, direction.y,
                    direction.z);
        return std::nullopt;
    }
    return normalize(direction);
}

[[nodiscard]] bool read_lighting(Reader& reader, const yyjson_val* root, Ambiance& ambiance) {
    const yyjson_val* light = reader.field(root, "the file", "light");
    if (light == nullptr ||
        !reader.only(light, "light",
                     {"sunDirection", "sun", "skyAmbient", "groundAmbient", "exposure"})) {
        return false;
    }
    const auto direction = read_direction(reader, light, "light", "sunDirection");
    const auto sun       = read_light(reader, light, "light", "sun");
    const auto sky       = read_light(reader, light, "light", "skyAmbient");
    const auto ground    = read_light(reader, light, "light", "groundAmbient");
    const auto exposure  = reader.number(light, "light", "exposure", 0.05, kMaxExposure);
    if (!direction || !sun || !sky || !ground || !exposure) {
        return false;
    }
    ambiance.sun_direction  = *direction;
    ambiance.sun            = *sun;
    ambiance.sky_ambient    = *sky;
    ambiance.ground_ambient = *ground;
    ambiance.exposure       = *exposure;
    return true;
}

// A light with an angle: { "color": "#RRGGBB", "intensity": 1, "<angle>": 2 }
// (degrees, in [min_angle, 90]).
[[nodiscard]] bool read_glow(Reader& reader, const yyjson_val* object, std::string_view key,
                             std::string_view angle_key, f64 min_angle, AmbianceLight& light,
                             f32& angle) {
    const yyjson_val* value = reader.field(object, "sky", key);
    if (value == nullptr) {
        return false;
    }
    const std::string at = std::format("sky.{}", key);
    if (!reader.only(value, at, {"color", "intensity", angle_key})) {
        return false;
    }
    const std::optional<u32> color     = read_color(reader, value, at, "color");
    const std::optional<f32> intensity = reader.number(value, at, "intensity", 0.0, kMaxIntensity);
    const std::optional<f32> degrees   = reader.number(value, at, angle_key, min_angle, 90.0);
    if (!color || !intensity || !degrees) {
        return false;
    }
    light = {.color = *color, .intensity = *intensity};
    angle = *degrees;
    return true;
}

[[nodiscard]] bool read_sky(Reader& reader, const yyjson_val* root, Ambiance& ambiance) {
    const yyjson_val* sky = reader.field(root, "the file", "sky");
    if (sky == nullptr ||
        !reader.only(sky, "sky", {"horizon", "zenith", "gradient", "sun", "halo"})) {
        return false;
    }
    const auto horizon  = read_color(reader, sky, "sky", "horizon");
    const auto zenith   = read_color(reader, sky, "sky", "zenith");
    const auto gradient = reader.number(sky, "sky", "gradient", 0.05, 8.0);
    if (!horizon || !zenith || !gradient ||
        !read_glow(reader, sky, "sun", "size", 0.0, ambiance.sun_disc, ambiance.sun_size) ||
        !read_glow(reader, sky, "halo", "spread", 1.0, ambiance.halo, ambiance.halo_spread)) {
        return false;
    }
    ambiance.horizon  = *horizon;
    ambiance.zenith   = *zenith;
    ambiance.gradient = *gradient;
    return true;
}

[[nodiscard]] bool read_fogs(Reader& reader, const yyjson_val* root, Ambiance& ambiance) {
    const yyjson_val* fog = reader.field(root, "the file", "fog");
    if (fog == nullptr || !reader.only(fog, "fog", {"start", "end", "obstacles"})) {
        return false;
    }
    const auto start = reader.number(fog, "fog", "start", 0.0, kMaxFogEnd);
    const auto end   = reader.number(fog, "fog", "end", 100.0, kMaxFogEnd);
    const auto spare = reader.number(fog, "fog", "obstacles", 0.0, 0.9);
    if (!start || !end || !spare) {
        return false;
    }
    if (*start >= *end) {
        return reader.fail("fog", "start ({}) must be before end ({})", *start, *end);
    }
    const yyjson_val* height = reader.field(root, "the file", "heightFog");
    if (height == nullptr ||
        !reader.only(height, "heightFog", {"top", "aboveCut", "amount", "color"})) {
        return false;
    }
    const auto top       = reader.number(height, "heightFog", "top", -1000.0, 100.0);
    const auto above_cut = reader.number(height, "heightFog", "aboveCut", 0.0, 1000.0);
    const auto amount    = reader.number(height, "heightFog", "amount", 0.0, 1.0);
    const auto color     = read_color(reader, height, "heightFog", "color");
    if (!top || !above_cut || !amount || !color) {
        return false;
    }
    ambiance.mist                 = *color;
    ambiance.fog_start            = *start;
    ambiance.fog_end              = *end;
    ambiance.fog_obstacles        = *spare;
    ambiance.height_fog_top       = *top;
    ambiance.height_fog_above_cut = *above_cut;
    ambiance.height_fog_amount    = *amount;
    return true;
}

[[nodiscard]] bool read_shadows(Reader& reader, const yyjson_val* root, Ambiance& ambiance) {
    const yyjson_val* shadows = reader.field(root, "the file", "shadows");
    if (shadows == nullptr || !reader.only(shadows, "shadows", {"strength"})) {
        return false;
    }
    const auto strength = reader.number(shadows, "shadows", "strength", 0.0, 1.0);
    if (!strength) {
        return false;
    }
    ambiance.shadow_strength = *strength;
    return true;
}

// The rim light, the tone curve and the curvature (C16 T5).
[[nodiscard]] bool read_finish(Reader& reader, const yyjson_val* root, Ambiance& ambiance) {
    const yyjson_val* rim = reader.field(root, "the file", "rim");
    if (rim == nullptr || !reader.only(rim, "rim", {"color", "intensity", "power", "scenery"})) {
        return false;
    }
    const auto        color     = read_color(reader, rim, "rim", "color");
    const auto        intensity = reader.number(rim, "rim", "intensity", 0.0, kMaxIntensity);
    const auto        power     = reader.number(rim, "rim", "power", 0.5, 16.0);
    const auto        scenery   = reader.number(rim, "rim", "scenery", 0.0, 1.0);
    const yyjson_val* grading   = reader.field(root, "the file", "grading");
    if (!color || !intensity || !power || !scenery || grading == nullptr ||
        !reader.only(grading, "grading", {"shoulder"})) {
        return false;
    }
    const auto        shoulder  = reader.number(grading, "grading", "shoulder", 0.3, 1.0);
    const yyjson_val* curvature = reader.field(root, "the file", "curvature");
    if (!shoulder || curvature == nullptr ||
        !reader.only(curvature, "curvature", {"down", "start"})) {
        return false;
    }
    const auto down  = reader.number(curvature, "curvature", "down", 0.0, 1000.0);
    const auto start = reader.number(curvature, "curvature", "start", 0.0, kMaxFogEnd);
    if (!down || !start) {
        return false;
    }
    ambiance.rim             = {.color = *color, .intensity = *intensity};
    ambiance.rim_sharpness   = *power;
    ambiance.rim_scenery     = *scenery;
    ambiance.tone_shoulder   = *shoulder;
    ambiance.curvature       = *down;
    ambiance.curvature_start = *start;
    return true;
}

} // namespace

std::expected<Ambiance, Error> read_ambiance(std::string_view json, std::string_view source) {
    Reader         reader(source);
    const Document document(yyjson_read(json.data(), json.size(), YYJSON_READ_NOFLAG));
    if (!document) {
        return failure(std::format("{}: not valid JSON", source));
    }
    const yyjson_val* root = yyjson_doc_get_root(document.get());
    if (!reader.only(root, "the file",
                     {
                         "version",
                         "biome",
                         "description",
                         "light",
                         "sky",
                         "fog",
                         "heightFog",
                         "shadows",
                         "rim",
                         "grading",
                         "curvature",
                     })) {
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
    Ambiance                         ambiance;
    const std::optional<std::string> biome = reader.string(root, "the file", "biome");
    if (!biome) {
        return Fail(reader.error());
    }
    ambiance.biome = *biome;
    if (yyjson_obj_get(root, "description") != nullptr &&
        !reader.string(root, "the file", "description")) {
        return Fail(reader.error());
    }
    if (!read_lighting(reader, root, ambiance) || !read_sky(reader, root, ambiance) ||
        !read_fogs(reader, root, ambiance) || !read_shadows(reader, root, ambiance) ||
        !read_finish(reader, root, ambiance)) {
        return Fail(reader.error());
    }
    return ambiance;
}

} // namespace g2t::world
