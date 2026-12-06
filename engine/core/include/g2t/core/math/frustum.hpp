#pragma once

#include <g2t/core/math/mat4.hpp>
#include <g2t/core/math/sphere.hpp>
#include <g2t/core/math/vec.hpp>

#include <algorithm>
#include <array>

namespace g2t {

// The plane of points p where dot(normal, p) + distance == 0; `normal` is
// unit length and points to the side kept by a frustum.
struct Plane {
    Vec3 normal{};
    f32  distance = 0.0f;

    [[nodiscard]] constexpr f32 signed_distance(Vec3 point) const noexcept {
        return dot(normal, point) + distance;
    }
};

// The volume a camera sees: six planes facing inwards (left, right, bottom,
// top, near, far), in the space the view-projection matrix starts from.
struct Frustum {
    std::array<Plane, 6> planes{};

    // Extracts the planes from a view-projection matrix (Gribb & Hartmann):
    // a point is visible when -w <= x, y <= w and the depth is in the clip
    // range of `depth`. Off-centre projections work the same.
    [[nodiscard]] static Frustum from(const Mat4& view_projection, ClipDepth depth) noexcept;
};

// Whether the sphere is at least partly inside. Conservative near the
// corners of the frustum (a sphere just outside a corner may pass), never
// the other way round: what is visible is never rejected.
[[nodiscard]] constexpr bool intersects(const Frustum& frustum, const Sphere& sphere) noexcept {
    return std::ranges::all_of(frustum.planes, [&sphere](const Plane& plane) {
        return plane.signed_distance(sphere.center) >= -sphere.radius;
    });
}

inline Frustum Frustum::from(const Mat4& view_projection, ClipDepth depth) noexcept {
    const Mat4 rows  = transpose(view_projection); // the planes combine its rows
    const auto plane = [](Vec4 p) {
        const Vec3 n{p.x, p.y, p.z};
        const f32  inverse_length = 1.0f / length(n);
        return Plane{.normal = n * inverse_length, .distance = p.w * inverse_length};
    };
    const Vec4 x = rows[0];
    const Vec4 y = rows[1];
    const Vec4 z = rows[2];
    const Vec4 w = rows[3];
    return {
        .planes =
            {
                plane(w + x),
                plane(w - x),
                plane(w + y),
                plane(w - y),
                plane(depth == ClipDepth::ZeroToOne ? z : w + z),
                plane(w - z),
            },
    };
}

} // namespace g2t
