#include <g2t/view/collision_shapes.hpp>
#include <g2t/view/model_cache.hpp>
#include <g2t/view/scene_view.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

#include <algorithm>
#include <set>
#include <string>
#include <string_view>
#include <vector>

using namespace g2t;
using assets::LoadState;
using view::ModelCache;

namespace {

// Never recycle an id, so stale references and duplicate releases are detectable.
class FakeUploader final : public view::MeshUploader {
public:
    [[nodiscard]] gfx::MeshId upload(const assets::Mesh& mesh, std::string_view label) override {
        if (label == reject) {
            ++failures;
            return gfx::kNoMesh;
        }
        live.push_back(true);
        peak = std::max(peak, live.size() - released);
        triangles.push_back(mesh.triangle_count());
        labels.emplace_back(label);
        return static_cast<gfx::MeshId>(triangles.size() - 1);
    }

    void release(gfx::MeshId id) noexcept override {
        if (id >= live.size() || !live[id]) {
            FAIL_CHECK("invalid mesh release");
            return;
        }
        live[id] = false;
        ++released;
    }

    std::string_view         reject;
    usize                    failures = 0;
    usize                    released = 0;
    usize                    peak     = 0;
    std::vector<bool>        live;
    std::vector<usize>       triangles;
    std::vector<std::string> labels;
};

void frame(platform::FileLoader& files, assets::Library& library, ModelCache& cache) {
    files.update();
    library.update(0.0);
    cache.update(library);
}

void check_residency(const assets::Library& library, const ModelCache& cache,
                     const FakeUploader& uploader) {
    for (const auto& entry : library.catalog()->entries()) {
        for (usize v = 0; v < entry.variants.size(); ++v) {
            const auto visible = cache.find(entry.id, v);
            REQUIRE(visible.mesh != gfx::kNoMesh);
            CHECK(uploader.live.at(visible.mesh));
            CHECK(visible.is_silhouette == (library.state(entry.id, v) == LoadState::Absent));
        }
    }
}

} // namespace

TEST_CASE("model cache: silhouettes first, then each model as it arrives") {
    platform::FileLoader files{std::string(G2T_TEST_DATA_DIR) + "streaming"};
    assets::Library      library(files, "catalog.json", 1);
    FakeUploader         uploader;
    ModelCache           cache(uploader);

    // Nothing before the startup is ready.
    cache.update(library);
    CHECK_FALSE(cache.is_ready());
    CHECK(cache.find(asset_id("a")).mesh == gfx::kNoMesh);

    for (int i = 0; i < 10 && library.startup_state() == LoadState::Loading; ++i) {
        frame(files, library, cache);
    }
    REQUIRE(library.startup_state() == LoadState::Ready);
    REQUIRE(cache.is_ready());

    // The essential model is in; the others show their silhouettes.
    const view::ModelRef first = cache.find(asset_id("first"));
    CHECK_FALSE(first.is_silhouette);
    CHECK(uploader.triangles[first.mesh] == library.model(asset_id("first"))->triangle_count());
    const view::ModelRef a = cache.find(asset_id("a"));
    CHECK(a.is_silhouette);
    CHECK(a.mesh != gfx::kNoMesh);
    CHECK(uploader.labels[a.mesh] ==
          library.catalog()->find(asset_id("a"))->variants[0].silhouette);
    CHECK(a.bounds.radius > 0.0f);

    // Until every download is over: models replace their silhouettes...
    for (int i = 0; i < 64 && library.downloads_in_flight() + library.queued_count() > 0; ++i) {
        frame(files, library, cache);
    }
    frame(files, library, cache);
    for (const char* name : {"a", "b", "c"}) {
        CAPTURE(name);
        CHECK_FALSE(cache.find(asset_id(name)).is_silhouette);
    }
    // ...except those that failed, which keep theirs.
    for (const char* name : {"missing", "corrupt"}) {
        CAPTURE(name);
        CHECK(library.state(asset_id(name)) == LoadState::Failed);
        CHECK(cache.find(asset_id(name)).is_silhouette);
        CHECK(cache.find(asset_id(name)).mesh != gfx::kNoMesh);
    }
    CHECK(cache.model_count() == 4);

    CHECK(cache.find(asset_id("unknown")).mesh == gfx::kNoMesh);
    CHECK(cache.find(asset_id("a"), 5).mesh == gfx::kNoMesh);
    CHECK(cache.variant_count(asset_id("a")) == 1);
    CHECK(cache.variant_count(asset_id("unknown")) == 0);
}

