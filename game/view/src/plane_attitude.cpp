#include <g2t/anim/smooth.hpp>
#include <g2t/view/plane_attitude.hpp>

#include <cmath>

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

    // Its life calms down at once in a move, comes back softly after it.
    const f32 moving = std::fmax(std::fabs(velocity.x), std::fabs(velocity.y));
    const f32 calm   = 1.0f - saturate(moving / settings_.life.quiet_speed);
    calm_            = calm < calm_ ? calm : anim::damp(calm_, calm, settings_.life.settle, dt);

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

void PlaneAttitude::live(f32 time, f32 speed_factor) noexcept {
    life_ = plane_life(time, speed_factor, calm_, settings_.life);
}

Quat PlaneAttitude::rotation() const noexcept {
    return flight_rotation(bank_.value + life_.bank, pitch_.value + life_.pitch, yaw_.value);
}

PlaneLife plane_life(f32 time, f32 speed_factor, f32 calm,
                     const PlaneLifeSettings& settings) noexcept {
    const f32 amount = settings.amount * saturate(calm) *
                       (settings.fade_in > 0.0f ? saturate(time / settings.fade_in) : 1.0f);
    if (amount <= 0.0f || time <= 0.0f) {
        return {};
    }
    // Two sines a non-multiple apart per motion, each its own: a swell in
    // [-1, 1] that does not repeat soon (as view::tremor_angles).
    const f32  slow  = kTau * time / settings.period;
    const auto swell = [&](f32 a, f32 b, f32 offset) {
        return 0.6f * std::sin((slow * a) + offset) + 0.4f * std::sin((slow * b) + 2.0f * offset);
    };
    const f32  fast   = kTau * settings.shiver_frequency * time;
    const f32  shiver = saturate(speed_factor);
    const auto buzz   = [&](f32 a, f32 b, f32 offset) {
        return shiver *
               (0.5f * std::sin((fast * a) + offset) + 0.5f * std::sin((fast * b) + offset));
    };
    return {
        .bank  = amount * ((settings.bank * swell(1.0f, 2.37f, 0.3f)) +
                           (settings.shiver_bank * buzz(1.0f, 1.31f, 0.7f))),
        .pitch = amount * settings.pitch * swell(1.29f, 3.07f, 1.7f),
        .lift  = amount * ((settings.lift * swell(0.83f, 1.91f, 2.6f)) +
                           (settings.shiver_lift * buzz(0.77f, 1.13f, 2.1f))),
    };
}

Quat flight_rotation(f32 bank, f32 pitch, f32 yaw) noexcept {
    // Turned half a turn around y, a model facing -z faces +z: its pitch and
    // roll axes point the other way, its yaw axis does not.
    return Quat::from_euler({.pitch = -pitch, .yaw = yaw, .roll = -bank});
}

} // namespace g2t::view
