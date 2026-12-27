// The biomes (C16, decision 9): their ambiances, and the one a game draws.

#include <g2t/rules/game.hpp>
#include <g2t/view/biome_layout.hpp>
#include <g2t/world/ambiance.hpp>
#include <g2t/world/biome.hpp>
#include <g2t/world/decor.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/world_data.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <string>
#include <tuple>
#include <vector>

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
    REQUIRE(list->playable.size() >= 7);
    CHECK(list->playable.at(0) == "cimes");
    CHECK(list->playable.at(1) == "port");
    CHECK(list->playable.at(2) == "campagne");
    CHECK(list->playable.at(3) == "cote");
    CHECK(list->playable.at(4) == "canyon");
    CHECK(list->playable.at(5) == "mons");
    CHECK(list->playable.at(6) == "bruxelles");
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

TEST_CASE("biome: scenery fields reject typos, duplicates and out-of-budget values") {
    const auto rejects = [](std::string_view fields) {
        const auto data =
            std::string(R"({"version":1,"biome":"test","ambiances":[{"name":"a","weight":1}],)") +
            std::string(fields) + "}";
        return !world::read_biome(data, "test");
    };
    CHECK(rejects(R"("pieces":{"towe":"building"})"));
    CHECK(rejects(R"("pieces":{"tower":"a","tower":"b"})"));
    CHECK(rejects(R"("pieces":{"tower":"../building"})"));
    CHECK(rejects(R"("runwayLift":101)"));
    CHECK(rejects(R"("runwayLift":1,"runwayLift":0)"));
    const std::string row    = R"({"model":"sea","x":0,"y":0,"spacing":120,"phase":60})";
    const std::string prefix = R"("departure":[)" + row + R"(],"layers":[)";
    CHECK_FALSE(rejects(prefix + row + "]"));
    CHECK(rejects(R"("waterLevel":0)"));
    CHECK_FALSE(rejects(prefix + row + R"(],"waterLevel":0)"));
    CHECK(rejects(prefix + row + R"(],"waterLevel":1)"));
    CHECK(rejects(prefix + row + R"(],"waterLevel":-11)"));
    const auto edge =
        prefix + row + R"(],"edge":{"model":"wall","x":0,"y":-200,"spacing":300,"count":)";
    CHECK_FALSE(rejects(edge + "4}"));
    CHECK(rejects(edge + "0}"));
    CHECK(rejects(edge + "9}"));
    CHECK(rejects(edge + "1.5}"));
    CHECK(rejects(edge + "8}")); // final centre beyond the scenery
    CHECK(rejects(edge + R"(4,"unknown":0})"));
    CHECK(rejects(R"("layers":[)" + row + "]"));
    std::string many = row;
    for (int i = 0; i < 16; ++i) {
        many += "," + row;
    }
    CHECK(rejects(prefix + many + "]"));
    for (const auto* field : {R"("turn":1.5)", R"("turn":4)", R"("variant":32)", R"("chance":0)",
                              R"("probability":1)"}) {
        CHECK(rejects(prefix + row.substr(0, row.size() - 1) + "," + field + "}]"));
    }
    CHECK(rejects(prefix + R"({"model":"sea","x":0,"y":0,"spacing":0,"phase":0}])"));
    CHECK(rejects(prefix + R"({"model":"sea","x":2001,"y":0,"spacing":60,"phase":0}])"));
    CHECK(rejects(prefix + row.substr(0, row.size() - 1) + R"(,"setback":120}])"));
    CHECK(rejects(R"("crossing":[{"model":"rock","x":150,"y":0,"z":120,"scale":0}])"));
    CHECK(rejects(R"("crossing":[{"model":"rock","x":150,"y":0,"z":241}])"));
}

TEST_CASE("biome: the catalog must supply each role, tag and variant before play") {
    const auto library = testing::game_library();
    const auto catalog =
        assets::Catalog::parse(testing::read_source_file("assets/catalog.json"), "catalog");
    REQUIRE(catalog);
    auto biome =
        world::read_biome(testing::read_source_file("assets/world/biomes/port.json"), "port");
    REQUIRE(biome);
    REQUIRE(view::biome_layout(*biome, library, *catalog));
    SUBCASE("wall above the flight floor") {
        if (auto& edge = biome->scene.edge) {
            edge->y = -1;
        } else {
            FAIL("the harbor needs its edge");
        }
    }
    SUBCASE("wrong stream") {
        biome->models = "cimes";
    }
    SUBCASE("missing layer model") {
        biome->scene.layers.front().model = asset_id("missing");
    }
    SUBCASE("out of range") {
        biome->scene.departure.front().variant = 31;
    }
    SUBCASE("not enough widths") {
        biome->scene.pieces.skybridge = asset_id("port.hoist");
    }
    SUBCASE("a rotated bank would reach into a lane") {
        biome->scene.crossing.push_back({.model    = asset_id("port.warehouse"),
                                         .position = {112, 0, 60},
                                         .turn     = sim::QuarterTurn::Quarter});
    }
    SUBCASE("missing piece") {
        biome->scene.pieces.mast = asset_id("absent");
    }
    CHECK_FALSE(view::biome_layout(*biome, library, *catalog));
}

