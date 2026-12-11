// The biomes' ambiance files (C16): read and checked, with readable errors.

#include <g2t/gfx/color.hpp>
#include <g2t/world/ambiance.hpp>

#include <doctest/doctest.h>
#include <support/world_data.hpp>

#include <filesystem>
#include <string>
#include <string_view>

using namespace g2t;

namespace {

// An ambiance file for the tests; `extra` is added to the root object,
// `sun` is the sun's light.
constexpr std::string_view kSun = R"({ "color": "#FFFBF4", "intensity": 0.62 })";

std::string ambiance_json(std::string_view sun = kSun, std::string_view extra = {}) {
    return std::string(R"({ "version": 1, "biome": "cimes",
        "light": { "sunDirection": [0.55, 1.0, 0.4], "sun": )") +
           std::string(sun) + R"(,
            "skyAmbient": { "color": "#F3F7FF", "intensity": 0.56 },
            "groundAmbient": { "color": "#FFF9F0", "intensity": 0.4 },
            "exposure": 1.0 },
        "sky": { "horizon": "#DDE8F0", "zenith": "#8DB4DE", "gradient": 0.6,
                 "sun": { "color": "#FFE2B0", "intensity": 2, "size": 2.5 },
                 "halo": { "color": "#FFB070", "intensity": 0.4, "spread": 20 } },
        "fog": { "start": 450, "end": 1400, "obstacles": 0.4 },
        "heightFog": { "top": -30, "aboveCut": 30, "amount": 1, "color": "#C0D0E0" },
        "shadows": { "strength": 0.7 },
        "rim": { "color": "#FFE6C0", "intensity": 0.5, "power": 3, "scenery": 0.2 },
        "grading": { "shoulder": 0.8 },
        "curvature": { "down": 90, "start": 300 })" +
           std::string(extra) + "}";
}

[[nodiscard]] gfx::Color linear(world::AmbianceLight light) {
    const gfx::Color hue = gfx::srgb(light.color);
    return {hue.r * light.intensity, hue.g * light.intensity, hue.b * light.intensity, 1.0f};
}

void check_near(gfx::Color color, gfx::Color expected) {
    // One step of an 8-bit sRGB code, at most.
    CHECK(color.r == doctest::Approx(expected.r).epsilon(0.005));
    CHECK(color.g == doctest::Approx(expected.g).epsilon(0.005));
    CHECK(color.b == doctest::Approx(expected.b).epsilon(0.005));
}

} // namespace

TEST_CASE("ambiance: the file sets the light, the sky and the fogs") {
    const auto ambiance = world::read_ambiance(ambiance_json(), "cimes.json");
    REQUIRE(ambiance);
    CHECK(ambiance->biome == "cimes");
    CHECK(length(ambiance->sun_direction) == doctest::Approx(1.0f));
    CHECK(ambiance->sun.color == 0xFFFBF4u);
    CHECK(ambiance->sun.intensity == doctest::Approx(0.62f));
    CHECK(ambiance->horizon == 0xDDE8F0u);
    CHECK(ambiance->gradient == doctest::Approx(0.6f));
    CHECK(ambiance->fog_start == 450.0f);
    CHECK(ambiance->fog_end == 1400.0f);
    CHECK(ambiance->height_fog_top == -30.0f);
    CHECK(ambiance->height_fog_above_cut == 30.0f);
    CHECK(ambiance->height_fog_amount == 1.0f);
    // C16 T3: the sun in the sky, the sea of mist.
    CHECK(ambiance->sun_disc.color == 0xFFE2B0u);
    CHECK(ambiance->sun_size == doctest::Approx(2.5f));
    CHECK(ambiance->halo.intensity == doctest::Approx(0.4f));
    CHECK(ambiance->halo_spread == doctest::Approx(20.0f));
    CHECK(ambiance->mist == 0xC0D0E0u);
    CHECK(ambiance->shadow_strength == doctest::Approx(0.7f));
    // C16 T5.
    CHECK(ambiance->rim.color == 0xFFE6C0u);
    CHECK(ambiance->rim_sharpness == doctest::Approx(3.0f));
    CHECK(ambiance->rim_scenery == doctest::Approx(0.2f));
    CHECK(ambiance->tone_shoulder == doctest::Approx(0.8f));
    CHECK(ambiance->curvature == doctest::Approx(90.0f));
    CHECK(ambiance->curvature_start == doctest::Approx(300.0f)); // C16 T7
    CHECK(ambiance->fog_obstacles == doctest::Approx(0.4f));     // C16 T6
}

