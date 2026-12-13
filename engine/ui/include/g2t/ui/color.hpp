#pragma once

#include <g2t/core/math/scalar.hpp>
#include <g2t/core/types.hpp>

namespace g2t::ui {

// A colour of the interface as the screen shows it: sRGB, 8 bits a channel,
// with a straight (not premultiplied) opacity. Unlike the world's linear
// gfx::Color, the interface is blended in sRGB, as the charter's mock-up is
// and as the debug lines are (C12, decision 12): a half-transparent pill
// looks the same in the game as in the gallery.
struct Rgba {
    u8 r = 0;
    u8 g = 0;
    u8 b = 0;
    u8 a = 0;

    friend constexpr bool operator==(const Rgba&, const Rgba&) noexcept = default;
};

// Nothing: a layer that is not drawn.
inline constexpr Rgba kClear{};

// The colour of a #RRGGBB code at `opacity` (0 to 1).
[[nodiscard]] constexpr Rgba rgba(u32 hex, f32 opacity = 1.0f) noexcept {
    return {
        .r = static_cast<u8>((hex >> 16u) & 0xFFu),
        .g = static_cast<u8>((hex >> 8u) & 0xFFu),
        .b = static_cast<u8>(hex & 0xFFu),
        // Never negative: adding a half rounds (std::lround is not constexpr).
        // NOLINTNEXTLINE(bugprone-incorrect-roundings)
        .a = static_cast<u8>((saturate(opacity) * 255.0f) + 0.5f),
    };
}

// The colour `alpha` (0 to 1) as opaque as it was: a transition's fade.
[[nodiscard]] constexpr Rgba faded(Rgba color, f32 alpha) noexcept {
    // NOLINTNEXTLINE(bugprone-incorrect-roundings): never negative
    color.a = static_cast<u8>((static_cast<f32>(color.a) * saturate(alpha)) + 0.5f);
    return color;
}

} // namespace g2t::ui
