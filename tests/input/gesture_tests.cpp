#include <g2t/input/gesture.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

#include <vector>

using namespace g2t;
using namespace g2t::input;

namespace {

constexpr Vec2 kPhone{390.0f, 844.0f}; // portrait, short side 390 px

// Builds synthetic event sequences; positions in pixels for readability.
struct Script {
    Vec2               screen = kPhone;
    Seconds            time   = 0.0;
    std::vector<Event> events;

    Script& pointer(EventType type, Vec2 pixels, PointerId id = 1,
                    PointerKind kind = PointerKind::Touch) {
        events.push_back({
            .type     = type,
            .time     = time,
            .kind     = kind,
            .pointer  = id,
            .position = {pixels.x / screen.x, pixels.y / screen.y},
            .screen   = screen,
        });
        return *this;
    }
    Script& down(Vec2 pixels, PointerId id = 1) {
        return pointer(EventType::PointerDown, pixels, id);
    }
    Script& move(Vec2 pixels, PointerId id = 1) {
        return pointer(EventType::PointerMove, pixels, id);
    }
    Script& up(Vec2 pixels, PointerId id = 1) { return pointer(EventType::PointerUp, pixels, id); }
    Script& cancel(Vec2 pixels, PointerId id = 1) {
        return pointer(EventType::PointerCancel, pixels, id);
    }
    Script& wait(Seconds seconds) {
        time += seconds;
        return *this;
    }
};

struct Recognized {
    Gesture gesture;
    usize   event_index; // which event produced it
};

std::vector<Recognized> run(const Script& script, GestureRecognizer recognizer = {}) {
    std::vector<Recognized> result;
    for (usize i = 0; i < script.events.size(); ++i) {
        if (const auto gesture = recognizer.feed(script.events[i])) {
            result.push_back({*gesture, i});
        }
    }
    return result;
}

// Pixels a swipe must travel on kPhone.
constexpr f32 kSwipePixels = kSwipeDistance * 390.0f;

} // namespace

TEST_CASE("a slow swipe is recognised during the movement, before the finger lifts") {
    Script script;
    script.down({200, 400});
    for (int i = 1; i <= 30; ++i) {
        script.wait(0.02).move({200.0f + static_cast<f32>(i) * 2.0f, 401});
    }
    script.wait(0.02).up({260, 401});

    const auto gestures = run(script);
    REQUIRE(gestures.size() == 1);
    CHECK(gestures[0].gesture.type == GestureType::Swipe);
    CHECK(gestures[0].gesture.direction == Direction::Right);
    CHECK(gestures[0].event_index < script.events.size() - 1); // not on the release
    // Reached at the first move past the threshold.
    const auto expected = static_cast<usize>(kSwipePixels / 2.0f + 0.999f);
    CHECK(gestures[0].event_index == expected);
    CHECK(gestures[0].gesture.time == doctest::Approx(script.events[expected].time));
}

TEST_CASE("a fast swipe in a single move is recognised") {
    Script script;
    script.down({200, 400}).wait(0.016).move({200, 300}).wait(0.016).up({200, 250});
    const auto gestures = run(script);
    REQUIRE(gestures.size() == 1);
    CHECK(gestures[0].gesture.type == GestureType::Swipe);
    CHECK(gestures[0].gesture.direction == Direction::Up);
    CHECK(gestures[0].event_index == 1);
}

TEST_CASE("a flick without any move event is recognised on release") {
    Script script;
    script.down({200, 400}).wait(0.03).up({120, 405});
    const auto gestures = run(script);
    REQUIRE(gestures.size() == 1);
    CHECK(gestures[0].gesture.type == GestureType::Swipe);
    CHECK(gestures[0].gesture.direction == Direction::Left);
}

TEST_CASE("the four directions follow the screen, y pointing down") {
    struct Case {
        Vec2      end{};
        Direction direction = Direction::Left;
    };
    constexpr Case kCases[] = {
        {{100, 400}, Direction::Left},
        {{300, 400}, Direction::Right},
        {{200, 300}, Direction::Up},
        {{200, 500}, Direction::Down},
    };
    for (const auto& c : kCases) {
        Script script;
        script.down({200, 400}).move(c.end).up(c.end);
        const auto gestures = run(script);
        REQUIRE(gestures.size() == 1);
        CHECK(gestures[0].gesture.direction == c.direction);
    }
}

