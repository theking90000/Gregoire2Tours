#pragma once

#include <g2t/assets/library.hpp>
#include <g2t/assets/mesh.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/core/math/sphere.hpp>
#include <g2t/gfx/mesh.hpp>

#include <string_view>
#include <vector>

namespace g2t::view {

// Where the cache sends meshes: the GPU's gfx::MeshStore in the game
// (StoreUploader), a fake in the tests.
class MeshUploader {
public:
    MeshUploader()                                 = default;
    MeshUploader(const MeshUploader&)              = delete;
    MeshUploader& operator=(const MeshUploader&)   = delete;
    MeshUploader(MeshUploader&&)                   = delete;
    MeshUploader& operator=(MeshUploader&&)        = delete;
    virtual void  release(gfx::MeshId id) noexcept = 0;
    virtual ~MeshUploader()                        = default;

    // kNoMesh when the mesh could not be uploaded (logged by the uploader).
    [[nodiscard]] virtual gfx::MeshId upload(const assets::Mesh& mesh, std::string_view label) = 0;
};

// Uploads to a gfx::MeshStore, without converting: assets::Vertex and
// gfx::Vertex share their layout (checked at compile time).
class StoreUploader final : public MeshUploader {
public:
    void release(gfx::MeshId id) noexcept override { store_->release(id); }
    explicit StoreUploader(gfx::MeshStore& store) noexcept : store_(&store) {}

    [[nodiscard]] gfx::MeshId upload(const assets::Mesh& mesh, std::string_view label) override;

private:
    gfx::MeshStore* store_; // never null
};

// What to draw for a model: its mesh and model-space bounds.
struct ModelRef {
    gfx::MeshId mesh = gfx::kNoMesh; // kNoMesh: nothing to draw (unknown id)
    Sphere      bounds;
    bool        is_silhouette = true; // the real model has not arrived (or failed)
};

// The models of the Library on the GPU. Every silhouette is uploaded as
// soon as the startup is ready; each real model replaces its silhouette
// the frame after it arrives, a few per frame so that a burst of arrivals
// does not stall one frame. A model that failed keeps its silhouette.
// find() is cheap and never allocates.
class ModelCache {
public:
    static constexpr u32 kDefaultUploadsPerFrame = 2;

    explicit ModelCache(MeshUploader& uploader) noexcept : uploader_(&uploader) {}

    // Uploads what arrived since the last frame (at most `max_uploads` real
    // models). Allocates only on the first call after the startup is Ready.
    void update(const assets::Library& library, u32 max_uploads = kDefaultUploadsPerFrame);

    // Ready once the silhouettes are uploaded.
    [[nodiscard]] bool is_ready() const noexcept { return !slots_.empty(); }

    [[nodiscard]] ModelRef find(AssetId id, usize variant = 0) const noexcept;

    // A catalog entry's category (C16 T5: obstacles take the full rim
    // light); Scenery for an unknown id.
    [[nodiscard]] assets::Category category(AssetId id) const noexcept;

    // Variants of a catalog entry (0 for an unknown id).
    [[nodiscard]] usize variant_count(AssetId id) const noexcept;

    // Real models uploaded so far.
    [[nodiscard]] u32 model_count() const noexcept { return model_count_; }

private:
    struct Slot {
        ModelRef silhouette;
        ModelRef model;        // mesh == kNoMesh until uploaded
        bool     done = false; // uploaded, or failed for good
    };

    void                                   release(Slot& slot) noexcept;
    void                                   start(const assets::Library& library);
    [[nodiscard]] const std::vector<Slot>* entry_slots(AssetId id) const noexcept;

    MeshUploader*                  uploader_; // never null
    const assets::Catalog*         catalog_ = nullptr;
    std::vector<std::vector<Slot>> slots_; // [entry][variant], as in the catalog
    u64                            revision_    = 0;
    u32                            model_count_ = 0;
};

} // namespace g2t::view