TEST_CASE("ambiance: cimes-original.json keeps the light the peaks had before C16") {
    const auto ambiance = world::read_ambiance(
        testing::read_source_file("assets/world/ambiances/cimes-original.json"),
        "cimes-original.json");
    REQUIRE(ambiance);
    // The values once written in game/view/src/scene_view.cpp (C07).
    check_near(linear(ambiance->sun), {0.62f, 0.60f, 0.56f});
    check_near(linear(ambiance->sky_ambient), {0.50f, 0.52f, 0.56f});
    check_near(linear(ambiance->ground_ambient), {0.40f, 0.38f, 0.35f});
    const Vec3 sun = normalize(Vec3{0.55f, 1.0f, 0.4f});
    CHECK(ambiance->sun_direction.x == doctest::Approx(sun.x));
    CHECK(ambiance->sun_direction.y == doctest::Approx(sun.y));
    CHECK(ambiance->sun_direction.z == doctest::Approx(sun.z));
    CHECK(ambiance->exposure == 1.0f);
    CHECK(ambiance->horizon == 0xDDE8F0u);
    CHECK(ambiance->zenith == 0x8DB4DEu);
}

TEST_CASE("ambiance: every ambiance file of the game reads") {
    const std::filesystem::path folder =
        std::filesystem::path(G2T_SOURCE_DIR) / "assets/world/ambiances";
    int files = 0;
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        if (entry.path().extension() != ".json") {
            continue;
        }
        const std::string name = entry.path().filename().string();
        const auto        read =
            world::read_ambiance(testing::read_source_file("assets/world/ambiances/" + name), name);
        INFO(name, ": ", read ? std::string() : read.error().message);
        CHECK(read.has_value());
        ++files;
    }
    CHECK(files >= 1);
}

TEST_CASE("ambiance: a mistake in the file is a readable error") {
    const auto error = [](const std::string& json) {
        const auto read = world::read_ambiance(json, "cimes.json");
        CHECK_FALSE(read);
        return read ? std::string() : read.error().message;
    };
    CHECK(error("{") == "cimes.json: not valid JSON");
    CHECK(error(ambiance_json(R"({ "color": "#FFF", "intensity": 0.6 })")) ==
          "cimes.json: light.sun: color: \"#FFF\" is not a colour (#RRGGBB, sRGB)");
    CHECK(error(ambiance_json(R"({ "color": "#FFFBF4", "intensity": -1 })")) ==
          "cimes.json: light.sun: intensity: -1 is out of range [0, 8]");
    CHECK(error(ambiance_json(R"({ "color": "#FFFBF4", "intensity": 1, "glow": 2 })")) ==
          "cimes.json: light.sun: unknown key \"glow\"");
    CHECK(error(ambiance_json(R"({ "color": "#FFFBF4" })")) ==
          "cimes.json: light.sun: intensity is missing");
    CHECK(error(ambiance_json(kSun, R"(, "rain": 3)")) ==
          "cimes.json: the file: unknown key \"rain\"");
    std::string halo = ambiance_json();
    halo.replace(halo.find(R"("spread": 20)"), 12, R"("spread": 0)");
    CHECK(error(halo) == "cimes.json: sky.halo: spread: 0 is out of range [1, 90]");
    std::string backwards = ambiance_json();
    backwards.replace(backwards.find(R"("start": 450)"), 12, R"("start": 1500)");
    CHECK(error(backwards) == "cimes.json: fog: start (1500) must be before end (1400)");
    std::string no_sun = ambiance_json();
    no_sun.replace(no_sun.find("[0.55, 1.0, 0.4]"), 16, "[0, 0, 0]");
    CHECK(error(no_sun) == "cimes.json: light: sunDirection: [0, 0, 0] has no direction");
    CHECK(error(R"({ "version": 2 })") == "cimes.json: version 2 (this game reads version 1)");
}
