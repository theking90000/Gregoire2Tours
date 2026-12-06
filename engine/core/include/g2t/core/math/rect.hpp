#pragma once

#include <g2t/core/math/vec.hpp>

namespace g2t {

// Axis-aligned rectangle from `min` (included) to `max`. With screen
// coordinates (input positions, safe area) `min` is the top-left corner:
// y grows downwards.
struct Rect {
    Vec2 min{};
    Vec2 max{};

    [[nodiscard]] constexpr Vec2 size() const noexcept { return max - min; }
    [[nodiscard]] constexpr Vec2 center() const noexcept { return (min + max) * 0.5f; }
    [[nodiscard]] constexpr bool contains(Vec2 point) const noexcept {
        return point.x >= min.x && point.x <= max.x && point.y >= min.y && point.y <= max.y;
    }

    friend constexpr bool operator==(const Rect&, const Rect&) noexcept = default;
};

// The whole screen in normalized coordinates.
inline constexpr Rect kUnitRect{.min = {0.0f, 0.0f}, .max = {1.0f, 1.0f}};

} // namespace g2t
