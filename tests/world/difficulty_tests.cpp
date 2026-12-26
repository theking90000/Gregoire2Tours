// The difficulty (C09): a game started late in its progression, the
// obstacle types read from the grids.

#include <g2t/core/fixed_step.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/sim/simulation.hpp>
#include <g2t/world/difficulty.hpp>
#include <g2t/world/feasibility.hpp>
#include <g2t/world/world.hpp>

#include <doctest/doctest.h>
#include <support/world_data.hpp>

#include <array>
#include <cmath>
#include <format>
#include <initializer_list>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace g2t;

namespace {

constexpr sim::FlightSettings kFlight{};
// Isolate the tier controls from the speed-dependent gap compensation.
constexpr sim::FlightSettings kSteady{.start_speed = 150.0f, .top_speed = 150.0f};

} // namespace

TEST_CASE("difficulty: a game started 180 s in flies at that speed, in that tier (--start-time=)") {
    const world::SegmentLibrary library = testing::game_library();
    const auto&                 shapes  = testing::game_shapes();
    world::World                world(library, shapes.table, kFlight);
    rules::Game game(3, kFlight, world, {.plane_box = shapes.plane_box}, {.invincible = true}, 0.0,
                     180.0);
    CHECK(world.start_time() == 180.0);
    const sim::Flight& start = game.simulation().current().flight;
    CHECK(start.flying_time == 180.0);
    CHECK(start.speed == doctest::Approx(500.0f));

    // The world plans its rows at that speed: acceleration continues after 180 s.
    CHECK(world.planned_distance(1.0) == doctest::Approx(501.322).epsilon(1e-5));
    // Past 3 km into the game, every difficulty is allowed from the start.
    usize segments = 0;
    world.for_each_block([&](const world::Block& block) {
        if (block.rank > 0) {
            CHECK(block.hardest == 5);
            ++segments;
        }
    });
    CHECK(segments > 0);

    // The take-off first (C13 T3): the flight, and its speed curve, start
    // as it ends.
    REQUIRE(game.push({.command = sim::Command::Action, .time = 0.0}));
    const auto takeoff = static_cast<int>(std::lround(rules::RulesSettings{}.takeoff_time / kStep));
    for (int i = 0; i < takeoff + 120; ++i) {
        game.step(kStep);
    }
    const sim::Flight& flown = game.simulation().current().flight;
    CHECK(flown.flying_time == doctest::Approx(182.0).epsilon(1e-3));
    CHECK(flown.distance == doctest::Approx(world.planned_distance(2.0)).epsilon(1e-3));

    // Without it, a game starts at the start speed, at the first tier.
    world::World first(library, shapes.table, kFlight);
    first.reset(3, 0.0);
    CHECK(first.planned_distance(1.0) == doctest::Approx(200.918).epsilon(1e-5));
}

TEST_CASE("difficulty: a segment's obstacle types are read from its grid") {
    const world::SegmentLibrary library = testing::test_library({
        {"plain", "+1.0  ## .. ##\n+1.0  .A .. .."},
        {"roofs", "+1.4  == == ==\n+1.0  =W .H .h"},
        {"stairs", "+0.5  .. == ..\n+0.5  .. 3. ..\n+0.5  .. 2. ..\n+1.0  .. 1. .."},
        {"sides", "+1.2  .G .G ..\n+1.5  .P .. ..\n+1.5  .s .. .S"},
    });
    using world::ObstacleType;
    const auto types = [&](usize index) { return library.segments()[index].types; };
    // The bits of `list`, kept in ObstacleTypes (an unsigned type) all along.
    const auto bits = [](std::initializer_list<ObstacleType> list) {
        world::ObstacleTypes result = 0;
        for (const ObstacleType type : list) {
            result |= world::type_bit(type);
        }
        return result;
    };
    CHECK(types(0) == bits({ObstacleType::Tower, ObstacleType::Mast}));
    CHECK(types(1) == bits({ObstacleType::Roof, ObstacleType::WaterTank, ObstacleType::Helicopter,
                            ObstacleType::LoadedHelicopter}));
    CHECK(types(2) == bits({ObstacleType::Roof, ObstacleType::Stairs}));
    CHECK(types(3) == bits({ObstacleType::Crane, ObstacleType::Skybridge, ObstacleType::LowScaffold,
                            ObstacleType::HighScaffold}));
    CHECK(world::name(ObstacleType::LoadedHelicopter) == "loaded-helicopter");
}

