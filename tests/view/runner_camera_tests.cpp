#include <g2t/sim/lanes.hpp>
#include <g2t/view/runner_camera.hpp>

#include <doctest/doctest.h>

#include <cmath>

using namespace g2t;

namespace {

// Where a world point lands on the screen, normalized like the safe area
// (origin top-left, y down).
Vec2 on_screen(const view::CameraRig& rig, Vec3d point) {
    const Mat4 vp   = rig.camera.view_projection(ClipDepth::ZeroToOne);
    const Vec3 p    = relative_to(point, rig.eye);
    const Vec4 clip = vp * Vec4{p.x, p.y, p.z, 1.0f};
    return {((clip.x / clip.w) + 1.0f) * 0.5f, (1.0f - (clip.y / clip.w)) * 0.5f};
}

constexpr Rect kPhoneSafe{.min = {0.0f, 0.06f}, .max = {1.0f, 0.96f}}; // notch and home bar
constexpr f32  kFogEnd = 1400.0f;

struct Screen {
    f32  aspect;
    Rect safe;
};

constexpr Screen kScreens[] = {
    {16.0f / 9.0f, kUnitRect},
    {0.46f, kPhoneSafe},
    {2.16f, {.min = {0.05f, 0.0f}, .max = {0.95f, 1.0f}}},
};

// The camera of a plane that has stopped in a cell.
view::CameraRig settled(i32 lane, i32 altitude, f64 distance, const Screen& screen,
                        const sim::Lanes& lanes = sim::kLanes, f32 speed_factor = 0.0f) {
    const Vec2 plane{sim::lane_x(lane, lanes), sim::altitude_y(altitude, lanes)};
    return view::runner_camera(distance, view::runner_anchor(plane, lanes), speed_factor,
                               screen.aspect, screen.safe, kFogEnd, lanes);
}

} // namespace

TEST_CASE("runner camera: the plane in view, the three lanes visible ahead") {
    const view::RunnerCameraSettings settings;
    for (const f32 spacing : {56.0f, 46.0f, 40.0f}) {
        const sim::Lanes lanes{.lane_spacing = spacing};
        for (const Screen& screen : kScreens) {
            CAPTURE(spacing);
            CAPTURE(screen.aspect);
            for (const i32 lane : {0, 1, 2}) {
                for (const i32 altitude : {0, 1, 2}) {
                    const f64   distance = 50'000.0;
                    const Vec3d plane{
                        sim::lane_x(lane, lanes),
                        sim::altitude_y(altitude, lanes),
                        distance,
                    };
                    const auto rig = settled(lane, altitude, distance, screen, lanes);
                    CHECK(rig.eye.z < plane.z);
                    // The plane and its wingtips.
                    const f32 wing = settings.plane_half_width;
                    CHECK(screen.safe.contains(on_screen(rig, plane)));
                    CHECK(screen.safe.contains(on_screen(rig, plane + Vec3{wing, 0.0f, 0.0f})));
                    CHECK(screen.safe.contains(on_screen(rig, plane + Vec3{-wing, 0.0f, 0.0f})));

                    // The three lanes and a little of the streets, ahead
                    // (C01's rule), on the ground and at the plane's height.
                    const f64 edge  = (1.5 * spacing) + 16.0;
                    const f64 ahead = plane.z + 500.0;
                    for (const f64 x : {edge, -edge}) {
                        for (const f64 y : {0.0, plane.y}) {
                            CHECK(screen.safe.contains(on_screen(rig, {x, y, ahead})));
                        }
                    }
                }
            }
        }
    }
}

TEST_CASE("runner camera: lower and closer than C01's, behind the plane, looking ahead") {
    const Screen landscape = kScreens[0];
    const auto   rig       = settled(1, 1, 0.0, landscape);
    const Vec3d  plane{0.0, sim::altitude_y(1), 0.0};
    const Vec3   offset = relative_to(rig.eye, plane);
    CHECK(offset.z < -40.0f);
    CHECK(offset.z > -120.0f); // C01: 120 m behind
    CHECK(offset.y > 0.0f);
    CHECK(offset.y < 30.0f); // C01: 30 m above
    CHECK(offset.x == doctest::Approx(0.0f));
    CHECK(rig.camera.forward.z > 0.99f); // straight ahead, slightly down
    CHECK(rig.camera.forward.y < 0.0f);
}

