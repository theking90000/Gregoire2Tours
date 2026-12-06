#pragma once

#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>

namespace g2t {

// A position in the world, in double precision: the plane flies tens of
// kilometres, and an f32 coordinate at 100 km only has centimetre steps,
// enough to make the picture shake. Positions are kept as Vec3d and only
// turned into f32 relative to the camera (`relative_to`), where the numbers
// are small again and f32 is precise. Not for general maths: Vec3 is.
struct Vec3d {
    f64 x = 0.0;
    f64 y = 0.0;
    f64 z = 0.0;

    friend constexpr bool operator==(const Vec3d&, const Vec3d&) noexcept = default;
};

[[nodiscard]] constexpr Vec3d to_vec3d(Vec3 v) noexcept {
    return {v.x, v.y, v.z};
}

// Rounds to f32: only for values known to be small (offsets).
[[nodiscard]] constexpr Vec3 to_vec3(Vec3d v) noexcept {
    return {static_cast<f32>(v.x), static_cast<f32>(v.y), static_cast<f32>(v.z)};
}

[[nodiscard]] constexpr Vec3d operator+(Vec3d a, Vec3d b) noexcept {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
[[nodiscard]] constexpr Vec3d operator-(Vec3d a, Vec3d b) noexcept {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
[[nodiscard]] constexpr Vec3d operator*(Vec3d v, f64 s) noexcept {
    return {v.x * s, v.y * s, v.z * s};
}

// A point moved by a small offset.
[[nodiscard]] constexpr Vec3d operator+(Vec3d point, Vec3 offset) noexcept {
    return point + to_vec3d(offset);
}

// `point` seen from `origin` (typically the camera), as an f32 offset: the
// subtraction happens in double precision, so the result is exact to f32
// precision however far both are from the world's origin.
[[nodiscard]] constexpr Vec3 relative_to(Vec3d point, Vec3d origin) noexcept {
    return to_vec3(point - origin);
}

} // namespace g2t
