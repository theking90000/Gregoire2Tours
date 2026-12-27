#include <g2t/core/math.hpp>
#include <g2t/view/crossing_flight.hpp>
#include <g2t/view/crossing_path.hpp>
#include <g2t/view/plane_attitude.hpp>
#include <g2t/world/world.hpp>

#include <cmath>

namespace g2t::view {

Quat CrossingFlight::apply(const CrossingPath& path, const sim::Flight& flight, Seconds time,
                           Vec3d& pilot, CameraRig& rig) noexcept {
    const auto* passage = path.passage();
    if (passage == nullptr || pilot.z < passage->start) {
        rank_.reset();
        return {};
    }
    const bool high = flight.soar == sim::Soar::Cruise;
    if (rank_ != passage->rank) {
        rank_ = passage->rank;
        high_ = high;
        released_.reset();
    }
    const bool roof_drop = flight.hop == sim::Hop::Air && flight.air_phase == sim::AirPhase::Fall &&
                           !flight.duck_on_landing;
    const bool input     = !flight.sideways.finished() ||
                           (flight.hop != sim::Hop::None && !roof_drop) || flight.held ||
                           flight.perch.active || !flight.impact.finished() || high_ != high ||
                           flight.soar == sim::Soar::Rise || flight.soar == sim::Soar::Fall;
    if (!released_ && input) {
        released_ = time;
    }
    const f32 control =
        released_ ? 1.0f - smoothstep(0, 0.42f, static_cast<f32>(time - *released_)) : 1.0f;
    const auto pose    = path.pose();
    const f32  upright = portrait_amount(rig.camera.aspect);
    const f32  sweep   = pose.orbit * control * lerp(1.0f, 0.76f, upright);
    const f32  crane =
        pose.climb * control * radians(lerp(high_ ? 8.0f : 17.0f, high_ ? 2.0f : 6.0f, upright));
    const f64 pull = pose.climb * control * (high_ ? 19.0 : 31.0);
    const f64 back = pilot.z - rig.eye.z + pull;
    // The local frame already points along the path. Pitch follows its
    // gradient; the roll leads each change in heading. Level horizon.
    const f32 lift = pose.lift * control * (high_ ? .035f : 1.0f);
    pilot.y += lift;
    rig.eye.x -= back * std::sin(sweep);
    rig.eye.y += lift + back * std::tan(crane) + pull * lerp(0.12f, 0.55f, upright);
    rig.eye.z = pilot.z - back * std::cos(sweep);
    rig.camera.forward =
        Quat::from_euler({.pitch = crane, .yaw = sweep * .91f}) * rig.camera.forward;
    rig.camera.fov_y += radians(4.0f) * pose.climb * control;
    return flight_rotation(pose.bank * control * (high_ ? .56f : 1.0f),
                           pose.pitch * control * (high_ ? .085f : 1.0f), 0);
}
} // namespace g2t::view
