#include <g2t/input/touch_timing.hpp>

#include <doctest/doctest.h>

using namespace g2t;
using namespace g2t::input;

namespace {

Event touch(EventType type, Seconds time, f32 y = 0.5f) {
    return {
        .type     = type,
        .time     = time,
        .kind     = PointerKind::Touch,
        .pointer  = 1,
        .position = {0.5f, y},
    };
}

} // namespace

TEST_CASE("touch timing: a swipe's time from the finger landing, waits and bursts") {
    TouchTiming timing;
    timing.begin_frame(1.000);
    timing.feed(touch(EventType::PointerDown, 0.990, 0.8f));
    timing.begin_frame(1.016);
    timing.feed(touch(EventType::PointerMove, 1.010));
    timing.begin_frame(1.100); // late: three events at once
    timing.feed(touch(EventType::PointerMove, 1.030));
    timing.feed(touch(EventType::PointerMove, 1.050));
    const Event swipe = touch(EventType::PointerMove, 1.070);
    timing.feed(swipe);
    timing.gesture(swipe);

    const TouchReading r = timing.reading();
    CHECK(r.gesture_ms == doctest::Approx(80.0));
    CHECK(r.gesture_moves == 4);
    CHECK(r.gesture_start_y == doctest::Approx(0.8f));
    CHECK(r.wait_ms == doctest::Approx(30.0));
    CHECK(r.wait_ms_worst == doctest::Approx(70.0));
    CHECK(r.burst == 3);
    CHECK(r.burst_worst == 3);

    timing.feed({.type = EventType::FocusLost});
    CHECK(timing.reading().focus_losses == 1);

    // The worst values last one more window, then go.
    timing.begin_frame(6.0);
    CHECK(timing.reading().burst_worst == 3);
    CHECK(timing.reading().burst == 0);
    timing.begin_frame(11.0);
    CHECK(timing.reading().burst_worst == 0);
    CHECK(timing.reading().gesture_ms_worst == 0.0);
}
