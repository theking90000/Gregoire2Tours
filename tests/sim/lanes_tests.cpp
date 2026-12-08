#include <g2t/sim/flight.hpp>
#include <g2t/sim/lanes.hpp>

#include <doctest/doctest.h>

using namespace g2t;

// The values of tools/assets/lanes.mjs (also checked by lanes.test.mjs).
static_assert(sim::lane_x(0) == 46.0f && sim::lane_x(1) == 0.0f && sim::lane_x(2) == -46.0f);
static_assert(sim::kLanes.ground_height == 18.0f && sim::kLanes.upper_height == 62.0f);
// The flight takes its heights from the grid.
static_assert(sim::FlightSettings{}.lanes.jump_height == sim::kLanes.jump_height);

TEST_CASE("lanes: other dimensions move the grid") {
    const sim::Lanes wide{.lane_spacing = 80.0f};
    CHECK(sim::lane_x(0, wide) == 80.0f);
    CHECK(sim::lane_x(2, wide) == -80.0f);
}
