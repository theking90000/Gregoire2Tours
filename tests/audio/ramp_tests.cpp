#include <g2t/audio/ramp.hpp>

#include <doctest/doctest.h>

using namespace g2t;
using audio::Ramp;

TEST_CASE("ramp: moves linearly and lands exactly on its target") {
    Ramp ramp{0.0f};
    ramp.set(1.0f, 4);
    CHECK(ramp.next() == doctest::Approx(0.0f));
    CHECK(ramp.next() == doctest::Approx(0.25f));
    CHECK(ramp.next() == doctest::Approx(0.5f));
    CHECK(ramp.next() == doctest::Approx(0.75f));
    CHECK(ramp.value() == 1.0f);
    CHECK_FALSE(ramp.moving());
    ramp.advance(100);
    CHECK(ramp.value() == 1.0f);
}

TEST_CASE("ramp: a new target starts from the value of this instant") {
    Ramp ramp{0.0f};
    ramp.set(1.0f, 1000);
    ramp.advance(400);
    CHECK(ramp.value() == doctest::Approx(0.4f));
    ramp.set(0.0f, 1000); // back down, from 0.4, never from 1
    CHECK(ramp.value() == doctest::Approx(0.4f));
    ramp.advance(500);
    CHECK(ramp.value() == doctest::Approx(0.2f));
    ramp.advance(500);
    CHECK(ramp.value() == 0.0f);
}

TEST_CASE("ramp: the same target again does not restart it") {
    Ramp ramp{0.0f};
    ramp.set(1.0f, 1000);
    ramp.advance(600);
    for (int i = 0; i < 10; ++i) {
        ramp.set(1.0f, 1000); // asked every frame: changes nothing
    }
    CHECK(ramp.frames_left() == 400);
    ramp.advance(400);
    CHECK(ramp.value() == 1.0f);
    ramp.set(1.0f, 1000); // reached: still nothing
    CHECK_FALSE(ramp.moving());
}

TEST_CASE("ramp: zero frames jumps; a long ramp does not drift") {
    Ramp ramp{0.3f};
    ramp.set(0.8f, 0);
    CHECK(ramp.value() == 0.8f);
    CHECK_FALSE(ramp.moving());

    // The music's crossfade: one bar, 73 500 frames, one frame at a time.
    Ramp bar{0.0f};
    bar.set(1.0f, 73'500);
    for (int i = 0; i < 36'750; ++i) {
        static_cast<void>(bar.next());
    }
    CHECK(bar.value() == doctest::Approx(0.5f).epsilon(1e-6));
    for (int i = 0; i < 36'750; ++i) {
        static_cast<void>(bar.next());
    }
    CHECK(bar.value() == 1.0f);
}
