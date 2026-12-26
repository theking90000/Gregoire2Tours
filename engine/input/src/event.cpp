#include <g2t/input/event.hpp>

#include <array>

namespace g2t::input {

std::string_view name(Key key) noexcept {
    static constexpr std::array<std::string_view, 10> kNamed = {
        "Other", "Left", "Right", "Up", "Down", "Space", "Enter", "Escape", "Tab", "Backspace",
    };
    static constexpr std::string_view kLetters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

    const auto index = static_cast<usize>(key);
    if (index < kNamed.size()) {
        return kNamed[index];
    }
    const usize letter = index - static_cast<usize>(Key::A);
    if (letter < kLetters.size()) {
        return kLetters.substr(letter, 1);
    }
    switch (key) {
    case Key::LeftBracket: return "[";
    case Key::RightBracket: return "]";
    default: return "?";
    }
}

std::string_view name(EventType type) noexcept {
    switch (type) {
    case EventType::KeyDown: return "KeyDown";
    case EventType::KeyUp: return "KeyUp";
    case EventType::Character: return "Character";
    case EventType::PointerDown: return "PointerDown";
    case EventType::PointerMove: return "PointerMove";
    case EventType::PointerUp: return "PointerUp";
    case EventType::PointerCancel: return "PointerCancel";
    case EventType::FocusLost: return "FocusLost";
    case EventType::FocusGained: return "FocusGained";
    case EventType::Scroll: return "Scroll";
    }
    return "?";
}

} // namespace g2t::input
