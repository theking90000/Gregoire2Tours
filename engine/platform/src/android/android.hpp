#pragma once

// The Android side of the platform layer (C35). Only compiled on Android.
#ifdef __ANDROID__

#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>
#include <g2t/platform/display.hpp>

#include <filesystem>

struct AAssetManager;

namespace g2t::platform::android {

// The APK's assets (the game's data, android/app/build.gradle.kts). Valid
// from the start of the activity (callable from sokol_main()).
[[nodiscard]] AAssetManager* asset_manager() noexcept;

// The app's private folder (/data/user/0/<app>/files): the save (C30). Kept
// across updates, removed with the app.
[[nodiscard]] std::filesystem::path internal_data_path();

// Logs what a crash report needs first: the Android version, the device,
// the OpenGL ES driver. Called once the graphics context exists.
void log_start() noexcept;

// The screen (T3). GameActivity (android/) keeps the game full screen and
// reports, from Android's UI thread, what the display cutout and the visible
// system bars hide; the frames read it on sokol_app's thread.

// The safe area of a `framebuffer`-sized screen, in its pixels.
[[nodiscard]] SafeArea safe_area(Vec2 framebuffer) noexcept;

// True once after GameActivity reported new insets: the safe area is to be
// measured again.
[[nodiscard]] bool take_insets_change() noexcept;

// True once after the window lost the focus (a system dialog, the
// notification shade over the game). sokol_app draws no frame meanwhile and
// sends no event: the next frame brings the pause.
[[nodiscard]] bool take_focus_loss() noexcept;

// The most framebuffer pixels per point (WindowConfig::max_pixel_ratio): a
// phone's density is often 3 or more, and the game renders at most at
// `ratio`, the image scaled up by the screen's compositor.
void set_max_pixel_ratio(f32 ratio) noexcept;

// Every frame, on sokol_app's thread: sizes the window's buffers to the
// pixel-ratio cap when the window, its size or the cap changed. The new
// framebuffer arrives with a resize event.
void fit_framebuffer() noexcept;

// The app went to the background: its window is gone, the next one is
// sized afresh.
void forget_window() noexcept;

// Framebuffer pixels per point: the density, scaled down by the cap.
[[nodiscard]] f32 pixel_scale() noexcept;

} // namespace g2t::platform::android

#endif
