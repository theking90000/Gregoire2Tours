// The difficulty (C09): a game started late in its progression, the
// obstacle types read from the grids.

#include <g2t/core/fixed_step.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/sim/simulation.hpp>
#include <g2t/world/world.hpp>

#include <doctest/doctest.h>
#include <support/world_data.hpp>

#include <cmath>

using namespace g2t;

namespace {

constexpr sim::FlightSettings kFlight{};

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
    CHECK(start.speed == doctest::Approx(kFlight.top_speed));

    // The world plans its rows at that speed: one second is 275 m.
    CHECK(world.planned_distance(1.0) == doctest::Approx(275.0).epsilon(1e-4));
    // Past 3 km into the game, every difficulty is allowed from the start.
    usize segments = 0;
    world.for_each_block([&](const world::Block& block) {
        if (block.rank > 0) {
            CHECK(block.hardest == 5);
            ++segments;
        }
    });
    CHECK(segments > 0);

    REQUIRE(game.push({.command = sim::Command::Action, .time = 0.0}));
    for (int i = 0; i < 120; ++i) {
        game.step(kStep);
    }
    const sim::Flight& flown = game.simulation().current().flight;
    CHECK(flown.flying_time == doctest::Approx(182.0).epsilon(1e-3));
    CHECK(flown.distance == doctest::Approx(world.planned_distance(2.0)).epsilon(1e-3));

    // Without it, a game starts at the start speed, at the first tier.
    world::World first(library, shapes.table, kFlight);
    first.reset(3, 0.0);
    CHECK(first.planned_distance(1.0) == doctest::Approx(150.0).epsilon(1e-2));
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
    CHECK(types(0) == (world::type_bit(ObstacleType::Tower) | world::type_bit(ObstacleType::Mast)));
    CHECK(types(1) ==
          (world::type_bit(ObstacleType::Roof) | world::type_bit(ObstacleType::WaterTank) |
           world::type_bit(ObstacleType::Helicopter) |
           world::type_bit(ObstacleType::LoadedHelicopter)));
    CHECK(types(2) ==
          (world::type_bit(ObstacleType::Roof) | world::type_bit(ObstacleType::Stairs)));
    CHECK(types(3) ==
          (world::type_bit(ObstacleType::Crane) | world::type_bit(ObstacleType::Skybridge) |
           world::type_bit(ObstacleType::LowScaffold) |
           world::type_bit(ObstacleType::HighScaffold)));
    CHECK(world::name(ObstacleType::LoadedHelicopter) == "loaded-helicopter");
}
