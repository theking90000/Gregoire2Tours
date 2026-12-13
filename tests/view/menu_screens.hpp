#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/input/event.hpp>
#include <g2t/platform/display.hpp>
#include <g2t/ui/batch.hpp>
#include <g2t/ui/layout.hpp>
#include <g2t/view/ui_style.hpp>

#include <algorithm>
#include <array>

// Screens and touches for the tests of the menus' screens (C13 T5).
namespace g2t::testing {

// A phone of `points` at three pixels a point, its safe area the margins
// in points (those G2T_SAFE_AREA simulates).
[[nodiscard]] inline ui::Screen phone(Vec2 points, platform::SafeArea margins) {
    constexpr f32            kPixels     = 3.0f;
    const Vec2               framebuffer = points * kPixels;
    const platform::SafeArea pixels{
        .top    = margins.top * kPixels,
        .right  = margins.right * kPixels,
        .bottom = margins.bottom * kPixels,
        .left   = margins.left * kPixels,
    };
    return ui::Screen::of(framebuffer, kPixels, platform::normalized_safe_rect(pixels, framebuffer),
                          view::kUiStyle.scale);
}

inline const ui::Screen portrait = phone({393.0f, 852.0f}, {.top = 59.0f, .bottom = 34.0f});
inline const ui::Screen landscape =
    phone({852.0f, 393.0f}, {.right = 59.0f, .bottom = 21.0f, .left = 59.0f});
inline const ui::Screen small_phone = phone({320.0f, 568.0f}, {.top = 20.0f});
inline const ui::Screen desktop     = phone({1280.0f, 720.0f}, {});
inline const std::array screens{portrait, landscape, small_phone, desktop};

[[nodiscard]] inline bool inside(const Rect& inner, const Rect& outer) {
    return inner.min.x >= outer.min.x - 1e-3f && inner.min.y >= outer.min.y - 1e-3f &&
           inner.max.x <= outer.max.x + 1e-3f && inner.max.y <= outer.max.y + 1e-3f;
}

[[nodiscard]] inline bool apart(const Rect& a, const Rect& b) {
    return a.max.x <= b.min.x || b.max.x <= a.min.x || a.max.y <= b.min.y || b.max.y <= a.min.y;
}

// A touch at `points` on `screen`, as the platform gives it (normalized).
[[nodiscard]] inline input::Event touch(const ui::Screen& screen, input::EventType type,
                                        Vec2 points, Seconds time = 0.0) {
    return {
        .type     = type,
        .time     = time,
        .kind     = input::PointerKind::Touch,
        .pointer  = 1,
        .position = points * Vec2{1.0f / screen.size.x, 1.0f / screen.size.y},
        .screen   = screen.size,
    };
}

// Does a quad of `batch` cover the whole screen (a veil)?
[[nodiscard]] inline bool veiled(const ui::Batch& batch, const ui::Screen& screen) {
    return std::ranges::any_of(batch.quads(), [&](const ui::Quad& quad) {
        return quad.kind == static_cast<f32>(ui::QuadKind::Box) && quad.rect.min.x <= 0.0f &&
               quad.rect.min.y <= 0.0f && quad.rect.max.x >= screen.size.x &&
               quad.rect.max.y >= screen.size.y;
    });
}

} // namespace g2t::testing
