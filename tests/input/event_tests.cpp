#include <g2t/input/event.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

using namespace g2t;
using namespace g2t::input;

TEST_CASE("Event defaults describe nothing in particular") {
    const Event event{};
    CHECK(event.type == EventType::KeyDown);
    CHECK(event.key == Key::Other);
    CHECK_FALSE(event.repeat);
    CHECK_FALSE(event.is_pointer());
}

TEST_CASE("pointer events are recognised as such") {
    constexpr EventType kPointerTypes[] = {
        EventType::PointerDown,
        EventType::PointerMove,
        EventType::PointerUp,
        EventType::PointerCancel,
    };
    for (const EventType type : kPointerTypes) {
        CHECK(Event{.type = type}.is_pointer());
    }
    for (const EventType type : {
             EventType::KeyDown,
             EventType::KeyUp,
             EventType::FocusLost,
             EventType::FocusGained,
             EventType::Scroll,
         }) {
        CHECK_FALSE(Event{.type = type}.is_pointer());
    }
}

TEST_CASE("keys and event types have readable names") {
    CHECK(name(Key::Other) == "Other");
    CHECK(name(Key::Left) == "Left");
    CHECK(name(Key::Backspace) == "Backspace");
    CHECK(name(Key::A) == "A");
    CHECK(name(Key::W) == "W");
    CHECK(name(Key::Z) == "Z");
    CHECK(name(Key::LeftBracket) == "[");
    CHECK(name(Key::RightBracket) == "]");
    CHECK(name(EventType::PointerCancel) == "PointerCancel");
    CHECK(name(EventType::FocusGained) == "FocusGained");
    CHECK(name(EventType::Scroll) == "Scroll");
}

TEST_CASE("a frame of events fits in the queue without allocating") {
    const usize before = testing::allocation_count();
    EventQueue  events;
    for (usize i = 0; i < kMaxEventsPerFrame; ++i) {
        CHECK(events.push({
            .type     = EventType::PointerMove,
            .time     = static_cast<Seconds>(i) * 0.001,
            .kind     = PointerKind::Touch,
            .pointer  = 7,
            .position = {0.5f, 0.5f},
            .screen   = {390.0f, 844.0f},
        }));
    }
    CHECK_FALSE(events.push(Event{}));
    CHECK(events[kMaxEventsPerFrame - 1].time == doctest::Approx(0.255));
    events.clear();
    CHECK(testing::allocation_count() == before);
}
