#pragma once

#include <g2t/anim/ease.hpp>
#include <g2t/core/math.hpp>

#include <concepts>

namespace g2t::anim {

// The natural way to blend each kind of value: straight lines for scalars and
// vectors, the shortest arc for rotations.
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

// One value going from `from` to `to` in `duration` seconds, along an easing
// curve. A plain struct for the simple cases where its owner drives it;
// sequences and handles are the Timeline's job.
//
//     Tween<f32> fade{.from = 0.0f, .to = 1.0f, .duration = 0.3f, .ease = Ease::QuadOut};
//     fade.update(dt);
//     draw_menu(fade.value());
template <Interpolable T>
struct Tween {
    T    from{};
    T    to{};
    f32  duration = 0.0f;
    Ease ease     = Ease::Linear;
    f32  elapsed  = 0.0f;

    void update(f32 dt) noexcept { elapsed = elapsed + dt < duration ? elapsed + dt : duration; }

    // Linear progress in [0, 1], before easing.
    [[nodiscard]] f32 progress() const noexcept {
        return duration > 0.0f ? saturate(elapsed / duration) : 1.0f;
    }

    [[nodiscard]] T value() const noexcept {
        return interpolate(from, to, anim::ease(ease, progress()));
    }

    [[nodiscard]] bool finished() const noexcept { return elapsed >= duration; }
};

} // namespace g2t::anim
