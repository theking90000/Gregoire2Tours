#pragma once

#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>

#include <array>
#include <optional>

namespace g2t::input {

// What one touch event means to a MultiTap.
struct MultiTapResult {
    // The fingers all lifted: a tap with exactly the expected number of them.
    bool tap = false;
    // The event belongs to a touch with several fingers: keep it from the
    // game's controls.
    bool claimed = false;
    // A second finger just landed: the contact the controls may be following
    // (the first finger) must be cancelled, or it would end as a tap or a
    // swipe of its own.
    std::optional<PointerId> cancel;
};

// Recognises a tap with several fingers at once (C19: three fingers show or
// hide the performance counter) and keeps every multi-finger touch from the
// game's controls:
//
//     const MultiTapResult touch = multi_tap.feed(event);
//     if (touch.tap) { ... }
//     if (touch.cancel) controls.feed(cancel event for *touch.cancel);
//     if (!touch.claimed) controls.feed(event);
//
// From the second finger on, every touch event is claimed until all fingers
// have lifted. It is a tap if, at its most, exactly `fingers` touched the
// screen, all were lifted (none cancelled), within `max_duration` of the
// first one landing. Mouse events are never claimed; a focus loss forgets
// everything.
class MultiTap {
public:
    static constexpr u32     kMaxFingers         = 10;
    static constexpr Seconds kDefaultMaxDuration = 0.5;

    explicit constexpr MultiTap(u32     fingers      = 3,
                                Seconds max_duration = kDefaultMaxDuration) noexcept
        : fingers_(fingers), max_duration_(max_duration) {}

    [[nodiscard]] MultiTapResult feed(const Event& event) noexcept;

private:
    [[nodiscard]] bool remove(PointerId pointer) noexcept;

    u32                                fingers_;
    Seconds                            max_duration_;
    std::array<PointerId, kMaxFingers> down_{};
    u32                                count_   = 0;
    u32                                most_    = 0;
    Seconds                            started_ = 0.0;
    bool                               claimed_ = false;
    bool                               spoiled_ = false; // a finger was cancelled
};

} // namespace g2t::input
