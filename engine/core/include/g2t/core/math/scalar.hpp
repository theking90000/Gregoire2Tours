#pragma once

#include <g2t/core/types.hpp>

#include <cmath>
#include <concepts>
#include <numbers>

namespace g2t {

inline constexpr f32 kPi  = std::numbers::pi_v<f32>;
inline constexpr f32 kTau = 2.0f * kPi;

[[nodiscard]] constexpr f32 radians(f32 degrees) noexcept {
    return degrees * (kPi / 180.0f);
}
[[nodiscard]] constexpr f32 degrees(f32 radians) noexcept {
    return radians * (180.0f / kPi);
}

[[nodiscard]] constexpr f32 clamp(f32 value, f32 low, f32 high) noexcept {
    if (value < low) {
        return low;
    }
    return high < value ? high : value;
}

[[nodiscard]] constexpr f32 saturate(f32 value) noexcept {
    return clamp(value, 0.0f, 1.0f);
}

// A value that blends linearly, component by component: f32 and the vectors,
// not quaternions (they need slerp).
template <typename T>
concept Blendable = requires(T a, f32 s) {
    { a + a } -> std::same_as<T>;
    { a - a } -> std::same_as<T>;
    { a * s } -> std::same_as<T>;
};

// Not clamped: t outside [0, 1] extrapolates, which overshooting easings rely on.
template <Blendable T>
[[nodiscard]] constexpr T lerp(const T& from, const T& to, f32 t) noexcept {
    return from + (to - from) * t;
}

// Where `value` sits between `from` and `to`: 0 at `from`, 1 at `to`.
[[nodiscard]] constexpr f32 inverse_lerp(f32 from, f32 to, f32 value) noexcept {
    return (value - from) / (to - from);
}

// Maps `value` from [in_low, in_high] to [out_low, out_high], without clamping.
[[nodiscard]] constexpr f32 remap(f32 value, f32 in_low, f32 in_high, f32 out_low,
                                  f32 out_high) noexcept {
    return lerp(out_low, out_high, inverse_lerp(in_low, in_high, value));
}

// Hermite ramp from 0 at `edge0` to 1 at `edge1`, flat at both ends.
[[nodiscard]] constexpr f32 smoothstep(f32 edge0, f32 edge1, f32 value) noexcept {
    const f32 t = saturate(inverse_lerp(edge0, edge1, value));
    return t * t * (3.0f - 2.0f * t);
}

// ---------------------------------------------------------------- angles
// Angles are radians. A heading can cross ±π between two frames: blending the
// raw numbers would then spin the long way round, hence these helpers.

// The same angle, brought into [-π, π).
[[nodiscard]] inline f32 wrap_angle(f32 angle) noexcept {
    return angle - kTau * std::floor((angle + kPi) / kTau);
}

// Signed shortest rotation from `from` to `to`, in [-π, π).
[[nodiscard]] inline f32 angle_delta(f32 from, f32 to) noexcept {
    return wrap_angle(to - from);
}

// Interpolates along the shortest arc; the result is wrapped into [-π, π).
[[nodiscard]] inline f32 lerp_angle(f32 from, f32 to, f32 t) noexcept {
    return wrap_angle(from + angle_delta(from, to) * t);
}

} // namespace g2t
