#pragma once

#include <g2t/anim/spring.hpp>
#include <g2t/core/math/quat.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/sim/command.hpp>

namespace g2t::view {

// How the plane leans into its moves on the screen (C05). The simulation
// owns where the plane is; the view only adds how it is turned. Starting
// values, to be tuned by eye.
struct PlaneAttitudeSettings {
    // Reached at the reference speeds (and no further).
    f32 max_bank    = radians(35.0f); // into a lane change
    f32 max_yaw     = radians(6.0f);  // the nose a little into it too
    f32 max_pitch   = radians(18.0f); // nose up in a jump, down in a duck
    f32 bank_speed  = 250.0f;         // m/s sideways for the full bank
    f32 pitch_speed = 120.0f;         // m/s up or down for the full pitch

    // Springs with a little overshoot: the plane settles with a wobble.
    f32 frequency     = 3.0f; // Hz
    f32 damping_ratio = 0.55f;
    // The pitch reacts faster: the nose snaps up at a jump's abrupt
    // take-off (decision 38).
    f32 pitch_frequency = 6.0f; // Hz

    // The jolt of hitting the grid's wall (decision 30), on top of the
    // simulation's impact: radians per second given to the bank (towards
    // the wall), to the yaw (the nose knocked away from it) and to the
    // pitch (nose up).
    f32 edge_kick       = 3.0f;
    f32 edge_yaw_kick   = 2.5f;
    f32 edge_pitch_kick = 2.5f;
};

// The plane's angles, in the plane's own terms: bank > 0 lowers its left
// wing (it moves to its left, +x), pitch > 0 lifts its nose, yaw > 0 turns
// it to its left.
//
//     attitude.update(flight.velocity, flight.edge_bumps, flight.last_bump, dt);
//     draw(plane_model, position, attitude.rotation());
class PlaneAttitude {
public:
    explicit PlaneAttitude(const PlaneAttitudeSettings& settings = {}) noexcept;

    // `velocity`: the plane's x and y speeds (sim::Flight::velocity).
    // `edge_bumps` and `last_bump`: sim::Flight's; each new bump jolts the
    // wings. `dt`: the animation's time step (zero during a pause).
    void update(Vec2 velocity, u32 edge_bumps, sim::Command last_bump, f32 dt) noexcept;

    // The jolt of a bump: the wall's, or the side of an obstacle (C06).
    // `towards`: where the plane hit, +1 its left (+x), -1 its right.
    void jolt(f32 towards) noexcept;

    [[nodiscard]] f32 bank() const noexcept { return bank_.value; }
    [[nodiscard]] f32 pitch() const noexcept { return pitch_.value; }
    [[nodiscard]] f32 yaw() const noexcept { return yaw_.value; }

    // The model's rotation (models face +z).
    [[nodiscard]] Quat rotation() const noexcept;

    [[nodiscard]] const PlaneAttitudeSettings& settings() const noexcept { return settings_; }

private:
    PlaneAttitudeSettings settings_;
    anim::Spring<f32>     bank_;
    anim::Spring<f32>     pitch_;
    anim::Spring<f32>     yaw_;
    u32                   edge_bumps_ = 0;
    bool                  started_    = false;
};

// The rotation of a model facing +z (the world's forward) for angles in the
// plane's own terms (see PlaneAttitude). Quat::from_euler is for a nose
// along kForward (-z): seen from there, the plane's left and its nose's
// pitch are mirrored.
[[nodiscard]] Quat flight_rotation(f32 bank, f32 pitch, f32 yaw) noexcept;

} // namespace g2t::view
