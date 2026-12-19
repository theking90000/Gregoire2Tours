#include <g2t/core/log.hpp>
#include <g2t/platform/display.hpp>

#include "android/android.hpp"
#include "safe_area.hpp"
#include "web/bridge.hpp"
#include <sokol_app.h>

#include <cstdlib>
#include <string_view>

namespace g2t::platform {

namespace {

// Set to true to follow each safe area line, in the browser console, with the
// viewport sizes and page styles behind it (web::log_viewport()): the way to
// diagnose the edge-to-edge layout on a phone.
constexpr bool kLogViewport = false;

// The last measure, read every frame by safe_area(). The platform layer owns
// it like sokol_app owns the window: there is only one screen.
struct Cache {
    SafeArea margins{};
    Vec2     framebuffer{};
};

[[nodiscard]] Cache& cache() noexcept {
    static Cache instance;
    return instance;
}

#ifndef __ANDROID__ // Android reports its own (android::safe_area())
// A desktop window has no notch. G2T_SAFE_AREA=iphone (portrait) or
// iphone-landscape simulates the margins of a recent iPhone, in points, to
// check a layout without a phone.
[[nodiscard]] SafeArea simulated_safe_area_points() noexcept {
    // Read on the main thread only, before anything could call setenv().
    const char* value = std::getenv("G2T_SAFE_AREA"); // NOLINT(concurrency-mt-unsafe)
    if (value == nullptr || *value == '\0') {
        return {};
    }
    const std::string_view name = value;
    if (name == "iphone") {
        return {.top = 59.0f, .right = 0.0f, .bottom = 34.0f, .left = 0.0f};
    }
    if (name == "iphone-landscape") {
        return {.top = 0.0f, .right = 59.0f, .bottom = 21.0f, .left = 59.0f};
    }
    log::warning("G2T_SAFE_AREA: unknown value '{}' (iphone, iphone-landscape)", name);
    return {};
}

[[nodiscard]] SafeArea scaled(const SafeArea& area, f32 scale) noexcept {
    return {
        .top    = area.top * scale,
        .right  = area.right * scale,
        .bottom = area.bottom * scale,
        .left   = area.left * scale,
    };
}

#endif

// The browser gives CSS pixels, the simulation points: both become
// framebuffer pixels through the device pixel ratio.
[[nodiscard]] SafeArea measure() noexcept {
#ifdef __ANDROID__
    // What Android reports through GameActivity, in window pixels (C35).
    return android::safe_area({sapp_widthf(), sapp_heightf()});
#else
    const SafeArea logical =
        web::is_browser() ? web::safe_area_css() : simulated_safe_area_points();
    return scaled(logical, sapp_dpi_scale());
#endif
}

} // namespace

void refresh_safe_area() noexcept {
    Cache&         current     = cache();
    const SafeArea margins     = measure();
    const Vec2     framebuffer = {sapp_widthf(), sapp_heightf()};
    if (margins == current.margins && framebuffer == current.framebuffer) {
        return;
    }
    current.margins     = margins;
    current.framebuffer = framebuffer;

    const Rect rect = normalized_safe_rect(margins, framebuffer);
    log::info("safe area: top {:.0f} right {:.0f} bottom {:.0f} left {:.0f} px on {:.0f}x{:.0f} "
              "(scale {:.2f}), rect ({:.3f}, {:.3f})-({:.3f}, {:.3f})",
              margins.top, margins.right, margins.bottom, margins.left, framebuffer.x,
              framebuffer.y, sapp_dpi_scale(), rect.min.x, rect.min.y, rect.max.x, rect.max.y);
    if constexpr (kLogViewport) {
        web::log_viewport();
    }
}

SafeArea safe_area() noexcept {
    return cache().margins;
}

Rect safe_rect() noexcept {
    const Cache& current = cache();
    return normalized_safe_rect(current.margins, current.framebuffer);
}

void change_max_pixel_ratio(f32 ratio) noexcept {
#ifdef __ANDROID__
    android::set_max_pixel_ratio(ratio);
#else
    web::change_max_pixel_ratio(ratio);
#endif
}

Vec2 framebuffer_size() noexcept {
    return {sapp_widthf(), sapp_heightf()};
}

f32 pixel_scale() noexcept {
#ifdef __ANDROID__
    return android::pixel_scale(); // the cap shrinks the framebuffer (C35)
#else
    return sapp_dpi_scale();
#endif
}

} // namespace g2t::platform
