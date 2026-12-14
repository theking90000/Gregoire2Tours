#pragma once

#include <g2t/core/types.hpp>

#include <optional>
#include <string_view>

namespace g2t::platform {

// Where the game stands on the device (C30, decision 13): the one signal
// the pause, the sound and the save all follow. The platform makes it from
// the window's events natively (focus, minimised, suspended, quit
// requested) and from the page's in the browser (focus, visibilitychange,
// pagehide / pageshow).
enum class Lifecycle : u8 {
    Active,    // seen and played
    Unfocused, // seen, but another window has the focus (a computer)
    Hidden,    // in the background: tab hidden, window minimised, app suspended
    Closing,   // about to go away: page left, window closed (may be the last call)
};

[[nodiscard]] std::string_view name(Lifecycle state) noexcept;

// Played: anything else pauses the game (the FocusLost event, as before C30).
[[nodiscard]] constexpr bool has_focus(Lifecycle state) noexcept {
    return state == Lifecycle::Active;
}

// Out of sight: the sound stops, the save is put out of harm's way.
[[nodiscard]] constexpr bool in_background(Lifecycle state) noexcept {
    return state == Lifecycle::Hidden || state == Lifecycle::Closing;
}

struct LifecycleChange {
    Lifecycle from = Lifecycle::Active;
    Lifecycle to   = Lifecycle::Active;

    // The game lost or got back the focus: the input events FocusLost and
    // FocusGained, which pause the game and reset the gestures.
    [[nodiscard]] constexpr bool focus_lost() const noexcept {
        return has_focus(from) && !has_focus(to);
    }
    [[nodiscard]] constexpr bool focus_gained() const noexcept {
        return !has_focus(from) && has_focus(to);
    }

    friend constexpr bool operator==(const LifecycleChange&, const LifecycleChange&) = default;
};

// Turns the raw signals, which come in any order and often twice (a tab
// switch is a blur and a visibilitychange), into one state. Each call gives
// the change it caused, if any.
class LifecycleTracker {
public:
    // The window got or lost the keyboard focus.
    std::optional<LifecycleChange> focus(bool focused) noexcept;
    // The window or the tab was hidden (minimised, suspended) or shown
    // again; shown again also means focused, as it always has.
    std::optional<LifecycleChange> visibility(bool visible) noexcept;
    // The page is being left or the window closed; false when the page
    // comes back (from the browser's back-forward cache).
    std::optional<LifecycleChange> closing(bool closing) noexcept;

    [[nodiscard]] Lifecycle state() const noexcept { return state_; }

private:
    std::optional<LifecycleChange> refresh() noexcept;

    bool      focused_ = true;
    bool      visible_ = true;
    bool      closing_ = false;
    Lifecycle state_   = Lifecycle::Active;
};

} // namespace g2t::platform
