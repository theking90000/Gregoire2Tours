#pragma once

#include <g2t/gfx/resource.hpp>
#include <g2t/sim/simulation.hpp>

namespace g2t::view {

// Bootstrap view: proves the whole chain (sim → view → gfx → shaders, on every
// backend) by spinning a triangle at the simulation's pace. To be replaced by
// the real scene.
class TriangleView {
public:
    TriangleView();

    // `alpha` in [0, 1) blends the simulation's previous and current states.
    void render(const sim::Simulation& simulation, f32 alpha, f32 aspect_ratio) noexcept;

private:
    gfx::Shader   shader_;
    gfx::Buffer   vertices_;
    gfx::Pipeline pipeline_;
};

} // namespace g2t::view
