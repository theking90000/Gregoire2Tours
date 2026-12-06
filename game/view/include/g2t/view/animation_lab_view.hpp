#pragma once

#include <g2t/sim/simulation.hpp>

#include <memory>

namespace g2t::view {

class QuadBatch;

// Provisional view (C04, T8): the animation lab, flat coloured squares that
// show the anim module at work. Thrown away when C01 brings the real scene.
//
// Two square panels, side by side in landscape and stacked in portrait:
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

    // `alpha` in [0, 1) blends the simulation's previous and current states.
    void render(const sim::Simulation& simulation, f32 alpha, f32 aspect_ratio) noexcept;

private:
    std::unique_ptr<QuadBatch> quads_;
};

} // namespace g2t::view
