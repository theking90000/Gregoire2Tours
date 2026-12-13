#include <g2t/core/math/scalar.hpp>
#include <g2t/sim/flight.hpp>
#include <g2t/view/takeoff.hpp>

#include <doctest/doctest.h>

#include <cmath>

using namespace g2t;

namespace {

// The world's runway (world::RunwaySettings): the plane waits 259.875 m
// before the start, its centre 110 m under its riding height.
constexpr f32     kRun  = 259.875f;
constexpr f32     kDrop = 110.0f;
constexpr Seconds kTime = 1.2; // rules::RulesSettings::takeoff_time

view::TakeoffPose pose(Seconds time, Seconds duration = kTime) {
    return view::takeoff_pose(time, duration, kRun, kDrop);
}

constexpr Seconds kH = 1e-3;

// The speeds along z and up, m/s, measured on the poses.
f32 speed(Seconds t) {
    return (pose(t - kH).behind - pose(t + kH).behind) / static_cast<f32>(2.0 * kH);
}
f32 rise(Seconds t) {
    return (pose(t - kH).below - pose(t + kH).below) / static_cast<f32>(2.0 * kH);
}

} // namespace

TEST_CASE("take-off: from the runway to the flight's start, level (C13 decision 15)") {
    CHECK(view::TakeoffLook{}.length == doctest::Approx(kTime));
    for (const Seconds before : {-1.0, 0.0}) {
        const view::TakeoffPose waiting = pose(before);
        CHECK(waiting.behind == kRun);
        CHECK(waiting.below == kDrop);
        CHECK(waiting.pitch == 0.0f);
    }
    const view::TakeoffPose end = pose(kTime);
    CHECK(end.behind == doctest::Approx(0.0f));
    CHECK(end.below == doctest::Approx(0.0f));
    CHECK(end.pitch == doctest::Approx(0.0f));
    CHECK(end.speed == doctest::Approx(1.0f));
}

TEST_CASE("take-off: almost at cruising speed, a peak far above it, then braking to it") {
    const f32 cruise = sim::FlightSettings{}.start_speed;
    // The measured speed matches the pose's share: the run is the world's.
    for (const Seconds t : {0.1, 0.3, 0.6, 1.0}) {
        CAPTURE(t);
        CHECK(speed(t) == doctest::Approx(pose(t).speed * cruise).epsilon(0.01));
    }
    CHECK(speed(0.002) == doctest::Approx(0.9f * cruise).epsilon(0.01));
    CHECK(speed(0.35) == doctest::Approx(2.2f * cruise).epsilon(0.01));
    // Into the flight without a jolt: at the cruising speed, no longer
    // braking.
    CHECK(speed(kTime - 0.002) == doctest::Approx(cruise).epsilon(0.01));
    CHECK(pose(kTime - 0.01).speed == doctest::Approx(1.0f).epsilon(0.001));
    // The wheels leave the runway after about 27 m, far from its end (140 m
    // of runway ahead of where the plane waits).
    CHECK(kRun - pose(0.15).behind == doctest::Approx(26.5f).epsilon(0.01));
}

