#include <g2t/sim/controls.hpp>

#include <doctest/doctest.h>

#include <vector>

using namespace g2t;
using namespace g2t::sim;
using input::EventType;
using input::Key;

namespace {

input::Event key_down(Key key, bool repeat = false) {
    return {.type = EventType::KeyDown, .key = key, .repeat = repeat};
}

input::Event touch(EventType type, Vec2 position) {
    return {
        .type     = type,
        .kind     = input::PointerKind::Touch,
        .pointer  = 3,
        .position = position,
        .screen   = {400.0f, 800.0f},
    };
}

std::vector<Command> feed_all(Controls& controls, const std::vector<input::Event>& events) {
    std::vector<Command> commands;
    for (const input::Event& event : events) {
        if (const auto command = controls.feed(event)) {
            commands.push_back(*command);
        }
    }
    return commands;
}

} // namespace

TEST_CASE("arrows and WASD give the four directions") {
    CHECK(command_for(Key::Left) == Command::Left);
    CHECK(command_for(Key::Right) == Command::Right);
    CHECK(command_for(Key::Up) == Command::Up);
    CHECK(command_for(Key::Down) == Command::Down);
    CHECK(command_for(Key::A) == Command::Left);
    CHECK(command_for(Key::D) == Command::Right);
    CHECK(command_for(Key::W) == Command::Up);
    CHECK(command_for(Key::S) == Command::Down);
}

TEST_CASE("Escape and P pause, Space and Enter are the action") {
    CHECK(command_for(Key::Space) == Command::Action); // provisional (C06, then C12, C13)
    CHECK(command_for(Key::Enter) == Command::Action);
    CHECK(command_for(Key::Escape) == Command::Pause);
    CHECK(command_for(Key::P) == Command::Pause);
}

TEST_CASE("F does nothing: no more floor switching (C07, decision 12)") {
    CHECK_FALSE(command_for(Key::F));
}

TEST_CASE("other keys give nothing") {
    CHECK_FALSE(command_for(Key::Other));
    CHECK_FALSE(command_for(Key::Tab));
    CHECK_FALSE(command_for(Key::Q));
}

TEST_CASE("another binding table can be used") {
    constexpr KeyBinding kLeftHanded[] = {{.key = Key::J, .command = Command::Left}};
    CHECK(command_for(Key::J, kLeftHanded) == Command::Left);
    CHECK_FALSE(command_for(Key::Left, kLeftHanded));
}

TEST_CASE("swipes give their direction, a tap is the action (C06)") {
    using input::Direction;
    using input::Gesture;
    using input::GestureType;
    CHECK(command_for(Gesture{.type = GestureType::Swipe, .direction = Direction::Left}) ==
          Command::Left);
    CHECK(command_for(Gesture{.type = GestureType::Swipe, .direction = Direction::Right}) ==
          Command::Right);
    CHECK(command_for(Gesture{.type = GestureType::Swipe, .direction = Direction::Up}) ==
          Command::Up);
    CHECK(command_for(Gesture{.type = GestureType::Swipe, .direction = Direction::Down}) ==
          Command::Down);
    CHECK(command_for(Gesture{.type = GestureType::Tap}) == Command::Action);
}

TEST_CASE("holding a key gives a single command") {
    Controls   controls;
    const auto commands = feed_all(controls, {
                                                 key_down(Key::Left),
                                                 key_down(Key::Left, true),
                                                 key_down(Key::Left, true),
                                                 key_down(Key::Left, true),
                                                 {.type = EventType::KeyUp, .key = Key::Left},
                                                 key_down(Key::Left),
                                             });
    CHECK(commands == std::vector{Command::Left, Command::Left});
}

TEST_CASE("Controls turns swipes into commands and remembers the last gesture") {
    Controls controls;
    CHECK_FALSE(controls.last_gesture());
    const auto commands = feed_all(controls, {
                                                 touch(EventType::PointerDown, {0.5f, 0.5f}),
                                                 touch(EventType::PointerMove, {0.5f, 0.4f}),
                                                 touch(EventType::PointerUp, {0.5f, 0.4f}),
                                                 touch(EventType::PointerDown, {0.5f, 0.5f}),
                                                 touch(EventType::PointerUp, {0.5f, 0.5f}),
                                             });
    CHECK(commands == std::vector{Command::Up, Command::Action});
    const auto last =
        controls.last_gesture().value_or(input::Gesture{.type = input::GestureType::Swipe});
    CHECK(last.type == input::GestureType::Tap);
}

TEST_CASE("losing focus pauses, and forgets the contact in progress") {
    Controls   controls;
    const auto commands = feed_all(controls, {
                                                 touch(EventType::PointerDown, {0.5f, 0.5f}),
                                                 {.type = EventType::FocusLost},
                                                 touch(EventType::PointerMove, {0.5f, 0.3f}),
                                                 touch(EventType::PointerUp, {0.5f, 0.3f}),
                                                 {.type = EventType::FocusGained},
                                             });
    CHECK(commands == std::vector{Command::Pause});
}

TEST_CASE("command names") {
    CHECK(name(Command::Left) == "Left");
    CHECK(name(Command::Pause) == "Pause");
    CHECK(name(Command::Action) == "Action");
    CHECK(name(Command::Resume) == "Resume");
}

TEST_CASE("while paused, any key, tap or swipe resumes, and only that (C12)") {
    Controls   controls;
    const auto feed_paused = [&](const std::vector<input::Event>& events) {
        std::vector<Command> commands;
        for (const input::Event& event : events) {
            if (const auto command = controls.feed(event, true)) {
                commands.push_back(*command);
            }
        }
        return commands;
    };
    CHECK(feed_paused({key_down(Key::P)}) == std::vector{Command::Resume}); // P toggles
    CHECK(feed_paused({key_down(Key::Escape)}) == std::vector{Command::Resume});
    CHECK(feed_paused({key_down(Key::Space)}) == std::vector{Command::Resume});
    CHECK(feed_paused({key_down(Key::Left)}) == std::vector{Command::Resume}); // no move
    CHECK(feed_paused({key_down(Key::Q)}) == std::vector{Command::Resume});    // any key
    CHECK(feed_paused({key_down(Key::Q, true)}).empty());                      // not held ones
    CHECK(feed_paused({
              touch(EventType::PointerDown, {0.5f, 0.5f}),
              touch(EventType::PointerUp, {0.5f, 0.5f}),
          }) == std::vector{Command::Resume});
    CHECK(feed_paused({
              touch(EventType::PointerDown, {0.5f, 0.5f}),
              touch(EventType::PointerMove, {0.3f, 0.5f}),
              touch(EventType::PointerUp, {0.3f, 0.5f}),
          }) == std::vector{Command::Resume});
    // A focus loss still pauses: it must never resume.
    CHECK(feed_paused({{.type = EventType::FocusLost}}) == std::vector{Command::Pause});
}