TEST_CASE("a diagonal swipe takes its dominant axis") {
    Script right;
    right.down({200, 400}).move({240, 370}).up({240, 370});
    auto gestures = run(right);
    REQUIRE(gestures.size() == 1);
    CHECK(gestures[0].gesture.direction == Direction::Right);

    Script down;
    down.down({200, 400}).move({185, 440}).up({185, 440});
    gestures = run(down);
    REQUIRE(gestures.size() == 1);
    CHECK(gestures[0].gesture.direction == Direction::Down);
}

TEST_CASE("only one swipe per contact, even if the finger keeps going or turns") {
    Script script;
    script.down({200, 400}).move({260, 400}).move({330, 400}).move({330, 250}).move({100, 250});
    script.up({100, 250});
    const auto gestures = run(script);
    REQUIRE(gestures.size() == 1);
    CHECK(gestures[0].gesture.direction == Direction::Right);
}

TEST_CASE("a micro-movement stays a tap") {
    Script script;
    script.down({200, 400}).wait(0.05).move({202, 401}).wait(0.05).move({199, 403});
    script.wait(0.05).up({201, 402});
    const auto gestures = run(script);
    REQUIRE(gestures.size() == 1);
    CHECK(gestures[0].gesture.type == GestureType::Tap);
    CHECK(gestures[0].gesture.position.x == doctest::Approx(200.0f / kPhone.x));
    CHECK(gestures[0].gesture.position.y == doctest::Approx(400.0f / kPhone.y));
    CHECK(gestures[0].event_index == 3);
}

TEST_CASE("neither a tap nor a swipe: too far for a tap, too short for a swipe") {
    Script script;
    script.down({200, 400}).move({215, 400}).up({215, 400});
    CHECK(run(script).empty());

    // Wandering away then coming back is not a tap either.
    Script back;
    back.down({200, 400}).move({215, 400}).move({200, 400}).up({200, 400});
    CHECK(run(back).empty());
}

TEST_CASE("a long press is not a tap") {
    Script script;
    script.down({200, 400}).wait(kTapMaxDuration + 0.1).up({200, 400});
    CHECK(run(script).empty());
}

TEST_CASE("a second finger is ignored while the first one is down") {
    Script script;
    script.down({200, 400}, 1);
    script.down({100, 100}, 2).move({300, 100}, 2).up({300, 100}, 2); // would be a swipe
    script.move({200, 300}, 1).up({200, 300}, 1);
    script.move({50, 50}, 2); // finger 2 still around, but never pressed again
    const auto gestures = run(script);
    REQUIRE(gestures.size() == 1);
    CHECK(gestures[0].gesture.direction == Direction::Up);
    CHECK(gestures[0].event_index == 4);
}

TEST_CASE("a second finger can start a contact once the first one is up") {
    Script script;
    script.down({200, 400}, 1).down({100, 400}, 2).up({200, 400}, 1);
    script.move({200, 400}, 2).up({200, 400}, 2); // finger 2 was never followed
    script.down({100, 400}, 2).move({200, 400}, 2).up({200, 400}, 2);
    const auto gestures = run(script);
    REQUIRE(gestures.size() == 2);
    CHECK(gestures[0].gesture.type == GestureType::Tap);
    CHECK(gestures[1].gesture.type == GestureType::Swipe);
    CHECK(gestures[1].gesture.direction == Direction::Right);
}

TEST_CASE("a cancelled contact produces nothing") {
    Script script;
    script.down({200, 400}).move({210, 400}).cancel({210, 400}).up({210, 400});
    CHECK(run(script).empty());

    // and the next contact works normally
    script.down({200, 400}).move({100, 400}).up({100, 400});
    const auto gestures = run(script);
    REQUIRE(gestures.size() == 1);
    CHECK(gestures[0].gesture.direction == Direction::Left);
}

TEST_CASE("losing focus forgets the contact") {
    GestureRecognizer recognizer;
    Script            script;
    script.down({200, 400});
    CHECK_FALSE(recognizer.feed(script.events[0]));
    CHECK(recognizer.tracking());
    CHECK_FALSE(recognizer.feed({.type = EventType::FocusLost}));
    CHECK_FALSE(recognizer.tracking());
    script.move({200, 300}).up({200, 300});
    CHECK_FALSE(recognizer.feed(script.events[1]));
    CHECK_FALSE(recognizer.feed(script.events[2]));
}

