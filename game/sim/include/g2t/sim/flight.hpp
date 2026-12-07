#pragma once

#include <g2t/anim/ease.hpp>
#include <g2t/anim/tween.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>
#include <g2t/sim/command.hpp>
#include <g2t/sim/lanes.hpp>

namespace g2t::sim {

// Everything that shapes how the plane flies, in one place so it can be
// tuned live later (C19). Starting values: to be tuned by eye (C05, pause).
struct FlightSettings {
    // The grid the plane moves on.
    Lanes lanes = kLanes;

    // Changing lanes is short and crisp: fast at the start, soft on arrival
    // (decision 2). The time is for one lane; a longer or shorter move
    // (a change of mind halfway) scales it, down to half.
    f32        lane_change_time = 0.2f; // seconds
    anim::Ease lane_change_ease = anim::Ease::QuadOut;

    // Up and down are temporary (decision 4): a climb (or a dive) to the
    // next altitude, a hold there, then a gentle return to the cruise.
    f32        climb_time  = 0.25f; // seconds, for one altitude
    anim::Ease climb_ease  = anim::Ease::QuadOut;
    f32        hold_time   = 0.8f;  // seconds at the reached altitude
    f32        return_time = 0.45f; // seconds, for one altitude
    anim::Ease return_ease = anim::Ease::SineInOut;

    // The speed rises with the time played, then levels off (decision 6).
    // Provisional curve: the real one is tuned with the obstacles (C09).
    f32        start_speed     = 70.0f;  // m/s
    f32        top_speed       = 140.0f; // m/s
    f32        speed_ramp_time = 180.0f; // seconds of play to reach top_speed
    anim::Ease speed_ease      = anim::Ease::SineOut;
};

// The altitude the plane always comes back to.
inline constexpr i32 kCruiseAltitude = 1;

// The plane's flight, part of the simulation's state: where it really is,
// even halfway between two lanes (decision 1: collisions will test this
// position, C06). Trivially copyable, so the view can blend two of them.
//
//     Flight flight = Flight::start(settings);
//     flight.apply(Command::Left, settings);
//     flight.advance(kStep, settings);
//     draw_plane_at(flight.position());
struct Flight {
    f64     distance    = 0.0; // flown along +z, metres
    f32     speed       = 0.0f;
    Seconds flying_time = 0.0; // what the speed ramp follows

    // Where the plane is across the grid: x (+x on the left, seen from
    // behind) and y, metres.
    f32  x = 0.0f;
    f32  y = 0.0f;
    Vec2 velocity{}; // of x and y, m/s, over the last step

    // Where it is going: the lane it moves to (0 left, 1 middle, 2 right),
    // the altitude it climbs or dives to (0 low, 1 cruise, 2 high).
    i32 lane     = 1;
    i32 altitude = kCruiseAltitude;

    anim::Tween<f32> sideways;   // x, towards `lane`
    anim::Tween<f32> vertical;   // y, towards `altitude`
    Seconds          hold = 0.0; // left to stay at `altitude` once there

    // Commands refused at the grid's edge (decision 5): the view answers
    // each with a jolt of the wings, towards the edge.
    u32     edge_bumps = 0;
    Command last_bump  = Command::Left; // meaningful once edge_bumps > 0

    // A plane cruising in the middle lane, `distance` metres along.
    [[nodiscard]] static Flight start(const FlightSettings& settings, f64 distance = 0.0) noexcept;

    // Turns towards a new target at once, even in the middle of a move
    // (decision 3). Returns false for a command it refuses: a move off the
    // grid's edge (counted in edge_bumps), or Pause (not a move).
    bool apply(Command command, const FlightSettings& settings) noexcept;

    void advance(Seconds dt, const FlightSettings& settings) noexcept;

    [[nodiscard]] Vec3d position() const noexcept { return {x, y, distance}; }

    // 0 at the start speed, 1 at the top speed: what the view widens the
    // field of view with.
    [[nodiscard]] f32 speed_factor(const FlightSettings& settings) const noexcept;
};

} // namespace g2t::sim