TEST_CASE("biome: the harbor apron meets the flight floor and the sea continues past the runway") {
    const auto          library = testing::game_library();
    sim::FlightSettings flight;
    auto                settings = testing::harbor_start(library, flight);
    settings.biome_every         = 5;
    world::World  route(library, testing::game_shapes().table, flight, settings);
    constexpr f64 kStart = 1'000'000.25;
    route.reset(41, kStart);
    const auto& runway = route.runway();
    CHECK(runway.model == asset_id("runway.port"));
    CHECK(runway.top == 0.0f);
    CHECK(runway.position.y == -160.0);
    CHECK(runway.hangar.position.y == runway.position.y);
    CHECK(runway.hangar.floor == runway.top);
    usize water = 0;
    usize quay  = 0;
    usize count = 0;
    world::for_each_decor(
        route, kStart - 480, kStart + 480, {}, [&](const world::DecorPiece& piece) {
            ++count;
            if (piece.model == asset_id("port.sea") && piece.position.x == 330.0) {
                CHECK(piece.position.y == -11.0);
                CHECK(std::fmod(std::abs(piece.position.z - kStart), 120.0) == 60.0);
                ++water;
            }
            if (piece.model == asset_id("port.quay") && piece.position.x == -88.0) {
                CHECK(piece.position.z == kStart + 60.0 + 120.0 * static_cast<f64>(quay));
                CHECK(piece.position.y == -12.0);
                ++quay;
            }
        });
    CHECK(water == 8);
    CHECK(quay == 4);
    CHECK(count < 128);

    const auto trace = [&]() {
        route.restart();
        u64  hash       = 0;
        bool saw_harbor = false;
        bool saw_peaks  = false;
        bool saw_both   = false;
        for (int i = 0; i < 200; ++i) {
            const f64 z = kStart + 100.0 * i;
            route.advance(z);
            bool harbor = false;
            bool peaks  = false;
            world::for_each_decor(route, z - 150, z + 1550, {}, [&](const world::DecorPiece& p) {
                harbor |= p.model == asset_id("port.quay");
                peaks |= p.model == world::models::kDecor;
                hash = mix64(hash, p.model.value + p.variant);
                hash = mix64(hash, static_cast<u64>(p.position.z));
            });
            saw_harbor |= harbor && !peaks;
            saw_peaks |= peaks && !harbor;
            saw_both |= harbor && peaks;
        }
        return saw_harbor && saw_peaks && saw_both ? hash : u64{0};
    };
    const usize before = testing::allocation_count();
    const auto  first  = trace();
    const auto  second = trace();
    const usize after  = testing::allocation_count();
    CHECK(before == after);
    CHECK(first != 0);
    CHECK(first == second);
    CHECK(route.runway().model == asset_id("runway.port"));
}

TEST_CASE("biome: forced segments use the selected models and their collision shapes") {
    const auto          library = testing::game_library();
    const auto&         shapes  = testing::game_shapes().table;
    sim::FlightSettings flight;
    auto                settings = testing::harbor_start(library, flight);
    const auto          forced   = library.find("gate-carrier");
    REQUIRE(forced);
    settings.forced_segment = *forced;
    world::World route(library, shapes, flight, settings);
    route.reset(41, 0);
    usize obstacles = 0;
    route.for_each_block([&](const world::Block& block) {
        for (usize i = 0; i < block.obstacle_count; ++i) {
            const auto& o        = block.obstacles.at(i);
            const auto& piece    = block.pieces.at(block.obstacle_pieces.at(i));
            AssetId     expected = asset_id("port.suspended-low");
            if (piece.kind == world::PieceKind::Tower) {
                expected = asset_id("port.funnel");
            } else if (piece.kind == world::PieceKind::Mast) {
                expected = asset_id("port.stack");
            }
            CHECK(piece.model == expected);
            CHECK(shapes.find(expected, piece.variant) == o.shape);
            CHECK(piece.position == o.position);
            CHECK(piece.turn == o.turn);
            ++obstacles;
        }
    });
    CHECK(obstacles >= 5);
}