TEST_CASE("model cache: a few uploads per frame at most") {
    platform::FileLoader files; // the game's own assets
    assets::Library      library(files, "catalog.json", 8);
    FakeUploader         uploader;
    ModelCache           cache(uploader);
    for (int i = 0; i < 10 && library.startup_state() == LoadState::Loading; ++i) {
        files.update();
        library.update(0.0);
    }
    REQUIRE(library.startup_state() == LoadState::Ready);
    for (int i = 0; i < 20; ++i) { // let every model arrive before the cache looks
        files.update();
        library.update(0.0);
    }

    cache.update(library, 2);
    const u32 after_first = cache.model_count();
    CHECK(after_first == 2);
    cache.update(library, 2);
    CHECK(cache.model_count() == after_first + 2);

    // Looking models up never allocates.
    const usize before = g2t::testing::allocation_count();
    for (int i = 0; i < 100; ++i) {
        static_cast<void>(cache.find(asset_id("plane.airliner")));
    }
    CHECK(g2t::testing::allocation_count() == before);
}

TEST_CASE("model cache: repeated biome visits reclaim CPU and GPU models and keep shared planes") {
    platform::FileLoader files;
    assets::Library      library(files);
    FakeUploader         uploader;
    ModelCache           cache(uploader);
    library.keep_biomes("cimes");
    const auto settle = [&]() {
        for (int i = 0; i < 160; ++i) {
            frame(files, library, cache);
        }
        REQUIRE(library.startup_state() == LoadState::Ready);
    };
    settle();
    const auto baseline = cache.model_count();
    const auto tower    = asset_id("tower.obstacle");
    for (int i = 0; i < 5; ++i) {
        library.keep_biomes("other", "cimes");
        frame(files, library, cache);
        CHECK_FALSE(cache.find(tower).is_silhouette);
        library.keep_biomes("other");
        frame(files, library, cache);
        CHECK(cache.find(tower).is_silhouette);
        CHECK(library.model(tower) == nullptr);
        CHECK_FALSE(cache.find(asset_id("plane.airliner")).is_silhouette);
        CHECK(cache.model_count() < baseline);
        library.keep_biomes("cimes");
        frame(files, library, cache);
        REQUIRE(library.downloads_in_flight() > 0);
        // A new game and an immediate return during the same download.
        library.keep_biomes("other");
        library.keep_biomes("cimes");
        settle();
        CHECK(cache.model_count() == baseline);
        CHECK(library.model(tower) != nullptr);
    }
    CHECK(uploader.released >= 5);
}

TEST_CASE("model cache: failed replacements keep the old mesh until the next visit") {
    platform::FileLoader files;
    assets::Library      library(files);
    FakeUploader         uploader;
    {
        ModelCache cache(uploader);
        library.keep_biomes("cimes");
        for (int i = 0; i < 10 && !cache.is_ready(); ++i) {
            frame(files, library, cache);
        }
        REQUIRE(cache.is_ready());
        constexpr auto kTower      = asset_id("tower.obstacle");
        const auto&    tower       = library.catalog()->find(kTower)->variants.front();
        const auto     placeholder = cache.find(kTower);
        REQUIRE(placeholder.is_silhouette);
        REQUIRE(placeholder.mesh != gfx::kNoMesh);
        uploader.reject   = tower.file;
        const auto settle = [&]() {
            for (int i = 0; i < 120; ++i) {
                const auto before = uploader.labels.size() + uploader.failures;
                frame(files, library, cache);
                CHECK(uploader.labels.size() + uploader.failures - before <=
                      ModelCache::kDefaultUploadsPerFrame);
            }
        };
        settle();
        CHECK(uploader.failures == 1);
        CHECK(cache.find(kTower).mesh == placeholder.mesh);
        CHECK(uploader.live.at(placeholder.mesh));

        library.keep_biomes("other");
        settle();
        library.keep_biomes("cimes");
        uploader.reject = tower.silhouette;
        settle();
        const auto model = cache.find(kTower);
        REQUIRE_FALSE(model.is_silhouette);
        CHECK_FALSE(uploader.live.at(placeholder.mesh));
        library.keep_biomes("other");
        cache.update(library, 0);
        CHECK(cache.find(kTower).mesh == model.mesh);
        settle();
        CHECK(uploader.failures == 2);
        CHECK(cache.find(kTower).mesh == model.mesh);
        CHECK(uploader.live.at(model.mesh));

        // Re-enter before the next restoration. The immutable asset is
        // still usable, even while its CPU copy is being fetched again.
        uploader.reject = {};
        library.keep_biomes("cimes");
        settle();
        CHECK(cache.find(kTower).mesh == model.mesh);
        library.keep_biomes("other");
        settle();
        CHECK_FALSE(uploader.live.at(model.mesh));
        CHECK(cache.find(kTower).is_silhouette);
        CHECK(cache.find(kTower).mesh != gfx::kNoMesh);
    }
    CHECK(uploader.released == uploader.labels.size());
}

