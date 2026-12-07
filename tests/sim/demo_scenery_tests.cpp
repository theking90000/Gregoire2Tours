#include <g2t/sim/demo_scenery.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace g2t;
using sim::DemoKind;
using sim::DemoObject;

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
        if (object.obstacle.is_valid()) {
            ++obstacles;
            const f64 row = object.position.z / spacing;
            CHECK(row == doctest::Approx(std::round(row)));
            CHECK(object.obstacle.value == static_cast<u32>(std::lround(row)));
            // In a lane, or a crane beside the grid with its jib over it.
            CHECK((in_grid || object.kind == DemoKind::Crane));
        } else {
            CHECK_FALSE(in_grid);
        }
    }
    // Rows 1 to 9 (none at the start line), but none on the test ramp.
    CHECK(obstacles >= 7);
    CHECK(obstacles <= 9);
}

TEST_CASE("demo test ramp: a slope up to a roof, then a drop, in one lane per period") {
    const sim::DemoGround ground;
    for (const i64 index : {0, 1, 2, 50, 1000}) {
        CAPTURE(index);
        const sim::DemoRamp ramp = sim::demo_ramp(index);
        CHECK(ramp.lane >= 0);
        CHECK(ramp.lane < sim::kLaneCount);
        CHECK(ramp.start >= static_cast<f64>(index) * sim::kDemoRampPeriod);
        CHECK(ramp.end < static_cast<f64>(index + 1) * sim::kDemoRampPeriod);
        // Continuous along the slope, flat on the roof, nothing elsewhere.
        CHECK(ground.surface(ramp.lane, ramp.start - 1.0) == 0.0f);
        CHECK(ground.surface(ramp.lane, ramp.start + 1.0) < 0.5f);
        const f64 middle = 0.5 * (ramp.start + ramp.roof_start);
        CHECK(ground.surface(ramp.lane, middle) == doctest::Approx(0.5f * sim::kDemoRoofHeight));
        CHECK(ground.surface(ramp.lane, ramp.end - 1.0) == sim::kDemoRoofHeight);
        CHECK(ground.surface(ramp.lane, ramp.end + 1.0) == 0.0f);
        CHECK(ground.surface((ramp.lane + 1) % sim::kLaneCount, middle) == 0.0f);
        // No obstacle on it.
        sim::for_each_demo_object(ramp.start - 60.0, ramp.end + 60.0, [&](const DemoObject& o) {
            const bool in_grid = std::abs(o.position.x) < 1.5 * sim::kLanes.lane_spacing;
            if (in_grid && o.position.z > ramp.start - 50.0 && o.position.z < ramp.end + 50.0) {
                CHECK(std::abs(o.position.x - sim::lane_x(ramp.lane)) > 1.0);
            }
        });
    }
    usize count = 0;
    sim::for_each_demo_ramp(0.0, 3.0 * sim::kDemoRampPeriod,
                            [&](const sim::DemoRamp&) { ++count; });
    CHECK(count == 3);
}

TEST_CASE("demo scenery: visiting never allocates") {
    usize       count  = 0;
    const usize before = g2t::testing::allocation_count();
    sim::for_each_demo_object(5000.0, 6200.0, [&](const DemoObject&) { ++count; });
    CHECK(g2t::testing::allocation_count() == before);
    CHECK(count > 0);
}

TEST_CASE("demo scenery: narrower lanes bring the obstacles and the streets closer") {
    const sim::Lanes narrow{.lane_spacing = 40.0f};
    f64              widest_obstacle = 0.0;
    f64              nearest_street  = 1e9;
    sim::for_each_demo_object(
        0.0, 3000.0,
        [&](const DemoObject& object) {
            const f64 x = std::abs(object.position.x);
            if (object.obstacle.is_valid()) {
                if (object.kind != DemoKind::Crane) { // the crane stands beside the grid
                    widest_obstacle = std::max(widest_obstacle, x);
                }
            } else {
                nearest_street = std::min(nearest_street, x);
            }
        },
        narrow);
    CHECK(widest_obstacle == doctest::Approx(40.0)); // the outer lanes' centres
    CHECK(nearest_street > 1.5 * narrow.lane_spacing);
    CHECK(nearest_street < 1.5 * sim::kLanes.lane_spacing); // closer than with the default
}