TEST_CASE("take-off: a climb seen frame by frame, the nose along the path") {
    CHECK(pose(0.15).below == doctest::Approx(kDrop));
    CHECK(pose(0.16).below < kDrop);
    // Never more than 3.5 m up between two frames at 60 Hz (the climb of
    // 0.5 s jumped 11 m).
    f32 below = kDrop;
    f32 pitch = 0.0f;
    for (int i = 0; i <= 72; ++i) {
        const Seconds           t  = i / 60.0;
        const view::TakeoffPose at = pose(t);
        CAPTURE(t);
        CHECK(below - at.below <= 3.5f);
        CHECK(at.below <= below); // always climbing
        // The nose never dips under the horizon, and comes back to level
        // gently at the top (it dived there: the user, 2026-12-13).
        CHECK(at.pitch >= 0.0f);
        CHECK(at.pitch < radians(40.0f));
        if (t > 0.8) {
            CHECK(at.pitch <= pitch);
            CHECK(pitch - at.pitch < radians(1.7f)); // the slope itself, rounded off
        }
        below = at.below;
        pitch = at.pitch;
    }
    // The nose comes up on the runway, then follows the path's slope,
    // a little late, and comes down to level under it.
    CHECK(pose(0.07).pitch > 0.0f);
    for (const Seconds t : {0.4, 0.6}) {
        CAPTURE(t);
        CHECK(std::abs(pose(t).pitch - std::atan2(rise(t), speed(t))) < radians(4.0f));
    }
    for (const Seconds t : {0.8, 1.0, 1.1}) {
        CAPTURE(t);
        CHECK(pose(t).pitch <= std::atan2(rise(t), speed(t)) + radians(0.5f));
    }
    // The top rounded off: the path's slope eases down to level.
    CHECK(std::atan2(rise(1.1), speed(1.1)) < radians(6.0f));
    CHECK(pose(1.15).below < 0.5f);
    // A longer take-off plays the same, slower.
    CHECK(pose(1.0, 2.4).below == doctest::Approx(pose(0.5).below));
    CHECK(pose(1.0, 2.4).behind == doctest::Approx(pose(0.5).behind));
}

TEST_CASE("take-off: the camera follows the climb hardly late, and not all of it (decision 16)") {
    const auto below = [](Seconds t, f32 aspect) {
        return view::takeoff_camera_below(t, kTime, kRun, kDrop, aspect);
    };
    constexpr f32 kUpright = 0.46f;
    constexpr f32 kWide    = 16.0f / 9.0f;
    // Waiting: up by 30 % of the drop upright, 10 % on a wide screen.
    CHECK(below(0.0, kUpright) == doctest::Approx(0.7f * kDrop));
    CHECK(below(0.0, kWide) == doctest::Approx(0.9f * kDrop));
    // 0.05 s late.
    CHECK(below(0.5, kUpright) == doctest::Approx(0.7f * pose(0.45).below));
    // The plane climbs into its place in the picture: under the camera's
    // centre on the runway, less and less so as it climbs.
    const auto under = [&](Seconds t) { return pose(t).below - below(t, kUpright); };
    CHECK(under(0.0) > under(0.5));
    CHECK(under(0.5) > under(1.0));
    CHECK(below(kTime, kUpright) < 0.5f); // in place, 0.05 s late
}

TEST_CASE("take-off: the nose comes down at an even pace that slows to the end, never diving") {
    // C13 T4, the user: « il faut qu'il pique moins vers la fin ». The nose
    // fell at 100 degrees a second 0.2 s before the end; now its fall is
    // no faster than 65 degrees a second (just after the peak), and slows
    // down over the last 0.4 s (no last-moment dip).
    const Seconds step = 1.0 / 120.0;
    f32           last = 1e9f; // the fall's rate a step before, after 0.8 s
    for (int i = 36; i <= 144; ++i) {
        const Seconds t = i * step;
        CAPTURE(t);
        const f32 fall = (pose(t).pitch - pose(t + step).pitch) / static_cast<f32>(step);
        CHECK(fall < radians(65.0f));
        if (t > kTime - 0.4) {
            CHECK(fall <= last + radians(0.5f));
            last = fall;
        }
    }
    CHECK(pose(kTime - 0.1).pitch < radians(2.5f)); // almost level as the flight starts
}

TEST_CASE("take-off: the race camera never under the plane, so that it never sinks into place") {
    for (const f32 aspect : {0.46f, 16.0f / 9.0f, 2.17f}) {
        for (int i = 0; i <= 120; ++i) {
            const Seconds t = i * 0.01;
            CAPTURE(aspect);
            CAPTURE(t);
            CHECK(view::takeoff_camera_below(t, kTime, kRun, kDrop, aspect) <= pose(t).below);
        }
    }
}
