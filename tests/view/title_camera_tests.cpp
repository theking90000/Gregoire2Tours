#include <g2t/sim/flight.hpp>
#include <g2t/view/runner_camera.hpp>
#include <g2t/view/takeoff.hpp>
#include <g2t/view/title_camera.hpp>

#include <doctest/doctest.h>

#include <optional>

using namespace g2t;

namespace {

constexpr f32                 kFogEnd = 1400.0f;
constexpr sim::FlightSettings kFlight{};
constexpr Rect                kPhoneSafe{.min = {0.0f, 0.06f}, .max = {1.0f, 0.96f}};

struct Screen {
    f32  aspect;
    Rect safe;
};
constexpr Screen kLandscape{852.0f / 393.0f, {.min = {0.07f, 0.0f}, .max = {0.93f, 0.95f}}};
constexpr Screen kPortrait{393.0f / 852.0f, kPhoneSafe};

// Where a world point lands on the screen, normalized (top left, y down).
Vec2 on_screen(const view::CameraRig& rig, Vec3d point) {
    const Mat4 vp   = rig.camera.view_projection(ClipDepth::ZeroToOne);
    const Vec3 p    = relative_to(point, rig.eye);
    const Vec4 clip = vp * Vec4{p.x, p.y, p.z, 1.0f};
    REQUIRE(clip.w > 0.0f);
    return {((clip.x / clip.w) + 1.0f) * 0.5f, (1.0f - (clip.y / clip.w)) * 0.5f};
}

// The plane waiting on its runway, far under its riding height, and the
// race camera over it (during the climb it holds a share of the drop).
const Vec3d waiting_plane{sim::lane_x(1, kFlight.lanes), -92.0, -260.0};

view::CameraRig race_camera(const Screen& screen, f32 above) {
    return view::runner_camera(
        waiting_plane.z,
        {static_cast<f32>(waiting_plane.x), static_cast<f32>(waiting_plane.y) + above}, 0.0f,
        screen.aspect, screen.safe, kFogEnd, kFlight.lanes);
}

} // namespace

TEST_CASE("title camera: three quarters from the front, the plane in sight, right of the menu "
          "on a wide screen") {
    for (const Screen& screen : {kLandscape, kPortrait}) {
        const view::CameraRig race = race_camera(screen, 0.0f);
        for (const Seconds time : {0.0, 10.0, 25.0, 30.0}) {
            const view::CameraRig rig =
                view::title_camera(waiting_plane, time, 0.0f, race, screen.safe);
            CHECK(rig.eye.z > waiting_plane.z); // in front of it
            CHECK(rig.eye.x > waiting_plane.x); // on its left
            const Vec2 plane = on_screen(rig, waiting_plane);
            CHECK(plane.y > 0.3f);
            CHECK(plane.y < 0.7f);
            if (screen.aspect > 1.0f) {
                CHECK(plane.x > 0.6f);
                CHECK(plane.x < 0.85f);
            } else {
                CHECK(plane.x > 0.35f);
                CHECK(plane.x < 0.65f);
            }
        }
    }
}

TEST_CASE("title camera: the glide turns around the plane to the race camera along the take-off, "
          "the plane in sight") {
    // The take-off as the game plays it (view::TakeoffLook, world::RunwaySettings).
    const view::TakeoffLook         look{};
    const view::TitleCameraSettings settings{};
    constexpr f32                   kRun   = 259.875f;
    const f32                       riding = kFlight.lanes.ground_height;
    const f32                       drop   = riding - (-100.0f + 7.75f);
    const Vec3d                     start{sim::lane_x(1, kFlight.lanes), riding, 0.0};
    for (const Screen& screen : {kLandscape, kPortrait}) {
        std::optional<Vec3> last;
        f32                 tilt = 1.0f; // forward.y: up
        for (int i = 0; i <= 120; ++i) {
            const Seconds           time  = settings.glide * 1.2 * static_cast<f64>(i) / 120.0;
            const view::TakeoffPose pose  = view::takeoff_pose(time, look.length, kRun, drop, look);
            const Vec3d             plane = start - Vec3d{0.0, pose.below, pose.behind};
            const f32               below =
                view::takeoff_camera_below(time, look.length, kRun, drop, screen.aspect, look);
            const view::CameraRig race =
                view::runner_camera(plane.z, {static_cast<f32>(plane.x), riding - below}, 0.0f,
                                    screen.aspect, screen.safe, kFogEnd, kFlight.lanes, {}, true);
            const f32             glide = view::title_glide(time, settings);
            const view::CameraRig rig   = view::title_camera(plane, 3.0, glide, race, screen.safe);
            if (glide >= 1.0f) {
                CHECK(rig.eye.z == race.eye.z);
            }
            // Smooth: no jump from one frame (60 Hz, ~4 ms here) to the
            // next, around the plane (never through it).
            const Vec3 eye = relative_to(rig.eye, plane);
            if (last) {
                CHECK(length(eye - *last) < 4.0f);
            }
            CHECK(length(eye) > 40.0f);
            // It tilts down from the presentation's tilt to the race
            // camera's steadily, never further (no plunging view).
            CAPTURE(time);
            if (screen.aspect < 1.0f) {
                CHECK(rig.camera.forward.y <= tilt + 1e-4f);
            }
            CHECK(rig.camera.forward.y >= std::fmin(race.camera.forward.y, -0.09f) - 1e-4f);
            tilt            = rig.camera.forward.y;
            last            = eye;
            const Vec2 seen = on_screen(rig, plane);
            CHECK(seen.x > 0.15f);
            CHECK(seen.x < 0.85f);
            CHECK(seen.y > 0.15f);
            CHECK(seen.y < 0.9f);
        }
    }
}

TEST_CASE("title camera: the glide eases from the take-off's start to its end") {
    const view::TitleCameraSettings settings{};
    CHECK(view::title_glide(0.0, settings) == 0.0f);
    CHECK(view::title_glide(settings.glide * 0.5, settings) == doctest::Approx(0.5f));
    CHECK(view::title_glide(settings.glide, settings) == 1.0f);
    CHECK(view::title_glide(10.0, settings) == 1.0f);
    // It ends after the speed peak, well before the take-off's end (1.2 s).
    CHECK(settings.glide > 0.35);
    CHECK(settings.glide < 0.7);
}
