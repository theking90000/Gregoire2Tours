#pragma once

#include <g2t/core/calendar.hpp>
#include <g2t/platform/audio_worklet.hpp>
#include <g2t/platform/display.hpp>
#include <g2t/platform/memory.hpp>
#include <g2t/platform/page.hpp>
#include <g2t/platform/signed_client.hpp>

#include <cstddef>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

// Every exchange between C++ and the browser goes through bridge.cpp
// (AGENT.md §8). Outside the browser these functions do nothing.
namespace g2t::platform::web {

// True in the browser build.
[[nodiscard]] bool is_browser() noexcept;

// Caps the device pixel ratio the canvas is rendered at (see
// web/pixel_ratio.js). Call before the window is created.
void set_max_pixel_ratio(f32 ratio) noexcept;

// What the page tells about its own life (C30, decision 13): the tab hidden
// or shown again (visibilitychange: sokol_app only sees window blur and
// focus, which some browsers skip on a tab switch), the page being left
// (pagehide, the last moment to save) or coming back from the browser's
// back-forward cache (pageshow).
// The values are bridge.cpp's JS's.
enum class PageSignal : u8 {
    Shown   = 0,
    Hidden  = 1,
    Leaving = 2,
    Back    = 3,
};
using PageListener = void (*)(void* user, PageSignal signal) noexcept;
// Calls `listener` at once (between frames) for each of them.
void watch_page_lifecycle(PageListener listener, void* user) noexcept;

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
// platform::page_age() (C20 T2): none natively.
[[nodiscard]] std::optional<Seconds> page_age() noexcept;
// platform::read_memory() in the browser (C20 T2): none natively.
[[nodiscard]] std::optional<MemoryReading> read_memory() noexcept;
// platform::read_device() in the browser (C20 T3): none natively.
[[nodiscard]] std::optional<DeviceReading> read_device() noexcept;
// platform::today() in the browser (C31): the page's `new Date()`, local;
// none natively.
[[nodiscard]] std::optional<Day> today() noexcept;
// platform::change_max_pixel_ratio() (C20 T3): the new cap, then a resize
// of the canvas' framebuffer.
void change_max_pixel_ratio(f32 ratio) noexcept;
// platform::set_page_color() (C16 T6).
void set_page_color(u32 srgb) noexcept;
// platform::watch_browser_audio() (C17) and hold_browser_audio() (C30).
void watch_browser_audio() noexcept;
void hold_browser_audio(bool held) noexcept;
// platform::browser_audio_latency() (C20 T6).
[[nodiscard]] std::optional<Seconds> browser_audio_latency() noexcept;
// platform::start_audio_worklet() and its posts (C20 T6, a trial).
[[nodiscard]] bool start_audio_worklet() noexcept;
void post_audio_worklet_orders(std::span<const std::byte> orders, u32 count, f64 age_ms) noexcept;
void post_audio_worklet_clip(u16 sound, u32 channels, u32 frames,
                             std::span<const i16> samples) noexcept;
[[nodiscard]] usize            take_audio_worklet_ended(std::span<u32> words) noexcept;
[[nodiscard]] AudioWorkletWait take_audio_worklet_wait() noexcept;

#if defined(G2T_ONLINE_URL) && defined(__EMSCRIPTEN__)
void start_signed(std::optional<SignedReply>& result, const std::string& location,
                  const std::string& method, const std::string& path, const std::string& body,
                  usize limit);
void cancel_signed(std::optional<SignedReply>& result) noexcept;
#endif

// localStorage (platform::open_storage, C30). Keys are UTF-8; each byte of
// a value is one character of the stored string.
struct StoredBytes {
    bool                   present = false; // false: nothing under that key
    std::vector<std::byte> bytes;
};
// True when localStorage can be written (false: private browsing, storage
// blocked, outside the browser).
[[nodiscard]] bool storage_available() noexcept;
// Nothing when the browser refused to read.
[[nodiscard]] std::optional<StoredBytes> storage_read(std::string_view key);
[[nodiscard]] bool storage_write(std::string_view key, std::span<const std::byte> bytes) noexcept;
[[nodiscard]] bool storage_remove(std::string_view key) noexcept;
// Asks the browser to keep the site's data (navigator.storage.persist());
// the answer arrives later and is logged.
void request_persistent_storage() noexcept;

} // namespace g2t::platform::web
