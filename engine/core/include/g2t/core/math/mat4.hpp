#pragma once

#include <g2t/core/assert.hpp>
#include <g2t/core/math/quat.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>

#include <array>
#include <cmath>
#include <cstdint>

namespace g2t {

// Depth range of clip space after projection: it differs between graphics
// APIs, and a projection matrix built for the wrong one clips half the scene.
enum class ClipDepth : std::uint8_t {
    ZeroToOne,     // Metal, D3D11, WebGPU
    MinusOneToOne, // OpenGL, WebGL2
};

// 4×4 matrix, column-major: `columns[c]` is column c, and the memory layout is
// the one GLSL expects, so a Mat4 can be uploaded as a uniform as is.
// Vectors are columns too: `m * v`, and `a * b` applies `b` first.
struct Mat4 {
    std::array<Vec4, 4> columns{};

    [[nodiscard]] constexpr Vec4& operator[](usize column) noexcept { return columns[column]; }
    [[nodiscard]] constexpr const Vec4& operator[](usize column) const noexcept {
        return columns[column];
    }

    [[nodiscard]] static constexpr Mat4 from_columns(Vec4 c0, Vec4 c1, Vec4 c2, Vec4 c3) noexcept {
        return {{c0, c1, c2, c3}};
    }

    [[nodiscard]] static constexpr Mat4 identity() noexcept {
        return from_columns({1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1});
    }

    [[nodiscard]] static constexpr Mat4 translation(Vec3 offset) noexcept {
        Mat4 m = identity();
        m[3]   = {offset.x, offset.y, offset.z, 1.0f};
        return m;
    }

    [[nodiscard]] static constexpr Mat4 scale(Vec3 factors) noexcept {
        Mat4 m = identity();
        m[0].x = factors.x;
        m[1].y = factors.y;
        m[2].z = factors.z;
        return m;
    }

    // The rotation matrix of a unit quaternion.
    [[nodiscard]] static constexpr Mat4 rotation(Quat q) noexcept {
        const auto [x, y, z, w] = q;
        // clang-format off
        return from_columns({1 - 2 * (y * y + z * z), 2 * (x * y + w * z),     2 * (x * z - w * y),     0},
                            {2 * (x * y - w * z),     1 - 2 * (x * x + z * z), 2 * (y * z + w * x),     0},
                            {2 * (x * z + w * y),     2 * (y * z - w * x),     1 - 2 * (x * x + y * y), 0},
                            {0,                       0,                       0,                       1});
        // clang-format on
    }

    // View matrix of a camera at `eye` looking at `target`: the camera looks
    // down its own -Z (kForward). `up` only needs to be roughly up.
    [[nodiscard]] static Mat4 look_at(Vec3 eye, Vec3 target, Vec3 up = kUp) noexcept;

    // Right-handed perspective projection. `fov_y` is the full vertical field
    // of view in radians; `aspect` is width / height. `lens_shift` moves the
    // picture's centre off the view axis, in normalized device coordinates
    // (1 = half the screen), like a shift lens: the camera keeps its
    // direction but what it looks at lands elsewhere on the screen.
    [[nodiscard]] static Mat4 perspective(f32 fov_y, f32 aspect, f32 z_near, f32 z_far,
                                          ClipDepth depth, Vec2 lens_shift = {}) noexcept;

    // Right-handed orthographic projection of the view-space box from
    // (left, bottom, -z_near) to (right, top, -z_far): parallel rays, like the
    // sun's (C16 shadows).
    [[nodiscard]] static Mat4 orthographic(f32 left, f32 right, f32 bottom, f32 top, f32 z_near,
                                           f32 z_far, ClipDepth depth) noexcept;

