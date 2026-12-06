#include <g2t/anim/spring.hpp>
#include <g2t/core/assert.hpp>

#include <cmath>

namespace g2t::anim::detail {

// The offset x from the target obeys x'' + 2ζω x' + ω² x = 0, with ω the
// angular frequency and ζ the damping ratio. Its solution over a step of
// length t depends on the sign of ζ² - 1.
SpringStep spring_step(f32 frequency, f32 damping_ratio, f32 dt) noexcept {
    G2T_ASSERT(frequency > 0.0f && damping_ratio >= 0.0f && dt >= 0.0f);
    const f32 omega = kTau * frequency;
    const f32 zeta  = damping_ratio;
    const f32 t     = dt;

    // Close to ζ = 1 the general formulas divide by numbers near zero; the
    // critical solution is the limit they tend to anyway.
    constexpr f32 kCriticalBand = 1e-4f;

    if (zeta < 1.0f - kCriticalBand) {
        // Under-damped: a sine wave in a shrinking envelope.
        const f32 alpha    = omega * std::sqrt(1.0f - zeta * zeta);
        const f32 envelope = std::exp(-zeta * omega * t);
        const f32 cos_term = envelope * std::cos(alpha * t);
        const f32 sin_term = envelope * std::sin(alpha * t) / alpha;
        return {
            .offset_from_offset     = cos_term + zeta * omega * sin_term,
            .offset_from_velocity   = sin_term,
            .velocity_from_offset   = -omega * omega * sin_term,
            .velocity_from_velocity = cos_term - zeta * omega * sin_term,
        };
    }

    if (zeta > 1.0f + kCriticalBand) {
        // Over-damped: the sum of a slow and a fast exponential decay.
        const f32 root      = std::sqrt(zeta * zeta - 1.0f);
        const f32 slow_rate = -omega * (zeta - root);
        const f32 fast_rate = -omega * (zeta + root);
        const f32 slow      = std::exp(slow_rate * t);
        const f32 fast      = std::exp(fast_rate * t);
        const f32 inv_gap   = 1.0f / (slow_rate - fast_rate);
        return {
            .offset_from_offset     = (slow_rate * fast - fast_rate * slow) * inv_gap,
            .offset_from_velocity   = (slow - fast) * inv_gap,
            .velocity_from_offset   = slow_rate * fast_rate * (fast - slow) * inv_gap,
            .velocity_from_velocity = (slow_rate * slow - fast_rate * fast) * inv_gap,
        };
    }

    // Critically damped: x(t) = (x0 + (v0 + ω x0) t) e^(-ω t).
    const f32 decay = std::exp(-omega * t);
    return {
        .offset_from_offset     = (1.0f + omega * t) * decay,
        .offset_from_velocity   = t * decay,
        .velocity_from_offset   = -omega * omega * t * decay,
        .velocity_from_velocity = (1.0f - omega * t) * decay,
    };
}

} // namespace g2t::anim::detail
