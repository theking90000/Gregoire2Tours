#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>

#include <optional>

namespace g2t::view {

// How a list of the menus scrolls (the mock-up's credits and news): the
// wheel, a drag, a fling. Lengths in charter points (× the layout scale).
struct ScrollTuning {
    // Points a wheel's notch moves the list.
    f32 wheel = 24.0f;
    // How long a flung list keeps the finger's speed going (s); how fast the
    // shown list catches up (half-life, s).
    f32 fling            = 0.25f;
    f32 scroll_half_life = 0.05f;
    // The finger's speed is smoothed over its moves (half-life, s).
    f32 speed_half_life = 0.03f;
};

// The scrolling of a list in a panel (C13 T5's news, C17 T7's credits): a
// drag that begins on the panel moves it with the finger (or the mouse),
// a flick lets it glide on, the wheel moves it a notch; it never goes
// past its ends. Never allocates.
//
//     if (scroll.feed(event, layout.panel, screen.size, screen.scale)) { claimed }
//     scroll.update(dt);
//     scroll.set_range(total - list_height);   // each layout
//     draw the lines from list.min.y - scroll.shown();
class ListScroll {
public:
    explicit ListScroll(const ScrollTuning& tuning = {}) noexcept : tuning_{tuning} {}

    // An event, `panel` the list's panel in points, `size` the screen's
    // size in points: true when it moves the list (the event is the list's).
    [[nodiscard]] bool feed(const input::Event& event, const Rect& panel, Vec2 size,
                            f32 scale) noexcept;
    // `dt` seconds: the shown list catches up with where it goes.
    void update(f32 dt) noexcept;
    // Back to the top at once (a new visit), the drag let go.
    void reset() noexcept;
    // The drag let go (the screen left).
    void release() noexcept { drag_.reset(); }
    // How far it can go (points, the lines' height less the room).
    void set_range(f32 range) noexcept;

    [[nodiscard]] f32 shown() const noexcept { return shown_; }
    [[nodiscard]] f32 range() const noexcept { return range_; }

private:
    // A finger (or the mouse) dragging the list.
    struct Drag {
        input::PointerKind kind    = input::PointerKind::Touch;
        input::PointerId   pointer = 0;
        f32                y       = 0.0f; // points, where it last was
        Seconds            time    = 0.0;  // when
        f32                speed   = 0.0f; // points a second, down the list
    };

    ScrollTuning        tuning_;
    std::optional<Drag> drag_;
    f32                 target_ = 0.0f; // where the list is going (points)
    f32                 shown_  = 0.0f;
    f32                 range_  = 0.0f;
};

} // namespace g2t::view
