#include <g2t/sim/controls.hpp>
#include <g2t/ui/buttons.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

#include <optional>
#include <vector>

using namespace g2t;
using input::EventType;
using sim::Command;

namespace {

constexpr Vec2         kPhone{390.0f, 844.0f}; // points, portrait
constexpr ui::ButtonId kPause = 1;
constexpr ui::ButtonId kOther = 2;

// The pause button's zone, top left of a phone, in points.
constexpr Rect kPauseZone{.min = {12.0f, 71.0f}, .max = {64.0f, 123.0f}};

[[nodiscard]] Rect normalized(const Rect& points) {
    return {
        .min = points.min * Vec2{1.0f / kPhone.x, 1.0f / kPhone.y},
        .max = points.max * Vec2{1.0f / kPhone.x, 1.0f / kPhone.y},
    };
}

[[nodiscard]] input::Event touch(EventType type, Vec2 points, input::PointerId id = 1,
                                 Seconds time = 0.0) {
    return {
        .type     = type,
        .time     = time,
        .kind     = input::PointerKind::Touch,
        .pointer  = id,
        .position = points * Vec2{1.0f / kPhone.x, 1.0f / kPhone.y},
        .screen   = kPhone,
    };
}

[[nodiscard]] ui::Buttons pause_button() {
    ui::Buttons buttons;
    buttons.add(kPause, normalized(kPauseZone));
    return buttons;
}

// What the app does with a frame's events: the buttons first, then the
// game's controls for whatever they did not claim.
struct Routed {
    std::vector<ui::ButtonId> pressed;
    std::vector<Command>      commands;
};

[[nodiscard]] Routed route(ui::Buttons& buttons, sim::Controls& controls,
                           const std::vector<input::Event>& events) {
    Routed routed;
    for (const input::Event& event : events) {
        const ui::ButtonResult result = buttons.feed(event);
        if (result.pressed) {
            routed.pressed.push_back(*result.pressed);
        }
        if (result.claimed) {
            continue;
        }
        if (const std::optional<Command> command = controls.feed(event)) {
            routed.commands.push_back(*command);
        }
    }
    return routed;
}

} // namespace

TEST_CASE("buttons: a tap on a button presses it, and is no tap for the game") {
    ui::Buttons   buttons = pause_button();
    sim::Controls controls;
    const Routed  routed = route(buttons, controls,
                                 {
                                     touch(EventType::PointerDown, {38.0f, 97.0f}),
                                     touch(EventType::PointerUp, {39.0f, 97.0f}),
                                 });
    CHECK(routed.pressed == std::vector{kPause});
    CHECK(routed.commands.empty());
}

TEST_CASE("buttons: a finger dragged far from the button never becomes a swipe") {
    ui::Buttons   buttons = pause_button();
    sim::Controls controls;
    const Routed  routed = route(buttons, controls,
                                 {
                                     touch(EventType::PointerDown, {38.0f, 97.0f}),
                                     touch(EventType::PointerMove, {120.0f, 97.0f}),
                                     touch(EventType::PointerMove, {250.0f, 97.0f}),
                                     touch(EventType::PointerUp, {250.0f, 97.0f}),
                                 });
    CHECK(routed.commands.empty()); // no Right
    CHECK(routed.pressed.empty());  // let go away from it: cancelled
}

TEST_CASE("buttons: a swipe that starts next to the button is the game's") {
    ui::Buttons   buttons = pause_button();
    sim::Controls controls;
    // Just right of the zone, crossing over the button on its way left.
    const Routed routed = route(buttons, controls,
                                {
                                    touch(EventType::PointerDown, {70.0f, 97.0f}),
                                    touch(EventType::PointerMove, {40.0f, 97.0f}),
                                    touch(EventType::PointerMove, {20.0f, 97.0f}),
                                    touch(EventType::PointerUp, {20.0f, 97.0f}),
                                });
    CHECK(routed.commands == std::vector{Command::Left});
    CHECK(routed.pressed.empty());
    // And a tap anywhere else is the game's action.
    const Routed tap = route(buttons, controls,
                             {
                                 touch(EventType::PointerDown, {200.0f, 500.0f}),
                                 touch(EventType::PointerUp, {200.0f, 500.0f}),
                             });
    CHECK(tap.commands == std::vector{Command::Action});
}

TEST_CASE("buttons: sliding off and back on still presses; held only while over it") {
    ui::Buttons buttons = pause_button();
    CHECK(buttons.feed(touch(EventType::PointerDown, {38.0f, 97.0f})).claimed);
    CHECK(buttons.held(kPause));
    CHECK(buttons.feed(touch(EventType::PointerMove, {150.0f, 97.0f})).claimed);
    CHECK_FALSE(buttons.held(kPause));
    CHECK(buttons.feed(touch(EventType::PointerMove, {40.0f, 100.0f})).claimed);
    CHECK(buttons.held(kPause));
    const ui::ButtonResult released = buttons.feed(touch(EventType::PointerUp, {40.0f, 100.0f}));
    CHECK(released.pressed == kPause);
    CHECK_FALSE(buttons.held(kPause));
}

