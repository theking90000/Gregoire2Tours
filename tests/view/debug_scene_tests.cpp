#include <g2t/sim/simulation.hpp>
#include <g2t/view/debug_scene.hpp>
#include <g2t/world/world.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/world_data.hpp>

#include <algorithm>
#include <string_view>

using namespace g2t;

namespace {

[[nodiscard]] usize lines_of(const gfx::LineList& lines, u32 rgb) {
    const std::array<u8, 4> color{
        static_cast<u8>((rgb >> 16u) & 0xFFu),
        static_cast<u8>((rgb >> 8u) & 0xFFu),
        static_cast<u8>(rgb & 0xFFu),
        255,
    };
    return static_cast<usize>(std::ranges::count_if(
               lines.vertices(), [&](const gfx::LineVertex& end) { return end.color == color; })) /
           2;
}

// A world of gates (towers in the side lanes), the plane at its start, a
// camera behind it looking ahead.
struct Fixture {
    world::SegmentLibrary library =
        testing::test_library({{"gate", "+0.9  ## .. ##", "calm", "normal", 2, "gate"}});
    sim::FlightSettings flight;
    world::World        world{library, testing::game_shapes().table, flight};
    sim::Simulation     simulation{
        1, flight, 0.0, world.environment(), {.plane_box = testing::game_shapes().plane_box}};
    view::CameraRig rig{
        .eye = {0.0, 40.0, -75.0},
        .camera =
            {
                .forward = normalize(Vec3{0.0f, -0.15f, 1.0f}),
                .aspect  = 16.0f / 9.0f,
                .z_far   = 1400.0f,
            },
    };

    Fixture() { world.reset(1, 0.0); }
};

} // namespace

TEST_CASE("debug layers are read from a comma-separated list") {
    const view::DebugLayers all =
        view::parse_debug_layers("segments,collision,lanes").value_or(view::DebugLayers{});
    CHECK((all.collision && all.lanes && all.segments));
    const view::DebugLayers one =
        view::parse_debug_layers("lanes").value_or(view::DebugLayers{.collision = true});
    CHECK((!one.collision && one.lanes && !one.segments));
    CHECK_FALSE(view::parse_debug_layers("lanes,boxes"));
    const auto none = view::parse_debug_layers("");
    REQUIRE(none.has_value());
    CHECK_FALSE(none.value_or(view::DebugLayers{.lanes = true}).any());
}

TEST_CASE("the debug scene draws nothing when every layer is off") {
    const Fixture    fixture;
    view::DebugScene debug;
    debug.build({}, fixture.simulation, {}, fixture.world, fixture.rig, ClipDepth::ZeroToOne);
    CHECK(debug.lines().lines() == 0);
    CHECK(debug.labels().empty());
}

TEST_CASE("the collision layer draws the plane's box and the obstacles' boxes, nothing else") {
    const Fixture    fixture;
    view::DebugScene debug;
    debug.build({.collision = true}, fixture.simulation, {}, fixture.world, fixture.rig,
                ClipDepth::ZeroToOne);
    CHECK(lines_of(debug.lines(), view::debug_colors::kPlane) == 12);
    const usize obstacles = lines_of(debug.lines(), view::debug_colors::kObstacle);
    CHECK(obstacles > 0);
    CHECK(obstacles % 12 == 0);
    CHECK(debug.lines().lines() == 12 + obstacles);
    CHECK(debug.labels().empty());
    // The plane's box sits around the plane: the eye is 75 m behind it.
    const gfx::LineVertex first = debug.lines().vertices()[0];
    CHECK(first.position.z > 75.0f - 30.0f);
    CHECK(first.position.z < 75.0f + 30.0f);
}

TEST_CASE("the lanes layer draws the edges and the riding height over the ground") {
    const Fixture    fixture;
    view::DebugScene debug;
    debug.build({.lanes = true}, fixture.simulation, {}, fixture.world, fixture.rig,
                ClipDepth::ZeroToOne);
    CHECK(lines_of(debug.lines(), view::debug_colors::kLaneEdge) >= 4);
    CHECK(lines_of(debug.lines(), view::debug_colors::kRiding) > 100);
    CHECK(lines_of(debug.lines(), view::debug_colors::kObstacle) == 0);
}

TEST_CASE("the segments layer marks the segments' starts and names them on the screen") {
    const Fixture    fixture;
    view::DebugScene debug;
    debug.build({.segments = true}, fixture.simulation, {}, fixture.world, fixture.rig,
                ClipDepth::ZeroToOne);
    CHECK(lines_of(debug.lines(), view::debug_colors::kSegmentStart) >= 4);
    REQUIRE_FALSE(debug.labels().empty());
    const bool named = std::ranges::any_of(debug.labels(), [](const view::ScreenText& label) {
        return label.text == std::string_view{"gate base d2"};
    });
    CHECK(named);
    for (const view::ScreenText& label : debug.labels()) {
        CHECK(label.position.x >= 0.0f);
        CHECK(label.position.x <= 1.0f);
        CHECK(label.position.y >= 0.0f);
        CHECK(label.position.y <= 1.0f);
    }
}

TEST_CASE("building the debug scene does not allocate") {
    const Fixture    fixture;
    view::DebugScene debug;
    const usize      before = testing::allocation_count();
    debug.build({.collision = true, .lanes = true, .segments = true}, fixture.simulation, {},
                fixture.world, fixture.rig, ClipDepth::ZeroToOne);
    CHECK(testing::allocation_count() == before);
    CHECK(debug.lines().dropped() == 0);
}
