#pragma once

#include <g2t/core/types.hpp>
#include <g2t/gfx/mesh.hpp>

#include <array>

namespace g2t::view {

// An sRGB code as the vertices' linear bytes.
[[nodiscard]] std::array<u8, 4> vertex_color(u32 code) noexcept;

// The particles' meshes, made here rather than in the asset workshop: a
// handful of triangles each, one colour each (a colour is a mesh: there is
// no colour per copy). Colours are sRGB codes.

// A spark (C11): a small diamond (an octahedron), 1 m across, its faces lit
// as one bright facet.
[[nodiscard]] gfx::MeshId upload_spark(gfx::MeshStore& meshes, u32 color, const char* label);

// A ball of fire or smoke (C18): an icosahedron 1 m across, flat faces.
[[nodiscard]] gfx::MeshId upload_ball(gfx::MeshStore& meshes, u32 color, const char* label);

// A shard of debris (C18): a bent plate about 1 m long, flat faces.
[[nodiscard]] gfx::MeshId upload_shard(gfx::MeshStore& meshes, u32 color, const char* label);

} // namespace g2t::view