namespace {

// A difficulty.json for the tests: `tiers` is the array's text.
std::string difficulty_json(std::string_view tiers, std::string_view extra = {}) {
    return std::format(R"({{
  "version": 1,
  "speed": {{ "start": 140, "top": 300, "rampTime": 150, "ease": "quad-out" }},
  "leadIn": 3, "junction": 0.3,
  "breath": {{ "calm": 0.5, "steady": 0.9, "intense": 1.4, "afterIntense": 2.4, "jitter": 0.3 }},
  "recent": 5,
  "presentations": {{ "enabled": true, "known": ["tower", "mast"], "mostDifficult": 2 }}{},
  "tiers": {}
}})",
                       extra, tiers);
}

constexpr std::string_view kTwoTiers =
    R"([{ "at": 0, "difficulty": [1, 2], "intense": 0, "calmEvery": 20 },
        { "at": 60, "difficulty": [2, 4], "intense": 1, "calmEvery": 30,
          "unlock": ["crane", "stairs"] }])";

} // namespace

TEST_CASE("difficulty: difficulty.json sets the speed curve, the breathing and the tiers") {
    sim::FlightSettings  flight;
    world::WorldSettings settings;
    REQUIRE(
        world::read_difficulty(difficulty_json(kTwoTiers), "difficulty.json", flight, settings));
    CHECK(flight.start_speed == 140.0f);
    CHECK(flight.top_speed == 300.0f);
    CHECK(flight.speed_ramp_time == 150.0f);
    CHECK(flight.speed_ease == anim::Ease::QuadOut);
    CHECK(settings.lead_in == 3.0f);
    CHECK(settings.junction_start == doctest::Approx(0.3f));
    CHECK(settings.breath[1] == doctest::Approx(0.9f));
    CHECK(settings.breath_after_intense == doctest::Approx(2.4f));
    CHECK(settings.breath_jitter == doctest::Approx(0.3f));
    CHECK(settings.recent == 5);
    REQUIRE(settings.tiers.size() == 2);
    CHECK(settings.tiers[1].at == 60.0);

    // Between two tiers, in a straight line; after the last one, its values.
    const world::Progress half = world::progress_at(settings.tiers, 30.0);
    CHECK(half.tier == 0);
    CHECK(half.easiest == doctest::Approx(1.5f));
    CHECK(half.hardest == doctest::Approx(3.0f));
    CHECK(half.intense == doctest::Approx(0.5f));
    CHECK(half.calm_every == doctest::Approx(25.0f));
    const world::Progress late = world::progress_at(settings.tiers, 600.0);
    CHECK(late.tier == 1);
    CHECK(late.hardest == 4.0f);
    // Two tiers at the same moment: a step.
    const std::array<world::Tier, 3> step = std::to_array<world::Tier>({
        {.at = 0.0, .hardest = 2.0f},
        {.at = 10.0, .hardest = 2.0f},
        {.at = 10.0, .hardest = 4.0f},
    });
    CHECK(world::progress_at(step, 9.99).hardest == 2.0f);
    CHECK(world::progress_at(step, 10.0).hardest == 4.0f);
    CHECK(world::progress_at({}, 10.0).hardest == 5.0f);

    // The types: those no tier unlocks from the start, the others from
    // their tier on; the presentations.
    const auto crane = world::type_bit(world::ObstacleType::Crane);
    const auto tower = world::type_bit(world::ObstacleType::Tower);
    CHECK(settings.tiers[1].unlocks == (crane | world::type_bit(world::ObstacleType::Stairs)));
    CHECK((half.unlocked & crane) == 0);
    CHECK((half.unlocked & tower) != 0);
    CHECK(late.unlocked == world::kAllObstacleTypes);
    CHECK(settings.presentations.enabled);
    CHECK(settings.presentations.known == (tower | world::type_bit(world::ObstacleType::Mast)));
    CHECK(settings.presentations.most_difficult == 2);

    // The game's own file reads.
    sim::FlightSettings  game_flight;
    world::WorldSettings game_settings;
    CHECK(world::read_difficulty(testing::read_source_file("assets/world/difficulty.json"),
                                 "difficulty.json", game_flight, game_settings));
}

