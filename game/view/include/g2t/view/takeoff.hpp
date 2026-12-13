#pragma once

#include <g2t/anim/ease.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/types.hpp>

namespace g2t::view {

// The take-off as the view plays it (C13, decisions 15 and 16; the
// gallery's `GO`, tools/gallery/interface.js, validated by the user). The
// rules only count its time (rules::Phase::TakingOff): the plane rolls from
// where it waits on the runway (world::Runway::wait), speeds up hard, noses
// up, lifts off and climbs to its riding height, levelling off, as the
// flight starts at the world's start. Times for the rules' 1 s: another
// duration scales them all.
//
// Fast (the user's request, 2026-12-13): the plane is already almost at its
// cruising speed when the player gives the first order.
struct TakeoffLook {
    // It starts at `start_share` of the flight's start speed, reaches it at
    // a steady rate in `accel`, then flies at it: the run from the runway to
    // the start is covered exactly (sim::FlightSettings::start_speed,
    // 150 m/s, gives the world's 147 m).
    f32     start_share = 0.9f;
    Seconds accel       = 0.4;
    // The wheels leave the runway (about 28 m rolled).
    Seconds lift_off = 0.2;
    // From the lift-off up to the riding height: the take-off's end.
    Seconds    climb      = 0.8;
    anim::Ease climb_ease = anim::Ease::SineInOut;
    // The nose comes up from `pitch_from` to the lift-off, then back to
    // level from `level_from` of the climb to its end (the gallery levels
    // off a little later, past the take-off's end: here the plane is level
    // as the player gets it).
    f32        pitch      = radians(18.0f);
    Seconds    pitch_from = 0.0;
    anim::Ease pitch_ease = anim::Ease::SineOut;
    f32        level_from = 0.45f;
    anim::Ease level_ease = anim::Ease::SineInOut;
    // The plane's centre over its wheels, while its model has not arrived
    // (then its own: half its height, 7.75 m).
    f32 wheels = 8.0f;

    // The race camera during the climb (decision 16): it follows the
    // plane's height this late, and stays up at the riding height by this
    // share of the plane's drop to the runway (upright, wide: the flatter
    // picture must keep the plane in it), so that the plane rolls low on
    // the screen and climbs into its place.
    Seconds camera_lag     = 0.2;
    f32     portrait_hold  = 0.3f;
    f32     landscape_hold = 0.1f;
};

// Where the plane is during the take-off, relative to where the flight
// starts (the world's start, at the riding height).
struct TakeoffPose {
    f32 behind = 0.0f; // metres before the start, along z
    f32 below  = 0.0f; // metres under the riding height
    f32 pitch  = 0.0f; // radians, nose up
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
