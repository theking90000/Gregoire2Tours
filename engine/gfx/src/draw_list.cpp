#include <g2t/core/assert.hpp>
#include <g2t/core/log.hpp>
#include <g2t/gfx/draw_list.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <span>

namespace g2t::gfx {

DrawList::DrawList(u32 max_instances, u32 max_meshes)
    : items_(max_instances), instances_(max_instances), counts_(max_meshes), nearest_(max_meshes),
      batches_(max_meshes) {
}

void DrawList::begin(const Frustum& frustum, Bend bend) noexcept {
    frustum_ = frustum;
    bend_    = bend;
    count_   = 0;
    stats_   = {};
}

bool DrawList::add(MeshId mesh, const Sphere& bounds, const Transform& transform) noexcept {
    if (mesh == kNoMesh) {
        return false;
    }
    G2T_ASSERT(mesh < counts_.size(), "MeshId beyond the draw list's max_meshes");
    ++stats_.submitted;

    // The model-space sphere, moved like the copy (a stretch grows it all
    // round: a little larger than needed, never too small).
    const Vec3   center = {bounds.center.x, bounds.center.y, bounds.center.z * transform.stretch};
    const Sphere placed{
        .center = transform.position + (transform.rotation * (center * transform.scale)),
        .radius = bounds.radius * transform.scale * std::fmax(1.0f, transform.stretch),
    };
    // Bent like the vertex shader bends it (C16 T7): the centre moves, and
    // the sphere grows by how much more its far side (z + r) goes down than
    // its centre, so that what is drawn is never culled.
    const f32    far  = std::fmax(placed.center.z + placed.radius - bend_.start, 0.0f);
    const f32    near = std::fmax(placed.center.z - bend_.start, 0.0f);
    const f32    sink = bend_.down * ((far * far) - (near * near));
    const Sphere seen{.center = bent(placed.center, bend_), .radius = placed.radius + sink};
    if (!intersects(frustum_, seen)) {
        ++stats_.culled;
        return false;
    }
    if (count_ == items_.size()) {
        ++stats_.dropped;
        return false;
    }
    items_[count_++] = {
        .mesh     = mesh,
        .distance = std::max(0.0f, length(placed.center) - placed.radius),
        .instance = to_instance(transform),
    };
    return true;
}

void DrawList::finish() noexcept {
    if (stats_.dropped > worst_dropped_) {
        worst_dropped_ = stats_.dropped;
        log::warning("gfx: draw list full ({} copies), {} visible copies not drawn", items_.size(),
                     stats_.dropped);
    }

    // Counting sort by mesh: count, then turn counts into first slots, then
    // place each copy. Stable (copies keep their order within a mesh).
    std::ranges::fill(counts_, 0u);
    std::ranges::fill(nearest_, std::numeric_limits<f32>::max());
    for (u32 i = 0; i < count_; ++i) {
        ++counts_[items_[i].mesh];
        nearest_[items_[i].mesh] = std::min(nearest_[items_[i].mesh], items_[i].distance);
    }
    u32 first   = 0;
    u32 batches = 0;
    for (usize mesh = 0; mesh < counts_.size(); ++mesh) {
        const u32 count = counts_[mesh];
        if (count == 0) {
            continue;
        }
        batches_[batches++] = {
            .mesh     = static_cast<MeshId>(mesh),
            .first    = first,
            .count    = count,
            .distance = nearest_[mesh],
        };
        counts_[mesh] = first; // from now on: where the next copy goes
        first += count;
    }
    for (u32 i = 0; i < count_; ++i) {
        instances_[counts_[items_[i].mesh]++] = items_[i].instance;
    }

    // Nearest first: what is in front hides what is behind, and the GPU
    // skips the hidden pixels (early depth test).
    std::ranges::sort(std::span(batches_).first(batches), {}, &DrawBatch::distance);

    stats_.drawn   = count_;
    stats_.batches = batches;
}

} // namespace g2t::gfx