TEST_CASE("difficulty: a mistake in difficulty.json is a readable error, and changes nothing") {
    const auto error = [](const std::string& json) {
        sim::FlightSettings  flight;
        world::WorldSettings settings;
        const auto read = world::read_difficulty(json, "difficulty.json", flight, settings);
        CHECK_FALSE(read);
        CHECK(flight.top_speed == sim::FlightSettings{}.top_speed);
        CHECK(settings.tiers.size() == world::kC07Tiers.size());
        return read ? std::string() : read.error().message;
    };
    CHECK(error("{") == "difficulty.json: not valid JSON");
    CHECK(error(difficulty_json(kTwoTiers, R"(, "tempo": 1)")) ==
          "difficulty.json: the file: unknown key \"tempo\"");
    CHECK(error(difficulty_json(
              R"([{ "at": 0, "difficulty": [1, 6], "intense": 0, "calmEvery": 20 }])")) ==
          "difficulty.json: tiers[0]: difficulty: [1, 6]: expected 1 <= easiest <= hardest <= 5");
    CHECK(error(difficulty_json(
              R"([{ "at": 5, "difficulty": [1, 2], "intense": 0, "calmEvery": 20 }])")) ==
          "difficulty.json: tiers[0]: at: the first tier is at 0 s (the start of a game)");
    CHECK(
        error(difficulty_json(R"([{ "at": 0, "difficulty": [1, 2], "intense": 0, "calmEvery": 20 },
               { "at": 60, "difficulty": [1, 2], "intense": 0, "calmEvery": 20 },
               { "at": 30, "difficulty": [1, 2], "intense": 0, "calmEvery": 20 }])")) ==
        "difficulty.json: tiers[2]: at: 30 s comes before the tier above (60 s): tiers go in "
        "order");
    CHECK(error(difficulty_json(
              R"([{ "at": 0, "difficulty": [1, 2], "intense": 2, "calmEvery": 20 }])")) ==
          "difficulty.json: tiers[0]: intense: 2 is out of range [0, 1]");
    CHECK(
        error(difficulty_json(
            R"([{ "at": 0, "difficulty": [1, 2], "intense": 0, "calmEvery": 20, "hard": 1 }])")) ==
        "difficulty.json: tiers[0]: unknown key \"hard\"");
    CHECK(
        error(difficulty_json(
            R"([{ "at": 0, "difficulty": [1, 2], "intense": 0, "calmEvery": 20, "unlock": ["ufo"] }])")) ==
        "difficulty.json: tiers[0]: unlock: unknown type \"ufo\" (tower, mast, water-tank, "
        "helicopter, loaded-helicopter, crane, skybridge, low-scaffold, high-scaffold, roof, "
        "stairs)");
    CHECK(error(difficulty_json(
              R"([{ "at": 0, "difficulty": [1, 2], "intense": 0, "calmEvery": 20 },
                  { "at": 9, "difficulty": [1, 2], "intense": 0, "calmEvery": 20, "unlock": ["roof"] },
                  { "at": 20, "difficulty": [1, 2], "intense": 0, "calmEvery": 20, "unlock": ["roof"] }])")) ==
          "difficulty.json: tiers[2]: unlock: a type already unlocked by a tier above");
    std::string off = difficulty_json(kTwoTiers);
    off.replace(off.find("true"), 4, "1");
    CHECK(error(off) == "difficulty.json: presentations: enabled: expected true or false");
    std::string slow = difficulty_json(kTwoTiers);
    slow.replace(slow.find("quad-out"), 8, "slow");
    CHECK(error(slow) == "difficulty.json: speed: ease: unknown curve \"slow\" (\"linear\", "
                         "\"sine-out\", \"quad-out\"...: g2t/anim/ease.hpp)");
}

TEST_CASE("difficulty: C07's time thresholds keep their times on the faster standard flight") {
    const world::SegmentLibrary library = testing::game_library();
    world::World                world(library, testing::game_shapes().table, kFlight);
    world.reset(1, 0.0);
    CHECK(world.planned_distance(world::kC07Tiers[1].at) == doctest::Approx(1326.11).epsilon(1e-5));
    CHECK(world.planned_distance(world::kC07Tiers[3].at) == doctest::Approx(3945.33).epsilon(1e-5));
}

TEST_CASE("difficulty: a fraction of a difficulty is a chance") {
    const world::SegmentLibrary library = testing::game_library();
    world::WorldSettings        settings;
    settings.tiers = {{.at = 0.0, .easiest = 1.5f, .hardest = 2.5f}};
    world::World         world(library, testing::game_shapes().table, kFlight, settings);
    std::array<usize, 6> chosen{};
    std::array<usize, 6> allowed{};
    for (u64 seed = 1; seed <= 40; ++seed) {
        world.reset(seed, 0.0);
        for (int step = 0; step < 100; ++step) {
            world.advance(step * 300.0);
        }
        world.for_each_block([&](const world::Block& block) {
            if (block.segment != world::kNoSegment) {
                chosen.at(library[static_cast<world::SegmentIndex>(block.segment)].difficulty) += 1;
                allowed.at(block.hardest) += 1;
            }
        });
    }
    CHECK(allowed[2] > 0);
    CHECK(allowed[3] > 0);
    CHECK(allowed[2] + allowed[3] == chosen[1] + chosen[2] + chosen[3]);
    CHECK(chosen[1] > 0); // kept out half of the times only
    CHECK(chosen[3] > 0);
    CHECK(chosen[4] == 0);
    CHECK(chosen[5] == 0);
}