TEST_CASE("runner camera: the plane sits low in the safe area, in the middle") {
    const view::RunnerCameraSettings settings;
    for (const Screen& screen : kScreens) {
        CAPTURE(screen.aspect);
        const Vec3d plane{0.0, sim::altitude_y(1), 1000.0};
        const Vec2  point = on_screen(settled(1, 1, plane.z, screen), plane);
        const Vec2  in_safe{
            inverse_lerp(screen.safe.min.x, screen.safe.max.x, point.x),
            inverse_lerp(screen.safe.min.y, screen.safe.max.y, point.y),
        };
        CHECK(in_safe.x == doctest::Approx(0.5f));
        CHECK(in_safe.y == doctest::Approx(settings.plane_screen_y).epsilon(0.01));
    }
}

TEST_CASE("runner camera: further back, higher and wider in portrait, centred in the safe area") {
    const auto landscape = settled(1, 1, 0.0, kScreens[0]);
    const auto portrait  = settled(1, 1, 0.0, {0.46f, kUnitRect});
    CHECK(portrait.eye.z < landscape.eye.z);
    CHECK(portrait.eye.y > landscape.eye.y);
    CHECK(portrait.camera.fov_y > landscape.camera.fov_y);

    const Rect right_half{.min = {0.5f, 0.0f}, .max = {1.0f, 1.0f}};
    const auto shifted = settled(1, 1, 0.0, {16.0f / 9.0f, right_half});
    const Vec3 ahead   = shifted.camera.forward * 100.0f;
    CHECK(on_screen(shifted, shifted.eye + ahead).x == doctest::Approx(0.75f));
}

TEST_CASE("runner camera: the field of view widens with the speed, the camera stays put") {
    const view::RunnerCameraSettings settings;
    const auto                       slow = settled(1, 1, 0.0, kScreens[0], sim::kLanes, 0.0f);
    const auto                       fast = settled(1, 1, 0.0, kScreens[0], sim::kLanes, 1.0f);
    CHECK(degrees(fast.camera.fov_y - slow.camera.fov_y) == doctest::Approx(settings.speed_fov));
    CHECK(fast.eye == slow.eye);
    const auto faster = settled(1, 1, 0.0, kScreens[0], sim::kLanes, 3.0f); // clamped
    CHECK(faster.camera.fov_y == doctest::Approx(fast.camera.fov_y));
}

TEST_CASE("runner camera: follows part of the plane's moves, with a lag") {
    const Vec2 middle  = view::runner_anchor({0.0f, sim::altitude_y(1)}, sim::kLanes);
    const Vec2 left_up = view::runner_anchor({sim::lane_x(0), sim::altitude_y(2)}, sim::kLanes);
    CHECK(middle.x == 0.0f);
    CHECK(middle.y == sim::altitude_y(1));
    CHECK(left_up.x > 0.0f);
    CHECK(left_up.x < sim::lane_x(0));
    CHECK(left_up.y > sim::altitude_y(1));
    CHECK(left_up.y < sim::altitude_y(2));

    view::RunnerCamera camera;
    const Screen       screen = kScreens[0];
    const auto         update = [&](Vec3d plane, f32 dt) {
        return camera.update(plane, 0.0f, dt, screen.aspect, screen.safe, kFogEnd, sim::kLanes);
    };
    const Vec3d start{0.0, sim::altitude_y(1), 0.0};
    const auto  first = update(start, 0.0f);
    CHECK(first.eye == settled(1, 1, 0.0, screen).eye); // no swoop in at the start

    const Vec3d moved{sim::lane_x(0), sim::altitude_y(2), 0.0};
    const auto  soon = update(moved, 0.05f);
    CHECK(soon.eye.x > first.eye.x);
    CHECK(soon.eye.x < first.eye.x + (0.5 * left_up.x)); // still lagging

    const auto paused = update(moved, 0.0f); // frozen during a pause
    CHECK(paused.eye == soon.eye);

    for (int i = 0; i < 300; ++i) {
        (void)update(moved, 1.0f / 60.0f);
    }
    const auto caught_up = update(moved, 1.0f / 60.0f);
    CHECK(caught_up.eye.x == doctest::Approx(left_up.x).epsilon(1e-3));
}