TEST_CASE("model cache: a pending craft keeps the prior body and its attachment points") {
    platform::FileLoader files;
    assets::Library      library(files);
    FakeUploader         uploader;
    ModelCache           cache(uploader);
    library.keep_biomes("port");
    for (int i = 0; i < 10 && !cache.is_ready(); ++i) {
        frame(files, library, cache);
    }
    REQUIRE(cache.is_ready());
    view::CraftLook shown     = view::kAirlinerLook;
    view::CraftLook requested = shown;
    requested.model           = asset_id("plane.airliner.pivoine");
    requested.centre.y += 1.0f;
    const auto original = cache.find(shown.model);
    REQUIRE(original.mesh != gfx::kNoMesh);
    REQUIRE_FALSE(original.is_silhouette);
    REQUIRE(library.silhouette(requested.model) != nullptr);
    CHECK(cache.find(requested.model).mesh == gfx::kNoMesh);
    REQUIRE(library.request(requested.model, 100));
    // Keep the same craft both in flight and in the shop, even once the
    // file has arrived while the GPU upload still waits for a slot.
    for (int i = 0; i < 10 && library.state(requested.model) != LoadState::Ready; ++i) {
        files.update();
        library.update(0.0);
    }
    REQUIRE(library.state(requested.model) == LoadState::Ready);
    CHECK(view::craft_model(cache, requested, shown).mesh == original.mesh);
    CHECK(shown.model == view::kAirlinerLook.model);
    CHECK(shown.centre.y == view::kAirlinerLook.centre.y);
    cache.update(library);
    const auto replacement = view::craft_model(cache, requested, shown);
    CHECK_FALSE(replacement.is_silhouette);
    CHECK(replacement.mesh != gfx::kNoMesh);
    CHECK(replacement.mesh != original.mesh);
    CHECK(shown.model == requested.model);
    CHECK(shown.centre.y == requested.centre.y);
    library.keep_biomes("cimes");
    frame(files, library, cache);
    CHECK(view::craft_model(cache, view::CraftLook{}, shown).mesh == replacement.mesh);
    CHECK(shown.model == requested.model);
}

TEST_CASE("model cache: the full catalog and biome crossings fit the scene and buffer budgets") {
    platform::FileLoader files;
    assets::Library      library(files);
    FakeUploader         uploader;
    ModelCache           cache(uploader);
    // Stress even the unfiltered catalog, including every on-demand variant.
    for (int i = 0; i < 10 && !cache.is_ready(); ++i) {
        frame(files, library, cache);
    }
    REQUIRE(cache.is_ready());
    const auto* catalog = library.catalog();
    REQUIRE(catalog != nullptr);
    usize                      variants     = 0;
    usize                      placeholders = 0;
    std::set<std::string_view> biomes;
    for (const auto& entry : catalog->entries()) {
        variants += entry.variants.size();
        biomes.insert(entry.biomes.begin(), entry.biomes.end());
        if (!entry.on_demand || entry.category != assets::Category::Plane) {
            placeholders += entry.variants.size();
        }
        REQUIRE(library.request(entry.id));
    }
    for (usize i = 0; i < 2 * variants && cache.model_count() < variants; ++i) {
        frame(files, library, cache);
    }
    REQUIRE(cache.model_count() == variants);
    CHECK(uploader.released == placeholders);
    CHECK(uploader.labels.size() == variants + placeholders);
    for (const auto& entry : catalog->entries()) {
        for (usize variant = 0; variant < entry.variants.size(); ++variant) {
            const auto uploaded = cache.find(entry.id, variant);
            REQUIRE(uploaded.mesh != gfx::kNoMesh);
            CHECK(uploader.labels.at(uploaded.mesh) == entry.variants.at(variant).file);
        }
    }
    // Visit each pair with all craft already resident. A departing model's
    // placeholder is uploaded before its old GPU buffers are released.
    biomes.erase("*");
    for (const auto first : biomes) {
        for (const auto second : biomes) {
            if (first >= second) {
                continue;
            }
            CAPTURE(first);
            CAPTURE(second);
            library.keep_biomes(first, second);
            for (usize i = 0; i < 2 * variants; ++i) {
                frame(files, library, cache);
            }
            check_residency(library, cache, uploader);
        }
    }
    CHECK(uploader.peak <= variants + 1);
    CHECK(uploader.labels.size() - uploader.released == variants);
    const usize meshes = variants + 1 + view::SceneView::kEffectMeshes;
    // Two instance streams plus UI, debug lines and debug text.
    constexpr usize kOtherBuffers = 2 + 1 + 1 + 1;
    CHECK(meshes <= view::SceneView::kMaxMeshes);
    CHECK(2 * meshes + kOtherBuffers <= gfx::Device::kBufferPoolSize);
    const auto collision = view::collision_shapes(*catalog, view::kPlaneModel);
    if (!collision) {
        FAIL("the full catalog must fit the collision table");
        return;
    }
    const auto& table = collision->table;
    usize       boxes = 0;
    for (usize i = 0; i < table.size(); ++i) {
        boxes += table.boxes(static_cast<sim::ShapeId>(i)).size();
    }
    CHECK(table.size() <= sim::kMaxShapes);
    CHECK(boxes <= sim::kMaxShapeBoxes);
    MESSAGE(variants, " models, ", placeholders, " silhouettes, ", meshes, " meshes, ",
            2 * meshes + kOtherBuffers, " buffers, ", table.size(), " collision shapes, ", boxes,
            " boxes");
}
