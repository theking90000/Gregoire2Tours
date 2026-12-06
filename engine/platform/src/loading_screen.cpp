#include <g2t/platform/loading_screen.hpp>

#include "web/bridge.hpp"

#include <cmath>

namespace g2t::platform {

void LoadingScreen::show_progress(f32 fraction) noexcept {
    const auto percent = static_cast<i32>(std::floor(fraction * 100.0f));
    if (closed_ || percent == shown_percent_) {
        return;
    }
    shown_percent_ = percent;
    web::loading_progress(static_cast<f32>(percent) / 100.0f);
}

void LoadingScreen::hide() noexcept {
    if (!closed_) {
        closed_ = true;
        web::loading_done();
    }
}

void LoadingScreen::show_error(std::string_view message) noexcept {
    if (!closed_) {
        closed_ = true;
        web::loading_failed(message);
    }
}

} // namespace g2t::platform
