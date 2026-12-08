#pragma once

#include <g2t/core/math/mat4.hpp>
#include <g2t/core/math/quat.hpp>
#include <g2t/core/math/vec.hpp>

#include <array>

namespace g2t::gfx {

// Where a copy of a mesh goes, relative to the camera (the renderer always
// draws with the camera at the origin: see Vec3d / relative_to). A uniform
// scale, and a stretch along the model's own z (before it turns): the
// sections of a long building (C07). Normals stay exact once renormalized
// on faces along the axes; on slanted ones they are off by little as long
// as the stretch stays near 1.
struct Transform {
    Vec3 position{};
    Quat rotation{};
    f32  scale   = 1.0f;
    f32  stretch = 1.0f; // along the model's z, on top of `scale`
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
    const Mat4 r  = Mat4::rotation(t.rotation);
    const f32  s  = t.scale;
    const f32  sz = t.scale * t.stretch;
    return {
        .rows =
            {
                Vec4{r[0].x * s, r[1].x * s, r[2].x * sz, t.position.x},
                Vec4{r[0].y * s, r[1].y * s, r[2].y * sz, t.position.y},
                Vec4{r[0].z * s, r[1].z * s, r[2].z * sz, t.position.z},
            },
    };
}

// What the vertex shader does with a model-space point (for tests).
[[nodiscard]] constexpr Vec3 transform_point(const Instance& instance, Vec3 p) noexcept {
    const Vec4 h{p.x, p.y, p.z, 1.0f};
    return {dot(instance.rows[0], h), dot(instance.rows[1], h), dot(instance.rows[2], h)};
}

} // namespace g2t::gfx
