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

void ModelCache::start(const assets::Library& library) {
    catalog_ = library.catalog();
    slots_.resize(catalog_->entries().size());
    for (usize e = 0; e < catalog_->entries().size(); ++e) {
        const assets::Entry& entry = catalog_->entries()[e];
        slots_[e].resize(entry.variants.size());
        // The shop and the flight keep their previous craft until the new
        // body is ready. Parts wait too. Reserving a GPU mesh per unused
        // placeholder would exhaust the buffer pool during a biome crossing.
        if (entry.on_demand && entry.category == assets::Category::Plane) {
            continue;
        }
        for (usize v = 0; v < entry.variants.size(); ++v) {
            Slot& slot = slots_[e][v];
            if (const assets::Mesh* silhouette = library.silhouette(entry.id, v)) {
                slot.silhouette = {
                    .mesh          = uploader_->upload(*silhouette, entry.variants[v].silhouette),
                    .bounds        = bounding_sphere(silhouette->bounds),
                    .is_silhouette = true,
                };
            }
        }
    }
}

void ModelCache::release(Slot& slot) noexcept {
    if (slot.model.mesh != gfx::kNoMesh) {
        uploader_->release(slot.model.mesh);
        --model_count_;
    }
    slot.model = {};
    slot.done  = false;
}

void ModelCache::update(const assets::Library& library, u32 max_uploads) {
    if (library.startup_state() != assets::LoadState::Ready) {
        return;
    }
    if (!is_ready()) {
        start(library);
    }
    if (revision_ == library.revision()) {
        return;
    }
    u32 uploads = 0;
    for (usize e = 0; e < slots_.size(); ++e) {
        const assets::Entry& entry = catalog_->entries()[e];
        for (usize v = 0; v < slots_[e].size(); ++v) {
            Slot& slot = slots_[e][v];
            if (slot.done && library.state(entry.id, v) == assets::LoadState::Absent) {
                release(slot);
            }
            if (slot.done || uploads >= max_uploads) {
                continue;
            }
            switch (library.state(entry.id, v)) {
            case assets::LoadState::Ready: {
                const assets::Mesh& model = *library.model(entry.id, v);
                slot.model                = {
                    .mesh          = uploader_->upload(model, entry.variants[v].file),
                    .bounds        = bounding_sphere(model.bounds),
                    .is_silhouette = false,
                };
                slot.done = true;
                ++uploads;
                if (slot.model.mesh != gfx::kNoMesh) {
                    ++model_count_;
                }
                break;
            }
            case assets::LoadState::Failed: slot.done = true; break;
            default: break;
            }
        }
    }
    if (uploads < max_uploads) {
        revision_ = library.revision();
    }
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
    const Slot& slot = (*slots)[variant];
    return slot.model.mesh != gfx::kNoMesh ? slot.model : slot.silhouette;
}

usize ModelCache::variant_count(AssetId id) const noexcept {
    const std::vector<Slot>* slots = entry_slots(id);
    return slots == nullptr ? 0 : slots->size();
}

} // namespace g2t::view
