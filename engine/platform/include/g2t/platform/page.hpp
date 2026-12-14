#pragma once

#include <g2t/core/types.hpp>

namespace g2t::platform {

// What the browser page does around the game (C19 T3, the swipe lag on
// iPhone): how late touch events reach the page, and whether the page itself
// scrolls or its visible area moves. All zero natively.
struct PageReadings {
    // From the event's own time stamp (`Event.timeStamp`) to the moment the
    // page handled it, for the last touch event and the worst since the
    // previous read_page().
    f64  touch_delay_ms       = 0.0;
    f64  touch_delay_worst_ms = 0.0;
    u32  scrolls              = 0; // scroll events of the page or any element, since watch_page()
    u32  viewport_changes     = 0; // visual viewport resized or moved, since watch_page()
    f32  scroll_y             = 0.0f;  // the page's scroll position, CSS pixels
    bool standalone           = false; // installed on the home screen (display-mode: standalone)
};

// Starts measuring (once; does nothing natively).
void watch_page() noexcept;

// The readings so far; resets touch_delay_worst_ms.
[[nodiscard]] PageReadings read_page() noexcept;

// The page's background and the browser's bar colour (`theme-color`), as
// an sRGB code 0xRRGGBB (C16 T6: the sky of the game's ambiance, so that
// what the canvas does not cover, or Safari paints in its bars, blends with
// the scene). Call it when the colour changes, not every frame. Does
// nothing natively.
void set_page_color(u32 srgb) noexcept;

// True in the browser build. For the few settings that must differ there
// (the audio output's buffer, C17); never for game logic.
[[nodiscard]] bool in_browser() noexcept;

// Sound in the browser (C17 decision 8), once sokol_audio is set up:
// suspends the page's audio context while the tab is hidden, so that
// nothing plays in the background (sokol_audio resumes it when the tab
// shows again, and on the first touch, click or key, which browsers
// require before any sound). Does nothing natively.
void suspend_audio_when_hidden() noexcept;

} // namespace g2t::platform
