#pragma once

#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>

#include <optional>
#include <string_view>

namespace g2t::input {

enum class Direction : u8 { Left, Right, Up, Down };

enum class GestureType : u8 { Swipe, Tap };

struct Gesture {
    GestureType type      = GestureType::Tap;
    Direction   direction = Direction::Left; // Swipe only
    PointerKind kind      = PointerKind::Touch;
    Vec2        position{}; // where the contact started, [0, 1] like Event::position
    Seconds     time = 0.0; // Event::time of the event that completed the gesture
};

// Starting values, to be tuned on real phones (C19). Distances are fractions
// of the screen's short side, so a gesture feels the same whatever the
// resolution, the pixel density or the orientation.
inline constexpr f32     kSwipeDistance  = 0.06f; // travel that makes a swipe
inline constexpr f32     kTapSlop        = 0.02f; // further than this, it is no longer a tap
inline constexpr Seconds kTapMaxDuration = 0.5;   // longer presses are not taps

struct GestureSettings {
    f32     swipe_distance   = kSwipeDistance;
    f32     tap_slop         = kTapSlop;
    Seconds tap_max_duration = kTapMaxDuration;
};

// Turns pointer events (touch or mouse) into swipes and taps.
//
// - A swipe is recognised during the movement, as soon as the contact has
//   travelled `swipe_distance` from where it started: the player does not
//   have to lift the finger. Its direction is the dominant axis (horizontal
//   on a tie). One swipe per contact at most.
// - A tap is a contact released quickly without straying beyond `tap_slop`.
// - One contact is followed at a time: other fingers are ignored until it
//   ends. A cancelled contact or a focus loss produces nothing.
//
//     for (const Event& event : events)
//         if (const auto gesture = recognizer.feed(event)) { ... }
class GestureRecognizer {
public:
    constexpr GestureRecognizer() noexcept = default;
    explicit constexpr GestureRecognizer(const GestureSettings& settings) noexcept
        : settings_(settings) {}

    // At most one gesture per event. Non-pointer events are ignored, except
    // FocusLost which forgets the current contact.
    [[nodiscard]] std::optional<Gesture> feed(const Event& event) noexcept;

    // Forgets the current contact, if any.
    void reset() noexcept { contact_.reset(); }

    [[nodiscard]] bool tracking() const noexcept { return contact_.has_value(); }

    [[nodiscard]] const GestureSettings& settings() const noexcept { return settings_; }

private:
    struct Contact {
        PointerKind kind    = PointerKind::Touch;
        PointerId   pointer = 0;
        Vec2        start{};
        Seconds     start_time = 0.0;
        f32         max_travel = 0.0f; // furthest distance from the start, in short sides
        bool        swiped     = false;
    };

    [[nodiscard]] std::optional<Gesture> track(Contact& contact, const Event& event) const noexcept;

    GestureSettings        settings_;
    std::optional<Contact> contact_;
};

// English names, for logs.
[[nodiscard]] std::string_view name(Direction direction) noexcept;
[[nodiscard]] std::string_view name(GestureType type) noexcept;

} // namespace g2t::input
