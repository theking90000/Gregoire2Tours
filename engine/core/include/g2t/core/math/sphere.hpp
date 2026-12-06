#pragma once

#include <g2t/core/math/box.hpp>
#include <g2t/core/math/vec.hpp>

namespace g2t {

// Bounding sphere: the cheapest volume to test against planes, and one that
// stays valid whatever the rotation of what it bounds.
struct Sphere {
    Vec3 center{};
    f32  radius = 0.0f;

    friend constexpr bool operator==(const Sphere&, const Sphere&) noexcept = default;
};

// The sphere around a box (through its corners). An empty box gives an
// empty sphere at the origin.
[[nodiscard]] inline Sphere bounding_sphere(const Box& box) noexcept {
    if (box.is_empty()) {
        return {};
    }
    return {.center = box.center(), .radius = length(box.half_extents())};
}

} // namespace g2t
