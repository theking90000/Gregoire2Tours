#include <g2t/core/fixed_step.hpp>
#include <g2t/sim/demo_flight.hpp>
#include <g2t/sim/simulation.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

#include <vector>

using namespace g2t;
using sim::Command;
using sim::DemoKind;
using sim::DemoObject;

TEST_CASE("demo flight: the plane starts in the middle cell and moves one cell per command") {
    sim::DemoFlight flight;
    CHECK(flight.lane == 1);
    CHECK(flight.altitude == 1);
    CHECK(flight.apply(Command::Left));
    CHECK(flight.lane == 0);
    CHECK_FALSE(flight.apply(Command::Left)); // the edge
    CHECK(flight.apply(Command::Up));
    CHECK_FALSE(flight.apply(Command::Up));
    CHECK(flight.altitude == 2);
    CHECK(flight.apply(Command::Right));
    CHECK(flight.apply(Command::Right));
    CHECK(flight.lane == 2);
    CHECK_FALSE(flight.apply(Command::Pause));

    // Lane 2 is on the right, seen from behind: -x.
    CHECK(flight.cell_centre().x == doctest::Approx(-56.0));
    CHECK(flight.cell_centre().y == doctest::Approx(50.0));
}

TEST_CASE("demo flight: the simulation flies it forward, except during a pause") {
    sim::Simulation simulation(1);
    for (int i = 0; i < 60; ++i) {
        simulation.step(kStep);
    }
    CHECK(simulation.current().flight.distance == doctest::Approx(sim::DemoFlight::kSpeed));

    REQUIRE(simulation.push({.command = Command::Pause, .time = simulation.current().time}));
    simulation.step(kStep);
    const f64 paused_at = simulation.current().flight.distance;
    simulation.step(kStep);
    CHECK(simulation.current().flight.distance == paused_at);

    // Resuming does not move; the next command does.
    REQUIRE(simulation.push({.command = Command::Down, .time = simulation.current().time}));
    simulation.step(kStep);
    CHECK(simulation.current().flight.altitude == 1);
    REQUIRE(simulation.push({.command = Command::Down, .time = simulation.current().time}));
    simulation.step(kStep);
    CHECK(simulation.current().flight.altitude == 0);
}

namespace {

std::vector<DemoObject> objects_between(f64 from, f64 to) {
    std::vector<DemoObject> objects;
    sim::for_each_demo_object(from, to, [&](const DemoObject& o) { objects.push_back(o); });
    return objects;
}

} // namespace

TEST_CASE("demo scenery: the same blocks every time, objects inside their block") {
    const auto first  = objects_between(0.0, 1200.0);
    const auto second = objects_between(0.0, 1200.0);
    REQUIRE(first.size() == second.size());
    CHECK(first.size() > 300); // "hundreds of objects"
    for (usize i = 0; i < first.size(); ++i) {
        CHECK(first[i].kind == second[i].kind);
        CHECK(first[i].position == second[i].position);
    }
    for (const DemoObject& object : first) {
        CHECK(object.position.z >= 0.0);
        CHECK(object.position.z < 1200.0 + sim::kDemoBlockLength);
    }
    // Far from the origin too (the pattern only depends on the block).
    CHECK(objects_between(100'000.0, 100'300.0).size() > 50);
}

TEST_CASE(
    "demo scenery: an obstacle in a cell every obstacle spacing, the streets beside the grid") {
    const f64 spacing   = sim::kLanes.obstacle_spacing;
    u32       obstacles = 0;
    for (const DemoObject& object : objects_between(0.0, 10.0 * spacing - 1.0)) {
        const bool in_grid = std::abs(object.position.x) < 1.5 * sim::kLanes.lane_spacing;
        if (in_grid) {
            ++obstacles;
            const f64 row = object.position.z / spacing;
            CHECK(row == doctest::Approx(std::round(row)));
        } else {
            CHECK(object.kind != DemoKind::Crane);
        }
    }
    CHECK(obstacles == 9); // rows 1 to 9 (none at the start line)
}

TEST_CASE("demo scenery: visiting never allocates") {
    usize       count  = 0;
    const usize before = g2t::testing::allocation_count();
    sim::for_each_demo_object(5000.0, 6200.0, [&](const DemoObject&) { ++count; });
    CHECK(g2t::testing::allocation_count() == before);
    CHECK(count > 0);
}
