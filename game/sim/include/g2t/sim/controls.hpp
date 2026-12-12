#pragma once

#include <g2t/input/event.hpp>
#include <g2t/input/gesture.hpp>
#include <g2t/sim/command.hpp>

#include <optional>
#include <span>

namespace g2t::sim {

struct KeyBinding {
    input::Key key     = input::Key::Other;
    Command    command = Command::Pause;
};

// Keyboard layout of the game. Keys are physical positions: WASD is ZQSD on
// an AZERTY keyboard. Escape and P pause (browsers keep Escape for
// themselves in fullscreen); while paused, any key resumes (Controls::feed).
// Space and Enter are the action, like a tap (C06): provisional, the keys
// are to be reviewed with the menus (C13).
inline constexpr KeyBinding kKeyBindings[] = {
    {.key = input::Key::Left, .command = Command::Left},
    {.key = input::Key::Right, .command = Command::Right},
    {.key = input::Key::Up, .command = Command::Up},
    {.key = input::Key::Down, .command = Command::Down},
    {.key = input::Key::A, .command = Command::Left},
    {.key = input::Key::D, .command = Command::Right},
    {.key = input::Key::W, .command = Command::Up},
    {.key = input::Key::S, .command = Command::Down},
    {.key = input::Key::Space, .command = Command::Action}, // provisional (C12, C13)
    {.key = input::Key::Enter, .command = Command::Action},
    {.key = input::Key::Escape, .command = Command::Pause},
    {.key = input::Key::P, .command = Command::Pause},
};

// The command bound to `key`, if any.
[[nodiscard]] std::optional<Command>
command_for(input::Key key, std::span<const KeyBinding> bindings = kKeyBindings) noexcept;

// Swipes move in their direction. A tap is the action (C06): it starts and
// restarts a game.
[[nodiscard]] std::optional<Command> command_for(const input::Gesture& gesture) noexcept;

// Turns the raw events of a frame into commands, one event at a time: key
// presses through the key bindings (holding a key repeats nothing), pointer
// events through a GestureRecognizer, and a focus loss (window or tab left)
// into Pause. While the game is `paused`, any key press, tap or swipe is
// Resume, and only that (C12, decision 9: « a key or a touch resumes »):
// P and Escape bring the game back as they paused it.
//
//     for (const input::Event& event : events)
//         if (const auto command = controls.feed(event, game.paused())) { ... }
class Controls {
public:
    [[nodiscard]] std::optional<Command> feed(const input::Event& event,
                                              bool                paused = false) noexcept;

    // The last swipe or tap recognised, for on-screen feedback.
    [[nodiscard]] const std::optional<input::Gesture>& last_gesture() const noexcept {
        return last_gesture_;
    }

private:
    input::GestureRecognizer      gestures_;
    std::optional<input::Gesture> last_gesture_;
};

} // namespace g2t::sim
