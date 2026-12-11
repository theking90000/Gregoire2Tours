#pragma once

#include <g2t/core/math/mat4.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>

namespace g2t::view {

// Where the sun's shadows are drawn (C16 T4, decision 3): a box around the
// plane, where the player looks (metres; the flight floor at y = 0), seen
// from the sun. Everything between the box and the sun, up to
// `toward_sun` metres, casts into it.
struct ShadowSettings {
    f32 behind     = 60.0f;  // along z, behind the plane
    f32 ahead      = 420.0f; // and ahead of it
    f32 half_width = 170.0f; // along x, each side of the plane
    f32 low        = -90.0f; // receivers' heights: below, the mist hides them
    f32 high       = 80.0f;
    f32 toward_sun = 700.0f;
};

// The sun's view of the box: camera-relative positions to the sun's clip
// space (gfx::Shadow::view_projection), and the box's depth in metres.
struct SunShadow {
    Mat4 view_projection = Mat4::identity();
    f32  depth_range     = 1.0f;
};

// The sun's view of the box around `focus` (the plane), for a camera at
// `eye`; `sun` points towards the sun. The box moves by whole texels of a
// `texels`-wide map, in world space: the shadows' edges do not crawl as
// the plane flies.
[[nodiscard]] SunShadow sun_shadow(Vec3d focus, Vec3d eye, Vec3 sun, const ShadowSettings& settings,
                                   u32 texels, ClipDepth depth) noexcept;

} // namespace g2t::view
