#pragma once

#include <g2t/core/math/box.hpp>
#include <g2t/core/math/sphere.hpp>
#include <g2t/core/types.hpp>
#include <g2t/gfx/resource.hpp>

#include <array>
#include <span>
#include <string_view>
#include <vector>

namespace g2t::gfx {

// The vertex of the "flat faces, vertex colours" style, as the GPU reads it
// (28 bytes): one normal per face (vertices are not shared between faces),
// colour in linear RGB, 8 bits per channel. Same layout as assets::Vertex,
// so loaded models are uploaded without conversion.
struct Vertex {
    Vec3              position;
    Vec3              normal; // unit length
    std::array<u8, 4> color{255, 255, 255, 255};
};
static_assert(sizeof(Vertex) == 28);

// A triangle list to upload, in model space, counter-clockwise seen from
// outside. Only read during MeshStore::add.
struct MeshData {
    std::span<const Vertex> vertices;
    std::span<const u32>    indices;
    Box                     bounds = kEmptyBox;
    std::string_view        label; // shows up in GPU debuggers
};

// A mesh in a MeshStore. Small and copyable: the store owns the buffers.
using MeshId                    = u16;
inline constexpr MeshId kNoMesh = 0xFFFF;

// What the CPU keeps of an uploaded mesh.
struct MeshInfo {
    u32    index_count = 0;
    Box    bounds      = kEmptyBox;
    Sphere sphere; // around `bounds`, for culling

    [[nodiscard]] u32 triangle_count() const noexcept { return index_count / 3; }
};

// Every mesh on the GPU: immutable vertex and index buffers, owned here and
// destroyed with the store. Capacity is fixed at construction; meshes are
// added when their model arrives (not every frame) and their slots are reused between biomes.
class MeshStore {
public:
    explicit MeshStore(u32 capacity);

    // Uploads a mesh. kNoMesh (logged as an error) when the store is full or
    // the mesh is empty: the caller keeps what it drew before.
    [[nodiscard]] MeshId add(const MeshData& mesh);

    void                release(MeshId id) noexcept { meshes_.at(id) = Slot{}; }
    [[nodiscard]] usize size() const noexcept { return meshes_.size(); }
    [[nodiscard]] u32   capacity() const noexcept { return capacity_; }

    [[nodiscard]] const MeshInfo& info(MeshId id) const noexcept;
    [[nodiscard]] sg_buffer       vertex_buffer(MeshId id) const noexcept;
    [[nodiscard]] sg_buffer       index_buffer(MeshId id) const noexcept;

private:
    struct Slot {
        Buffer   vertices;
        Buffer   indices;
        MeshInfo info;
    };

    u32               capacity_;
    std::vector<Slot> meshes_; // reserved to capacity_: ids stay valid
};

} // namespace g2t::gfx
