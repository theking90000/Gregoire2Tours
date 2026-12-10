#include <g2t/platform/file.hpp>
#include <g2t/sim/collision.hpp>
#include <g2t/view/collision_shapes.hpp>
#include <g2t/world/world.hpp>

#include <doctest/doctest.h>

#include <cstring>
#include <string>

using namespace g2t;

namespace {

[[nodiscard]] assets::Catalog game_catalog() {
    platform::FileLoader loader; // the game's asset root
    const auto           request = loader.request("catalog.json");
    REQUIRE(request.has_value());
    loader.update();
    auto bytes = loader.take(request.value_or(platform::FileRequest{}));
    REQUIRE(bytes.has_value());
    std::string text(bytes->size(), '\0');
    std::memcpy(text.data(), bytes->data(), bytes->size());
    auto catalog = assets::Catalog::parse(text, "catalog.json");
    REQUIRE(catalog.has_value());
    return std::move(*catalog); // NOLINT(bugprone-unchecked-optional-access): REQUIRE stops before
}

} // namespace

TEST_CASE("collision shapes: the game's catalog gives every world piece and the plane's box") {
    const assets::Catalog catalog = game_catalog();
    const auto            found   = view::collision_shapes(catalog, asset_id("plane.airliner"));
    REQUIRE(found.has_value());
    const view::CollisionShapes& shapes = *found; // NOLINT(bugprone-unchecked-optional-access)

    for (const AssetId id : {
             world::models::kTower,
             world::models::kRamp,
             world::models::kRoof,
             world::models::kStep,
             world::models::kMast,
             world::models::kRoofMast,
             world::models::kWaterTank,
             world::models::kCrane,
             world::models::kHelicopter,
             world::models::kLoadedHelicopter,
             world::models::kSkybridge,
             world::models::kSkybridgeSign,
             world::models::kSkybridgeGondola,
             world::models::kLowScaffold,
             world::models::kHighScaffold,
             world::models::kHighCrane,
         }) {
        CAPTURE(id.value);
        CHECK(shapes.table.find(id).has_value());
    }
    CHECK_FALSE(shapes.table.find(asset_id("scenery.sign"))); // never collides
    // The crane is its parts, not its bounds.
    const auto crane = shapes.table.find(world::models::kCrane);
    REQUIRE(crane.has_value());
    CHECK(shapes.table.boxes(crane.value_or(0)).size() > 1);
    // The high crane over 1 or 2 lanes, its parts too (C08 T4).
    for (u32 variant = 0; variant < 2; ++variant) {
        const auto high = shapes.table.find(world::models::kHighCrane, variant);
        REQUIRE(high.has_value());
        CHECK(shapes.table.boxes(high.value_or(0)).size() > 1);
    }
    // A scaffold over 1, 2, 3 lanes, low or high (C08 T3).
    for (u32 variant = 0; variant < 3; ++variant) {
        CHECK(shapes.table.find(world::models::kLowScaffold, variant).has_value());
        CHECK(shapes.table.find(world::models::kHighScaffold, variant).has_value());
    }
    // A skybridge over 1, 2, 3 lanes; its sign and gondola have its box (C08, decision 8).
    for (u32 variant = 0; variant < 3; ++variant) {
        CHECK(shapes.table.find(world::models::kSkybridge, variant).has_value());
    }
    const auto size = [&](AssetId id) {
        return shapes.table.bounds(shapes.table.find(id).value_or(0)).size();
    };
    for (const AssetId id : {world::models::kSkybridgeSign, world::models::kSkybridgeGondola}) {
        CHECK(size(id).x == doctest::Approx(size(world::models::kSkybridge).x));
        CHECK(size(id).y == doctest::Approx(size(world::models::kSkybridge).y));
        CHECK(size(id).z == doctest::Approx(size(world::models::kSkybridge).z));
    }

    // The plane's box: forgiving (about 40 % of a lane), around its centre.
    const Box& plane = shapes.plane_box;
    CHECK(plane.size().x == doctest::Approx(0.4f * sim::kLanes.lane_spacing).epsilon(0.05));
    CHECK(plane.min.y < 0.0f);
    CHECK(plane.max.y <= 0.0f + 1.0f);
    // The simulation's default is the same box, for the tests.
    const sim::CollisionSettings defaults;
    CHECK(plane.min.x == doctest::Approx(defaults.plane_box.min.x).epsilon(0.01));
    CHECK(plane.min.y == doctest::Approx(defaults.plane_box.min.y).epsilon(0.01));
    CHECK(plane.max.y == doctest::Approx(defaults.plane_box.max.y).epsilon(0.02));
    CHECK(plane.max.z == doctest::Approx(defaults.plane_box.max.z).epsilon(0.01));
}
