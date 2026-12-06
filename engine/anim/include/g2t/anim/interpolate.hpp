#pragma once

#include <g2t/core/math.hpp>

#include <concepts>

namespace g2t::anim {

// The natural way to blend each kind of value: straight lines for scalars and
// vectors, the shortest arc for rotations.
//
// A type of the game joins in by declaring its own `interpolate` next to it
// (found by argument-dependent lookup); tweens and StateBlend then accept it.
template <Blendable T>
[[nodiscard]] constexpr T interpolate(const T& from, const T& to, f32 t) noexcept {
    return lerp(from, to, t);
}

[[nodiscard]] inline Quat interpolate(Quat from, Quat to, f32 t) noexcept {
    return slerp(from, to, t);
}

template <typename T>
concept Interpolable = requires(T value, f32 t) {
    { interpolate(value, value, t) } -> std::same_as<T>;
};

// Blends the two latest simulation states for rendering.
//
// The simulation advances in fixed steps while frames come at any rate; the
// view draws the state `alpha` of the way between the previous step and the
// current one (`FixedStepClock::alpha()`), which shows motion one step late
// but without the judder of snapping to whole steps.
//
//     const StateBlend blend{clock.alpha()};
//     const Vec3 position = blend(previous.position, current.position); // lerp
//     const Quat attitude = blend(previous.attitude, current.attitude); // slerp
//     const f32  heading  = blend.angle(previous.heading, current.heading);
//
// Angles stored as plain f32 need `angle()`: a heading going from 179° to
// -179° must turn by 2°, not sweep back through 0°.
struct StateBlend {
    f32 alpha = 1.0f;

    template <Interpolable T>
    [[nodiscard]] T operator()(const T& previous, const T& current) const noexcept {
        return interpolate(previous, current, alpha);
    }

    [[nodiscard]] f32 angle(f32 previous, f32 current) const noexcept {
        return lerp_angle(previous, current, alpha);
    }
};

} // namespace g2t::anim
