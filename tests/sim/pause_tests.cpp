#include <g2t/core/fixed_step.hpp>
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

TEST_CASE("the simulation moves the plane with the commands it receives") {
    sim::Simulation simulation(3);
    play(simulation, Command::Up);
    play(simulation, Command::Left);
    CHECK(simulation.current().flight.lane == 0);
    CHECK(simulation.current().flight.hop == sim::Hop::Air);
    CHECK(simulation.previous().flight.lane == 1); // for interpolation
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
    CHECK(still.flight.distance == frozen.flight.distance);

    play(simulation, Command::Right); // ignored as a move: it resumes
    const sim::State& resumed = simulation.current();
    CHECK_FALSE(resumed.paused);
    CHECK(resumed.flight.lane == 1);
    CHECK(resumed.play_time == doctest::Approx(frozen.play_time + kStep));

    play(simulation, Command::Right);
    CHECK(simulation.current().flight.lane == 2);
    CHECK(simulation.current().play_time > frozen.play_time);
}

TEST_CASE("Pause while paused stays paused, so a focus loss never resumes") {
    sim::Simulation simulation(3);
    play(simulation, Command::Pause);
    play(simulation, Command::Pause);
    CHECK(simulation.current().paused);
    play(simulation, Command::Down);
    CHECK_FALSE(simulation.current().paused);
    CHECK(simulation.current().flight.hop == sim::Hop::None);
}

TEST_CASE("Resume ends a pause and does nothing else (C12)") {
    sim::Simulation simulation(3);
    play(simulation, Command::Resume); // not paused: nothing happens
    CHECK_FALSE(simulation.current().paused);
    CHECK(simulation.current().flight.lane == 1);

    play(simulation, Command::Pause);
    const Seconds frozen = simulation.current().play_time;
    play(simulation, Command::Resume);
    CHECK_FALSE(simulation.current().paused);
    CHECK(simulation.current().flight.lane == 1);
    CHECK(simulation.current().flight.hop == sim::Hop::None);
    CHECK(simulation.current().play_time == doctest::Approx(frozen + kStep));
}
