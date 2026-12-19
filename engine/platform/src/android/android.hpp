#pragma once

// The Android side of the platform layer (C35). Only compiled on Android.
#ifdef __ANDROID__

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

} // namespace g2t::platform::android

#endif
