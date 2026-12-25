#include <g2t/core/log.hpp>
#include <g2t/view/model_cache.hpp>

#include <cstddef>
#include <span>

namespace g2t::view {

static_assert(sizeof(assets::Vertex) == sizeof(gfx::Vertex));
static_assert(offsetof(assets::Vertex, position) == offsetof(gfx::Vertex, position));
static_assert(offsetof(assets::Vertex, normal) == offsetof(gfx::Vertex, normal));
static_assert(offsetof(assets::Vertex, color) == offsetof(gfx::Vertex, color));

gfx::MeshId StoreUploader::upload(const assets::Mesh& mesh, std::string_view label) {
    // Same layout (checked above): the loaded vertices go to the GPU as is.
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast)
    const auto* vertices = reinterpret_cast<const gfx::Vertex*>(mesh.vertices.data());
    return store_->add({
        .vertices = std::span(vertices, mesh.vertices.size()),
        .indices  = mesh.indices,
        .bounds   = mesh.bounds,
        .label    = label,
    });
}

ModelCache::~ModelCache() {
    for (const auto& variants : slots_) {
        for (const Slot& slot : variants) {
            if (slot.visible.mesh != gfx::kNoMesh) {
                uploader_->release(slot.visible.mesh);
            }
        }
    }
}

void ModelCache::replace(Slot& slot, const assets::Mesh& mesh, std::string_view label,
                         bool silhouette) {
    // At most one extra mesh during the handoff. Never drop a drawable
    // obstacle until both buffers of its replacement have been created.
    const auto id = uploader_->upload(mesh, label);
    if (id == gfx::kNoMesh) {
        return;
    }
    if (slot.visible.mesh != gfx::kNoMesh) {
        uploader_->release(slot.visible.mesh);
    }
    if (!slot.visible.is_silhouette) {
        --model_count_;
    }
    if (!silhouette) {
        ++model_count_;
    }
    slot.visible = {
        .mesh = id, .bounds = bounding_sphere(mesh.bounds), .is_silhouette = silhouette};
}

void ModelCache::start(const assets::Library& library) {
    catalog_ = library.catalog();
    slots_.resize(catalog_->entries().size());
    for (usize e = 0; e < catalog_->entries().size(); ++e) {
        const assets::Entry& entry = catalog_->entries()[e];
        slots_[e].resize(entry.variants.size());
        // The shop and the flight keep their previous craft until the new
        // body is ready. Parts wait too, so no placeholders are needed.
        if (entry.on_demand && entry.category == assets::Category::Plane) {
            continue;
        }
        for (usize v = 0; v < entry.variants.size(); ++v) {
            replace(slots_[e][v], *library.silhouette(entry.id, v), entry.variants[v].silhouette,
                    true);
        }
    }
}

void ModelCache::update(const assets::Library& library, u32 max_uploads) {
    using assets::LoadState;
    if (library.startup_state() != LoadState::Ready) {
        return;
    }
    if (!is_ready()) {
        start(library);
    }
    if (revision_ == library.revision()) {
        return;
    }

    // Prioritize arriving models over restoring the departed biome. A quick
    // return can reuse a still-visible model, with no intervening placeholder.
    if (update_slots(library, LoadState::Ready, max_uploads) &&
        update_slots(library, LoadState::Absent, max_uploads)) {
        revision_ = library.revision();
    }
}

bool ModelCache::update_slots(const assets::Library& library, assets::LoadState target,
                              u32& uploads_left) {
    const bool silhouette = target == assets::LoadState::Absent;
    for (usize e = 0; e < slots_.size(); ++e) {
        const assets::Entry& entry = catalog_->entries()[e];
        for (usize v = 0; v < slots_[e].size(); ++v) {
            Slot& slot = slots_[e][v];
            if (slot.attempted == target || library.state(entry.id, v) != target) {
                continue;
            }
            if (slot.visible.is_silhouette != silhouette) {
                if (uploads_left == 0) {
                    return false; // resume this revision on the next frame
                }
                const auto& variant = entry.variants[v];
                if (silhouette) {
                    replace(slot, *library.silhouette(entry.id, v), variant.silhouette, true);
                } else {
                    replace(slot, *library.model(entry.id, v), variant.file, false);
                }
                --uploads_left;
            }
            slot.attempted = target;
        }
    }
    return true;
}

assets::Category ModelCache::category(AssetId id) const noexcept {
    const assets::Entry* entry = catalog_ != nullptr ? catalog_->find(id) : nullptr;
    return entry != nullptr ? entry->category : assets::Category::Scenery;
}

const std::vector<ModelCache::Slot>* ModelCache::entry_slots(AssetId id) const noexcept {
    if (catalog_ == nullptr) {
        return nullptr;
    }
    const assets::Entry* entry = catalog_->find(id);
    if (entry == nullptr) {
        return nullptr;
    }
    return &slots_[static_cast<usize>(entry - catalog_->entries().data())];
}

ModelRef ModelCache::find(AssetId id, usize variant) const noexcept {
    const std::vector<Slot>* slots = entry_slots(id);
    if (slots == nullptr || variant >= slots->size()) {
        return {};
    }
    return (*slots)[variant].visible;
}

usize ModelCache::variant_count(AssetId id) const noexcept {
    const std::vector<Slot>* slots = entry_slots(id);
    return slots == nullptr ? 0 : slots->size();
}

} // namespace g2t::view