namespace {

// Every block of a seed's first `seconds` of play, in order.
template <typename Visit>
void follow_route(world::World& world, Seconds seconds, const Visit& visit) {
    const f64 until = world.planned_distance(seconds);
    u64       next  = 0;
    for (u64 step = 0; 400.0 * static_cast<f64>(step) < until; ++step) {
        const f64 at = 400.0 * static_cast<f64>(step);
        world.advance(at);
        world.for_each_block([&](const world::Block& block) {
            if (block.rank == next && block.start <= until) {
                next += 1;
                visit(block);
            }
        });
    }
}

template <typename Visit>
void follow_blocks(world::World& world, u64 seed, Seconds seconds, const Visit& visit) {
    world.reset(seed, 0.0);
    follow_route(world, seconds, visit);
}

} // namespace

TEST_CASE("difficulty: a type comes once unlocked, presented alone first (decision 5)") {
    const world::SegmentLibrary library = testing::game_library();
    const auto                  known =
        world::type_bit(world::ObstacleType::Tower) | world::type_bit(world::ObstacleType::Mast);
    const auto           skybridge = world::type_bit(world::ObstacleType::Skybridge);
    world::WorldSettings settings;
    settings.tiers = {
        {.at = 0.0, .hardest = 3.0f},
        {.at = 40.0, .hardest = 3.0f, .unlocks = skybridge},
    };
    settings.presentations = {.enabled = true, .known = known, .most_difficult = 2};
    world::World world(library, testing::game_shapes().table, kFlight, settings);

    usize presentations = 0;
    for (u64 seed = 1; seed <= 30; ++seed) {
        world::ObstacleTypes seen = known;
        follow_blocks(world, seed, 90.0, [&](const world::Block& block) {
            if (block.segment == world::kNoSegment) {
                return;
            }
            const world::Segment& segment =
                library[static_cast<world::SegmentIndex>(block.segment)];
            const auto fresh = static_cast<world::ObstacleTypes>(
                segment.types & static_cast<world::ObstacleTypes>(~seen));
            if (block.time < 40.0) {
                CHECK((segment.types & skybridge) == 0); // not unlocked yet
            }
            if (block.presents) {
                presentations += 1;
                // Simple, and the one type not met yet.
                CHECK(fresh == world::type_bit(*block.presents));
                CHECK(segment.difficulty <= 2);
                CHECK(segment.intensity != world::Intensity::Intense);
            } else if (fresh != 0) {
                MESSAGE(std::format("seed {}: {} met without a presentation", seed, segment.id));
            }
            seen |= segment.types;
        });
    }
    // Every type but the basics, presented in every game (the library has a
    // presentation for each).
    CHECK(presentations == 30 * (world::kObstacleTypeCount - 2));

    // Started late (--start-time): what was unlocked before is met already.
    world.reset(1, 0.0, 100.0);
    for (int step = 0; step < 20; ++step) {
        world.advance(step * 300.0);
        world.for_each_block([&](const world::Block& block) { CHECK_FALSE(block.presents); });
    }

    // Off: no presentation, the same types.
    settings.presentations.enabled = false;
    world::World plain(library, testing::game_shapes().table, kFlight, settings);
    follow_blocks(plain, 1, 90.0, [&](const world::Block& block) { CHECK_FALSE(block.presents); });
}

