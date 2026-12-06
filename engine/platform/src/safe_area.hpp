#pragma once

namespace g2t::platform {

// Measures the safe area again and logs it when it changed. Called by the
// sokol_app callbacks when the window is created, resized or rotated.
void refresh_safe_area() noexcept;

} // namespace g2t::platform
