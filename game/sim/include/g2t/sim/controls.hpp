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
// an AZERTY keyboard. Space pauses as well as Escape, which browsers keep for
// themselves in fullscreen. F switches floors (provisional test control, C05).
inline constexpr KeyBinding kKeyBindings[] = {
    {.key = input::Key::Left, .command = Command::Left},
    {.key = input::Key::Right, .command = Command::Right},
    {.key = input::Key::Up, .command = Command::Up},
    {.key = input::Key::Down, .command = Command::Down},
    {.key = input::Key::A, .command = Command::Left},
    {.key = input::Key::D, .command = Command::Right},
    {.key = input::Key::W, .command = Command::Up},
    {.key = input::Key::S, .command = Command::Down},
    {.key = input::Key::Space, .command = Command::Pause},
    {.key = input::Key::Escape, .command = Command::Pause},
    {.key = input::Key::P, .command = Command::Pause},
    {.key = input::Key::F, .command = Command::SwitchFloor},
};

// The command bound to `key`, if any.
[[nodiscard]] std::optional<Command>
command_for(input::Key key, std::span<const KeyBinding> bindings = kKeyBindings) noexcept;

// Swipes move in their direction. Taps switch floors for now (provisional
// test control, C05, so that phones can try it too); later the menus (C12).
[[nodiscard]] std::optional<Command> command_for(const input::Gesture& gesture) noexcept;

// Turns the raw events of a frame into commands, one event at a time: key
// presses through the key bindings (holding a key repeats nothing), pointer
// events through a GestureRecognizer, and a focus loss (window or tab left)
// into Pause.
//
//     for (const input::Event& event : events)
//         if (const auto command = controls.feed(event)) { ... }
class Controls {
public:
    [[nodiscard]] std::optional<Command> feed(const input::Event& event) noexcept;

    // The last swipe or tap recognised, for on-screen feedback.
    [[nodiscard]] const std::optional<input::Gesture>& last_gesture() const noexcept {
        return last_gesture_;
    }

private:
    input::GestureRecognizer      gestures_;
    std::optional<input::Gesture> last_gesture_;
};

} // namespace g2t::sim
