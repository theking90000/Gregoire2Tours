#pragma once

// The Android side of the platform layer (C35). Only compiled on Android.
#ifdef __ANDROID__

namespace g2t::platform::android {

// Logs what a crash report needs first: the Android version, the device,
// the OpenGL ES driver. Called once the graphics context exists.
void log_start() noexcept;

} // namespace g2t::platform::android

#endif
