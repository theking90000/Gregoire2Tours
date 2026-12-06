#pragma once

#include <g2t/core/math/box.hpp>
#include <g2t/core/types.hpp>

#include <vector>

namespace g2t::assets {

// 8-bit colour, as stored in the model: linear, like glTF vertex colours.
struct Rgba8 {
    u8 r = 255;
    u8 g = 255;
    u8 b = 255;
    u8 a = 255;

    friend constexpr bool operator==(const Rgba8&, const Rgba8&) noexcept = default;
};

// The vertex of the "flat faces, vertex colours" style: no texture
// coordinates. Interleaved, ready to be copied to a GPU buffer.
struct Vertex {
    Vec3  position;
    Vec3  normal; // unit length
    Rgba8 color;
};

// A whole model as one triangle list, in model space: the node transforms of
// the file are already applied.
struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<u32>    indices; // three per triangle, counter-clockwise
    Box                 bounds = kEmptyBox;

    [[nodiscard]] usize triangle_count() const noexcept { return indices.size() / 3; }
};

} // namespace g2t::assets
