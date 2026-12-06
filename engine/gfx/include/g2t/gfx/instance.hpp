#pragma once

#include <g2t/core/math/mat4.hpp>
#include <g2t/core/math/quat.hpp>
#include <g2t/core/math/vec.hpp>

#include <array>

namespace g2t::gfx {

// Where a copy of a mesh goes, relative to the camera (the renderer always
// draws with the camera at the origin: see Vec3d / relative_to). Only a
// uniform scale: normals then stay exact once renormalized.
struct Transform {
    Vec3 position{};
    Quat rotation{};
    f32  scale = 1.0f;
};

// A copy of a mesh as the GPU reads it (48 bytes per instance): the first
// three rows of the affine model matrix, rotation × scale in xyz and the
// translation in w. The shader computes `dot(row, vec4(p, 1))` per axis.
struct Instance {
    std::array<Vec4, 3> rows{};

    friend constexpr bool operator==(const Instance&, const Instance&) noexcept = default;
};
static_assert(sizeof(Instance) == 48);

[[nodiscard]] constexpr Instance to_instance(const Transform& t) noexcept {
    const Mat4 r = Mat4::rotation(t.rotation);
    const f32  s = t.scale;
    return {
        .rows =
            {
                Vec4{r[0].x * s, r[1].x * s, r[2].x * s, t.position.x},
                Vec4{r[0].y * s, r[1].y * s, r[2].y * s, t.position.y},
                Vec4{r[0].z * s, r[1].z * s, r[2].z * s, t.position.z},
            },
    };
}

// What the vertex shader does with a model-space point (for tests).
[[nodiscard]] constexpr Vec3 transform_point(const Instance& instance, Vec3 p) noexcept {
    const Vec4 h{p.x, p.y, p.z, 1.0f};
    return {dot(instance.rows[0], h), dot(instance.rows[1], h), dot(instance.rows[2], h)};
}

} // namespace g2t::gfx
