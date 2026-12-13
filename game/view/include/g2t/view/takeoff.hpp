#pragma once

#include <g2t/anim/ease.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/types.hpp>

namespace g2t::view {

// The take-off as the view plays it (C13, decisions 15 and 16; the
// gallery's `GO`, tools/gallery/interface.js). The rules only count its
// time (rules::Phase::TakingOff): the plane rolls from where it waits on the
// runway (world::Runway::wait), lifts off and climbs to its riding height,
// far faster than its cruising speed, then slows down to it as the flight
// starts at the world's start. Times for the rules' 1.2 s (`length`):
// another duration scales them all.
//
// The user's requests (2026-12-13): already almost at the cruising speed at
// the first order; the power is in the speed forwards (a peak at more than
// twice the cruising speed), the climb is long enough to be seen without
// jumps from frame to frame, the nose follows the path.
struct TakeoffLook {
    Seconds length = 1.2; // the whole take-off, in the look's seconds
    // The speed, in shares of the flight's start speed
    // (sim::FlightSettings::start_speed, 150 m/s): from `start_share` up to
    // `peak_share` at a steady rate in `boost`, then braking (quadratic, no
    // jolt) back to 1 at the end. The run from the runway to the start is
    // covered exactly (world::RunwaySettings::run: 259.875 m, as far as
    // 1.7325 s at 150 m/s).
    f32     start_share = 0.9f;
    f32     peak_share  = 2.2f;
    Seconds boost       = 0.35;
    // The wheels leave the runway (about 27 m rolled).
    Seconds lift_off = 0.15;
    // From the lift-off up to the riding height, at the take-off's end: off
    // at once, settling softly (no slow start).
    // A cubic Bézier (as CSS's): it leaves at about 1.8 times its mean
    // pace and arrives along a long flat handle, the top rounded off softly.
    Seconds           climb       = 1.05;
    anim::CubicBezier climb_curve = {.x1 = 0.25f, .y1 = 0.45f, .x2 = 0.45f, .y2 = 1.0f};
    // The nose follows the path's slope (about 38 degrees as it lifts off);
    // on the runway it comes up to it from `pitch_from`. Smoothed, a little
    // late (the mean slope over the last `pitch_smoothing`), and brought
    // back to level over the last `level` seconds (`level_ease`): it never
    // dips, it rounds off the top of the climb. Brought back from just
    // after the peak, slowly at first: the nose comes down at an even pace
    // that only slows down to the end (C13 T4, the user: it still dived at
    // the end, its nose falling at 100 degrees a second 0.2 s before it).
    Seconds    pitch_from      = 0.0;
    anim::Ease pitch_ease      = anim::Ease::SineOut;
    Seconds    pitch_smoothing = 0.15;
    Seconds    level           = 0.9;
    anim::Ease level_ease      = anim::Ease::SineIn;
    // The plane's centre over its wheels, while its model has not arrived
    // (then its own: half its height, 7.75 m).
    f32 wheels = 8.0f;

    // The race camera during the climb (decision 16): it follows the
    // plane's height this late (hardly: it must not eat the climb), and
    // stays up at the riding height by this share of the plane's drop to
    // the runway (upright, wide: the flatter picture must keep the plane in
    // it), so that the plane rolls low on the screen and climbs into its
    // place. Its field of view widens with the speed peak, as in flight
    // (RunnerCameraSettings::speed_fov). Never under the plane (C13 T4: on a
    // wide screen the lag put it there, and the plane then sank into its
    // place at the top, a dive).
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