TEST_CASE("pressing the followed contact again restarts it") {
    // The release was lost (it happened outside the window, say).
    Script script;
    script.down({200, 400}).move({205, 400}).down({50, 50}).move({50, 150}).up({50, 150});
    const auto gestures = run(script);
    REQUIRE(gestures.size() == 1);
    CHECK(gestures[0].gesture.direction == Direction::Down);
}

TEST_CASE("thresholds are relative to the screen's short side") {
    const f32 pixels = 30.0f; // above the threshold on a phone, below on a large window
    REQUIRE(pixels > kSwipePixels);

    Script phone;
    phone.down({200, 400}).move({200.0f + pixels, 400}).up({200.0f + pixels, 400});
    CHECK(run(phone).size() == 1);

    Script desktop;
    desktop.screen = {2560, 1440};
    desktop.down({1000, 700}).move({1000.0f + pixels, 700}).up({1000.0f + pixels, 700});
    CHECK(run(desktop).empty());

    // The same window in portrait or landscape: same threshold in pixels.
    for (const Vec2 screen : {Vec2{1440, 2560}, Vec2{2560, 1440}}) {
        Script script;
        script.screen    = screen;
        const f32 needed = kSwipeDistance * 1440.0f;
        script.down({500, 500}).move({500, 500.0f + needed * 0.95f});
        script.move({500, 500.0f + needed * 1.05f}).up({500, 600});
        const auto gestures = run(script);
        REQUIRE(gestures.size() == 1);
        CHECK(gestures[0].event_index == 2);
    }
}

TEST_CASE("the mouse swipes and taps like a finger") {
    Script script;
    script.screen = {1280, 720};
    script.pointer(EventType::PointerMove, {100, 100}, kMousePointer, PointerKind::Mouse); // hover
    script.pointer(EventType::PointerDown, {640, 360}, kMousePointer, PointerKind::Mouse);
    script.pointer(EventType::PointerMove, {640, 300}, kMousePointer, PointerKind::Mouse);
    script.pointer(EventType::PointerUp, {640, 300}, kMousePointer, PointerKind::Mouse);
    script.pointer(EventType::PointerDown, {640, 360}, kMousePointer, PointerKind::Mouse);
    script.pointer(EventType::PointerUp, {641, 360}, kMousePointer, PointerKind::Mouse);
    const auto gestures = run(script);
    REQUIRE(gestures.size() == 2);
    CHECK(gestures[0].gesture.type == GestureType::Swipe);
    CHECK(gestures[0].gesture.direction == Direction::Up);
    CHECK(gestures[0].gesture.kind == PointerKind::Mouse);
    CHECK(gestures[1].gesture.type == GestureType::Tap);
}

TEST_CASE("a touch and the mouse with the same identifier are different contacts") {
    Script script;
    script.down({200, 400}, kMousePointer); // touch #0
    script.pointer(EventType::PointerMove, {200, 200}, kMousePointer, PointerKind::Mouse);
    script.up({200, 400}, kMousePointer);
    const auto gestures = run(script);
    REQUIRE(gestures.size() == 1);
    CHECK(gestures[0].gesture.type == GestureType::Tap);
}

TEST_CASE("events without a screen size are ignored") {
    Script script;
    script.down({200, 400});
    script.events.push_back({.type = EventType::PointerMove, .pointer = 1, .position = {0, 0}});
    script.up({200, 400});
    const auto gestures = run(script);
    REQUIRE(gestures.size() == 1);
    CHECK(gestures[0].gesture.type == GestureType::Tap);
}

TEST_CASE("settings change the thresholds") {
    Script script;
    script.down({200, 400}).move({215, 400}).up({215, 400}); // 15 px of 390
    CHECK(run(script).empty());
    const auto gestures = run(script, GestureRecognizer({.swipe_distance = 0.03f}));
    REQUIRE(gestures.size() == 1);
    CHECK(gestures[0].gesture.type == GestureType::Swipe);
}

TEST_CASE("recognising gestures does not allocate") {
    Script script;
    for (int i = 0; i < 50; ++i) {
        script.down({200, 400}).move({200, 300}).up({200, 300});
        script.down({200, 400}).up({200, 400});
    }
    GestureRecognizer recognizer;
    usize             count  = 0;
    const usize       before = testing::allocation_count();
    for (const Event& event : script.events) {
        count += recognizer.feed(event) ? 1U : 0U;
    }
    CHECK(testing::allocation_count() == before);
    CHECK(count == 100);
}
