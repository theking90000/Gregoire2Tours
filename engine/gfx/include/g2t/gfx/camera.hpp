#pragma once

#include <g2t/core/math/mat4.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/math/vec.hpp>

#include <optional>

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

// Where `point` (camera-relative) shows on the screen, normalized: 0 to 1
// from the left and from the top (like platform::safe_rect()); nullopt when
// it is behind the camera. Points outside the picture give values outside
// [0, 1]. The same in every clip depth convention.
[[nodiscard]] inline std::optional<Vec2> project(const Mat4& view_projection, Vec3 point) noexcept {
    const Vec4 clip = view_projection * Vec4{point.x, point.y, point.z, 1.0f};
    if (clip.w <= 0.0f) {
        return std::nullopt;
    }
    return Vec2{0.5f + 0.5f * clip.x / clip.w, 0.5f - 0.5f * clip.y / clip.w};
}

} // namespace g2t::gfx
