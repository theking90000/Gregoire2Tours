#include <g2t/core/math/scalar.hpp>
#include <g2t/sim/flight.hpp>
#include <g2t/view/takeoff.hpp>

#include <doctest/doctest.h>

using namespace g2t;

namespace {

// The world's runway (world::RunwaySettings): the plane waits 147 m before
// the start, its centre 110 m under its riding height.
constexpr f32     kRun  = 147.0f;
constexpr f32     kDrop = 110.0f;
constexpr Seconds kTime = 1.0; // rules::RulesSettings::takeoff_time

view::TakeoffPose pose(Seconds time, Seconds duration = kTime) {
    return view::takeoff_pose(time, duration, kRun, kDrop);
}

} // namespace

TEST_CASE("take-off: from the runway to the flight's start, level (C13 decision 15)") {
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
}

TEST_CASE("take-off: speeds up to the flight's start speed, then flies at it") {
    const f32  start_speed = sim::FlightSettings{}.start_speed;
    const auto speed       = [](Seconds t) {
        constexpr Seconds kH = 1e-3;
        return (pose(t - kH).behind - pose(t + kH).behind) / static_cast<f32>(2.0 * kH);
    };
    // Almost at the cruising speed from the start (the user's request).
    CHECK(speed(0.002) == doctest::Approx(0.9f * start_speed).epsilon(0.01));
    CHECK(speed(0.2) == doctest::Approx(0.95f * start_speed).epsilon(0.01));
    CHECK(speed(0.6) == doctest::Approx(start_speed).epsilon(0.01));
    CHECK(speed(kTime - 0.01) == doctest::Approx(start_speed).epsilon(0.01));
    // The wheels leave the runway after about 28 m, far from its end (140 m
    // of runway ahead of where the plane waits).
    CHECK(kRun - pose(0.2).behind == doctest::Approx(27.75f).epsilon(0.01));
}

TEST_CASE("take-off: on the runway until the lift-off, the nose up at once") {
    CHECK(pose(0.2).below == doctest::Approx(kDrop));
    CHECK(pose(0.21).below < kDrop);
    CHECK(pose(0.1).pitch > 0.0f);
    CHECK(pose(0.2).pitch == doctest::Approx(radians(18.0f)));
    f32 below = kDrop;
    for (int i = 0; i <= 100; ++i) {
        const view::TakeoffPose at = pose(0.01 * i);
        CHECK(at.below <= below); // always climbing
        CHECK(at.pitch <= radians(18.0f) + 1e-5f);
        below = at.below;
    }
    // A longer take-off plays the same, slower.
    CHECK(pose(1.0, 2.0).below == doctest::Approx(pose(0.5).below));
    CHECK(pose(1.0, 2.0).behind == doctest::Approx(pose(0.5).behind));
}

TEST_CASE("take-off: the camera follows the climb late, and not all of it (decision 16)") {
    const auto below = [](Seconds t, f32 aspect) {
        return view::takeoff_camera_below(t, kTime, kRun, kDrop, aspect);
    };
    constexpr f32 kUpright = 0.46f;
    constexpr f32 kWide    = 16.0f / 9.0f;
    // Waiting: up by 30 % of the drop upright, 10 % on a wide screen.
    CHECK(below(0.0, kUpright) == doctest::Approx(0.7f * kDrop));
    CHECK(below(0.0, kWide) == doctest::Approx(0.9f * kDrop));
    // 0.2 s late: still where the plane was.
    CHECK(below(0.4, kUpright) == doctest::Approx(0.7f * pose(0.2).below));
    CHECK(below(0.6, kUpright) > 0.7f * pose(0.6).below);
    // The plane climbs into its place in the picture: lower than the
    // camera's centre on the runway, above it at the end.
    CHECK(pose(0.0).below > below(0.0, kUpright));
    CHECK(pose(kTime).below < below(kTime, kUpright));
}
