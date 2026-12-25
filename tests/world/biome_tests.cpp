// The biomes (C16, decision 9): their ambiances, and the one a game draws.

#include <g2t/world/ambiance.hpp>
#include <g2t/world/biome.hpp>

#include <doctest/doctest.h>
#include <support/world_data.hpp>

#include <algorithm>
#include <array>
#include <filesystem>
#include <string>

using namespace g2t;

namespace {

constexpr std::string_view kBiome = R"({ "version": 1, "biome": "cimes",
    "ambiances": [ { "name": "cimes-morning", "weight": 3 },
                   { "name": "cimes-golden", "weight": 3 },
                   { "name": "cimes-overcast", "weight": 1 } ] })";

[[nodiscard]] std::string error_of(std::string_view json) {
    const auto read = world::read_biome(json, "cimes.json");
    CHECK_FALSE(read);
    return read ? std::string() : read.error().message;
}

} // namespace

TEST_CASE("biome: the file names its ambiances and their weights") {
    const auto biome = world::read_biome(kBiome, "cimes.json");
    REQUIRE(biome);
    CHECK(biome->name == "cimes");
    REQUIRE(biome->ambiances.size() == 3);
    CHECK(biome->ambiances[0].name == "cimes-morning");
    CHECK(biome->ambiances[2].weight == 1.0f);
}

TEST_CASE("biome: a mistake in the file is a readable error") {
    CHECK(error_of("[") == "cimes.json: not valid JSON");
    CHECK(error_of(R"({ "version": 1, "biome": "cimes", "ambiances": [] })") ==
          "cimes.json: ambiances: expected a list of at least one ambiance "
          "({ \"name\": \"cimes-golden\", \"weight\": 1 })");
    CHECK(error_of(R"({ "version": 1, "biome": "cimes",
                        "ambiances": [ { "name": "a", "weight": 1 }, { "name": "b", "weight": 0 } ] })") ==
          "cimes.json: ambiances[1]: weight: must be more than 0");
    CHECK(error_of(R"({ "version": 1, "biome": "cimes",
                        "ambiances": [ { "name": "../x", "weight": 1 } ] })") ==
          "cimes.json: ambiances[0]: name: \"../x\" is not a file name (lowercase letters, "
          "digits, '-' and '.')");
    CHECK(error_of(R"({ "version": 1, "biome": "cimes",
                        "ambiances": [ { "name": "a", "weight": 1 }, { "name": "a", "weight": 2 } ] })") ==
          "cimes.json: ambiances[1]: \"a\" is listed twice");
    CHECK(error_of(R"({ "version": 1, "biome": "cimes", "ambiances": [ { "name": "a" } ] })") ==
          "cimes.json: ambiances[0]: weight is missing");
    CHECK(error_of(R"({ "version": 1, "biome": "cimes", "ambiance": [] })") ==
          "cimes.json: the file: unknown key \"ambiance\"");
}

TEST_CASE("biome: the same seed draws the same ambiance, by weight") {
    const auto biome = world::read_biome(kBiome, "cimes.json");
    REQUIRE(biome);
    std::array<int, 3> drawn{};
    for (u64 seed = 0; seed < 7000; ++seed) {
        const usize pick = world::pick_ambiance(*biome, seed);
        REQUIRE(pick < 3);
        CHECK(world::pick_ambiance(*biome, seed) == pick);
        ++drawn.at(pick);
    }
    // 3:3:1 of 7000.
    CHECK(drawn[0] == doctest::Approx(3000).epsilon(0.08));
    CHECK(drawn[1] == doctest::Approx(3000).epsilon(0.08));
    CHECK(drawn[2] == doctest::Approx(1000).epsilon(0.15));
}

TEST_CASE("biome: the game's biome files name ambiances that exist and dress them") {
    const std::filesystem::path folder =
        std::filesystem::path(G2T_SOURCE_DIR) / "assets/world/biomes";
    int files = 0;
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        if (entry.path().extension() != ".json") {
            continue;
        }
        const std::string name = entry.path().filename().string();
        const auto        biome =
            world::read_biome(testing::read_source_file("assets/world/biomes/" + name), name);
        INFO(name, ": ", biome ? std::string() : biome.error().message);
        REQUIRE(biome);
        for (const world::BiomeAmbiance& listed : biome->ambiances) {
            const std::string path = "assets/world/ambiances/" + listed.name + ".json";
            const auto ambiance    = world::read_ambiance(testing::read_source_file(path), path);
            INFO(path, ": ", ambiance ? std::string() : ambiance.error().message);
            REQUIRE(ambiance);
            CHECK(ambiance->biome == biome->name);
        }
        ++files;
    }
    CHECK(files >= 1);
}

TEST_CASE("biome: the seeds the documentation gives draw each ambiance of the peaks") {
    const auto biome = world::read_biome(
        testing::read_source_file("assets/world/biomes/cimes.json"), "cimes.json");
    REQUIRE(biome);
    // docs/chantiers/C16-direction-artistique.md, « Interfaces ».
    const auto drawn = [&](u64 seed) {
        return biome->ambiances.at(world::pick_ambiance(*biome, seed)).name;
    };
    CHECK(drawn(0x28) == "cimes-morning");
    CHECK(drawn(0x29) == "cimes-golden");
    CHECK(drawn(0x2a) == "cimes-overcast");
}

TEST_CASE("biome: test scenery is opt-in and borrows the peaks' segments") {
    const auto list =
        world::read_biomes(testing::read_source_file("assets/world/biomes.json"), "biomes.json");
    REQUIRE(list);
    CHECK(std::ranges::find(list->playable, "essai") == list->playable.end());
    CHECK(std::ranges::find(list->tests, "essai") != list->tests.end());
    const auto test = world::read_biome(testing::read_source_file("assets/world/biomes/essai.json"),
                                        "essai.json");
    REQUIRE(test);
    CHECK(test->segments == "cimes");
    CHECK_FALSE(world::read_biomes(R"({"biomes":[],"tests":["essai"]})", "empty"));
    CHECK_FALSE(world::read_biomes(R"({"biomes":["essai"],"tests":["essai"]})", "duplicate"));
    CHECK_FALSE(world::read_biomes(R"({"biomes":["../bad"],"tests":[]})", "invalid"));
}

TEST_CASE("biome: a runway is a model name") {
    const auto parsed = world::read_biome(
        R"({"version":1,"biome":"port","runway":"runway.port","ambiances":[{"name":"day","weight":1}]})",
        "port");
    REQUIRE(parsed);
    CHECK(parsed->runway == asset_id("runway.port"));
    CHECK_FALSE(world::read_biome(
        R"({"version":1,"biome":"port","runway":"../port","ambiances":[{"name":"day","weight":1}]})",
        "port"));
}

TEST_CASE("biome: opening belongs to the biome itself or its shared segment set") {
    const auto   library = testing::game_library();
    world::Biome biome;
    biome.name     = "essai";
    biome.segments = "cimes";
    CHECK(biome.opening_segment(library) == std::nullopt);
    biome.opening    = "sliding-helicopters";
    const auto index = library.find(biome.opening);
    REQUIRE(index.has_value());
    CHECK(biome.opening_segment(library) == *index);
    biome.name = "cimes";
    CHECK_FALSE(biome.opening_segment(library).has_value());
    biome.opening = "unknown";
    CHECK_FALSE(biome.opening_segment(library).has_value());
}
