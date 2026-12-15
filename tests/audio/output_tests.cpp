#include <g2t/audio/output.hpp>

#include <doctest/doctest.h>

using namespace g2t;
using namespace g2t::audio;

// The device itself is never opened in the tests (no sound card there): the
// mixer it calls is tested on its own (live_mixer_tests.cpp).

TEST_CASE("output: held in the background, even before it opens (C30)") {
    Output output; // never opened: no device in the tests
    CHECK_FALSE(output.is_held());
    output.hold(true);
    CHECK(output.is_held());
    CHECK_FALSE(output.is_suspended()); // closed: nothing to suspend
    output.hold(false);
    CHECK_FALSE(output.is_held());
    CHECK(output.blocks() == 0);
}