TEST_CASE("difficulty: types known before the game are never presented (C14)") {
    const world::SegmentLibrary library = testing::game_library();
    const auto                  known =
        world::type_bit(world::ObstacleType::Tower) | world::type_bit(world::ObstacleType::Mast);
    const auto           crane = world::type_bit(world::ObstacleType::Crane);
    world::WorldSettings settings;
    settings.presentations = {.enabled = true, .known = known, .most_difficult = 2};
    world::World world(library, testing::game_shapes().table, kFlight, settings);
    world::World twin(library, testing::game_shapes().table, kFlight, settings);
    CHECK(world.known_types() == 0);

    const auto blocks = [&](world::World& of, u64 seed) {
        std::vector<i32> segments;
        follow_blocks(of, seed, 90.0, [&](const world::Block& block) {
            segments.push_back(block.segment);
            if (block.presents) {
                segments.push_back(1000 + static_cast<i32>(*block.presents));
            }
        });
        return segments;
    };
    for (u64 seed = 1; seed <= 10; ++seed) {
        // None known: the world of C09, the same again.
        world.set_known_types(0);
        const std::vector<i32> plain = blocks(world, seed);
        CHECK(plain == blocks(twin, seed));

        // The crane known: never presented, the rest as before; the same
        // seed and types, the same world.
        world.set_known_types(crane);
        twin.set_known_types(crane);
        const std::vector<i32> knowing = blocks(world, seed);
        CHECK(knowing == blocks(twin, seed));
        bool presented = false;
        follow_blocks(world, seed, 90.0, [&](const world::Block& block) {
            presented = presented || block.presents == world::ObstacleType::Crane;
        });
        CHECK_FALSE(presented);
        twin.set_known_types(0);
    }
}

TEST_CASE("difficulty: the types met are those of the segments the plane reached (C14)") {
    const world::SegmentLibrary library = testing::game_library();
    world::World world(library, testing::game_shapes().table, kFlight, world::WorldSettings{});
    world.reset(4, 0.0);
    CHECK(world.met_types() == 0);
    world::ObstacleTypes expected = 0;
    for (int step = 0; step < 60; ++step) {
        const f64 at = step * 300.0;
        world.advance(at);
        world.for_each_block([&](const world::Block& block) {
            if (block.segment != world::kNoSegment && block.z(block.junction_rows) <= at) {
                expected |= library[static_cast<world::SegmentIndex>(block.segment)].types;
            }
        });
        CHECK(world.met_types() == expected);
    }
    CHECK(expected != 0);
    world.reset(4, 0.0);
    CHECK(world.met_types() == 0); // a new game
}

TEST_CASE("difficulty: the tempo spaces rows and segments, never under the reaction time") {
    const world::SegmentLibrary library = testing::game_library();
    const auto&                 shapes  = testing::game_shapes();
    const world::SegmentIndex   index   = *library.find("skybridge-trial");
    const world::Segment&       segment = library[index];
    const std::array            script{index, index};
    const f32 floor = world::kReactionTimes.at(static_cast<usize>(segment.reaction));

    // The blocks of the script at `tempo` (and `breath_scale`).
    const auto lay_out = [&](f32 tempo, f32 breath_scale, f32 spacing = 1.0f) {
        world::WorldSettings settings;
        settings.tiers = {
            {.at = 0.0, .tempo = tempo, .breath_scale = breath_scale, .spacing = spacing},
        };
        world::World world(library, shapes.table, kSteady, settings);
        world.reset_script(script, 0.0);
        world.advance(0.0);
        std::array<world::Block, 3> blocks{};
        world.for_each_block([&](const world::Block& block) {
            if (block.rank < blocks.size()) {
                blocks.at(block.rank) = block;
            }
        });
        REQUIRE(blocks[2].rank == 2);
        return blocks;
    };
    const auto plain     = lay_out(1.0f, 1.0f);
    const auto airy      = lay_out(1.2f, 1.0f);
    const auto tight     = lay_out(0.5f, 1.0f);
    const auto rows_time = [](const world::Block& block) {
        return block.last_row_time - block.first_row_time;
    };
    CHECK(plain[1].tempo == 1.0f);
    CHECK(airy[1].tempo == 1.2f);
    f64 expected_airy  = 0.0;
    f64 expected_tight = 0.0;
    for (usize r = 1; r < segment.rows.size(); ++r) {
        const f32 gap = segment.rows[r].gap;
        expected_airy += static_cast<f64>(gap * 1.2f);
        expected_tight += static_cast<f64>(std::max(gap * 0.5f, std::min(gap, floor)));
    }
    CHECK(rows_time(airy[1]) == doctest::Approx(expected_airy));
    CHECK(rows_time(tight[1]) == doctest::Approx(expected_tight));
    CHECK(rows_time(tight[1]) < rows_time(plain[1]));

    // Between two segments: the junction's start and the breath too.
    const auto between = [](const std::array<world::Block, 3>& blocks) {
        return blocks[2].first_row_time - blocks[1].last_row_time;
    };
    CHECK(between(airy) > between(plain));
    CHECK(between(lay_out(1.0f, 0.5f)) < between(plain));
    // The spacing: the junction's start, and the segment's first gap, never
    // under its reaction time (C09 T7); not its other rows.
    const auto close = lay_out(1.0f, 1.0f, 0.4f);
    const f32  first = segment.rows.front().gap;
    REQUIRE(first * 0.4f < floor);
    CHECK(between(close) ==
          doctest::Approx(between(plain) - (0.6 * 0.25) - static_cast<f64>(first - floor))
              .epsilon(1e-4));
    CHECK(rows_time(close[1]) == doctest::Approx(rows_time(plain[1])));
}

