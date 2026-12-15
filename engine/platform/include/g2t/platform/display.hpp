#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>

namespace g2t::platform {

// Margins of the screen hidden by a notch, the status bar, the browser bars
// or the home indicator, in framebuffer pixels (the unit of the render size).
// The game still draws on the whole screen: the safe area only says where
// text and buttons stay readable and touchable.
struct SafeArea {
    f32 top    = 0.0f;
    f32 right  = 0.0f;
    f32 bottom = 0.0f;
    f32 left   = 0.0f;

    friend constexpr bool operator==(const SafeArea&, const SafeArea&) noexcept = default;
};

// The part of a `framebuffer`-sized screen left by `margins`, normalized to
// [0, 1] like input positions (origin top-left, y down). Margins wider than
// the screen leave an empty rectangle in the middle of their overlap; an
// empty framebuffer gives the whole screen.
[[nodiscard]] constexpr Rect normalized_safe_rect(const SafeArea& margins,
                                                  Vec2            framebuffer) noexcept {
    if (framebuffer.x <= 0.0f || framebuffer.y <= 0.0f) {
        return kUnitRect;
    }
    Rect rect{
        .min = {margins.left / framebuffer.x, margins.top / framebuffer.y},
        .max = {1.0f - (margins.right / framebuffer.x), 1.0f - (margins.bottom / framebuffer.y)},
    };
    if (rect.min.x > rect.max.x) {
        rect.min.x = rect.max.x = (rect.min.x + rect.max.x) * 0.5f;
    }
    if (rect.min.y > rect.max.y) {
        rect.min.y = rect.max.y = (rect.min.y + rect.max.y) * 0.5f;
    }
    return rect;
}

// The current safe area. Measured when the window is created, resized or
// rotated, then cached: cheap to call every frame. Empty on a desktop window,
// unless G2T_SAFE_AREA simulates a phone (see display.cpp).
[[nodiscard]] SafeArea safe_area() noexcept;

// safe_area() as a normalized rectangle of the current framebuffer.
[[nodiscard]] Rect safe_rect() noexcept;

// The size of the window's framebuffer, in pixels.
[[nodiscard]] Vec2 framebuffer_size() noexcept;

// Framebuffer pixels per point (per CSS pixel in the browser, capped by
// WindowConfig::max_pixel_ratio): what keeps text the same size on screens
// of every density.
[[nodiscard]] f32 pixel_scale() noexcept;

// In the browser, a new cap of the framebuffer pixels per CSS pixel
// (WindowConfig::max_pixel_ratio) while running: the quality dropped (C20
// T3). The framebuffer is resized at once (a resize event follows). Does
// nothing natively.
void change_max_pixel_ratio(f32 ratio) noexcept;

} // namespace g2t::platform
