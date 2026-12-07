// C01, decision 7: the plane flies tens of kilometres, and an f32 world
// position at 100 km only has steps of 7.8 mm (62.5 mm at 1000 km): drawn
// that way, the picture would shake. Everything the GPU receives is placed
// relative to the camera (Vec3d, relative_to). These tests follow the chain
// the view uses (simulation → interpolation → runner camera → offsets for the
// GPU) far from the origin, and check it stays as precise as at the origin.

#include <g2t/anim/interpolate.hpp>
#include <g2t/core/fixed_step.hpp>
#include <g2t/core/math.hpp>
#include <g2t/sim/demo_scenery.hpp>
#include <g2t/sim/lanes.hpp>
#include <g2t/sim/simulation.hpp>
#include <g2t/view/runner_camera.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

#include <algorithm>
#include <cmath>

using namespace g2t;
using testing::near;

namespace {

constexpr f32 kFogEnd = 1400.0f;
constexpr f32 kAspect = 16.0f / 9.0f;

// Sub-millimetre: what "no visible shake" means here, with a wide margin
// (a pixel at 100 m is several centimetres).
constexpr f64 kMaxError = 1e-4; // 0.1 mm

constexpr f64 kDistances[] = {0.0, 10'000.0, 100'000.0, 1'000'000.0};

// How far `drawn` (an f32 offset, as sent to the GPU) is from the exact
// offset, computed in double precision.
[[nodiscard]] f64 error(Vec3 drawn, Vec3d exact) noexcept {
    const Vec3d d = to_vec3d(drawn) - exact;
    return std::sqrt((d.x * d.x) + (d.y * d.y) + (d.z * d.z));
}

// The runner camera of a plane that has stopped at `plane`.
[[nodiscard]] view::CameraRig camera_for(Vec3d plane) noexcept {
    const Vec2 anchor = view::runner_anchor({static_cast<f32>(plane.x), static_cast<f32>(plane.y)},
                                            static_cast<f32>(plane.y), kAspect);
    return view::runner_camera(plane.z, anchor, 0.0f, kAspect, kUnitRect, kFogEnd, sim::kLanes);
}

// What rendering in f32 world coordinates would send instead: the error
// these tests guard against.
[[nodiscard]] Vec3 naive_offset(Vec3d point, Vec3d eye) noexcept {
    return to_vec3(point) - to_vec3(eye);
}

} // namespace

TEST_CASE("long distances: the plane, the camera and the scenery are as precise at 1000 km as "
          "at the origin") {
    for (const f64 start : kDistances) {
        CAPTURE(start);
        // Mid-glide between two cells: no round numbers.
        const Vec3d plane{
            sim::lane_x(2) * 0.73,
            sim::kLanes.ground_height + 2.345,
            start + 12.3456,
        };
        const Vec3d near_origin{plane.x, plane.y, plane.z - start};
        const auto  rig  = camera_for(plane);
        const auto  rig0 = camera_for(near_origin);

        // The same camera, the same plane on the screen.
        CHECK(near(rig.camera.forward, rig0.camera.forward, 1e-6f));
        CHECK(rig.camera.fov_y == rig0.camera.fov_y);
        CHECK(near(rig.camera.lens_shift, rig0.camera.lens_shift, 1e-6f));
        CHECK(error(relative_to(plane, rig.eye), plane - rig.eye) <= kMaxError);
        CHECK(near(relative_to(plane, rig.eye), relative_to(near_origin, rig0.eye), 1e-4f));

        // Everything the demo draws, from behind the camera to the fog's end.
        f64   worst       = 0.0;
        f64   worst_naive = 0.0;
        usize count       = 0;
        sim::for_each_demo_object(
            start - 150.0, start + kFogEnd, [&](const sim::DemoObject& object) {
                const Vec3d exact = object.position - rig.eye;
                worst = std::max(worst, error(relative_to(object.position, rig.eye), exact));
                worst_naive =
                    std::max(worst_naive, error(naive_offset(object.position, rig.eye), exact));
                ++count;
            });
        CHECK(count > 300);
        CHECK(worst <= kMaxError);
        // The test would see the shake: in f32 world coordinates, millimetres
        // off from 100 km on.
        if (start >= 100'000.0) {
            CHECK(worst_naive > 1e-3);
        }
    }
}

