#include <g2t/sim/lanes.hpp>
#include <g2t/world/runway.hpp>

#include <cmath>

namespace g2t::world {

Runway runway_at(f64 start_distance, f32 base_y, const RunwaySettings& settings) noexcept {
    const f64   wait  = start_distance - static_cast<f64>(settings.run);
    const f64   start = wait - static_cast<f64>(settings.wait);
    const f64   end   = start + static_cast<f64>(settings.length);
    const f64   x     = sim::lane_x(1);
    const Vec3d middle{x, base_y, 0.5 * (start + end)};
    return {
        .model    = settings.model,
        .position = middle,
        .start    = start,
        .end      = end,
        .wait     = wait,
        .top      = settings.top,
    };
}

bool Runway::in_clearing(Vec3d at, const RunwaySettings& settings) const noexcept {
    const auto clearing = static_cast<f64>(settings.clearing);
    return at.z > start - clearing && at.z < end + clearing &&
           std::abs(at.x - position.x) < static_cast<f64>(settings.clearing_across);
}

} // namespace g2t::world
