#pragma once

#include <g2t/core/math/box.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/sim/collision.hpp>
#include <g2t/sim/simulation.hpp>

#include <array>
#include <span>

namespace g2t::view {

// Calls `visit(box)` for every collision box of the world's obstacles
// between `from` and `to` (z) at `time`, as the simulation sees them
// (Environment: gather, then each shape's boxes, turned and placed),
// relative to `origin` (the precision far from the world's origin). At most
// `kMax` obstacles; never allocates. Used by the debug drawings (C19) and
// the fighter jets (C10).
//
//     for_each_obstacle_box(simulation.environment(), time, eye, z0, z1,
//                           [&](const Box& box) { lines.box(box, colour); });
template <usize kMax = 64, typename Visit>
void for_each_obstacle_box(const sim::Environment& environment, Seconds time, Vec3d origin,
                           f64 from, f64 to, const Visit& visit) noexcept {
    if (environment.obstacles == nullptr || environment.shapes == nullptr) {
        return;
    }
    std::array<sim::Obstacle, kMax> near{};
    const usize                     count = environment.obstacles->gather(from, to, time, near);
    for (const sim::Obstacle& obstacle : std::span(near).first(count)) {
        const Vec3 at    = relative_to(obstacle.position_at(time), origin);
        const auto turns = static_cast<u32>(obstacle.turn);
        for (const Box& shape : environment.shapes->boxes(obstacle.shape)) {
            visit(translated(quarter_turned(shape, turns), at));
        }
    }
}

} // namespace g2t::view
