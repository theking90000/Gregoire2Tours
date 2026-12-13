#include "particle_meshes.hpp"

#include <g2t/core/math.hpp>
#include <g2t/gfx/color.hpp>

#include <array>
#include <cmath>
#include <span>
#include <utility>

namespace g2t::view {

namespace {

// An sRGB code as the vertices' linear bytes.
[[nodiscard]] std::array<u8, 4> vertex_color(u32 code) noexcept {
    const gfx::Color linear = gfx::srgb(code);
    const auto       byte   = [](f32 value) {
        return static_cast<u8>(std::lround(clamp(value, 0.0f, 1.0f) * 255.0f));
    };
    return {byte(linear.r), byte(linear.g), byte(linear.b), 255};
}

// A closed, convex-ish shape from its triangles (any winding): each turned
// counter-clockwise seen from outside (away from `inside`), flat, with its
// own normal, or `kUp` everywhere when `glint` (a spark is never in its own
// shade).
template <usize Triangles>
[[nodiscard]] gfx::MeshId upload_flat(gfx::MeshStore&                                   meshes,
                                      const std::array<std::array<Vec3, 3>, Triangles>& faces,
                                      Vec3 inside, u32 color, bool glint, const char* label) {
    const std::array<u8, 4>                 rgba = vertex_color(color);
    std::array<gfx::Vertex, Triangles * 3u> vertices{};
    std::array<u32, Triangles * 3u>         indices{};
    Box                                     bounds = kEmptyBox;
    usize                                   n      = 0;
    for (std::array<Vec3, 3> face : faces) {
        Vec3 normal = cross(face[1] - face[0], face[2] - face[0]);
        if (dot(normal, face[0] + face[1] + face[2] - (inside * 3.0f)) < 0.0f) {
            std::swap(face[1], face[2]);
            normal = -normal;
        }
        normal = glint ? kUp : normalize(normal);
        for (const Vec3& corner : face) {
            vertices.at(n) = {.position = corner, .normal = normal, .color = rgba};
            indices.at(n)  = static_cast<u32>(n);
            bounds         = enclose(bounds, corner);
            ++n;
        }
    }
    return meshes.add({
        .vertices = vertices,
        .indices  = indices,
        .bounds   = bounds,
        .label    = label,
    });
}

} // namespace

gfx::MeshId upload_spark(gfx::MeshStore& meshes, u32 color, const char* label) {
    constexpr std::array<Vec3, 6> kTips{
        Vec3{0.5f, 0.0f, 0.0f},  Vec3{-0.5f, 0.0f, 0.0f}, Vec3{0.0f, 0.5f, 0.0f},
        Vec3{0.0f, -0.5f, 0.0f}, Vec3{0.0f, 0.0f, 0.5f},  Vec3{0.0f, 0.0f, -0.5f},
    };
    std::array<std::array<Vec3, 3>, 8> faces{};
    usize                              n = 0;
    for (const usize x : {0u, 1u}) {
        for (const usize y : {2u, 3u}) {
            for (const usize z : {4u, 5u}) {
                faces.at(n++) = {kTips.at(x), kTips.at(y), kTips.at(z)};
            }
        }
    }
    return upload_flat(meshes, faces, Vec3{}, color, true, label);
}

gfx::MeshId upload_ball(gfx::MeshStore& meshes, u32 color, const char* label) {
    // The icosahedron's twelve corners: (0, ±1, ±φ) and its turns.
    const f32            phi = 0.5f * (1.0f + std::sqrt(5.0f));
    const f32            r   = 0.5f / std::sqrt(1.0f + (phi * phi)); // 1 m across
    std::array<Vec3, 12> corner{
        Vec3{-1.0f, phi, 0.0f},  Vec3{1.0f, phi, 0.0f},   Vec3{-1.0f, -phi, 0.0f},
        Vec3{1.0f, -phi, 0.0f},  Vec3{0.0f, -1.0f, phi},  Vec3{0.0f, 1.0f, phi},
        Vec3{0.0f, -1.0f, -phi}, Vec3{0.0f, 1.0f, -phi},  Vec3{phi, 0.0f, -1.0f},
        Vec3{phi, 0.0f, 1.0f},   Vec3{-phi, 0.0f, -1.0f}, Vec3{-phi, 0.0f, 1.0f},
    };
    for (Vec3& c : corner) {
        c = c * r;
    }
    constexpr std::array<std::array<usize, 3>, 20> kFaces{
        {
            {0, 11, 5},  {0, 5, 1},  {0, 1, 7},  {0, 7, 10}, {0, 10, 11}, {1, 5, 9}, {5, 11, 4},
            {11, 10, 2}, {10, 7, 6}, {7, 1, 8},  {3, 9, 4},  {3, 4, 2},   {3, 2, 6}, {3, 6, 8},
            {3, 8, 9},   {4, 9, 5},  {2, 4, 11}, {6, 2, 10}, {8, 6, 7},   {9, 8, 1},
        },
    };
    std::array<std::array<Vec3, 3>, 20> faces{};
    for (usize i = 0; i < kFaces.size(); ++i) {
        const std::array<usize, 3>& face = kFaces.at(i);
        faces.at(i) = {corner.at(face[0]), corner.at(face[1]), corner.at(face[2])};
    }
    return upload_flat(meshes, faces, Vec3{}, color, false, label);
}

gfx::MeshId upload_shard(gfx::MeshStore& meshes, u32 color, const char* label) {
    // A plate bent along its length: two quads of a thin wedge, a skin
    // panel torn off, 1 m long, 0.7 m wide, 0.25 m thick.
    constexpr f32                 kHalfLength = 0.5f;
    constexpr f32                 kHalfWidth  = 0.35f;
    constexpr f32                 kThick      = 0.25f;
    constexpr f32                 kBend       = 0.15f;
    constexpr std::array<Vec3, 6> kTop{
        Vec3{-kHalfWidth, 0.0f, -kHalfLength},
        Vec3{kHalfWidth, 0.0f, -kHalfLength},
        Vec3{-kHalfWidth, kBend, 0.0f},
        Vec3{kHalfWidth * 0.7f, kBend, 0.0f},
        Vec3{-kHalfWidth * 0.5f, 0.0f, kHalfLength},
        Vec3{kHalfWidth * 0.4f, 0.0f, kHalfLength},
    };
    std::array<Vec3, 6> bottom{};
    for (usize i = 0; i < kTop.size(); ++i) {
        bottom.at(i) = kTop.at(i) - Vec3{0.0f, kThick, 0.0f};
    }
    const auto& t = kTop;
    const auto& b = bottom;
    // Top, bottom, and the four sides of each half.
    const std::array<std::array<Vec3, 3>, 20> faces{
        {
            {t[0], t[1], t[2]}, {t[1], t[3], t[2]}, {t[2], t[3], t[4]}, {t[3], t[5], t[4]},
            {b[0], b[2], b[1]}, {b[1], b[2], b[3]}, {b[2], b[4], b[3]}, {b[3], b[4], b[5]},
            {t[0], b[0], t[1]}, {t[1], b[0], b[1]}, {t[4], t[5], b[4]}, {t[5], b[5], b[4]},
            {t[0], t[2], b[0]}, {t[2], b[2], b[0]}, {t[2], t[4], b[2]}, {t[4], b[4], b[2]},
            {t[1], b[1], t[3]}, {t[3], b[1], b[3]}, {t[3], b[3], t[5]}, {t[5], b[3], b[5]},
        },
    };
    return upload_flat(meshes, faces, Vec3{0.0f, (0.5f * kBend) - (0.5f * kThick), 0.0f}, color,
                       false, label);
}

} // namespace g2t::view