TEST_CASE("long distances: from frame to frame, the scenery moves smoothly, without jumps") {
    // Frames that do not line up with the simulation's steps (75 Hz against
    // 60 Hz): the view interpolates between the last two states, as in game.
    constexpr Seconds kFrameTime = 1.0 / 75.0;
    // A constant speed, so that every frame moves by the same amount.
    constexpr sim::FlightSettings kSettings{.start_speed = 70.0f, .top_speed = 70.0f};
    constexpr f64                 kExpected = 70.0 * kFrameTime; // per frame
    constexpr u32                 kFrames   = 240;

    for (const f64 start : kDistances) {
        CAPTURE(start);
        sim::Simulation simulation(1, kSettings, start);
        FixedStepClock  clock;

        // A building ahead, standing still while the camera flies past it.
        Vec3d building{};
        bool  found = false;
        sim::for_each_demo_object(start + 600.0, start + 630.0, [&](const sim::DemoObject& object) {
            building = found ? building : object.position;
            found    = true;
        });
        REQUIRE(found);

        f64  worst_jump       = 0.0;
        f64  worst_naive_jump = 0.0;
        f64  worst_plane      = 0.0;
        Vec3 last{};
        Vec3 last_naive{};
        Vec3 first_plane{};
        for (u32 frame = 0; frame < kFrames; ++frame) {
            const u32 steps = clock.advance(kFrameTime);
            for (u32 i = 0; i < steps; ++i) {
                simulation.step(clock.step());
            }
            const anim::StateBlend blend{clock.alpha()};
            const f64              distance =
                blend(simulation.previous().flight.distance, simulation.current().flight.distance);
            const Vec3d plane{sim::lane_x(1), sim::kLanes.upper_height, distance};
            const auto  rig = camera_for(plane);

            const Vec3 drawn       = relative_to(building, rig.eye);
            const Vec3 drawn_naive = naive_offset(building, rig.eye);
            const Vec3 plane_drawn = relative_to(plane, rig.eye);
            if (frame == 0) {
                first_plane = plane_drawn;
            }
            // The first frames start the interpolation (one step behind).
            if (frame >= 3) {
                worst_jump = std::max(worst_jump, error(drawn - last, {0.0, 0.0, -kExpected}));
                worst_naive_jump = std::max(
                    worst_naive_jump, error(drawn_naive - last_naive, {0.0, 0.0, -kExpected}));
                worst_plane = std::max(worst_plane, error(plane_drawn, to_vec3d(first_plane)));
            }
            last       = drawn;
            last_naive = drawn_naive;
        }
        // The building comes closer by the same amount every frame, and the
        // plane stays still in front of the camera.
        CHECK(worst_jump <= kMaxError);
        CHECK(worst_plane <= kMaxError);
        if (start >= 100'000.0) {
            CHECK(worst_naive_jump > 1e-3);
        }
    }
}

TEST_CASE("long distances: the demo's scenery keeps its pattern far from the origin") {
    for (const f64 start : kDistances) {
        CAPTURE(start);
        usize count = 0;
        sim::for_each_demo_object(start, start + 300.0, [&](const sim::DemoObject& object) {
            // Each object inside its block, at the place the pattern gives it.
            const f64 block = std::floor(object.position.z / sim::kDemoBlockLength);
            const f64 along = object.position.z - (block * sim::kDemoBlockLength);
            CHECK(along >= 0.0);
            CHECK(along < sim::kDemoBlockLength);
            CHECK(std::abs(object.position.x) < 400.0);
            ++count;
        });
        CHECK(count > 50);
    }
}
