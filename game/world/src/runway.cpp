#include <g2t/core/math/scalar.hpp>
#include <g2t/sim/lanes.hpp>
#include <g2t/world/runway.hpp>

#include <cmath>

namespace g2t::world {

Runway runway_at(f64 start_distance, f32 base_y, const RunwaySettings& settings) noexcept {
    const f64             wait  = start_distance - static_cast<f64>(settings.run);
    const f64             start = wait - static_cast<f64>(settings.wait);
    const f64             end   = start + static_cast<f64>(settings.length);
    const f64             x     = sim::lane_x(1);
    const Vec3d           middle{x, base_y, 0.5 * (start + end)};
    const HangarSettings& shop   = settings.hangar;
    const f64             hangar = x + static_cast<f64>(shop.side);
    return {
        .model    = settings.model,
        .position = middle,
        .start    = start,
        .end      = end,
        .wait     = wait,
        .top      = settings.top,
        .hangar =
            {
                .model    = shop.model,
                .variant  = shop.variant,
                .position = {hangar, base_y, wait - static_cast<f64>(shop.back)},
                .yaw      = -0.5f * kPi,
                .door     = hangar + static_cast<f64>(shop.door),
                .floor    = settings.top,
            },
    };
}

bool Runway::in_clearing(Vec3d at, const RunwaySettings& settings) const noexcept {
    const auto clearing = static_cast<f64>(settings.clearing);
    return (at.z > start - clearing && at.z < end + clearing &&
            std::abs(at.x - position.x) < static_cast<f64>(settings.clearing_across)) ||
           hangar.in_clearing(at, settings.hangar);
}

bool Hangar::in_clearing(Vec3d at, const HangarSettings& settings) const noexcept {
    const auto clearing = static_cast<f64>(settings.clearing);
    return std::abs(at.x - position.x) < static_cast<f64>(settings.half_across) + clearing &&
           std::abs(at.z - position.z) < static_cast<f64>(settings.half_along) + clearing;
}

} // namespace g2t::world
