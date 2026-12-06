#pragma once

#include <g2t/core/math/frustum.hpp>
#include <g2t/core/math/sphere.hpp>
#include <g2t/core/types.hpp>
#include <g2t/gfx/instance.hpp>
#include <g2t/gfx/mesh.hpp>

#include <span>
#include <vector>

namespace g2t::gfx {

// All the copies of one mesh, drawn by a single instanced call:
// instances()[first, first + count).
struct DrawBatch {
    MeshId mesh     = kNoMesh;
    u32    first    = 0;
    u32    count    = 0;
    f32    distance = 0.0f; // of the nearest copy to the camera, for ordering
};

struct DrawStats {
    u32 submitted = 0; // add() calls with a mesh
    u32 culled    = 0; // outside the camera's view
    u32 dropped   = 0; // visible but over capacity
    u32 drawn     = 0; // instances() of this frame
    u32 batches   = 0;
};

// What to draw this frame, built from scratch every frame without
// allocating (capacities fixed at construction): copies outside the view
// are culled as they are added, then finish() groups the rest by mesh, one
// batch per mesh, nearest batches first. Pure CPU, no GPU: tested as is.
//
//     list.begin(Frustum::from(camera.view_projection(depth), depth));
//     list.add(mesh, store.info(mesh).sphere, transform); // for each copy
//     list.finish();
//     renderer.draw(frame, list, store);
class DrawList {
public:
    // `max_meshes`: MeshIds go from 0 to max_meshes - 1.
    DrawList(u32 max_instances, u32 max_meshes);

    // Starts a frame: empties the list. Copies are culled against `frustum`
    // (camera-relative, like the transforms).
    void begin(const Frustum& frustum) noexcept;

    // Adds a copy of `mesh` whose model-space bounds are `bounds`. False
    // when it is culled, or dropped because the list is full: counted in
    // stats(), and a growing number of drops is logged, never silent.
    bool add(MeshId mesh, const Sphere& bounds, const Transform& transform) noexcept;

    // Groups the copies by mesh. Call once, after the last add().
    void finish() noexcept;

    [[nodiscard]] std::span<const Instance> instances() const noexcept {
        return {instances_.data(), stats_.drawn};
    }
    [[nodiscard]] std::span<const DrawBatch> batches() const noexcept {
        return {batches_.data(), stats_.batches};
    }
    [[nodiscard]] const DrawStats& stats() const noexcept { return stats_; }

    [[nodiscard]] u32 max_instances() const noexcept { return static_cast<u32>(items_.size()); }

private:
    struct Item {
        MeshId   mesh     = kNoMesh;
        f32      distance = 0.0f;
        Instance instance;
    };

    Frustum                frustum_;
    std::vector<Item>      items_;     // max_instances, filled up to count_
    std::vector<Instance>  instances_; // max_instances, grouped by mesh
    std::vector<u32>       counts_;    // per mesh, then next free slot per mesh
    std::vector<f32>       nearest_;   // per mesh
    std::vector<DrawBatch> batches_;   // max_meshes
    u32                    count_ = 0;
    DrawStats              stats_;
    u32                    worst_dropped_ = 0;
};

} // namespace g2t::gfx
