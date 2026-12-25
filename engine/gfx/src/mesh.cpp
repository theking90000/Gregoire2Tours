#include <g2t/core/assert.hpp>
#include <g2t/core/log.hpp>
#include <g2t/gfx/mesh.hpp>

#include <cstddef>
#include <utility>

namespace g2t::gfx {

static_assert(offsetof(Vertex, normal) == 12 && offsetof(Vertex, color) == 24);

MeshStore::MeshStore(u32 capacity) : capacity_(capacity) {
    G2T_ASSERT(capacity < kNoMesh);
    meshes_.reserve(capacity);
}

MeshId MeshStore::add(const MeshData& mesh) {
    if (mesh.vertices.empty() || mesh.indices.empty()) {
        log::error("gfx: mesh {} is empty, not uploaded", mesh.label);
        return kNoMesh;
    }
    usize index = 0;
    while (index < meshes_.size() && meshes_[index].vertices.valid()) {
        ++index;
    }
    if (index >= capacity_) {
        log::error("gfx: mesh store full ({} meshes), {} not uploaded", capacity_, mesh.label);
        return kNoMesh;
    }

    sg_buffer_desc vertices{};
    vertices.usage.vertex_buffer = true;
    vertices.data                = {mesh.vertices.data(), mesh.vertices.size_bytes()};
    vertices.label               = mesh.label.data();

    sg_buffer_desc indices{};
    indices.usage.index_buffer = true;
    indices.data               = {mesh.indices.data(), mesh.indices.size_bytes()};
    indices.label              = mesh.label.data();

    Buffer vertex_buffer(sg_make_buffer(&vertices));
    Buffer index_buffer(sg_make_buffer(&indices));
    if (sg_query_buffer_state(vertex_buffer.get()) != SG_RESOURCESTATE_VALID ||
        sg_query_buffer_state(index_buffer.get()) != SG_RESOURCESTATE_VALID) {
        log::error("gfx: could not create buffers for mesh {}", mesh.label);
        return kNoMesh;
    }

    Slot& slot    = index == meshes_.size() ? meshes_.emplace_back() : meshes_[index];
    slot.vertices = std::move(vertex_buffer);
    slot.indices  = std::move(index_buffer);
    slot.info     = {
        .index_count = static_cast<u32>(mesh.indices.size()),
        .bounds      = mesh.bounds,
        .sphere      = bounding_sphere(mesh.bounds),
    };
    return static_cast<MeshId>(index);
}

const MeshInfo& MeshStore::info(MeshId id) const noexcept {
    G2T_ASSERT(id < meshes_.size());
    return meshes_[id].info;
}

sg_buffer MeshStore::vertex_buffer(MeshId id) const noexcept {
    G2T_ASSERT(id < meshes_.size());
    return meshes_[id].vertices.get();
}

sg_buffer MeshStore::index_buffer(MeshId id) const noexcept {
    G2T_ASSERT(id < meshes_.size());
    return meshes_[id].indices.get();
}

} // namespace g2t::gfx
