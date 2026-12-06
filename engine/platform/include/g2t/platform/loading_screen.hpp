#pragma once

#include <g2t/core/types.hpp>

#include <string_view>

namespace g2t::platform {

// The browser's loading screen (the web shell's #loader), which covers the
// canvas until the game has what it needs for its first screen. Natively
// there is none: the calls do nothing, the game logs its progress instead.
//
// One per game. Calls are cheap: only a change reaches the page, and nothing
// does once the screen is closed (hidden or showing an error).
class LoadingScreen {
public:
    // How much is loaded, in [0, 1].
    void show_progress(f32 fraction) noexcept;

    // The game is ready: the loading screen fades out.
    void hide() noexcept;

    // Loading failed: the screen stays and shows `message` (one line, for the
    // curious; the shell writes its own sentence above it).
    void show_error(std::string_view message) noexcept;

private:
    i32  shown_percent_ = -1; // finer steps would not show
    bool closed_        = false;
};

} // namespace g2t::platform
