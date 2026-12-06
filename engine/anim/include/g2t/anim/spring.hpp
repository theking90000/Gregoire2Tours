#pragma once

#include <g2t/core/math/scalar.hpp>
#include <g2t/core/types.hpp>

namespace g2t::anim {

namespace detail {

// How the offset from the target and the velocity evolve over one step:
// both are linear combinations of their values at the start of the step.
struct SpringStep {
    f32 offset_from_offset     = 1.0f;
    f32 offset_from_velocity   = 0.0f;
    f32 velocity_from_offset   = 0.0f;
    f32 velocity_from_velocity = 1.0f;
};

[[nodiscard]] SpringStep spring_step(f32 frequency, f32 damping_ratio, f32 dt) noexcept;

} // namespace detail

// A value pulled towards `target` by a damped spring.
//
//     Spring<Vec3> camera{.value = start, .frequency = 1.5f, .damping_ratio = 0.7f};
//     camera.target = plane_position;
//     camera.update(dt);
//
// Each update applies the exact solution of the damped oscillator over `dt`
// rather than integrating the forces step by step (Euler and its variants):
// those gain energy and explode once `dt` gets large next to the period, and
// their result depends on how time is split. The exact solution stays stable
// for any `dt` and gives the same motion at any frame rate, for the price of
// an exp() and, when it bounces, a sin() and a cos() per update.
template <Blendable T>
struct Spring {
    T value{};
    T velocity{};
    T target{};

    // Oscillations per second if nothing damped them: how stiff it feels.
    f32 frequency = 2.0f;
    // 1 settles as fast as possible without overshooting (critical damping);
    // below 1 it overshoots and bounces, 0 never stops; above 1 it crawls in.
    f32 damping_ratio = 1.0f;

    void update(f32 dt) noexcept {
        const detail::SpringStep step   = detail::spring_step(frequency, damping_ratio, dt);
        const T                  offset = value - target;
        value    = target + offset * step.offset_from_offset + velocity * step.offset_from_velocity;
        velocity = offset * step.velocity_from_offset + velocity * step.velocity_from_velocity;
    }
};

} // namespace g2t::anim
