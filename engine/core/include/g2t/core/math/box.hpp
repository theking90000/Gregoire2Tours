#pragma once

#include <g2t/core/math/vec.hpp>

#include <limits>

namespace g2t {

// Axis-aligned box from `min` to `max`, both included: bounds of a mesh,
// collision volumes. An empty box has min > max on every axis (kEmptyBox),
// so that enclosing a first point gives that point.
struct Box {
    Vec3 min{};
    Vec3 max{};

    [[nodiscard]] constexpr bool is_empty() const noexcept {
        return min.x > max.x || min.y > max.y || min.z > max.z;
    }
    [[nodiscard]] constexpr Vec3 size() const noexcept { return max - min; }
    [[nodiscard]] constexpr Vec3 center() const noexcept { return (min + max) * 0.5f; }
    [[nodiscard]] constexpr Vec3 half_extents() const noexcept { return (max - min) * 0.5f; }
    [[nodiscard]] constexpr bool contains(Vec3 point) const noexcept {
        return point.x >= min.x && point.x <= max.x && point.y >= min.y && point.y <= max.y &&
               point.z >= min.z && point.z <= max.z;
    }

    friend constexpr bool operator==(const Box&, const Box&) noexcept = default;
};

inline constexpr Box kEmptyBox{
    .min = Vec3{1.0f, 1.0f, 1.0f} * std::numeric_limits<f32>::infinity(),
    .max = Vec3{1.0f, 1.0f, 1.0f} * -std::numeric_limits<f32>::infinity(),
};

// The smallest box holding `box` and `point`.
[[nodiscard]] constexpr Box enclose(const Box& box, Vec3 point) noexcept {
    return {.min = min(box.min, point), .max = max(box.max, point)};
}

// The smallest box holding both boxes.
[[nodiscard]] constexpr Box enclose(const Box& a, const Box& b) noexcept {
    return {.min = min(a.min, b.min), .max = max(a.max, b.max)};
}

} // namespace g2t
