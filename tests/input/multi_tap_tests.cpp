#include <g2t/input/multi_tap.hpp>

#include <doctest/doctest.h>

#include <vector>

using namespace g2t;
using namespace g2t::input;

namespace {

Event touch(EventType type, PointerId pointer, Seconds time,
            PointerKind kind = PointerKind::Touch) {
    return {.type = type, .time = time, .kind = kind, .pointer = pointer};
}

// Feeds `events`; what each one meant.
std::vector<MultiTapResult> feed(MultiTap& tap, const std::vector<Event>& events) {
    std::vector<MultiTapResult> results;
    results.reserve(events.size());
    for (const Event& event : events) {
        results.push_back(tap.feed(event));
    }
    return results;
}

[[nodiscard]] int taps(const std::vector<MultiTapResult>& results) {
    int count = 0;
    for (const MultiTapResult& result : results) {
        count += result.tap ? 1 : 0;
    }
    return count;
}

} // namespace

TEST_CASE("multi tap: three fingers down and up is a tap; the game never sees it") {
    MultiTap   tap;
    const auto results = feed(tap, {
                                       touch(EventType::PointerDown, 7, 0.00),
                                       touch(EventType::PointerDown, 8, 0.02),
                                       touch(EventType::PointerDown, 9, 0.03),
                                       touch(EventType::PointerMove, 8, 0.05),
                                       touch(EventType::PointerUp, 9, 0.10),
                                       touch(EventType::PointerUp, 7, 0.11),
                                       touch(EventType::PointerUp, 8, 0.12),
                                   });
    // The first finger reaches the controls, until the second lands and
    // cancels it.
    CHECK_FALSE(results.at(0).claimed);
    CHECK_FALSE(results.at(0).cancel.has_value());
    CHECK(results.at(1).claimed);
    CHECK(results.at(1).cancel == PointerId{7});
    for (usize i = 2; i < results.size(); ++i) {
        CHECK(results.at(i).claimed);
        CHECK_FALSE(results.at(i).cancel.has_value());
    }
    CHECK(taps(results) == 1);
    CHECK(results.back().tap);

    // Then a single finger is the game's again.
    const auto single =
        feed(tap, {touch(EventType::PointerDown, 7, 1.0), touch(EventType::PointerUp, 7, 1.1)});
    CHECK_FALSE(single.at(0).claimed);
    CHECK_FALSE(single.at(1).claimed);
    CHECK(taps(single) == 0);
}

TEST_CASE("multi tap: not a tap") {
    MultiTap tap;

    SUBCASE("two fingers: claimed, but no tap") {
        const auto results = feed(tap, {
                                           touch(EventType::PointerDown, 1, 0.0),
                                           touch(EventType::PointerDown, 2, 0.0),
                                           touch(EventType::PointerUp, 1, 0.1),
                                           touch(EventType::PointerUp, 2, 0.1),
                                       });
        CHECK(results.at(1).claimed);
        CHECK(results.at(3).claimed);
        CHECK(taps(results) == 0);
    }

    SUBCASE("four fingers") {
        const auto results = feed(tap, {
                                           touch(EventType::PointerDown, 1, 0.0),
                                           touch(EventType::PointerDown, 2, 0.0),
                                           touch(EventType::PointerDown, 3, 0.0),
                                           touch(EventType::PointerDown, 4, 0.0),
                                           touch(EventType::PointerUp, 1, 0.1),
                                           touch(EventType::PointerUp, 2, 0.1),
                                           touch(EventType::PointerUp, 3, 0.1),
                                           touch(EventType::PointerUp, 4, 0.1),
                                       });
        CHECK(taps(results) == 0);
    }

    SUBCASE("held too long") {
        const auto results = feed(tap, {
                                           touch(EventType::PointerDown, 1, 0.0),
                                           touch(EventType::PointerDown, 2, 0.0),
                                           touch(EventType::PointerDown, 3, 0.0),
                                           touch(EventType::PointerUp, 1, 0.8),
                                           touch(EventType::PointerUp, 2, 0.8),
                                           touch(EventType::PointerUp, 3, 0.8),
                                       });
        CHECK(taps(results) == 0);
    }

    SUBCASE("a finger taken over by the system") {
        const auto results = feed(tap, {
                                           touch(EventType::PointerDown, 1, 0.0),
                                           touch(EventType::PointerDown, 2, 0.0),
                                           touch(EventType::PointerDown, 3, 0.0),
                                           touch(EventType::PointerCancel, 1, 0.1),
                                           touch(EventType::PointerUp, 2, 0.1),
                                           touch(EventType::PointerUp, 3, 0.1),
                                       });
        CHECK(taps(results) == 0);
    }

    SUBCASE("a focus loss forgets the fingers") {
        const auto results = feed(tap, {
                                           touch(EventType::PointerDown, 1, 0.0),
                                           touch(EventType::PointerDown, 2, 0.0),
                                           touch(EventType::PointerDown, 3, 0.0),
                                           {.type = EventType::FocusLost, .time = 0.05},
                                           touch(EventType::PointerUp, 1, 0.1),
                                           touch(EventType::PointerUp, 2, 0.1),
                                           touch(EventType::PointerUp, 3, 0.1),
                                       });
        CHECK(taps(results) == 0);
        CHECK_FALSE(results.back().claimed);
    }

    SUBCASE("the mouse is never claimed") {
        const auto results =
            feed(tap, {
                          touch(EventType::PointerDown, kMousePointer, 0.0, PointerKind::Mouse),
                          touch(EventType::PointerUp, kMousePointer, 0.1, PointerKind::Mouse),
                      });
        CHECK_FALSE(results.at(0).claimed);
        CHECK_FALSE(results.at(1).claimed);
    }
}
