#pragma once

#include <g2t/platform/display.hpp>

namespace g2t::platform {
class EventFeed;
}

// Every exchange between C++ and the browser goes through bridge.cpp
// (AGENT.md §8). Outside the browser these functions do nothing.
namespace g2t::platform::web {

// True in the browser build.
[[nodiscard]] bool is_browser() noexcept;

// Reports the tab being hidden or shown again as focus changes: sokol_app
// only sees window blur/focus, which some browsers skip on a tab switch.
void watch_visibility(EventFeed& feed) noexcept;

// The page's env(safe-area-inset-*), in CSS pixels. Forces a style
// computation: call it on resize, not every frame. Zero outside the browser.
[[nodiscard]] SafeArea safe_area_css() noexcept;

// Logs the viewport sizes the browser reports (window, visual viewport,
// screen, canvas box) to the console, to diagnose an edge-to-edge layout on
// a phone.
void log_viewport() noexcept;

} // namespace g2t::platform::web