TEST_CASE("difficulty: the spacing brings the next segment's first row closer, never under its "
          "floor (C09 T7)") {
    testing::TestSegment led{"led", "+1.2  .A .A ..\n+1.2  .. .A .A", "calm", "normal", 1, "led"};
    led.lead                            = 0.9f;
    const world::SegmentLibrary library = testing::test_library({
        {"open", "+1.2  .A .A ..\n+1.2  .. .A .A", "calm", "normal", 1, "open"},
        led,
        {"forced", "+1.3  .H .H .H\n+1.3  .A .A .A", "calm", "normal", 1, "forced"},
        {"roof", "+1.4  == .. ..\n+1.2  // .. ..", "calm", "normal", 1, "roof"},
    });
    const auto&                 shapes  = testing::game_shapes();
    // From the last row of the first segment to the first row of the second,
    // without breath, at the spacing.
    const auto between = [&](std::string_view a, std::string_view b, f32 spacing) {
        world::WorldSettings settings;
        settings.tiers = {{.at = 0.0, .tempo = 1.0f, .breath_scale = 0.0f, .spacing = spacing}};
        world::World     world(library, shapes.table, kSteady, settings);
        const std::array script{*library.find(a), *library.find(b)};
        world.reset_script(script, 0.0);
        world.advance(0.0);
        Seconds last  = 0.0;
        Seconds first = 0.0;
        world.for_each_block([&](const world::Block& block) {
            last  = block.rank == 1 ? block.last_row_time : last;
            first = block.rank == 2 ? block.first_row_time : first;
        });
        return first - last;
    };
    const f64 junction = 0.25 * 0.2;
    // Written: the junction's start, then the first gap.
    CHECK(between("open", "open", 1.0f) == doctest::Approx(0.25 + 1.2));
    // Closer: down to the reaction time (normal), or the segment's lead.
    CHECK(between("open", "open", 0.2f) == doctest::Approx(junction + 0.7));
    CHECK(between("open", "led", 0.2f) == doctest::Approx(junction + 0.9));
    // A duck, then a jump: both rows ask for one, the gap stays as written.
    CHECK(between("forced", "forced", 0.2f) == doctest::Approx(junction + 1.3));
    CHECK(between("open", "forced", 0.2f) == doctest::Approx(junction + 0.7));
    // Off a roof: a first row with a free lane is answered from the roof's
    // end, while falling; one without waits for the landing.
    const f64 fall = std::sqrt(2.0 * 44.0 / static_cast<f64>(kFlight.fall_gravity()));
    REQUIRE(fall < 0.7);
    CHECK(between("roof", "open", 0.2f) == doctest::Approx(junction + 0.3 + 0.7));
    CHECK(between("roof", "forced", 0.2f) == doctest::Approx(junction + 0.3 + fall + 0.7));
}

TEST_CASE("difficulty: difficulty.json reads each tier's tempo and breaths") {
    sim::FlightSettings  flight;
    world::WorldSettings settings;
    REQUIRE(world::read_difficulty(
        difficulty_json(R"([{ "at": 0, "difficulty": [1, 2], "intense": 0, "calmEvery": 20,
                              "tempo": 1.15 },
                            { "at": 100, "difficulty": [1, 2], "intense": 0, "calmEvery": 20,
                              "tempo": 0.9, "breathScale": 0.6, "spacing": 0.5 }])"),
        "difficulty.json", flight, settings));
    CHECK(settings.tiers[0].tempo == doctest::Approx(1.15f));
    CHECK(settings.tiers[0].breath_scale == 1.0f); // not given
    const world::Progress half = world::progress_at(settings.tiers, 50.0);
    CHECK(half.tempo == doctest::Approx(1.025f));
    CHECK(half.breath_scale == doctest::Approx(0.8f));
    CHECK(half.spacing == doctest::Approx(0.75f));

    const auto read = world::read_difficulty(
        difficulty_json(
            R"([{ "at": 0, "difficulty": [1, 2], "intense": 0, "calmEvery": 20, "tempo": 0.5 }])"),
        "difficulty.json", flight, settings);
    REQUIRE_FALSE(read);
    CHECK(read.error().message ==
          "difficulty.json: tiers[0]: tempo: 0.5 is out of range [0.7, 1.5]");
}

