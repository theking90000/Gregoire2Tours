#include <g2t/core/fixed_step.hpp>
#include <g2t/core/time_control.hpp>

#include <doctest/doctest.h>

using namespace g2t;

TEST_CASE("TimeControl: speeds, pause and single steps") {
    TimeControl time(0.125);
    CHECK(time.normal());
    CHECK(time.frame(0.25) == 0.25);

    time.slower();
    CHECK(time.frame(0.25) == 0.125);
    time.slower();
    time.slower(); // no slower than the slowest
    CHECK(time.speed() == 0.25);
    CHECK(time.frame(0.25) == 0.0625);
    CHECK_FALSE(time.normal());
    time.faster();
    time.faster();
    time.faster();
    CHECK(time.speed() == 1.0);
    CHECK(time.normal());

    time.step_once(); // only while paused
    CHECK(time.frame(0.25) == 0.25);

    time.toggle_pause();
    CHECK(time.paused());
    CHECK(time.frame(0.25) == 0.0);
    time.step_once();
    time.step_once();
    CHECK(time.frame(0.25) == 0.125); // one whole step a frame
    CHECK(time.frame(0.25) == 0.125);
    CHECK(time.frame(0.25) == 0.0);
    time.step_once();
    time.toggle_pause(); // a step left over is dropped
    CHECK(time.frame(0.25) == 0.25);
}
