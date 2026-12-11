// The sun's view for the shadows (C16 T4): the box around the plane, and
// what casts into it.

#include <g2t/core/math.hpp>
#include <g2t/view/sun_shadow.hpp>

#include <doctest/doctest.h>

using namespace g2t;

namespace {

// Where a camera-relative point lands in the sun's clip space.
[[nodiscard]] Vec3 seen(const view::SunShadow& shadow, Vec3d point, Vec3d eye) {
    return transform_point(shadow.view_projection, relative_to(point, eye));
}

[[nodiscard]] bool inside(Vec3 clip) {
    return clip.x >= -1.0f && clip.x <= 1.0f && clip.y >= -1.0f && clip.y <= 1.0f &&
           clip.z >= 0.0f && clip.z <= 1.0f;
}

} // namespace

TEST_CASE("sun shadow: the box around the plane, and its casters towards the sun, are in view") {
    const view::ShadowSettings settings;
    const Vec3d                plane{12.0, 20.0, 250'000.0}; // far from the origin
    const Vec3d                eye{10.0, 45.0, 249'925.0};
    for (const Vec3 sun :
         {Vec3{0.462f, 0.174f, 0.869f}, Vec3{-0.75f, 0.5f, -0.3f}, Vec3{0.0f, 1.0f, 0.0f}}) {
        const view::SunShadow shadow =
            view::sun_shadow(plane, eye, normalize(sun), settings, 2048, ClipDepth::ZeroToOne);
        CHECK(shadow.depth_range > settings.toward_sun);
        CHECK(inside(seen(shadow, plane, eye)));
        CHECK(inside(seen(shadow, plane + Vec3d{-160.0, -80.0, 400.0}, eye)));
        CHECK(inside(seen(shadow, plane + Vec3d{160.0, 60.0, -50.0}, eye)));
        // A tower top between the plane and the sun casts on it.
        const Vec3 towards = normalize(sun) * 500.0f;
        CHECK(inside(seen(shadow, plane + Vec3d{towards.x, towards.y, towards.z}, eye)));
    }
}

TEST_CASE("sun shadow: the box moves by whole texels") {
    const view::ShadowSettings settings;
    const Vec3                 sun = normalize(Vec3{0.462f, 0.174f, 0.869f});
    const Vec3d                point{30.0, 0.0, 1000.0};
    const Vec3d                eye{0.0, 40.0, 900.0};
    const auto                 texel_of = [&](f64 plane_z) {
        const view::SunShadow shadow =
            view::sun_shadow({0.0, 20.0, plane_z}, eye, sun, settings, 1024, ClipDepth::ZeroToOne);
        const Vec3 clip = seen(shadow, point, eye);
        return Vec2{(clip.x * 0.5f + 0.5f) * 1024.0f, (clip.y * 0.5f + 0.5f) * 1024.0f};
    };
    // A fixed point of the world keeps its place in the map, give or take
    // whole texels, whatever the plane's position.
    for (const f64 z : {1000.0, 1000.37, 1003.9, 1047.21}) {
        const Vec2 texel = texel_of(z);
        CHECK(std::fabs(texel.x - std::round(texel.x) -
                        (texel_of(1000.0).x - std::round(texel_of(1000.0).x))) < 0.02f);
        CHECK(std::fabs(texel.y - std::round(texel.y) -
                        (texel_of(1000.0).y - std::round(texel_of(1000.0).y))) < 0.02f);
    }
}
