// Checks what `just assets` produced in assets/: the game must accept the
// catalog, find every silhouette it names, and see the models as measured.
#include <g2t/assets/catalog.hpp>
#include <g2t/assets/gltf.hpp>
#include <g2t/platform/file.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

#include <algorithm>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

using namespace g2t;
using g2t::testing::near;

namespace {

[[nodiscard]] platform::FileData read_asset(std::string_view path) {
    platform::FileLoader loader; // the game's asset root
    const auto           request = loader.request(path);
    REQUIRE(request.has_value());
    const platform::FileRequest id = request.value_or(platform::FileRequest{});
    loader.update();
    auto bytes = loader.take(id);
    REQUIRE_MESSAGE(bytes.has_value(), (bytes ? std::string{} : bytes.error().message()));
    return bytes ? std::move(*bytes) : platform::FileData{};
}

[[nodiscard]] assets::Catalog read_catalog() {
    const platform::FileData bytes = read_asset("catalog.json");
    std::string              text(bytes.size(), '\0');
    std::memcpy(text.data(), bytes.data(), bytes.size());
    auto catalog = assets::Catalog::parse(text, "catalog.json");
    REQUIRE_MESSAGE(catalog.has_value(), (catalog ? std::string{} : catalog.error().message));
    return std::move(*catalog); // NOLINT(bugprone-unchecked-optional-access): REQUIRE stops before
}

// Rounded outwards to 1/1000 by the tools, then quantized in the files.
constexpr f32 kBoundsTolerance = 0.01f;
// The silhouettes are quantized to 16 bits over all of them together: a step
// of about 1/65536 of the tallest one (a skyline tower, ~545 m: 8 mm).
constexpr f32 kSilhouetteTolerance = 0.01f;

} // namespace

TEST_CASE("pipeline: the produced catalog is valid and holds the expected models") {
    const assets::Catalog catalog = read_catalog();

    const assets::Entry* plane = catalog.find(asset_id("plane.airliner"));
    REQUIRE(plane != nullptr);
    CHECK(plane->category == assets::Category::Plane);
    CHECK(plane->essential);
    CHECK(plane->biomes == std::vector<std::string>{"*"}); // C16: every biome

    // The world of peaks (C07): its towers, the bulk of the scene, essential.
    const assets::Entry* tower = catalog.find(asset_id("tower.obstacle"));
    REQUIRE(tower != nullptr);
    CHECK(tower->category == assets::Category::Building);
    CHECK(tower->essential);
    CHECK(tower->variants.size() == 4);
    CHECK(tower->biomes == std::vector<std::string>{"cimes"});
    for (const char* name : {"tower.roof", "tower.ramp", "tower.decor"}) {
        CAPTURE(name);
        const assets::Entry* building = catalog.find(asset_id(name));
        REQUIRE(building != nullptr);
        CHECK(building->essential);
    }
    const assets::Entry* helicopter = catalog.find(asset_id("obstacle.helicopter"));
    REQUIRE(helicopter != nullptr);
    CHECK_FALSE(helicopter->essential);

    // Sizes from tools/assets/models.mjs, in metres.
    REQUIRE(!plane->variants.empty());
    CHECK(near(plane->variants[0].bounds.size().z, 48.0f, kBoundsTolerance));
    CHECK(tower->variants[0].bounds.size().y > 300.0f); // built in metres, from the cut
}

TEST_CASE("pipeline: every silhouette named in the catalog is in the silhouettes file") {
    const assets::Catalog catalog = read_catalog();
    const auto            parts =
        assets::load_glb_parts(read_asset(catalog.silhouettes()), catalog.silhouettes());
    REQUIRE_MESSAGE(parts.has_value(), (parts ? std::string{} : parts.error().message));

    for (const assets::Entry& entry : catalog.entries()) {
        for (const assets::Model& model : entry.variants) {
            CAPTURE(model.silhouette);
            const auto part = std::ranges::find(*parts, model.silhouette, &assets::NamedMesh::name);
            REQUIRE(part != parts->end());
            // Keep a strict budget for authored shapes and a six-face box elsewhere.
            if (model.silhouette.ends_with(".open")) {
                CHECK(part->mesh.triangle_count() > 0);
                CHECK(part->mesh.triangle_count() <= 192);
            } else {
                CHECK(part->mesh.triangle_count() == 12);
            }
            CHECK(near(part->mesh.bounds.min, model.bounds.min, kSilhouetteTolerance));
            CHECK(near(part->mesh.bounds.max, model.bounds.max, kSilhouetteTolerance));
        }
    }
}

TEST_CASE("pipeline: the models match their catalog entries") {
    const assets::Catalog catalog = read_catalog();
    for (const assets::Entry& entry : catalog.entries()) {
        for (const assets::Model& model : entry.variants) {
            CAPTURE(model.file);
            const auto mesh = assets::load_glb(read_asset(model.file), model.file);
            REQUIRE_MESSAGE(mesh.has_value(), (mesh ? std::string{} : mesh.error().message));
            CHECK(mesh->triangle_count() == model.triangles);
            CHECK(near(mesh->bounds.min, model.bounds.min, kBoundsTolerance));
            CHECK(near(mesh->bounds.max, model.bounds.max, kBoundsTolerance));
            // Collision boxes (C06): inside the model.
            REQUIRE_FALSE(model.collision.empty());
            for (const Box& box : model.collision) {
                CHECK(box.min.x >= model.bounds.min.x - kBoundsTolerance);
                CHECK(box.min.y >= model.bounds.min.y - kBoundsTolerance);
                CHECK(box.min.z >= model.bounds.min.z - kBoundsTolerance);
                CHECK(box.max.x <= model.bounds.max.x + kBoundsTolerance);
                CHECK(box.max.y <= model.bounds.max.y + kBoundsTolerance);
                CHECK(box.max.z <= model.bounds.max.z + kBoundsTolerance);
            }

            // The common scale: base centred at the origin, in metres.
            const Box& box = model.bounds;
            CHECK(near(box.center().x, 0.0f, kBoundsTolerance));
            CHECK(near(box.center().z, 0.0f, kBoundsTolerance));
            CHECK(near(box.min.y, 0.0f, kBoundsTolerance));
        }
    }
}
