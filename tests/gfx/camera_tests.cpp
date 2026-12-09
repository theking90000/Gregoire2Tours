#include <g2t/gfx/camera.hpp>
#include <g2t/gfx/instance.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

using namespace g2t;
using namespace g2t::gfx;
using g2t::testing::near;

namespace {

Vec3 to_ndc(const Mat4& m, Vec3 p) {
    const Vec4 clip = m * Vec4{p.x, p.y, p.z, 1.0f};
    return Vec3{clip.x, clip.y, clip.z} / clip.w;
}

} // namespace

TEST_CASE("to_instance places, turns and scales like the model matrix") {
    const Transform t{
        .position = {10.0f, -2.0f, 300.0f},
        .rotation = Quat::from_axis_angle(kUp, radians(90.0f)),
        .scale    = 2.0f,
    };
    const Instance instance = to_instance(t);
    const Mat4     model    = Mat4::translation(t.position) * Mat4::rotation(t.rotation) *
                              Mat4::scale({t.scale, t.scale, t.scale});
    for (const Vec3 p : {Vec3{}, Vec3{1.0f, 0.0f, 0.0f}, Vec3{0.5f, 2.0f, -3.0f}}) {
        CHECK(near(transform_point(instance, p), transform_point(model, p), 1e-4f));
    }
    // A model's +z (its nose) turned 90° left around y points to +x.
    CHECK(near(transform_point(instance, {0.0f, 0.0f, 1.0f}) - t.position, {2.0f, 0.0f, 0.0f},
               1e-5f));
}

TEST_CASE("to_instance stretches along the model's z before turning it") {
    const Transform t{
        .position = {5.0f, 0.0f, -40.0f},
        .rotation = Quat::from_axis_angle(kUp, radians(90.0f)),
        .scale    = 1.0f,
        .stretch  = 1.25f,
    };
    const Instance instance = to_instance(t);
    const Mat4     model    = Mat4::translation(t.position) * Mat4::rotation(t.rotation) *
                              Mat4::scale({1.0f, 1.0f, t.stretch});
    for (const Vec3 p : {Vec3{}, Vec3{1.0f, 0.0f, 0.0f}, Vec3{0.5f, 2.0f, -3.0f}}) {
        CHECK(near(transform_point(instance, p), transform_point(model, p), 1e-4f));
    }
}

TEST_CASE("camera looks along forward, what it looks at lands in the centre") {
    for (const ClipDepth depth : {ClipDepth::ZeroToOne, ClipDepth::MinusOneToOne}) {
        const Camera camera{.forward = normalize(Vec3{0.0f, -0.3f, 1.0f}), .aspect = 0.5f};
        const Mat4   vp     = camera.view_projection(depth);
        const Vec3   centre = to_ndc(vp, camera.forward * 50.0f);
        CHECK(near(centre.x, 0.0f, 1e-5f));
        CHECK(near(centre.y, 0.0f, 1e-5f));
        // Up stays up on the screen.
        CHECK(to_ndc(vp, camera.forward * 50.0f + Vec3{0.0f, 1.0f, 0.0f}).y > 0.0f);
        // Seen from behind (looking towards +z), +x is on the left.
        CHECK(to_ndc(vp, camera.forward * 50.0f + Vec3{1.0f, 0.0f, 0.0f}).x < 0.0f);
        // Near and far planes map to the clip depth range.
        const f32 near_depth = depth == ClipDepth::ZeroToOne ? 0.0f : -1.0f;
        CHECK(near(to_ndc(vp, camera.forward * camera.z_near).z, near_depth, 1e-4f));
        CHECK(near(to_ndc(vp, camera.forward * camera.z_far).z, 1.0f, 1e-4f));
    }
}

TEST_CASE("portrait aspect narrows the horizontal view") {
    Camera     camera{.forward = {0.0f, 0.0f, -1.0f}, .aspect = 2.0f};
    const Vec3 side{20.0f, 0.0f, -50.0f};
    CHECK(std::fabs(to_ndc(camera.view_projection(ClipDepth::ZeroToOne), side).x) < 1.0f);
    camera.aspect = 0.5f;
    CHECK(std::fabs(to_ndc(camera.view_projection(ClipDepth::ZeroToOne), side).x) > 1.0f);
}

TEST_CASE("24-bit depth separates surfaces a few centimetres apart in the fog range") {
    // WebGL2's default depth buffer is a 24-bit integer: two surfaces z-fight
    // when they fall on the same depth step.
    const Camera camera{.z_near = 1.0f, .z_far = 1200.0f};
    const Mat4   projection = camera.projection(ClipDepth::MinusOneToOne);
    const auto   depth_step = [&](f32 distance) {
        const f32 ndc = to_ndc(projection, {0.0f, 0.0f, -distance}).z;
        return static_cast<i64>(((ndc * 0.5f) + 0.5f) * 16'777'215.0f);
    };
    CHECK(depth_step(200.0f) != depth_step(200.01f)); // 1 cm at 200 m
    CHECK(depth_step(800.0f) != depth_step(800.1f));  // 10 cm at 800 m (foggy already)
}

TEST_CASE("project gives where a point shows on the screen, from the top left") {
    const Camera camera{.forward = {0.0f, 0.0f, 1.0f}, .aspect = 1.0f};
    for (const ClipDepth depth : {ClipDepth::ZeroToOne, ClipDepth::MinusOneToOne}) {
        const Mat4 vp     = camera.view_projection(depth);
        const auto centre = project(vp, {0.0f, 0.0f, 100.0f});
        REQUIRE(centre);
        CHECK(near(centre.value_or(Vec2{}), {0.5f, 0.5f}, 1e-5f));
        // Up is towards the top (smaller y); seen from behind, +x is on the left.
        const auto above = project(vp, {0.0f, 10.0f, 100.0f});
        REQUIRE(above);
        CHECK(above.value_or(Vec2{1.0f, 1.0f}).y < 0.5f);
        const auto left = project(vp, {10.0f, 0.0f, 100.0f});
        REQUIRE(left);
        CHECK(left.value_or(Vec2{1.0f, 1.0f}).x < 0.5f);
        // Behind the camera: nowhere on the screen.
        CHECK_FALSE(project(vp, {0.0f, 0.0f, -100.0f}));
    }
}