TEST_CASE("biome: exposed ends close once at the joint, facing the towers on either route") {
    const auto          library = testing::game_library();
    sim::FlightSettings flight;
    auto                settings = testing::harbor_start(library, flight);
    world::DecorEdge    expected;
    SUBCASE("harbor") {
        expected = {asset_id("port.seawall"), -199, -228, 494, 4};
    }
    SUBCASE("countryside") {
        settings.biomes.at(1) = testing::playable_biomes(library).at(2);
        expected              = {asset_id("farm.bank"), -960, -220, 480, 5};
    }
    SUBCASE("canyon") {
        settings.biomes.at(1) = testing::playable_biomes(library).at(4);
        expected              = {asset_id("canyon.edge"), -720, -220, 480, 4};
    }
    settings.biome_every = 5;
    world::World route(library, testing::game_shapes().table, flight, settings);
    route.reset(41, 0.0);
    const auto& scene = settings.biomes.at(1).scene;
    REQUIRE((scene.edge && scene.edge->model == expected.model));
    REQUIRE_FALSE(scene.layers.empty());
    world::for_each_decor(route, -400, 400, {}, [&](const world::DecorPiece& piece) {
        CHECK(piece.model != expected.model);
    });
    usize crossings = 0;
    u64   seen      = 0;
    for (f64 z = 0; z < 20'000 && crossings < 2; z += 100) {
        route.advance(z);
        route.for_each_block([&](const world::Block& block) {
            if (!block.transition() || block.rank <= seen) {
                return;
            }
            seen             = block.rank;
            const auto turn  = block.biome == 0 ? sim::QuarterTurn::None : sim::QuarterTurn::Half;
            usize      count = 0;
            f64        joint = 0;
            world::for_each_decor(
                route, block.start, block.end, {}, [&](const world::DecorPiece& piece) {
                    if (piece.model != expected.model) {
                        return;
                    }
                    CHECK(piece.turn == turn);
                    CHECK(piece.position.x ==
                          expected.x + expected.spacing * static_cast<f64>(count));
                    CHECK(piece.position.y == expected.y);
                    if (count == 0) {
                        joint = piece.position.z;
                    }
                    CHECK(piece.position.z == joint);
                    ++count;
                });
            REQUIRE(count == expected.count);
            CHECK(std::fmod(joint, scene.layers.front().spacing) == 0);
            std::array<sim::Obstacle, sim::kMaxNearObstacles> nearby{};
            CHECK(route.gather(joint - 10, joint + 10, 0.0, nearby) == 0);
            ++crossings;
        });
    }
    CHECK(crossings == 2);
}

TEST_CASE("biome: malformed and duplicate rotor attachments are rejected") {
    const std::string prefix =
        R"({"version":1,"biome":"test","ambiances":[{"name":"a","weight":1}],"rotors":[)";
    const std::string item =
        R"({"parent":"a","variant":0,"model":"b","at":{"x":0,"y":1,"z":0},"pivot":{"x":0,"y":0,"z":0},"speed":1})";
    const auto accepts = [&](const std::string& list) {
        return world::read_biome(prefix + list + "]}", "test").has_value();
    };
    CHECK(accepts(item));
    CHECK_FALSE(accepts(item + "," + item));
    for (const auto& [key, value] : std::array{
             std::pair{"\"speed\":1", "\"speed\":0"}, std::pair{"\"variant\":0", "\"variant\":32"},
             std::pair{"\"y\":1", "\"y\":501"}, std::pair{"\"pivot\"", "\"piivot\""}}) {
        std::string copy = item;
        copy.replace(copy.find(key), std::string_view(key).size(), value);
        CHECK_FALSE(accepts(copy));
    }
}

namespace {
[[nodiscard]] world::Biome countryside() {
    auto biome = world::read_biome(testing::read_source_file("assets/world/biomes/campagne.json"),
                                   "campagne");
    REQUIRE(biome);
    return std::move(*biome);
}
} // namespace

TEST_CASE("biome: only available rotor models and matching parent variants are accepted") {
    const auto library = testing::game_library();
    const auto catalog =
        assets::Catalog::parse(testing::read_source_file("assets/catalog.json"), "catalog");
    REQUIRE(catalog);
    auto biome = countryside();
    REQUIRE(view::biome_layout(biome, library, *catalog));
    REQUIRE(biome.scene.rotors.size() == 2);
    auto& rotor = biome.scene.rotors.front();
    SUBCASE("wrong stream") {
        rotor.model = asset_id("port.seawall");
    }
    SUBCASE("unplaced support") {
        rotor.parent = asset_id("farm.bank");
    }
    SUBCASE("nonexistent variant") {
        rotor.variant = 31;
    }
    SUBCASE("pivot outside the mesh") {
        rotor.pivot.y = 400;
    }
    CHECK_FALSE(view::biome_layout(biome, library, *catalog));
}

