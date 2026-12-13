#include <g2t/core/math/scalar.hpp>
#include <g2t/sim/flight.hpp>
#include <g2t/view/takeoff.hpp>

#include <doctest/doctest.h>

using namespace g2t;

namespace {

// The world's runway (world::RunwaySettings): the plane waits 146.25 m
// before the start, its centre 110 m under its riding height.
constexpr f32     kRun  = 146.25f;
constexpr f32     kDrop = 110.0f;
constexpr Seconds kTime = 0.8; // rules::RulesSettings::takeoff_time

view::TakeoffPose pose(Seconds time, Seconds duration = kTime) {
    return view::takeoff_pose(time, duration, kRun, kDrop);
}

// The speed along z, m/s, measured on the poses.
f32 speed(Seconds t) {
    constexpr Seconds kH = 1e-3;
    return (pose(t - kH).behind - pose(t + kH).behind) / static_cast<f32>(2.0 * kH);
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

TEST_CASE("take-off: almost at cruising speed, a peak, then braking to it (2026-12-13)") {
    const f32 cruise = sim::FlightSettings{}.start_speed;
    // The measured speed matches the pose's share: the run is the world's.
    for (const Seconds t : {0.1, 0.3, 0.5, 0.7}) {
        CAPTURE(t);
        CHECK(speed(t) == doctest::Approx(pose(t).speed * cruise).epsilon(0.01));
    }
    CHECK(speed(0.002) == doctest::Approx(0.9f * cruise).epsilon(0.01));
    CHECK(speed(0.3) == doctest::Approx(1.6f * cruise).epsilon(0.01));
    // Into the flight without a jolt: at the cruising speed, no longer
    // braking.
    CHECK(speed(kTime - 0.002) == doctest::Approx(cruise).epsilon(0.01));
    CHECK(pose(kTime - 0.01).speed == doctest::Approx(1.0f).epsilon(0.001));
    // The wheels leave the runway after about 19 m, far from its end (140 m
    // of runway ahead of where the plane waits).
    CHECK(kRun - pose(0.12).behind == doctest::Approx(18.7f).epsilon(0.01));
}

TEST_CASE("take-off: tears off the runway and climbs hard, the nose up then back") {
    CHECK(pose(0.12).below == doctest::Approx(kDrop));
    CHECK(pose(0.13).below < kDrop);
    CHECK(pose(0.06).pitch > 0.0f);
    CHECK(pose(0.12).pitch == doctest::Approx(radians(22.0f)));
    // Strong at first: more than half the climb within its first quarter.
    CHECK(pose(0.12 + 0.125).below < 0.5f * kDrop);
    // Up by 0.62 s, then level.
    CHECK(pose(0.62).below == doctest::Approx(0.0f));
    f32  below  = kDrop;
    bool dipped = false;
    for (int i = 0; i <= 80; ++i) {
        const view::TakeoffPose at = pose(0.01 * i);
        CHECK(at.below <= below); // always climbing
        CHECK(at.pitch <= radians(22.0f) + 1e-5f);
        CHECK(at.pitch > radians(-4.0f)); // a little dip, no dive
        dipped = dipped || at.pitch < 0.0f;
        below  = at.below;
    }
    CHECK(dipped);
    // A longer take-off plays the same, slower.
    CHECK(pose(1.0, 1.6).below == doctest::Approx(pose(0.5).below));
    CHECK(pose(1.0, 1.6).behind == doctest::Approx(pose(0.5).behind));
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
    CHECK(below(0.3, kUpright) == doctest::Approx(0.7f * pose(0.25).below));
    // The plane climbs into its place in the picture: lower than the
    // camera's centre on the runway, above it during the climb, in place
    // at the end.
    CHECK(pose(0.0).below > below(0.0, kUpright));
    CHECK(pose(0.3).below < below(0.3, kUpright));
    CHECK(below(kTime, kUpright) == doctest::Approx(0.0f));
}