TEST_CASE("difficulty: difficulty.json sets the power-ups' frequency (C25), or keeps it") {
    sim::FlightSettings  flight;
    world::WorldSettings settings;
    REQUIRE(
        world::read_difficulty(difficulty_json(kTwoTiers), "difficulty.json", flight, settings));
    CHECK(settings.power_ups.first == world::PowerUpSettings{}.first);
    REQUIRE(world::read_difficulty(
        difficulty_json(
            kTwoTiers,
            R"(, "powerUps": { "first": 15, "gap": [20, 40], "kinds": ["shield", "magnet"] })"),
        "difficulty.json", flight, settings));
    CHECK(settings.power_ups.first == 15.0);
    CHECK(settings.power_ups.gap_min == 20.0);
    CHECK(settings.power_ups.gap_max == 40.0);
    CHECK(settings.power_ups.kinds == (world::power_up_bit(world::PowerUp::Shield) |
                                       world::power_up_bit(world::PowerUp::Magnet)));

    const auto error = [&](std::string_view power_ups) {
        world::WorldSettings untouched;
        const auto           read = world::read_difficulty(
            difficulty_json(kTwoTiers, std::format(R"(, "powerUps": {})", power_ups)),
            "difficulty.json", flight, untouched);
        CHECK_FALSE(read);
        CHECK(untouched.power_ups.first == world::PowerUpSettings{}.first);
        return read ? std::string() : read.error().message;
    };
    CHECK(error(R"({ "first": 15, "gap": [40, 20], "kinds": [] })") ==
          "difficulty.json: powerUps: gap: [40, 20]: expected 1 <= least <= most <= 3600");
    CHECK(error(R"({ "first": 15, "gap": [20, 40], "kinds": ["rocket"] })") ==
          "difficulty.json: powerUps: kinds: unknown power-up \"rocket\" (afterburner, magnet, "
          "double, super-jump, shield)");
}

TEST_CASE("difficulty: all normal starts teach each type once and use the right models across "
          "crossings") {
    const auto           library = testing::game_library();
    sim::FlightSettings  flight;
    world::WorldSettings settings;
    SUBCASE("original harbor rotation") {
        settings = testing::harbor_start(library, flight);
    }
    SUBCASE("all playable biomes") {
        REQUIRE(world::read_difficulty(testing::read_source_file("assets/world/difficulty.json"),
                                       "difficulty", flight, settings));
        settings.biomes = testing::playable_biomes(library);
    }
    std::set<std::pair<usize, usize>> pairs;
    const auto&                       shapes = testing::game_shapes();
    world::World                      route(library, shapes.table, flight, settings);
    // With seven biomes, the last of the 42 crossings first occurs on seed 91.
    for (u64 seed = 1; seed <= 100; ++seed) {
        CAPTURE(seed);
        world::ObstacleTypes seen      = settings.presentations.known;
        usize                biome     = settings.starting_biome(seed);
        usize                crossings = 0;
        follow_blocks(route, seed, 200, [&](const world::Block& block) {
            REQUIRE(block.biome == biome);
            const auto& current = settings.biomes.at(biome);
            if (block.transition()) {
                CHECK(block.obstacle_count == 0);
                CHECK(block.segment == world::kNoSegment);
                pairs.emplace(biome, block.next_biome);
                biome = block.next_biome;
                ++crossings;
                return;
            }
            if (block.rank == 0) {
                return;
            }
            REQUIRE(block.segment != world::kNoSegment);
            const auto& segment = library[static_cast<world::SegmentIndex>(block.segment)];
            CAPTURE(segment.id);
            CHECK(segment.in_biome(current.segments));
            const auto unlocked = world::progress_at(settings.tiers, block.time).unlocked;
            CHECK((segment.types & ~unlocked) == 0);
            const auto fresh = segment.types & ~seen;
            if (fresh != 0) {
                REQUIRE(block.presents);
                CHECK(fresh == world::type_bit(*block.presents));
                CHECK(segment.difficulty <= settings.presentations.most_difficult);
                CHECK(segment.intensity != world::Intensity::Intense);
            } else {
                CHECK_FALSE(block.presents);
            }
            seen |= segment.types;
            if (block.rank == 1 && current.opening) {
                CHECK(block.segment == *current.opening);
                // Flagey starts with familiar kiosks and towers. Other openings
                // introduce a full-width crossing before any other new obstacle.
                const auto bridge = world::type_bit(world::ObstacleType::Skybridge);
                CHECK(fresh == (current.segments == "bruxelles" ? 0 : bridge));
            }
            for (const auto& piece : block.placed()) {
                CHECK(std::ranges::any_of(world::kPieceRoles, [&](const world::PieceRole& role) {
                    return piece.model == current.scene.pieces.*role.field;
                }));
            }
            for (usize i = 0; i < block.obstacle_count; ++i) {
                const auto& piece = block.pieces.at(block.obstacle_pieces.at(i));
                CHECK(shapes.table.find(piece.model, piece.variant) == block.obstacles.at(i).shape);
            }
        });
        CHECK(crossings >= 2);
        CHECK(seen == world::kAllObstacleTypes);
    }

    const auto count = settings.biomes.size();
    CHECK(pairs.size() == count * (count - 1));
}

