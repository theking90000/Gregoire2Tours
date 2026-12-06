#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>

namespace g2t::view {

// Where the animation lab's three square panels go on the screen, in
// normalized screen coordinates (origin top-left, y down, like
// platform::safe_rect()). Pure: no GPU, tested.
struct LabLayout {
    Rect grid{};   // the input demo: left in landscape, top in portrait
    Rect easing{}; // the middle panel
    Rect demos{};  // followers, sequence and curve: right, or bottom
    bool landscape = true;
};

// Lays the panels out inside `safe` (a normalized rectangle of the screen)
// on a screen `aspect_ratio` wide for 1 high: side by side when the safe
// area is wider than high, stacked otherwise, as large as fits with a small
// margin, centred in the safe area. An empty safe area gives empty panels at
// its centre.
[[nodiscard]] LabLayout lab_layout(const Rect& safe, f32 aspect_ratio) noexcept;

} // namespace g2t::view
