#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>

#include <algorithm>

namespace g2t::ui {

// How the interface's size follows the screen's (C12, decision 13): the
// screen's short side in points over `reference`, clamped to [min, max].
// The short side gives the same scale in portrait and in landscape; the
// bounds keep the interface readable on a small phone and stop it growing
// without end on a large screen.
struct ScaleRule {
    f32 reference = 1.0f; // points
    f32 min       = 1.0f;
    f32 max       = 1.0f;
};

[[nodiscard]] constexpr f32 layout_scale(Vec2 screen, const ScaleRule& rule) noexcept {
    return clamp(std::min(screen.x, screen.y) / rule.reference, rule.min, rule.max);
}

// The screen as the interface lays itself out on it, in points (the unit of
// a Batch): its size, the safe area where text and buttons go (C21), and
// the layout scale every length of the charter is multiplied by.
struct Screen {
    Vec2 size{};
    Rect safe{};
    f32  scale = 1.0f;

    // The screen of a `framebuffer` (pixels) at `pixel_scale` pixels per
    // point, `safe` normalized like platform::safe_rect().
    [[nodiscard]] static constexpr Screen of(Vec2 framebuffer, f32 pixel_scale, const Rect& safe,
                                             const ScaleRule& rule) noexcept {
        const Vec2 size = framebuffer / std::max(pixel_scale, 1e-3f);
        return {
            .size  = size,
            .safe  = {.min = safe.min * size, .max = safe.max * size},
            .scale = layout_scale(size, rule),
        };
    }

    // A rectangle of points normalized to [0, 1] like input positions.
    [[nodiscard]] constexpr Rect normalized(const Rect& points) const noexcept {
        const Vec2 per_point{1.0f / size.x, 1.0f / size.y};
        return {.min = points.min * per_point, .max = points.max * per_point};
    }
};

// How a box lines up along one axis: at the start (left, top), centred, or
// at the end (right, bottom).
enum class Align : u8 { Start, Center, End };

// Where a length starts between `low` and `high` once lined up, `margin`
// from the edge it is lined up with (none when centred).
[[nodiscard]] constexpr f32 aligned(Align align, f32 low, f32 high, f32 length,
                                    f32 margin = 0.0f) noexcept {
    switch (align) {
    case Align::Start: return low + margin;
    case Align::Center: return ((low + high) - length) * 0.5f;
    case Align::End: return high - margin - length;
    }
    return low;
}

// Where a box sits in an area: a corner, the middle of an edge, or the
// centre. In reading order, three a row: each row and column is an Align.
enum class Anchor : u8 {
    TopLeft,
    Top,
    TopRight,
    Left,
    Center,
    Right,
    BottomLeft,
    Bottom,
    BottomRight,
};

// A box of `size` at `anchor` in `area`, `margin` inside the edges it is
// anchored to (none along a centred axis).
//
//     const Rect pause = ui::anchored(screen.safe, ui::Anchor::TopLeft, size, margin);
[[nodiscard]] constexpr Rect anchored(const Rect& area, Anchor anchor, Vec2 size,
                                      f32 margin = 0.0f) noexcept {
    const auto across = static_cast<Align>(static_cast<u8>(anchor) % 3);
    const auto down   = static_cast<Align>(static_cast<u8>(anchor) / 3);
    const Vec2 min{
        aligned(across, area.min.x, area.max.x, size.x, margin),
        aligned(down, area.min.y, area.max.y, size.y, margin),
    };
    return {.min = min, .max = min + size};
}

// A box of `size` stacked `gap` under `above`, lined up with it: the coin
// counter under the score, the next button of a menu.
[[nodiscard]] constexpr Rect below(const Rect& above, Vec2 size, f32 gap, Align align) noexcept {
    const Vec2 min{
        aligned(align, above.min.x, above.max.x, size.x),
        above.max.y + gap,
    };
    return {.min = min, .max = min + size};
}

} // namespace g2t::ui