namespace {

// Duck a quarter of a second before each overhead crossing of the middle
// lane. Use the actual row times, including the opening and junctions.
[[nodiscard]] std::vector<world::Decision> middle_ducks(world::World& route, Seconds duration) {
    std::vector<world::Decision> path;
    route.restart();
    follow_route(route, duration, [&](const world::Block& block) {
        for (usize i = block.junction_rows; i < block.row_count; ++i) {
            const Seconds time = block.time + block.row_time.at(i);
            if (block.rows.at(i)[1].thing == world::Thing::Skybridge && time <= duration) {
                path.push_back(
                    {static_cast<u32>(std::lround((time - 0.25) / kStep)), world::Move::Duck});
            }
        }
    });
    return path;
}

} // namespace

TEST_CASE("difficulty: the first rural power line requires one duck, then the center stays clear") {
    const auto           library = testing::game_library();
    sim::FlightSettings  flight;
    world::WorldSettings settings;
    REQUIRE(world::read_difficulty(testing::read_source_file("assets/world/difficulty.json"),
                                   "difficulty", flight, settings));
    settings.biomes = testing::playable_biomes(library);
    // Preserve this three-biome draw when more destinations join the manifest.
    REQUIRE(settings.biomes.size() >= 3);
    settings.biomes.resize(3);
    REQUIRE(settings.biomes.at(2).segments == "campagne");
    REQUIRE(settings.biomes.at(2).opening);
    REQUIRE(settings.biomes.at(2).opening == library.find("meadow-wire"));
    const auto&  shapes = testing::game_shapes();
    world::World route(library, shapes.table, flight, settings);
    route.reset(1, 0);
    REQUIRE(route.runway().model == asset_id("runway.campagne"));
    const auto                   until = route.planned_distance(14);
    const sim::CollisionSettings collision{.plane_box = shapes.plane_box};
    CHECK(world::replay(route, {}, until, collision).has_value());
    const auto path = middle_ducks(route, 14);
    REQUIRE(path.size() == 1);
    const auto problem = world::replay(route, path, until, collision);
    CHECK_MESSAGE(!problem, problem.value_or(""));
}

TEST_CASE("difficulty: the harbor's gantries and ramp can be flown without changing lanes") {
    const auto          library = testing::game_library();
    sim::FlightSettings flight;
    const auto          settings = testing::harbor_start(library, flight);
    REQUIRE(settings.biomes.at(1).opening);
    REQUIRE(settings.biomes.at(1).opening == library.find("harbor-mouth"));
    const auto&  shapes = testing::game_shapes();
    world::World route(library, shapes.table, flight, settings);
    // Reproduce the two gantries and the central ramp with actual flight.
    const std::array script{*library.find("harbor-mouth"), *library.find("quay-ascent")};
    route.reset_script(script, 0, 41);
    const auto path = middle_ducks(route, 23);
    REQUIRE(path.size() == 2);
    std::vector<Vec3d> trail;
    const auto         problem = world::replay(route, path, route.planned_distance(23),
                                               {.plane_box = shapes.plane_box}, &trail);
    REQUIRE_MESSAGE(!problem, problem.value_or(""));
    CHECK(std::ranges::any_of(
        trail, [&](const auto& point) { return point.y >= flight.lanes.upper_height - 0.1; }));
    route.set_known_types(world::kAllObstacleTypes);
    follow_blocks(route, 41, 45, [](const auto& block) { CHECK_FALSE(block.presents); });
}
