#pragma once

#include <g2t/core/math/mat4.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/math/vec.hpp>

namespace g2t::gfx {

// A perspective camera at the origin: what it looks at is placed relative
// to it (Transform), so only its direction and lens matter here.
struct Camera {
    Vec3 forward = {0.0f, 0.0f, -1.0f}; // unit length
    Vec3 up      = kUp;                 // roughly up
    f32  fov_y   = radians(60.0f);      // full vertical field of view
    f32  aspect  = 1.0f;                // width / height
    f32  z_near  = 1.0f;
    f32  z_far   = 1000.0f;
    Vec2 lens_shift{}; // see Mat4::perspective

    [[nodiscard]] Mat4 view() const noexcept { return Mat4::look_at({}, forward, up); }

    [[nodiscard]] Mat4 projection(ClipDepth depth) const noexcept {
        return Mat4::perspective(fov_y, aspect, z_near, z_far, depth, lens_shift);
    }

    [[nodiscard]] Mat4 view_projection(ClipDepth depth) const noexcept {
        return projection(depth) * view();
    }
};

} // namespace g2t::gfx
