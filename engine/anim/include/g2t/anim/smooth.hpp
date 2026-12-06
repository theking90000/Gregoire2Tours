#pragma once

#include <g2t/core/math.hpp>

#include <cmath>

// Frame-rate independent smoothing: chasing a target that moves every frame.
//
// Both functions are exact solutions of their differential equation rather
// than per-frame approximations, so ten steps of 0.01 s land exactly where a
// single step of 0.1 s does: the motion is identical at 30, 60 or 144 Hz.
//
//     camera_position = damp(camera_position, plane_position, 0.15f, dt);
//     bank = smooth_damp(bank, target_bank, bank_velocity, 0.3f, dt);
namespace g2t::anim {

// ---------------------------------------------------------------- damp
// Exponential decay: covers half of the remaining distance every `half_life`
// seconds. Starts fast and slows down; responds instantly to a new target.

template <Blendable T>
[[nodiscard]] T damp(const T& current, const T& target, f32 half_life, f32 dt) noexcept {
    if (half_life <= 0.0f) {
        return target;
    }
    return lerp(target, current, std::exp2(-dt / half_life));
}

// Along the shortest arc; the result is wrapped into [-π, π).
[[nodiscard]] inline f32 damp_angle(f32 current, f32 target, f32 half_life, f32 dt) noexcept {
    return wrap_angle(damp(current, current + angle_delta(current, target), half_life, dt));
}

[[nodiscard]] inline Quat damp(Quat current, Quat target, f32 half_life, f32 dt) noexcept {
    if (half_life <= 0.0f) {
        return target;
    }
    return slerp(current, target, 1.0f - std::exp2(-dt / half_life));
}

// ---------------------------------------------------------------- smooth_damp
// A critically damped spring (the Game Programming Gems 4 formulation, also
// Unity's SmoothDamp): eases out of rest and into the target, without
// overshooting it when starting from rest. `smooth_time` is roughly the time
// to reach the target. The caller keeps `velocity` between frames.

template <Blendable T>
[[nodiscard]] T smooth_damp(const T& current, const T& target, T& velocity, f32 smooth_time,
                            f32 dt) noexcept {
    // Gems 4 approximates exp() with a polynomial to save cycles; the real
    // one is cheap today and makes the step exact, hence the frame-rate
    // independence.
    const f32 omega = 2.0f / std::fmax(smooth_time, 1e-4f);
    const f32 decay = std::exp(-omega * dt);

    const T offset  = current - target;
    const T impulse = (velocity + offset * omega) * dt;
    velocity        = (velocity - impulse * omega) * decay;
    return target + (offset + impulse) * decay;
}

// Along the shortest arc; the result is wrapped into [-π, π).
[[nodiscard]] inline f32 smooth_damp_angle(f32 current, f32 target, f32& velocity, f32 smooth_time,
                                           f32 dt) noexcept {
    const f32 unwrapped_target = current + angle_delta(current, target);
    return wrap_angle(smooth_damp(current, unwrapped_target, velocity, smooth_time, dt));
}

// Smooths the four components and renormalizes. `velocity` is the rate of
// change of those components, not a rotation: start it at zero.
[[nodiscard]] inline Quat smooth_damp(Quat current, Quat target, Vec4& velocity, f32 smooth_time,
                                      f32 dt) noexcept {
    // q and -q are the same rotation: chase the copy on the short side.
    if (dot(current, target) < 0.0f) {
        target = {-target.x, -target.y, -target.z, -target.w};
    }
    const Vec4 smoothed =
        smooth_damp(Vec4{current.x, current.y, current.z, current.w},
                    Vec4{target.x, target.y, target.z, target.w}, velocity, smooth_time, dt);
    const Quat result = normalize(Quat{smoothed.x, smoothed.y, smoothed.z, smoothed.w});
    // Renormalizing moved the value back onto the unit sphere; keep the
    // velocity tangent to it too, or it would keep pushing off the sphere.
    const Vec4 radial{result.x, result.y, result.z, result.w};
    velocity -= radial * dot(velocity, radial);
    return result;
}

} // namespace g2t::anim
