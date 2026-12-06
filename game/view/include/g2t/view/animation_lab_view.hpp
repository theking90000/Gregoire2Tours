#pragma once

#include <g2t/core/math/vec.hpp>
#include <g2t/input/gesture.hpp>
#include <g2t/sim/simulation.hpp>

#include <memory>
#include <optional>

namespace g2t::view {

class QuadBatch;

// Provisional view (C04, T8): the animation lab, flat coloured squares that
// show the anim module at work. Thrown away when C01 brings the real scene.
//
// Three square panels, side by side in landscape and stacked in portrait:
// - the input demo (C03, T7): a square moved on a 3 × 3 grid by the player's
//   commands, gliding with smooth_damp, two bars over it during a pause, and
//   below it a small pad lighting up the last swipe or tap;
// - one row per easing family, its In, Out and InOut curves going back and
//   forth;
// - a target jumping every 1.5 s, chased by a smooth_damp follower and a
//   Spring follower; a Timeline sequence going round its box; a keyframed
//   Curve plotted, with a marker running along it.
class AnimationLabView {
public:
    AnimationLabView();
    ~AnimationLabView();

    AnimationLabView(const AnimationLabView&)            = delete;
    AnimationLabView& operator=(const AnimationLabView&) = delete;
    AnimationLabView(AnimationLabView&&)                 = delete;
    AnimationLabView& operator=(AnimationLabView&&)      = delete;

    // How long the grid square takes, roughly, to glide to a new cell.
    static constexpr f32 kGridSmoothTime = 0.08f;

    // `alpha` in [0, 1) blends the simulation's previous and current states.
    // `last_gesture` and `now` (platform clock, like Gesture::time) drive the
    // gesture indicator.
    void render(const sim::Simulation& simulation, f32 alpha, f32 aspect_ratio,
                const std::optional<input::Gesture>& last_gesture, Seconds now) noexcept;

private:
    std::unique_ptr<QuadBatch> quads_;

    // The grid square, smoothed towards its cell (cell units).
    Vec2                   square_{};
    Vec2                   square_velocity_{};
    std::optional<Seconds> last_time_;
};

} // namespace g2t::view