TEST_CASE("biome: the rural rotors stay out of the three lanes, jumps and afterburner") {
    const auto  biome = countryside();
    const auto& scene = biome.scene;
    const auto* tower = scene.rotor(scene.pieces.tower, 2);
    REQUIRE(tower != nullptr);
    CHECK(scene.rotor(scene.pieces.tower, 0) == nullptr);
    CHECK(scene.rotor(scene.pieces.tower, 1) == nullptr);
    CHECK(scene.rotor(scene.pieces.tower, 3) == nullptr);
    // Verified against every vertex by farm.test.mjs. Include quantization.
    constexpr f32             kRadius = 48.01f;
    const auto&               box     = testing::game_shapes().plane_box;
    const sim::FlightSettings flight;
    const f32                 hub = tower->at.y - testing::game_library().heights().cut;
    const f32 highest = flight.lanes.upper_height + 22.0f +
                        flight.lanes.jump_height * rules::PowerUpRules{}.super_jump.height +
                        box.max.y;
    CHECK(hub - kRadius > highest);
    CHECK(hub + kRadius < flight.soar_height + box.min.y);
    const auto* side = scene.rotor(asset_id("farm.turbine"), 0);
    REQUIRE(side != nullptr);
    CHECK(side->model == asset_id("farm.rotor"));
    CHECK(side->model == tower->model);
    CHECK(side->pivot == tower->pivot);
    CHECK(side->pivot == Vec3{0, 24, 0});
    for (const auto* rows : {&scene.layers, &scene.departure}) {
        usize seen = 0;
        for (const auto& layer : *rows) {
            if (layer.model == side->parent) {
                ++seen;
                CHECK(std::abs(layer.x) - kRadius > 1.5f * flight.lanes.lane_spacing);
            }
        }
        CHECK(seen >= 2);
    }
}

TEST_CASE("biome: ground tiles join both ways at large distances") {
    const auto          library = testing::game_library();
    const auto          layouts = testing::playable_biomes(library);
    sim::FlightSettings flight;
    auto                settings = testing::harbor_start(library, flight);
    settings.biome_every         = 5;
    SUBCASE("countryside and harbor") {
        settings.biomes.front() = layouts.at(2);
    }
    SUBCASE("canyon and harbor") {
        settings.biomes.front() = layouts.at(4);
    }
    SUBCASE("canyon and countryside") {
        settings.biomes = {layouts.at(4), layouts.at(2)};
    }
    SUBCASE("Mons and Brussels") {
        settings.biomes = {layouts.at(5), layouts.at(6)};
    }
    SUBCASE("Brussels and harbor") {
        settings.biomes.front() = layouts.at(6);
    }
    SUBCASE("canyon and coast") {
        settings.biomes = {layouts.at(4), layouts.at(3)};
    }
    world::World  route(library, testing::game_shapes().table, flight, settings);
    constexpr f64 kOrigin = 1'000'000.25;
    route.reset(41, kOrigin);
    usize seen = 0;
    u64   rank = 0;
    for (f64 z = kOrigin; z < kOrigin + 40'000 && seen < 8; z += 200) {
        route.advance(z);
        route.for_each_block([&](const world::Block& block) {
            if (!block.transition() || block.rank <= rank) {
                return;
            }
            rank               = block.rank;
            const auto& before = settings.biomes.at(block.biome).scene.layers.front();
            const auto& after  = settings.biomes.at(block.next_biome).scene.layers.front();
            const f64   middle = std::midpoint(block.start, block.end);
            f64         last   = block.start - 500;
            f64         first  = block.end + 500;
            world::for_each_decor(
                route, middle - 400, middle + 400, {}, [&](const world::DecorPiece& piece) {
                    if (piece.model == before.model) {
                        last = std::max(last, piece.position.z + before.spacing * 0.5);
                    }
                    if (piece.model == after.model) {
                        first = std::min(first, piece.position.z - after.spacing * 0.5);
                    }
                });
            CHECK(last == first);
            CHECK(std::fmod(first - kOrigin, 240) == 0);
            CHECK(std::abs(first - middle) <= 120);
            ++seen;
        });
    }
    CHECK(seen == 8);
}

