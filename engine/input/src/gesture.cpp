#include <g2t/input/gesture.hpp>

#include <algorithm>
#include <cmath>

namespace g2t::input {

namespace {

// Offset from `start` to the event's position, in short sides of the screen:
// 1 is the screen's width in portrait, its height in landscape.
[[nodiscard]] std::optional<Vec2> offset(Vec2 start, const Event& event) noexcept {
    const f32 short_side = std::min(event.screen.x, event.screen.y);
    if (!(short_side > 0.0f)) {
        return std::nullopt; // no usable screen size (minimised window)
    }
    return (event.position - start) * event.screen / short_side;
}

[[nodiscard]] Direction dominant_direction(Vec2 offset) noexcept {
    if (std::fabs(offset.x) >= std::fabs(offset.y)) {
        return offset.x < 0.0f ? Direction::Left : Direction::Right;
    }
    return offset.y < 0.0f ? Direction::Up : Direction::Down; // y points down
}

} // namespace

std::optional<Gesture> GestureRecognizer::feed(const Event& event) noexcept {
    if (event.type == EventType::FocusLost) {
        reset();
        return std::nullopt;
    }
    if (!event.is_pointer()) {
        return std::nullopt;
    }

    const auto follows = [&](const Contact& contact) {
        return contact.kind == event.kind && contact.pointer == event.pointer;
    };

    if (event.type == EventType::PointerDown) {
        // A new press of the followed contact means its release was lost:
        // start over rather than stay stuck on it.
        if (!contact_ || follows(*contact_)) {
            contact_ = Contact{
                .kind       = event.kind,
                .pointer    = event.pointer,
                .start      = event.position,
                .start_time = event.time,
            };
        }
        return std::nullopt;
    }
    if (!contact_ || !follows(*contact_)) {
        return std::nullopt; // hover, or a second finger
    }
    Contact& contact = *contact_;

    if (event.type == EventType::PointerCancel) {
        reset();
        return std::nullopt;
    }

    std::optional<Gesture> gesture = track(contact, event);
    if (event.type == EventType::PointerUp) {
        if (!gesture && !contact.swiped && contact.max_travel <= settings_.tap_slop &&
            event.time - contact.start_time <= settings_.tap_max_duration) {
            gesture = Gesture{
                .type     = GestureType::Tap,
                .kind     = contact.kind,
                .position = contact.start,
                .time     = event.time,
            };
        }
        reset();
    }
    return gesture;
}

// Move or release of the followed contact: a swipe once it has gone far
// enough. A release can complete a swipe too, when a fast flick arrives
// without any move event in between.
std::optional<Gesture> GestureRecognizer::track(Contact&     contact,
                                                const Event& event) const noexcept {
    const std::optional<Vec2> travel = offset(contact.start, event);
    if (!travel) {
        return std::nullopt;
    }
    const f32 distance = length(*travel);
    contact.max_travel = std::max(contact.max_travel, distance);
    if (contact.swiped || distance < settings_.swipe_distance) {
        return std::nullopt;
    }
    contact.swiped = true;
    return Gesture{
        .type      = GestureType::Swipe,
        .direction = dominant_direction(*travel),
        .kind      = contact.kind,
        .position  = contact.start,
        .time      = event.time,
    };
}

std::string_view name(Direction direction) noexcept {
    switch (direction) {
    case Direction::Left: return "Left";
    case Direction::Right: return "Right";
    case Direction::Up: return "Up";
    case Direction::Down: return "Down";
    }
    return "?";
}

std::string_view name(GestureType type) noexcept {
    switch (type) {
    case GestureType::Swipe: return "Swipe";
    case GestureType::Tap: return "Tap";
    }
    return "?";
}

} // namespace g2t::input
