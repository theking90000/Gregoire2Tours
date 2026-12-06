#include <g2t/sim/lanes.hpp>
#include <g2t/view/chase_camera.hpp>

#include <doctest/doctest.h>

using namespace g2t;

namespace {

// Where a world point lands on the screen, normalized like the safe area
// (origin top-left, y down).
Vec2 on_screen(const view::ChaseCamera& rig, Vec3d point) {
    const Mat4 vp   = rig.camera.view_projection(ClipDepth::ZeroToOne);
    const Vec3 p    = relative_to(point, rig.eye);
    const Vec4 clip = vp * Vec4{p.x, p.y, p.z, 1.0f};
    return {((clip.x / clip.w) + 1.0f) * 0.5f, (1.0f - (clip.y / clip.w)) * 0.5f};
}

constexpr Rect kPhoneSafe{.min = {0.0f, 0.06f}, .max = {1.0f, 0.96f}}; // notch and home bar

} // namespace

TEST_CASE("chase camera: the plane in view, the three lanes ahead in the safe area") {
    struct Screen {
        f32  aspect;
        Rect safe;
    };
    for (const Screen screen : {
             Screen{16.0f / 9.0f, kUnitRect},
             Screen{0.46f, kPhoneSafe},
             Screen{2.16f, {.min = {0.05f, 0.0f}, .max = {0.95f, 1.0f}}},
         }) {
        CAPTURE(screen.aspect);
        for (const i32 lane : {0, 1, 2}) {
            for (const i32 altitude : {0, 2}) {
                const Vec3d plane{sim::lane_x(lane), sim::altitude_y(altitude), 50'000.0};
                const auto  rig = view::chase_camera(plane, screen.aspect, screen.safe, 1400.0f);
                CHECK(rig.eye.z < plane.z);
                CHECK(screen.safe.contains(on_screen(rig, plane)));
                // The outer lanes' far edges, where the camera looks.
                const f64 ahead = plane.z + 160.0;
                for (const f64 x : {84.0, -84.0}) {
                    const Vec2 edge = on_screen(rig, {x, plane.y, ahead});
                    CHECK(edge.x >= screen.safe.min.x);
                    CHECK(edge.x <= screen.safe.max.x);
                }
            }
        }
    }
}

TEST_CASE("chase camera: centred in the safe area, and further back in portrait") {
    const Vec3d plane{0.0, sim::altitude_y(1), 0.0};
    const Rect  right_half{.min = {0.5f, 0.0f}, .max = {1.0f, 1.0f}};
    const auto  shifted = view::chase_camera(plane, 16.0f / 9.0f, right_half, 1400.0f);
    // What the camera looks at is in the middle of the safe area.
    const Vec2 target = on_screen(shifted, {0.0, sim::altitude_y(1), 160.0});
    CHECK(target.x == doctest::Approx(0.75f));

    const auto landscape = view::chase_camera(plane, 16.0f / 9.0f, kUnitRect, 1400.0f);
    const auto portrait  = view::chase_camera(plane, 0.46f, kUnitRect, 1400.0f);
    CHECK(portrait.eye.z < landscape.eye.z);
    CHECK(portrait.camera.fov_y > landscape.camera.fov_y);
}
