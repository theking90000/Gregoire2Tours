#include <g2t/core/fixed_step.hpp>

#include <doctest/doctest.h>

using namespace g2t;

// Durations are powers of two so the arithmetic is exact in binary floating
// point and the step boundaries are hit precisely.

TEST_CASE("FixedStepClock turns frame time into whole steps") {
    FixedStepClock clock(0.125);

    CHECK(clock.advance(0.0625) == 0);
    CHECK(clock.alpha() == doctest::Approx(0.5));

    CHECK(clock.advance(0.1875) == 2);
    CHECK(clock.alpha() == doctest::Approx(0.0));
}

TEST_CASE("FixedStepClock clamps long frames") {
    FixedStepClock clock(1.0 / 64.0);

    // e.g. the tab spent ten seconds in the background
    CHECK(clock.advance(10.0) == 16); // kMaxFrameTime (0.25 s) worth of steps
}

TEST_CASE("FixedStepClock exposes the time accumulated towards the next step") {
    FixedStepClock clock(0.125);
    CHECK(clock.accumulated() == 0.0);
    CHECK(clock.advance(0.1875) == 1);
    CHECK(clock.accumulated() == 0.0625);
    CHECK(clock.alpha() == doctest::Approx(0.5));
}
