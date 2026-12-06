#include <g2t/core/fixed_step.hpp>
#include <g2t/sim/simulation.hpp>

#include <doctest/doctest.h>

using namespace g2t;

TEST_CASE("Simulation keeps the previous state for interpolation") {
    sim::Simulation simulation(42);
    simulation.step(kStep);
    simulation.step(kStep);

    CHECK(simulation.previous().tick == 1);
    CHECK(simulation.current().tick == 2);
    CHECK(simulation.current().time == doctest::Approx(2 * kStep));
}

TEST_CASE("Simulation is deterministic for a given seed") {
    sim::Simulation a(7);
    sim::Simulation b(7);
    for (int i = 0; i < 600; ++i) {
        a.step(kStep);
        b.step(kStep);
    }
    CHECK(a.current().tick == b.current().tick);
    CHECK(a.current().time == b.current().time);
}
