#include <g2t/view/plane_attitude.hpp>

namespace g2t::view {

PlaneAttitude::PlaneAttitude(const PlaneAttitudeSettings& settings) noexcept : settings_(settings) {
}

void PlaneAttitude::update(Vec2 velocity, u32 edge_bumps, sim::Command last_bump, f32 dt) noexcept {
    if (!started_) {
        edge_bumps_ = edge_bumps; // bumps from before the first frame are old news
        started_    = true;
    }
    if (edge_bumps != edge_bumps_) {
        edge_bumps_ = edge_bumps;
        // Left is +x: the plane leans its left wing down, towards that edge.
        jolt(last_bump == sim::Command::Left ? 1.0f : -1.0f);
    }

    const f32 sideways = clamp(velocity.x / settings_.bank_speed, -1.0f, 1.0f);
    const f32 vertical = clamp(velocity.y / settings_.pitch_speed, -1.0f, 1.0f);
    bank_.target       = sideways * settings_.max_bank;
    yaw_.target        = sideways * settings_.max_yaw;
    pitch_.target      = vertical * settings_.max_pitch;

    for (anim::Spring<f32>* spring : {&bank_, &pitch_, &yaw_}) {
        spring->frequency     = spring == &pitch_ ? settings_.pitch_frequency : settings_.frequency;
        spring->damping_ratio = settings_.damping_ratio;
        spring->update(dt);
    }
}

void PlaneAttitude::jolt(f32 towards) noexcept {
    bank_.velocity += towards * settings_.edge_kick;
    yaw_.velocity -= towards * settings_.edge_yaw_kick;
    pitch_.velocity += settings_.edge_pitch_kick;
}

Quat PlaneAttitude::rotation() const noexcept {
    return flight_rotation(bank_.value, pitch_.value, yaw_.value);
}

Quat flight_rotation(f32 bank, f32 pitch, f32 yaw) noexcept {
    // Turned half a turn around y, a model facing -z faces +z: its pitch and
    // roll axes point the other way, its yaw axis does not.
    return Quat::from_euler({.pitch = -pitch, .yaw = yaw, .roll = -bank});
}

} // namespace g2t::view
