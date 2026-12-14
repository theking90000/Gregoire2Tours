#pragma once

#include <g2t/platform/display.hpp>
#include <g2t/platform/page.hpp>

#include <string_view>

namespace g2t::platform {
class EventFeed;
}

// Every exchange between C++ and the browser goes through bridge.cpp
// (AGENT.md §8). Outside the browser these functions do nothing.
namespace g2t::platform::web {

// True in the browser build.
[[nodiscard]] bool is_browser() noexcept;

// Caps the device pixel ratio the canvas is rendered at (see
// web/pixel_ratio.js). Call before the window is created.
void set_max_pixel_ratio(f32 ratio) noexcept;

// Reports the tab being hidden or shown again as focus changes: sokol_app
// only sees window blur/focus, which some browsers skip on a tab switch.
void watch_visibility(EventFeed& feed) noexcept;

// The margins of the canvas the player cannot see, in CSS pixels: the page's
// env(safe-area-inset-*) plus whatever the canvas reaches past the visible
// area (on iOS Safari, behind the floating toolbar). Forces a style
// computation: call it on resize, not every frame. Zero outside the browser.
[[nodiscard]] SafeArea safe_area_css() noexcept;

// Logs the viewport sizes the browser reports (window, visual viewport,
// screen, canvas box) and the page styles behind them (html and body boxes,
// svh/dvh/lvh, raw env() insets, hidden canvas parts, fixed elements) to the
// console, to diagnose an edge-to-edge layout on a phone.
void log_viewport() noexcept;

// The loading screen of the shell (platform::LoadingScreen), told through
// window events the shell listens to: `g2t:loading` (detail.progress in
// [0, 1]), `g2t:ready`, `g2t:error` (detail.message).
void loading_progress(f32 fraction) noexcept;
void loading_done() noexcept;
void loading_failed(std::string_view message) noexcept;

// platform::watch_page() and read_page() (C19 T3).
void         watch_page() noexcept;
PageReadings read_page() noexcept;
// platform::set_page_color() (C16 T6).
void set_page_color(u32 srgb) noexcept;
// platform::suspend_audio_when_hidden() (C17).
void suspend_audio_when_hidden() noexcept;

} // namespace g2t::platform::web
