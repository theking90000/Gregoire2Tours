#pragma once

#include <g2t/core/assert.hpp>
#include <g2t/core/types.hpp>

#include <cmath>
#include <concepts>

namespace g2t {

// Plain aggregates: `Vec3{1, 2, 3}`, `Vec3{}` is zero. Arithmetic is
// component-wise, including `a * b`, which scales each axis.

struct Vec2 {
    f32 x = 0.0f;
    f32 y = 0.0f;

    friend constexpr bool operator==(const Vec2&, const Vec2&) noexcept = default;
};

struct Vec3 {
    f32 x = 0.0f;
    f32 y = 0.0f;
    f32 z = 0.0f;

    friend constexpr bool operator==(const Vec3&, const Vec3&) noexcept = default;
};

struct Vec4 {
    f32 x = 0.0f;
    f32 y = 0.0f;
    f32 z = 0.0f;
    f32 w = 0.0f;

    friend constexpr bool operator==(const Vec4&, const Vec4&) noexcept = default;
};

// The axes of a view: right-handed, Y up, looking down -Z (OpenGL style), as
// look_at and Quat::from_euler expect. Not the game's direction of flight:
// the world and the models face +Z, so the plane's own forward is -kForward
// and its right is -kRight (math.hpp).
inline constexpr Vec3 kRight{1.0f, 0.0f, 0.0f};
inline constexpr Vec3 kUp{0.0f, 1.0f, 0.0f};
inline constexpr Vec3 kForward{0.0f, 0.0f, -1.0f};

// ---------------------------------------------------------------- Vec2

[[nodiscard]] constexpr Vec2 operator+(Vec2 a, Vec2 b) noexcept {
    return {a.x + b.x, a.y + b.y};
}
[[nodiscard]] constexpr Vec2 operator-(Vec2 a, Vec2 b) noexcept {
    return {a.x - b.x, a.y - b.y};
}
[[nodiscard]] constexpr Vec2 operator*(Vec2 a, Vec2 b) noexcept {
    return {a.x * b.x, a.y * b.y};
}
[[nodiscard]] constexpr Vec2 operator*(Vec2 v, f32 s) noexcept {
    return {v.x * s, v.y * s};
}
[[nodiscard]] constexpr Vec2 operator*(f32 s, Vec2 v) noexcept {
    return v * s;
}
[[nodiscard]] constexpr Vec2 operator/(Vec2 v, f32 s) noexcept {
    return {v.x / s, v.y / s};
}
[[nodiscard]] constexpr Vec2 operator-(Vec2 v) noexcept {
    return {-v.x, -v.y};
}

[[nodiscard]] constexpr f32 dot(Vec2 a, Vec2 b) noexcept {
    return a.x * b.x + a.y * b.y;
}

// ---------------------------------------------------------------- Vec3

[[nodiscard]] constexpr Vec3 operator+(Vec3 a, Vec3 b) noexcept {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
[[nodiscard]] constexpr Vec3 operator-(Vec3 a, Vec3 b) noexcept {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
[[nodiscard]] constexpr Vec3 operator*(Vec3 a, Vec3 b) noexcept {
    return {a.x * b.x, a.y * b.y, a.z * b.z};
}
[[nodiscard]] constexpr Vec3 operator*(Vec3 v, f32 s) noexcept {
    return {v.x * s, v.y * s, v.z * s};
}
[[nodiscard]] constexpr Vec3 operator*(f32 s, Vec3 v) noexcept {
    return v * s;
}
[[nodiscard]] constexpr Vec3 operator/(Vec3 v, f32 s) noexcept {
    return {v.x / s, v.y / s, v.z / s};
}
[[nodiscard]] constexpr Vec3 operator-(Vec3 v) noexcept {
    return {-v.x, -v.y, -v.z};
}

[[nodiscard]] constexpr f32 dot(Vec3 a, Vec3 b) noexcept {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

[[nodiscard]] constexpr Vec3 cross(Vec3 a, Vec3 b) noexcept {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

// Component by component.
// Component `axis` of `v`: 0 is x, 1 y, 2 z (loops over the axes).
[[nodiscard]] constexpr f32 component(Vec3 v, usize axis) noexcept {
    switch (axis) {
    case 0: return v.x;
    case 1: return v.y;
    default: return v.z;
    }
}

// The vector of length `length` along axis `axis` (0 x, 1 y, 2 z).
[[nodiscard]] constexpr Vec3 along_axis(usize axis, f32 length = 1.0f) noexcept {
    switch (axis) {
    case 0: return {length, 0.0f, 0.0f};
    case 1: return {0.0f, length, 0.0f};
    default: return {0.0f, 0.0f, length};
    }
}

[[nodiscard]] constexpr Vec3 min(Vec3 a, Vec3 b) noexcept {
    return {a.x < b.x ? a.x : b.x, a.y < b.y ? a.y : b.y, a.z < b.z ? a.z : b.z};
}
[[nodiscard]] constexpr Vec3 max(Vec3 a, Vec3 b) noexcept {
    return {a.x > b.x ? a.x : b.x, a.y > b.y ? a.y : b.y, a.z > b.z ? a.z : b.z};
}

// ---------------------------------------------------------------- Vec4

[[nodiscard]] constexpr Vec4 operator+(Vec4 a, Vec4 b) noexcept {
    return {a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w};
}
[[nodiscard]] constexpr Vec4 operator-(Vec4 a, Vec4 b) noexcept {
    return {a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w};
}
[[nodiscard]] constexpr Vec4 operator*(Vec4 a, Vec4 b) noexcept {
    return {a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w};
}
[[nodiscard]] constexpr Vec4 operator*(Vec4 v, f32 s) noexcept {
    return {v.x * s, v.y * s, v.z * s, v.w * s};
}
[[nodiscard]] constexpr Vec4 operator*(f32 s, Vec4 v) noexcept {
    return v * s;
}
[[nodiscard]] constexpr Vec4 operator/(Vec4 v, f32 s) noexcept {
    return {v.x / s, v.y / s, v.z / s, v.w / s};
}
[[nodiscard]] constexpr Vec4 operator-(Vec4 v) noexcept {
    return {-v.x, -v.y, -v.z, -v.w};
}

[[nodiscard]] constexpr f32 dot(Vec4 a, Vec4 b) noexcept {
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

// ---------------------------------------------------------------- all vectors

template <typename V>
concept Vector = requires(V v, f32 s) {
    { v + v } -> std::same_as<V>;
    { v - v } -> std::same_as<V>;
    { v * s } -> std::same_as<V>;
    { v / s } -> std::same_as<V>;
    { dot(v, v) } -> std::same_as<f32>;
};

template <Vector V>
constexpr V& operator+=(V& a, V b) noexcept {
    return a = a + b;
}
template <Vector V>
constexpr V& operator-=(V& a, V b) noexcept {
    return a = a - b;
}
template <Vector V>
constexpr V& operator*=(V& v, f32 s) noexcept {
    return v = v * s;
}
template <Vector V>
constexpr V& operator/=(V& v, f32 s) noexcept {
    return v = v / s;
}

template <Vector V>
[[nodiscard]] constexpr f32 length_squared(V v) noexcept {
    return dot(v, v);
}

template <Vector V>
[[nodiscard]] inline f32 length(V v) noexcept {
    return std::sqrt(dot(v, v));
}

template <Vector V>
[[nodiscard]] inline f32 distance(V a, V b) noexcept {
    return length(b - a);
}

// The direction of `v`. A zero vector has no direction: that is a bug at the
// call site, use `normalize_or_zero` where it can legitimately happen.
template <Vector V>
[[nodiscard]] inline V normalize(V v) noexcept {
    const f32 len = length(v);
    G2T_ASSERT(len > 0.0f, "normalizing a zero vector");
    return v / len;
}

template <Vector V>
[[nodiscard]] inline V normalize_or_zero(V v) noexcept {
    const f32 len = length(v);
    return len > 0.0f ? v / len : V{};
}

} // namespace g2t
