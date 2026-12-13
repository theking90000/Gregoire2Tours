#pragma once

#include <g2t/core/assert.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>

#include <cmath>

namespace g2t {

// Plane attitude, in radians, for a nose along kForward (-Z, see math.hpp).
// Positive angles turn counter-clockwise when looking from the tip of the
// axis towards the origin: pitch (around X) lifts the nose, yaw (around Y)
// turns left, roll (around Z) raises the right wing.
struct Euler {
    f32 pitch = 0.0f;
    f32 yaw   = 0.0f;
    f32 roll  = 0.0f;
};

// A rotation, as a unit quaternion (x, y, z) * sin(θ/2) + w * cos(θ/2).
//
// `a * b` rotates by `b` first, then by `a`, like matrices.
struct Quat {
    f32 x = 0.0f;
    f32 y = 0.0f;
    f32 z = 0.0f;
    f32 w = 1.0f; // default-constructed quaternions are the identity

    [[nodiscard]] static constexpr Quat identity() noexcept { return {}; }

    // Rotation of `angle` radians around the unit vector `axis`.
    [[nodiscard]] static Quat from_axis_angle(Vec3 axis, f32 angle) noexcept {
        const f32  half = 0.5f * angle;
        const Vec3 v    = axis * std::sin(half);
        return {v.x, v.y, v.z, std::cos(half)};
    }

    // Yaw, then pitch, then roll, each around the plane's own axes: the
    // order that keeps a banked turn readable (heading stays heading).
    [[nodiscard]] static Quat from_euler(Euler angles) noexcept;

    friend constexpr bool operator==(const Quat&, const Quat&) noexcept = default;
};

[[nodiscard]] constexpr f32 dot(Quat a, Quat b) noexcept {
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

[[nodiscard]] constexpr Quat operator*(Quat a, Quat b) noexcept {
    return {
        a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
        a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
        a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
    };
}

// Rotates a vector. Cheaper than building the matrix for a single vector.
[[nodiscard]] constexpr Vec3 operator*(Quat q, Vec3 v) noexcept {
    const Vec3 axis{q.x, q.y, q.z};
    const Vec3 t = 2.0f * cross(axis, v);
    return v + q.w * t + cross(axis, t);
}

// The inverse rotation (for a unit quaternion).
[[nodiscard]] constexpr Quat conjugate(Quat q) noexcept {
    return {-q.x, -q.y, -q.z, q.w};
}

[[nodiscard]] inline f32 length(Quat q) noexcept {
    return std::sqrt(dot(q, q));
}

// Repeated products slowly drift away from unit length: renormalize the
// quaternions that accumulate rotations.
[[nodiscard]] inline Quat normalize(Quat q) noexcept {
    const f32 len = length(q);
    G2T_ASSERT(len > 0.0f, "normalizing a zero quaternion");
    return {q.x / len, q.y / len, q.z / len, q.w / len};
}

inline Quat Quat::from_euler(Euler angles) noexcept {
    return from_axis_angle(kUp, angles.yaw) * from_axis_angle(kRight, angles.pitch) *
           from_axis_angle(-kForward, angles.roll);
}

// Constant-speed interpolation along the shortest arc between two rotations.
[[nodiscard]] inline Quat slerp(Quat from, Quat to, f32 t) noexcept {
    // q and -q are the same rotation: pick the sign that takes the short way.
    f32 cos_theta = dot(from, to);
    if (cos_theta < 0.0f) {
        to        = {-to.x, -to.y, -to.z, -to.w};
        cos_theta = -cos_theta;
    }

    // Nearly identical rotations: sin(θ) tends to zero and the slerp weights
    // become unstable, but the arc is so short that a straight line is exact
    // to within float precision.
    f32 weight_from = 1.0f - t;
    f32 weight_to   = t;
    if (cos_theta < 0.9995f) {
        const f32 theta     = std::acos(cos_theta);
        const f32 sin_theta = std::sin(theta);
        weight_from         = std::sin(weight_from * theta) / sin_theta;
        weight_to           = std::sin(weight_to * theta) / sin_theta;
    }
    return normalize(Quat{
        weight_from * from.x + weight_to * to.x,
        weight_from * from.y + weight_to * to.y,
        weight_from * from.z + weight_to * to.z,
        weight_from * from.w + weight_to * to.w,
    });
}

// The shortest rotation turning the unit vector `from` onto the unit
// vector `to` (C18: a streak along a view's axis). Opposite vectors: half a
// turn around some axis at right angles.
[[nodiscard]] inline Quat rotation_between(Vec3 from, Vec3 to) noexcept {
    const f32 w = 1.0f + dot(from, to);
    if (w < 1e-6f) {
        const Vec3 helper = std::fabs(from.x) < 0.9f ? kRight : kUp;
        return Quat::from_axis_angle(normalize(cross(from, helper)), kPi);
    }
    const Vec3 axis = cross(from, to);
    return normalize(Quat{axis.x, axis.y, axis.z, w});
}

// Angle of the rotation that takes `a` to `b`, in [0, π].
[[nodiscard]] inline f32 angle_between(Quat a, Quat b) noexcept {
    const f32 cos_half = std::fabs(dot(a, b));
    return 2.0f * std::acos(cos_half < 1.0f ? cos_half : 1.0f);
}

} // namespace g2t
