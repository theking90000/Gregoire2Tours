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

// Whether the boxes share some volume: faces that only touch do not count.
[[nodiscard]] constexpr bool overlaps(const Box& a, const Box& b) noexcept {
    return a.min.x < b.max.x && b.min.x < a.max.x && a.min.y < b.max.y && b.min.y < a.max.y &&
           a.min.z < b.max.z && b.min.z < a.max.z;
}

// `box` moved by `offset`.
[[nodiscard]] constexpr Box translated(const Box& box, Vec3 offset) noexcept {
    return {.min = box.min + offset, .max = box.max + offset};
}

// `box` grown by `half_extents` on every side. A box of those half extents
// touches `box` exactly when its centre is inside the result (the Minkowski
// sum): what turns a box-against-box test into a point-against-box one.
[[nodiscard]] constexpr Box inflated(const Box& box, Vec3 half_extents) noexcept {
    return {.min = box.min - half_extents, .max = box.max + half_extents};
}

// `box` turned by `turns` quarter turns about +y (right-handed: one turn
// takes +x to -z, like Quat::from_axis_angle(kUp, pi / 2)). Exact: an
// axis-aligned box stays one.
[[nodiscard]] constexpr Box quarter_turned(const Box& box, u32 turns) noexcept {
    switch (turns % 4u) {
    case 1:
        return {
            .min = {box.min.z, box.min.y, -box.max.x},
            .max = {box.max.z, box.max.y, -box.min.x},
        };
    case 2:
        return {
            .min = {-box.max.x, box.min.y, -box.max.z},
            .max = {-box.min.x, box.max.y, -box.min.z},
        };
    case 3:
        return {
            .min = {-box.max.z, box.min.y, box.min.x},
            .max = {-box.min.z, box.max.y, box.max.x},
        };
    default: return box;
    }
}

} // namespace g2t
