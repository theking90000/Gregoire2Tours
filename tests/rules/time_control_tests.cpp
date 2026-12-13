#include <g2t/core/fixed_step.hpp>
#include <g2t/core/time_control.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/world/world.hpp>

#include <doctest/doctest.h>
#include <support/world_data.hpp>

#include <array>
#include <utility>

using namespace g2t;

namespace {

struct Played {
    u64              tick = 0;
    rules::GameState state;
    sim::Flight      flight;
};

// The app's loop (app/main.cpp), on frames of `frame_time`, with `control`
// applied to the clock, until `ticks` steps; the same commands, timed on
// the game's clock.
Played play(const world::SegmentLibrary& library, TimeControl control, Seconds frame_time,
            u64 ticks) {
    const sim::FlightSettings flight;
    const auto&               shapes = testing::game_shapes();
    world::World              world(library, shapes.table, flight);
    // Without the take-off (C13 T3): its moves are the flight's.
    rules::Game          game(0x2a, flight, world, {.plane_box = shapes.plane_box},
                              {.invincible = true, .takeoff_time = 0.0});
    constexpr std::array kCommands = {
        sim::TimedCommand{.command = sim::Command::Action, .time = 0.5},
        sim::TimedCommand{.command = sim::Command::Left, .time = 2.0},
        sim::TimedCommand{.command = sim::Command::Up, .time = 3.1},
        sim::TimedCommand{.command = sim::Command::Right, .time = 4.0},
    };
    for (const sim::TimedCommand& command : kCommands) {
        REQUIRE(game.push(command));
    }
    FixedStepClock clock;
    u32            frames = 0;
    while (game.state().tick < ticks) {
        // Now and then, a pause stepped through frame by frame.
        if (++frames % 50 == 0) {
            control.toggle_pause();
        }
        if (control.paused()) {
            control.step_once();
        }
        const u32 steps = clock.advance(control.frame(frame_time));
        for (u32 i = 0; i < steps && game.state().tick < ticks; ++i) {
            game.step(clock.step());
        }
    }
    return {game.state().tick, game.state(), game.simulation().current().flight};
}

} // namespace

TEST_CASE("TimeControl: the same game at any speed (C19)") {
    const world::SegmentLibrary library = testing::game_library();
    constexpr u64               kTicks  = 480; // 8 s

    const TimeControl normal;
    TimeControl       slow;
    slow.slower();
    TimeControl slowest;
    slowest.slower();
    slowest.slower();

    const Played reference = play(library, normal, 1.0 / 60.0, kTicks);
    CHECK(reference.state.phase == rules::Phase::Flying);
    CHECK(reference.state.score.distance > 1000.0);
    for (const auto& [control, frame_time] : {
             std::pair{slow, 1.0 / 60.0},
             std::pair{slowest, 1.0 / 144.0},
             std::pair{normal, 1.0 / 30.0},
         }) {
        const Played played = play(library, control, frame_time, kTicks);
        CHECK(played.tick == reference.tick);
        CHECK(played.state.phase == reference.state.phase);
        CHECK(played.state.score.distance == reference.state.score.distance);
        CHECK(played.flight.distance == reference.flight.distance);
        CHECK(played.flight.x == reference.flight.x);
        CHECK(played.flight.y == reference.flight.y);
    }
}
