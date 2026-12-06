#include <g2t/core/fixed_step.hpp>
#include <g2t/sim/grid_demo.hpp>
#include <g2t/sim/simulation.hpp>

#include <doctest/doctest.h>

using namespace g2t;
using sim::Command;

namespace {

// Applies `command` at the start of the next step and runs that step.
void play(sim::Simulation& simulation, Command command) {
    REQUIRE(simulation.push({.command = command, .time = simulation.current().time}));
    simulation.step(kStep);
}

} // namespace

TEST_CASE("the grid square starts in the middle cell") {
    const sim::GridDemo grid;
    CHECK(grid.column == 0);
    CHECK(grid.row == 0);
}

TEST_CASE("one command moves the square by one cell, y up") {
    struct Move {
        Command command = Command::Pause;
        i32     column  = 0;
        i32     row     = 0;
    };
    constexpr Move kMoves[] = {
        {.command = Command::Left, .column = -1, .row = 0},
        {.command = Command::Right, .column = 1, .row = 0},
        {.command = Command::Up, .column = 0, .row = 1},
        {.command = Command::Down, .column = 0, .row = -1},
    };
    for (const auto& move : kMoves) {
        sim::GridDemo grid;
        CHECK(grid.apply(move.command));
        CHECK(grid.column == move.column);
        CHECK(grid.row == move.row);
    }
}

TEST_CASE("the square stops at the edges, without wrapping round") {
    sim::GridDemo grid;
    CHECK(grid.apply(Command::Right));
    CHECK_FALSE(grid.apply(Command::Right));
    CHECK_FALSE(grid.apply(Command::Right));
    CHECK(grid.column == 1);

    CHECK(grid.apply(Command::Down));
    CHECK_FALSE(grid.apply(Command::Down));
    CHECK(grid.row == -1);

    CHECK(grid.apply(Command::Left));
    CHECK(grid.apply(Command::Left));
    CHECK_FALSE(grid.apply(Command::Left));
    CHECK(grid.column == -1);

    CHECK(grid.apply(Command::Up));
    CHECK(grid.apply(Command::Up));
    CHECK_FALSE(grid.apply(Command::Up));
    CHECK(grid.row == 1);
}

TEST_CASE("Pause does not move the square") {
    sim::GridDemo grid;
    CHECK_FALSE(grid.apply(Command::Pause));
    CHECK(grid.column == 0);
    CHECK(grid.row == 0);
}

TEST_CASE("the simulation moves the square with the commands it receives") {
    sim::Simulation simulation(3);
    play(simulation, Command::Up);
    play(simulation, Command::Left);
    CHECK(simulation.current().grid.column == -1);
    CHECK(simulation.current().grid.row == 1);
    CHECK(simulation.previous().grid.column == 0); // for interpolation
}

TEST_CASE("a pause freezes the game, the next direction resumes it without moving") {
    sim::Simulation simulation(3);
    for (int i = 0; i < 30; ++i) {
        simulation.step(kStep);
    }
    play(simulation, Command::Pause);
    CHECK(simulation.current().paused);
    const sim::State frozen = simulation.current();

    for (int i = 0; i < 60; ++i) {
        simulation.step(kStep);
    }
    const sim::State& still = simulation.current();
    CHECK(still.tick == frozen.tick + 60);      // the clock kept running
    CHECK(still.play_time == frozen.play_time); // the game did not
    CHECK(still.lab.smooth_follower == frozen.lab.smooth_follower);
    CHECK(still.lab.sequence_position == frozen.lab.sequence_position);

    play(simulation, Command::Right); // ignored as a move: it resumes
    const sim::State& resumed = simulation.current();
    CHECK_FALSE(resumed.paused);
    CHECK(resumed.grid.column == 0);
    CHECK(resumed.play_time == doctest::Approx(frozen.play_time + kStep));

    play(simulation, Command::Right);
    CHECK(simulation.current().grid.column == 1);
    CHECK(simulation.current().play_time > frozen.play_time);
}

TEST_CASE("Pause while paused stays paused, so a focus loss never resumes") {
    sim::Simulation simulation(3);
    play(simulation, Command::Pause);
    play(simulation, Command::Pause);
    CHECK(simulation.current().paused);
    play(simulation, Command::Down);
    CHECK_FALSE(simulation.current().paused);
    CHECK(simulation.current().grid.row == 0);
}
