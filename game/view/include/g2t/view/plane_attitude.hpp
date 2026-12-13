#pragma once

#include <g2t/anim/spring.hpp>
#include <g2t/core/math/quat.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/sim/command.hpp>

namespace g2t::view {

// The plane alive in flight (C18, decision 7, on trial): a few slow swells
// at frequencies that are not multiples of each other (no visible repeat)
// on its bank, pitch and height, and a fine vibration growing with the
// speed, like a runner's stride. The view only: where the simulation puts
// the plane never changes. Calmed during a lane change or a jump, so those
// moves read clearly. Very light at first (the user, 2026-12-13: "or else
// very light"): about half of decision 7's values. `amount` scales it all:
// 0 turns it off.
struct PlaneLifeSettings {
    f32 amount = 1.0f;
    f32 bank   = radians(1.0f);  // the swells, at most
    f32 pitch  = radians(0.75f); //
    f32 lift   = 0.3f;           // m
    f32 period = 3.1f;           // s, of the slowest swell
    // The vibration, at the top speed (none at the start speed).
    f32 shiver_bank      = radians(0.25f);
    f32 shiver_lift      = 0.04f; // m
    f32 shiver_frequency = 9.0f;  // Hz
    // Moving across or up and down faster than this calms it all (m/s,
    // either way); it comes back over `settle` seconds (half-life), fades
    // at once.
    f32 quiet_speed = 20.0f;
    f32 settle      = 0.25f;
    // Grows from nothing over the first seconds of flight (no pop at the
    // end of the take-off).
    f32 fade_in = 1.0f;
};

// The plane's life at an instant: angles in the plane's own terms (see
// PlaneAttitude) and metres up.
struct PlaneLife {
    f32 bank  = 0.0f;
    f32 pitch = 0.0f;
    f32 lift  = 0.0f;
};

// The life `time` seconds into the flight (the time played: frozen by a
// pause, the same for the same time), at `speed_factor` (0 to 1,
// sim::Flight::speed_factor), `calm` of it left (1 in a straight flight, 0
// in the middle of a move). Deterministic, smooth.
[[nodiscard]] PlaneLife plane_life(f32 time, f32 speed_factor, f32 calm,
                                   const PlaneLifeSettings& settings = {}) noexcept;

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

    PlaneLifeSettings life; // C18
};

// The plane's angles, in the plane's own terms: bank > 0 lowers its left
// wing (it moves to its left, +x), pitch > 0 lifts its nose, yaw > 0 turns
// it to its left.
//
//     attitude.update(flight.velocity, flight.edge_bumps, flight.last_bump, dt);
//     attitude.live(play_time, flight.speed_factor(settings));
//     draw(plane_model, position + Vec3{0, attitude.life().lift, 0}, attitude.rotation());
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

    // The plane's life (C18) at `time` seconds of flight and `speed_factor`,
    // calmed by the moves update() last saw. Without a call, none.
    void live(f32 time, f32 speed_factor) noexcept;

    // Its life, already in rotation(); its lift is for the caller to add.
    [[nodiscard]] const PlaneLife& life() const noexcept { return life_; }

    [[nodiscard]] f32 bank() const noexcept { return bank_.value; }
    [[nodiscard]] f32 pitch() const noexcept { return pitch_.value; }
    [[nodiscard]] f32 yaw() const noexcept { return yaw_.value; }

    // The model's rotation (models face +z), its life included.
    [[nodiscard]] Quat rotation() const noexcept;

    [[nodiscard]] const PlaneAttitudeSettings& settings() const noexcept { return settings_; }

private:
    PlaneAttitudeSettings settings_;
    anim::Spring<f32>     bank_;
    anim::Spring<f32>     pitch_;
    anim::Spring<f32>     yaw_;
    PlaneLife             life_;
    f32                   calm_       = 1.0f; // of the life left (C18)
    u32                   edge_bumps_ = 0;
    bool                  started_    = false;
};

// The rotation of a model facing +z (the world's forward) for angles in the
// plane's own terms (see PlaneAttitude). Quat::from_euler is for a nose
// along kForward (-z): seen from there, the plane's left and its nose's
// pitch are mirrored.
[[nodiscard]] Quat flight_rotation(f32 bank, f32 pitch, f32 yaw) noexcept;

} // namespace g2t::view
