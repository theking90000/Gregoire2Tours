#include <g2t/core/math.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

using namespace g2t;
using g2t::testing::near;

namespace {

// Projects a view-space point to normalized device coordinates.
Vec3 project(const Mat4& m, Vec3 p) {
    const Vec4 clip = m * Vec4{p.x, p.y, p.z, 1.0f};
    return Vec3{clip.x, clip.y, clip.z} / clip.w;
}

} // namespace

// ---------------------------------------------------------------- Vec3d

TEST_CASE("relative_to keeps f32 precision far from the origin") {
    // 100 km out, an f32 coordinate only has steps of about 8 mm.
    const Vec3d camera{12.5, 40.0, 100'000.0};
    const Vec3d object{-56.0, 14.0, 100'030.123'4};
    const Vec3  offset = relative_to(object, camera);
    CHECK(near(offset, Vec3{-68.5f, -26.0f, 30.1234f}, 1e-5f));

    const f32 rounded = static_cast<f32>(object.z) - static_cast<f32>(camera.z);
    CHECK(std::fabs(rounded - 30.1234f) > 1e-3f); // what f32 alone would have done
}

TEST_CASE("Vec3d adds, subtracts and blends") {
    const Vec3d a{1.0, 2.0, 3.0};
    CHECK(a + Vec3{1.0f, 1.0f, 1.0f} == Vec3d{2.0, 3.0, 4.0});
    CHECK(a - a == Vec3d{});
    CHECK(lerp(Vec3d{}, Vec3d{0.0, 0.0, 10.0}, 0.25f) == Vec3d{0.0, 0.0, 2.5});
}

// ---------------------------------------------------------------- spheres

TEST_CASE("bounding_sphere goes through the box's corners") {
    const Sphere s = bounding_sphere({.min = {-1.0f, 0.0f, -1.0f}, .max = {1.0f, 2.0f, 1.0f}});
    CHECK(near(s.center, Vec3{0.0f, 1.0f, 0.0f}));
    CHECK(near(s.radius, std::sqrt(3.0f)));
    CHECK(bounding_sphere(kEmptyBox) == Sphere{});
}

// ---------------------------------------------------------------- lens shift

TEST_CASE("lens_shift moves the picture's centre in device coordinates") {
    const Mat4 shifted =
        Mat4::perspective(radians(60.0f), 1.0f, 1.0f, 100.0f, ClipDepth::ZeroToOne, {0.25f, -0.5f});
    const Mat4 centred =
        Mat4::perspective(radians(60.0f), 1.0f, 1.0f, 100.0f, ClipDepth::ZeroToOne);
    for (const f32 depth : {-2.0f, -50.0f}) {
        const Vec3 on_axis = project(shifted, {0.0f, 0.0f, depth});
        CHECK(near(on_axis.x, 0.25f));
        CHECK(near(on_axis.y, -0.5f));
        // Depth is unchanged.
        CHECK(near(on_axis.z, project(centred, {0.0f, 0.0f, depth}).z));
    }
}

// ---------------------------------------------------------------- frustum

TEST_CASE("frustum planes keep what the camera sees") {
    for (const ClipDepth depth : {ClipDepth::ZeroToOne, ClipDepth::MinusOneToOne}) {
        CAPTURE(static_cast<int>(depth));
        const Mat4    projection = Mat4::perspective(radians(90.0f), 1.0f, 1.0f, 100.0f, depth);
        const Frustum frustum    = Frustum::from(projection, depth);

        // Inside, then just beyond each of the six planes.
        CHECK(intersects(frustum, {{0.0f, 0.0f, -10.0f}, 0.1f}));
        CHECK_FALSE(intersects(frustum, {{-10.5f, 0.0f, -10.0f}, 0.1f})); // left
        CHECK_FALSE(intersects(frustum, {{10.5f, 0.0f, -10.0f}, 0.1f}));  // right
        CHECK_FALSE(intersects(frustum, {{0.0f, -10.5f, -10.0f}, 0.1f})); // bottom
        CHECK_FALSE(intersects(frustum, {{0.0f, 10.5f, -10.0f}, 0.1f}));  // top
        CHECK_FALSE(intersects(frustum, {{0.0f, 0.0f, -0.5f}, 0.1f}));    // near
        CHECK_FALSE(intersects(frustum, {{0.0f, 0.0f, -101.0f}, 0.5f}));  // far
        CHECK_FALSE(intersects(frustum, {{0.0f, 0.0f, 10.0f}, 1.0f}));    // behind

        // Straddling a plane counts as visible.
        CHECK(intersects(frustum, {{-10.5f, 0.0f, -10.0f}, 1.0f}));
        CHECK(intersects(frustum, {{0.0f, 0.0f, -101.0f}, 2.0f}));

        // Plane distances are true distances (normalized planes).
        CHECK(near(frustum.planes[4].signed_distance({0.0f, 0.0f, -3.0f}), 2.0f, 1e-4f));
    }
}

TEST_CASE("frustum follows the view and the lens shift") {
    const ClipDepth depth = ClipDepth::ZeroToOne;
    // A camera at (0, 0, 10) looking towards -Z: the origin is in front.
    const Mat4    view       = Mat4::look_at({0.0f, 0.0f, 10.0f}, {});
    const Mat4    projection = Mat4::perspective(radians(60.0f), 1.0f, 1.0f, 100.0f, depth);
    const Frustum frustum    = Frustum::from(projection * view, depth);
    CHECK(intersects(frustum, {{}, 1.0f}));
    CHECK_FALSE(intersects(frustum, {{0.0f, 0.0f, 20.0f}, 1.0f}));

    // Shifted right by half a screen: a point just left of the old left edge
    // becomes visible... and the right edge moves in.
    const Mat4 shifted = Mat4::perspective(radians(90.0f), 1.0f, 1.0f, 100.0f, depth, {0.5f, 0.0f});
    const Frustum moved = Frustum::from(shifted, depth);
    CHECK(intersects(moved, {{-14.0f, 0.0f, -10.0f}, 0.1f}));
    CHECK_FALSE(intersects(moved, {{6.0f, 0.0f, -10.0f}, 0.1f}));
}
