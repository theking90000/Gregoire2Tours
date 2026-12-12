#include <g2t/sim/controls.hpp>

namespace g2t::sim {

std::optional<Command> command_for(input::Key key, std::span<const KeyBinding> bindings) noexcept {
    for (const KeyBinding& binding : bindings) {
        if (binding.key == key) {
            return binding.command;
        }
    }
    return std::nullopt;
}

std::optional<Command> command_for(const input::Gesture& gesture) noexcept {
    if (gesture.type == input::GestureType::Tap) {
        return Command::Action;
    }
    switch (gesture.direction) {
    case input::Direction::Left: return Command::Left;
    case input::Direction::Right: return Command::Right;
    case input::Direction::Up: return Command::Up;
    case input::Direction::Down: return Command::Down;
    }
    return std::nullopt;
}

std::optional<Command> Controls::feed(const input::Event& event, bool paused) noexcept {
    // Leaving the window or the tab pauses the game: the player cannot see it.
    if (event.type == input::EventType::FocusLost) {
        gestures_.reset();
        return Command::Pause;
    }
    if (event.type == input::EventType::KeyDown) {
        if (event.repeat) {
            return std::nullopt;
        }
        return paused ? Command::Resume : command_for(event.key);
    }
    if (const std::optional<input::Gesture> gesture = gestures_.feed(event)) {
        last_gesture_ = gesture;
        return paused ? Command::Resume : command_for(*gesture);
    }
    return std::nullopt;
}

} // namespace g2t::sim
