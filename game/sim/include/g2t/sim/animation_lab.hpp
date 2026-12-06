#pragma once

#include <g2t/anim/spring.hpp>
#include <g2t/anim/timeline.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>

namespace g2t::sim {

// The lab's animated values at one simulation step. Each demo works in its
// own [-1, 1] box; the view decides where the boxes go on screen.
struct LabState {
    Vec2 target{};          // jumps somewhere else every kTargetPeriod
    Vec2 smooth_follower{}; // chases it with smooth_damp
    Vec2 spring_follower{}; // chases it with a bouncy Spring
    Vec2 sequence_position{};
    f32  sequence_size = 1.0f; // scale factor, 1 at rest
};

// Lets anim::StateBlend blend two lab states for rendering.
[[nodiscard]] LabState interpolate(const LabState& from, const LabState& to, f32 t) noexcept;

// Provisional (C04, T8): the stateful half of the animation lab, which shows
// the anim module at work until C01 brings the real scene. Followers and the
// Timeline sequence advance with the fixed simulation step, like real game
// objects will; animations that only depend on time (easing rows, Curve) are
// drawn by the view directly.
class AnimationLab {
public:
    static constexpr f32 kTargetPeriod = 1.5f; // seconds

    AnimationLab();

    void step(f32 dt) noexcept;

    [[nodiscard]] const LabState& state() const noexcept { return state_; }

private:
    void queue_sequence() noexcept;

    LabState state_;

    usize target_index_ = 0;
    f32   target_age_   = 0.0f;

    Vec2               smooth_velocity_{};
    anim::Spring<Vec2> spring_;

    anim::Timeline    timeline_;
    anim::Track<Vec2> sequence_position_;
    anim::Track<f32>  sequence_size_;
};

} // namespace g2t::sim
