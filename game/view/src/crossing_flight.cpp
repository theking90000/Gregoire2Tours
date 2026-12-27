#include <g2t/core/math.hpp>
#include <g2t/view/crossing_flight.hpp>
#include <g2t/view/plane_attitude.hpp>
#include <g2t/world/world.hpp>

#include <cmath>

namespace g2t::view {

namespace {

[[nodiscard]] bool clear(const world::Block* block) noexcept {
    return block != nullptr && block->transition() && block->end > block->start &&
           block->obstacle_count == 0 && block->coin_count == 0 && block->power_up_count == 0;
}

[[nodiscard]] bool manoeuvring(const sim::Flight& flight, bool dropping) noexcept {
    return !flight.sideways.finished() || (flight.hop != sim::Hop::None && !dropping) ||
           flight.held || flight.perch.active || !flight.impact.finished() ||
           flight.soar == sim::Soar::Rise || flight.soar == sim::Soar::Fall;
}

// Head toward the centre from either outside lane. From the middle lane,
// reversing the itinerary reverses the turn.
[[nodiscard]] f32 heading(const world::Block& block, i32 lane) noexcept {
    if (lane != 1) {
        return lane == 0 ? -1.0f : 1.0f;
    }
    return block.biome > block.next_biome ? 1.0f : -1.0f;
}

} // namespace

Quat CrossingFlight::apply(const world::Block* passage, const sim::Flight& flight, Seconds time,
                           Vec3d& pilot, CameraRig& rig) noexcept {
    if (!clear(passage)) {
        rank_.reset();
        return {};
    }
    const bool high     = flight.soar == sim::Soar::Cruise;
    const bool dropping = flight.hop == sim::Hop::Air && flight.air_phase == sim::AirPhase::Fall &&
                          !flight.duck_on_landing;
    if (rank_ != passage->rank) {
        roof_ = !high && (flight.floor_y > sim::kLanes.ground_height + 1.0f || dropping);
        rank_ = passage->rank;
        side_ = heading(*passage, flight.lane);
        high_ = high;
        released_.reset();
    }
    // Leave the first 4.5% clear for the tail and the final 19.5% for
    // reading the next obstacle from the ordinary chase camera.
    const f64 along = (pilot.z - passage->start) / (passage->end - passage->start);
    // A roof may continue a little way into the junction. Let the
    // automatic drop finish before starting a shorter, shallower turn.
    const f64 start = roof_ ? 0.34 : 0.045;
    const f32 t     = saturate(static_cast<f32>((along - start) / (0.805 - start)));
    if (!released_ && (manoeuvring(flight, roof_ && dropping && along < start) || high_ != high)) {
        released_ = time;
    }
    const f32 control =
        released_ ? 1.0f - smoothstep(0.0f, 0.42f, static_cast<f32>(time - *released_)) : 1.0f;
    if (t <= 0 || t >= 1 || control <= 0) {
        return {};
    }
    // A turn out, then a counter-bank to catch the runway. Keep the
    // afterburner's line of coins within the span of the aircraft.
    const f32 s       = std::sin(kPi * t);
    const f32 arc     = s * s * control * (roof_ ? 0.68f : 1.0f);
    const f32 steer   = 1.30f * s * std::sin(kTau * t) * control * (roof_ ? 0.8f : 1.0f);
    const f32 lift    = (high_ ? 5.0f : 72.0f) * arc;
    const f32 across  = (high_ ? 6.0f : 48.0f) * side_ * arc;
    const f32 upright = portrait_amount(rig.camera.aspect);
    const f32 sweep =
        side_ * arc * radians(lerp(high_ ? 13.0f : 32.0f, high_ ? 7.0f : 14.0f, upright));
    const f32 crane = arc * radians(lerp(high_ ? 7.0f : 14.0f, high_ ? 2.0f : 5.0f, upright));
    const f64 pull  = arc * (high_ ? 17.0 : 34.0);
    const f64 back  = pilot.z - rig.eye.z + pull;
    // Rotate the chase camera around the aircraft. Keep the horizon level,
    // the safe-area lens shift and the runner spring's unmodified anchor.
    pilot.x += across;
    pilot.y += lift;
    rig.eye.x += across - back * std::sin(sweep);
    rig.eye.y += lift + back * std::tan(crane) + pull * lerp(0.12f, 0.55f, upright);
    rig.eye.z          = pilot.z - back * std::cos(sweep);
    const Quat orbit   = Quat::from_euler({.pitch = crane, .yaw = sweep * 0.86f});
    rig.camera.forward = orbit * rig.camera.forward;
    rig.camera.fov_y += radians(4.0f) * arc;
    return flight_rotation(side_ * radians(high_ ? 30.0f : 49.0f) * steer,
                           radians(high_ ? 6.0f : 18.0f) * steer,
                           side_ * radians(high_ ? 5.0f : 14.0f) * steer);
}

} // namespace g2t::view
