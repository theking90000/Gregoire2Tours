#include <g2t/view/model_cache.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

#include <string>
#include <vector>

using namespace g2t;
using assets::LoadState;
using view::ModelCache;

namespace {

// Records what would go to the GPU; ids count up like a MeshStore's.
class FakeUploader final : public view::MeshUploader {
public:
    [[nodiscard]] gfx::MeshId upload(const assets::Mesh& mesh, std::string_view label) override {
        triangles.push_back(mesh.triangle_count());
        labels.emplace_back(label);
        return static_cast<gfx::MeshId>(triangles.size() - 1);
    }

    usize released = 0;
    void  release(gfx::MeshId id) noexcept override {
        if (id != gfx::kNoMesh) {
            ++released;
        }
    }
    std::vector<usize>       triangles;
    std::vector<std::string> labels;
};

void frame(platform::FileLoader& files, assets::Library& library, ModelCache& cache) {
    files.update();
    library.update(0.0);
    cache.update(library);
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
