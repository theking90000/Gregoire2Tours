#pragma once

#include <g2t/anim/ease.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/types.hpp>

namespace g2t::view {

// The take-off as the view plays it (C13, decisions 15 and 16; the
// gallery's `GO`, tools/gallery/interface.js). The rules only count its
// time (rules::Phase::TakingOff): the plane rolls from where it waits on the
// runway (world::Runway::wait), tears off it and climbs to its riding height
// in one go, faster than its cruising speed, then slows down to it as the
// flight starts at the world's start. Times for the rules' 0.8 s (`length`):
// another duration scales them all.
//
// Nervous and powerful (the user's requests, 2026-12-13): already almost at
// the cruising speed at the first order, a speed peak, a climb that starts
// hard and settles softly, the nose up then back with a little dip.
struct TakeoffLook {
    Seconds length = 0.8; // the whole take-off, in the look's seconds
    // The speed, in shares of the flight's start speed
    // (sim::FlightSettings::start_speed, 150 m/s): from `start_share` up to
    // `peak_share` at a steady rate in `boost`, then braking (quadratic, no
    // jolt) back to 1 at the end. The run from the runway to the start is
    // covered exactly (world::RunwaySettings::run: 146.25 m, as far as
    // 0.975 s at 150 m/s).
    f32     start_share = 0.9f;
    f32     peak_share  = 1.6f;
    Seconds boost       = 0.3;
    // The wheels leave the runway (about 19 m rolled).
    Seconds lift_off = 0.12;
    // From the lift-off up to the riding height, strong then soft.
    Seconds    climb      = 0.5;
    anim::Ease climb_ease = anim::Ease::CubicOut;
    // The nose comes up from `pitch_from` to the lift-off, then back to
    // level from `level_from` to the end, a little past it and back (a dip:
    // weight).
    f32        pitch      = radians(22.0f);
    Seconds    pitch_from = 0.0;
    anim::Ease pitch_ease = anim::Ease::SineOut;
    Seconds    level_from = 0.27;
    anim::Ease level_ease = anim::Ease::BackOut;
    // The plane's centre over its wheels, while its model has not arrived
    // (then its own: half its height, 7.75 m).
    f32 wheels = 8.0f;

    // The race camera during the climb (decision 16): it follows the
    // plane's height this late (hardly: it must not eat the climb), and
    // stays up at the riding height by this share of the plane's drop to
    // the runway (upright, wide: the flatter picture must keep the plane in
    // it), so that the plane rolls low on the screen and climbs into its
    // place. Its field of view widens with the speed peak, as in flight
    // (RunnerCameraSettings::speed_fov).
    Seconds camera_lag     = 0.05;
    f32     portrait_hold  = 0.3f;
    f32     landscape_hold = 0.1f;
};

// Where the plane is during the take-off, relative to where the flight
// starts (the world's start, at the riding height).
struct TakeoffPose {
    f32 behind = 0.0f; // metres before the start, along z
    f32 below  = 0.0f; // metres under the riding height
    f32 pitch  = 0.0f; // radians, nose up
    f32 speed  = 0.0f; // share of the flight's start speed (1 at the end)
};

// The pose `time` seconds into a take-off of `duration` (before it: waiting
// at the runway's start), the plane waiting `run` metres before the start
// and `drop` metres under its riding height. At the end: no offset, level.
[[nodiscard]] TakeoffPose takeoff_pose(Seconds time, Seconds duration, f32 run, f32 drop,
                                       const TakeoffLook& look = {}) noexcept;

// How far under the riding height the race camera centres itself at `time`
// into the take-off (decision 16), on a screen `aspect` wide for 1 high:
// the plane's drop `camera_lag` earlier, less the share it holds.
[[nodiscard]] f32 takeoff_camera_below(Seconds time, Seconds duration, f32 run, f32 drop,
                                       f32 aspect, const TakeoffLook& look = {}) noexcept;

} // namespace g2t::view
