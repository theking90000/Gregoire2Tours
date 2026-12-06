#include <g2t/sim/lanes.hpp>

#include <doctest/doctest.h>

using namespace g2t;

// The values of tools/assets/lanes.mjs (also checked by lanes.test.mjs).
static_assert(sim::lane_x(0) == 56.0f && sim::lane_x(1) == 0.0f && sim::lane_x(2) == -56.0f);
static_assert(sim::altitude_y(0) == 14.0f && sim::altitude_y(2) == 50.0f);

TEST_CASE("lanes: other dimensions move the grid") {
    const sim::Lanes wide{.lane_spacing = 80.0f};
    CHECK(sim::lane_x(0, wide) == 80.0f);
    CHECK(sim::altitude_y(1, wide) == 32.0f);
}