TEST_CASE("biome: banks stay fixed as the window crosses the joint and recycles its block") {
    const auto           library = testing::game_library();
    sim::FlightSettings  flight;
    world::WorldSettings settings;
    REQUIRE(world::read_difficulty(testing::read_source_file("assets/world/difficulty.json"),
                                   "difficulty", flight, settings));
    settings.biomes      = testing::playable_biomes(library);
    settings.biome_every = 5;
    world::World  route(library, testing::game_shapes().table, flight, settings);
    constexpr f64 kOrigin = 1'000'000.25;
    // Both directions through each landscape, including the shorter sea tiles.
    for (const u64 seed : {7u, 66u, 1u, 158u, 50u, 21u, 128u, 71u, 28u, 12u}) {
        CAPTURE(seed);
        route.reset(seed, kOrigin);
        const world::Block* crossing = nullptr;
        for (f64 z = kOrigin; z < kOrigin + 20'000; z += 100) {
            route.advance(z);
            crossing = route.block_at(z);
            REQUIRE(crossing);
            if (crossing->transition()) {
                break;
            }
        }
        REQUIRE(crossing->transition());
        const auto& before  = settings.biomes.at(crossing->biome).scene;
        const auto& after   = settings.biomes.at(crossing->next_biome).scene;
        const f64   joint   = world::ground_joint(kOrigin, *crossing, before.layers, after.layers);
        const auto  collect = [&](f64 from, f64 to) {
            std::vector<std::tuple<AssetId, Vec3d, u32, sim::QuarterTurn, f32>> result;
            world::for_each_decor(route, from, to, {}, [&](const world::DecorPiece& piece) {
                result.emplace_back(piece.model, piece.position, piece.variant, piece.turn,
                                    piece.scale);
            });
            return result;
        };
        const auto check_bank = [&](const world::BiomeScene& scene, f64 sign) {
            if (scene.layers.empty()) {
                // In the first rows of peaks only the side towers change.
                const f64  at    = joint + sign * 135.0;
                const auto row   = collect(at, at + 1);
                usize      count = 0;
                world::for_each_decor_tower(
                    route, at, at + 1, {}, [&](const world::DecorTower& tower) {
                        ++count;
                        const auto original = std::tuple(tower.model, tower.position, tower.variant,
                                                         tower.turn, tower.scale);
                        const bool under =
                            std::abs(tower.position.x) < 1.5 * flight.lanes.lane_spacing;
                        CHECK(std::ranges::contains(row, original) == under);
                    });
                CHECK(row.size() == count);
            }
            for (const auto& bank : scene.crossing) {
                auto position  = bank.position;
                position.z     = joint + sign * position.z;
                const auto row = collect(position.z, position.z + 1);
                const auto expected =
                    std::tuple(bank.model, position, bank.variant, bank.turn, bank.scale);
                CHECK(std::ranges::count(row, expected) == 1);
            }
        };
        REQUIRE_FALSE((before.crossing.empty() && after.crossing.empty()));
        check_bank(before, -1.0);
        check_bank(after, 1.0);

        const f64 recycle = crossing->end + settings.behind;
        route.advance(recycle);
        const auto last = collect(recycle - 150, recycle + 250);
        route.advance(recycle + 1);
        CHECK(collect(recycle - 150, recycle + 250) == last);
    }
}

TEST_CASE("biome: the wake follows the coast tile in both directions") {
    const auto          library = testing::game_library();
    sim::FlightSettings flight;
    auto                settings = testing::harbor_start(library, flight);
    settings.biomes.back()       = testing::playable_biomes(library).at(3);
    const auto& coast            = settings.biomes.back();
    REQUIRE(coast.scene.water_level);
    REQUIRE(coast.opening == library.find("channel-bridge"));
    settings.biome_every = 5;
    world::World route(library, testing::game_shapes().table, flight, settings);
    route.reset(41, 0);
    usize crossings = 0;
    u64   rank      = 0;
    for (f64 z = 0; z < 20'000 && crossings < 2; z += 200) {
        route.advance(z);
        route.for_each_block([&](const world::Block& block) {
            if (!block.transition() || block.rank <= rank) {
                return;
            }
            rank               = block.rank;
            const auto& before = settings.biomes.at(block.biome).scene;
            const auto& after  = settings.biomes.at(block.next_biome).scene;
            const auto  joint =
                world::ground_joint(route.start_distance(), block, before.layers, after.layers);
            CHECK(world::water_level_at(route, joint - 0.1) == before.water_level);
            CHECK(world::water_level_at(route, joint) == after.water_level);
            ++crossings;
        });
    }
    CHECK(crossings >= 2);
}
