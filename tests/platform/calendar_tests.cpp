#include <g2t/platform/calendar.hpp>

#include <doctest/doctest.h>

// The device's day (C31: the daily challenge).

using namespace g2t;

TEST_CASE("calendar: the device's today is a real day") {
    const Day today = platform::today();
    CHECK(is_valid(today));
    CHECK(today.year >= 2026);
}
