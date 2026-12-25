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

// The models of the Library on the GPU. Upload drawable silhouettes at
// startup, then real models a few per frame. On-demand craft and parts
// never draw placeholders: find() returns kNoMesh until the upload succeeds.
// One live mesh per variant. On eviction restore the CPU silhouette within
// the same upload budget. A failed replacement leaves the current mesh intact.
// find() is cheap and never allocates.
class ModelCache {
public:
    static constexpr u32 kDefaultUploadsPerFrame = 2;

    // The uploader must outlive this cache.
    explicit ModelCache(MeshUploader& uploader) noexcept : uploader_(&uploader) {}
    ~ModelCache();
    ModelCache(const ModelCache&)            = delete;
    ModelCache& operator=(const ModelCache&) = delete;
    ModelCache(ModelCache&&)                 = delete;
    ModelCache& operator=(ModelCache&&)      = delete;

    // At most `max_uploads` replacements, including failed attempts. Only
    // the initial allocation and upload of placeholders are outside that budget.
    void update(const assets::Library& library, u32 max_uploads = kDefaultUploadsPerFrame);

    // Ready once the silhouettes are uploaded.
    [[nodiscard]] bool is_ready() const noexcept { return !slots_.empty(); }

    [[nodiscard]] ModelRef find(AssetId id, usize variant = 0) const noexcept;

    // A catalog entry's category (C16 T5: obstacles take the full rim
    // light); Scenery for an unknown id.
    [[nodiscard]] assets::Category category(AssetId id) const noexcept;

    // Variants of a catalog entry (0 for an unknown id).
    [[nodiscard]] usize variant_count(AssetId id) const noexcept;

    // Real models currently on the GPU.
    [[nodiscard]] u32 model_count() const noexcept { return model_count_; }

private:
    struct Slot {
        ModelRef visible;
        // Remember failed attempts too. Try again only after a change of residency.
        assets::LoadState attempted = assets::LoadState::Absent;
    };

    void replace(Slot& slot, const assets::Mesh& mesh, std::string_view label, bool silhouette);
    void start(const assets::Library& library);
    [[nodiscard]] bool update_slots(const assets::Library& library, assets::LoadState target,
                                    u32& uploads_left);
    [[nodiscard]] const std::vector<Slot>* entry_slots(AssetId id) const noexcept;

    MeshUploader*                  uploader_; // never null
    const assets::Catalog*         catalog_ = nullptr;
    std::vector<std::vector<Slot>> slots_; // [entry][variant], as in the catalog
    u64                            revision_    = 0;
    u32                            model_count_ = 0;
};

} // namespace g2t::view