TEST_CASE("buttons: one finger swipes while another presses the button") {
    ui::Buttons   buttons = pause_button();
    sim::Controls controls;
    const Routed  routed = route(buttons, controls,
                                 {
                                     touch(EventType::PointerDown, {200.0f, 600.0f}, 1),
                                     touch(EventType::PointerDown, {38.0f, 97.0f}, 2),
                                     touch(EventType::PointerMove, {200.0f, 520.0f}, 1),
                                     touch(EventType::PointerUp, {38.0f, 97.0f}, 2),
                                     touch(EventType::PointerUp, {200.0f, 520.0f}, 1),
                                 });
    CHECK(routed.commands == std::vector{Command::Up});
    CHECK(routed.pressed == std::vector{kPause});
}

TEST_CASE("buttons: a cancelled contact or a focus loss presses nothing") {
    ui::Buttons buttons = pause_button();
    CHECK(buttons.feed(touch(EventType::PointerDown, {38.0f, 97.0f})).claimed);
    const ui::ButtonResult cancelled =
        buttons.feed(touch(EventType::PointerCancel, {38.0f, 97.0f}));
    CHECK(cancelled.claimed);
    CHECK_FALSE(cancelled.pressed);

    CHECK(buttons.feed(touch(EventType::PointerDown, {38.0f, 97.0f})).claimed);
    // The game must still see the focus loss: it pauses.
    CHECK_FALSE(buttons.feed({.type = EventType::FocusLost}).claimed);
    CHECK_FALSE(buttons.held(kPause));
    const ui::ButtonResult after = buttons.feed(touch(EventType::PointerUp, {38.0f, 97.0f}));
    CHECK_FALSE(after.claimed);
    CHECK_FALSE(after.pressed);
}

TEST_CASE("buttons: a button gone from the screen before the release is not pressed") {
    ui::Buttons buttons = pause_button();
    CHECK(buttons.feed(touch(EventType::PointerDown, {38.0f, 97.0f})).claimed);
    buttons.clear(); // the next frame lays out no pause button (the game is paused)
    const ui::ButtonResult released = buttons.feed(touch(EventType::PointerUp, {38.0f, 97.0f}));
    CHECK(released.claimed); // still the button's contact: not a tap for the game
    CHECK_FALSE(released.pressed);
}

TEST_CASE("buttons: each contact presses the button it went down on") {
    ui::Buttons buttons = pause_button();
    buttons.add(kOther, normalized({.min = {300.0f, 71.0f}, .max = {380.0f, 123.0f}}));
    CHECK(buttons.feed(touch(EventType::PointerDown, {330.0f, 90.0f}, 7)).claimed);
    // Released over the other button: the one it went down on is not it.
    CHECK_FALSE(buttons.feed(touch(EventType::PointerUp, {38.0f, 97.0f}, 7)).pressed);
    CHECK(buttons.feed(touch(EventType::PointerDown, {330.0f, 90.0f}, 7)).claimed);
    CHECK(buttons.feed(touch(EventType::PointerUp, {331.0f, 91.0f}, 7)).pressed == kOther);
}

TEST_CASE("buttons: the mouse hovering over a button is not claimed") {
    ui::Buttons        buttons = pause_button();
    const input::Event hover{
        .type     = EventType::PointerMove,
        .kind     = input::PointerKind::Mouse,
        .pointer  = input::kMousePointer,
        .position = kPauseZone.center() * Vec2{1.0f / kPhone.x, 1.0f / kPhone.y},
        .screen   = kPhone,
    };
    CHECK_FALSE(buttons.feed(hover).claimed);
    CHECK_FALSE(buttons.feed({.type = EventType::KeyDown, .key = input::Key::P}).claimed);
}

TEST_CASE("buttons: routing a frame's touches never allocates") {
    ui::Buttons        buttons = pause_button();
    const input::Event down    = touch(EventType::PointerDown, {38.0f, 97.0f});
    const input::Event up      = touch(EventType::PointerUp, {38.0f, 97.0f});
    const usize        before  = testing::allocation_count();
    buttons.clear();
    buttons.add(kPause, normalized(kPauseZone));
    const bool claimed = buttons.feed(down).claimed;
    const auto pressed = buttons.feed(up).pressed;
    CHECK(testing::allocation_count() == before);
    CHECK(claimed);
    CHECK(pressed == kPause);
}