    friend constexpr bool operator==(const Mat4&, const Mat4&) noexcept = default;
};

static_assert(sizeof(Mat4) == 16 * sizeof(f32), "Mat4 must match a GLSL mat4");

[[nodiscard]] constexpr Vec4 operator*(const Mat4& m, Vec4 v) noexcept {
    return m[0] * v.x + m[1] * v.y + m[2] * v.z + m[3] * v.w;
}

[[nodiscard]] constexpr Mat4 operator*(const Mat4& a, const Mat4& b) noexcept {
    return Mat4::from_columns(a * b[0], a * b[1], a * b[2], a * b[3]);
}

[[nodiscard]] constexpr Mat4 transpose(const Mat4& m) noexcept {
    // clang-format off
    return Mat4::from_columns({m[0].x, m[1].x, m[2].x, m[3].x},
                              {m[0].y, m[1].y, m[2].y, m[3].y},
                              {m[0].z, m[1].z, m[2].z, m[3].z},
                              {m[0].w, m[1].w, m[2].w, m[3].w});
    // clang-format on
}

// A position: affected by translation.
[[nodiscard]] constexpr Vec3 transform_point(const Mat4& m, Vec3 p) noexcept {
    const Vec4 r = m * Vec4{p.x, p.y, p.z, 1.0f};
    return {r.x, r.y, r.z};
}

// A direction or an offset: translation does not apply.
[[nodiscard]] constexpr Vec3 transform_vector(const Mat4& m, Vec3 v) noexcept {
    const Vec4 r = m * Vec4{v.x, v.y, v.z, 0.0f};
    return {r.x, r.y, r.z};
}

inline Mat4 Mat4::look_at(Vec3 eye, Vec3 target, Vec3 up) noexcept {
    const Vec3 forward = normalize(target - eye);
    const Vec3 right   = normalize(cross(forward, up));
    const Vec3 true_up = cross(right, forward);
    // The inverse of the camera's placement: its axes as rows, then the
    // eye moved back to the origin.
    // clang-format off
    return from_columns({right.x,          true_up.x,          -forward.x,        0},
                        {right.y,          true_up.y,          -forward.y,        0},
                        {right.z,          true_up.z,          -forward.z,        0},
                        {-dot(right, eye), -dot(true_up, eye), dot(forward, eye), 1});
    // clang-format on
}

inline Mat4 Mat4::perspective(f32 fov_y, f32 aspect, f32 z_near, f32 z_far, ClipDepth depth,
                              Vec2 lens_shift) noexcept {
    G2T_ASSERT(fov_y > 0.0f && aspect > 0.0f && 0.0f < z_near && z_near < z_far);
    const f32 focal = 1.0f / std::tan(0.5f * fov_y);
    const f32 range = 1.0f / (z_near - z_far);
    // Maps view-space depth -near → first bound, -far → 1; w takes -z for the
    // perspective divide. The shift adds shift × w to x and y, so shift after
    // the divide.
    const bool zero_to_one = depth == ClipDepth::ZeroToOne;
    const f32  depth_scale = zero_to_one ? z_far * range : (z_far + z_near) * range;
    const f32  depth_shift = zero_to_one ? z_near * z_far * range : 2.0f * z_near * z_far * range;
    // clang-format off
    return from_columns({focal / aspect, 0,     0,           0},
                        {0,              focal, 0,           0},
                        {-lens_shift.x,  -lens_shift.y, depth_scale, -1},
                        {0,              0,     depth_shift, 0});
    // clang-format on
}

inline Mat4 Mat4::orthographic(f32 left, f32 right, f32 bottom, f32 top, f32 z_near, f32 z_far,
                               ClipDepth depth) noexcept {
    G2T_ASSERT(left < right && bottom < top && z_near < z_far);
    const f32  w           = 1.0f / (right - left);
    const f32  h           = 1.0f / (top - bottom);
    const f32  d           = 1.0f / (z_far - z_near);
    const bool zero_to_one = depth == ClipDepth::ZeroToOne;
    // View-space z = -near → first bound (0 or -1), -far → 1.
    const f32 depth_scale = zero_to_one ? -d : -2.0f * d;
    const f32 depth_shift = zero_to_one ? -z_near * d : -(z_far + z_near) * d;
    // clang-format off
    return from_columns({2.0f * w,                0,                       0,           0},
                        {0,                       2.0f * h,                0,           0},
                        {0,                       0,                       depth_scale, 0},
                        {-(right + left) * w,     -(top + bottom) * h,     depth_shift, 1});
    // clang-format on
}

} // namespace g2t
