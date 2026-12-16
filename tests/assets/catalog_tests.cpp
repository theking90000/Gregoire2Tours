#include <g2t/assets/catalog.hpp>
#include <g2t/platform/file.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/approx.hpp>

#include <cstring>
#include <format>
#include <string>
#include <string_view>
#include <vector>

using namespace g2t;
using assets::Catalog;
using assets::Category;

namespace {

// FNV-1a reference values.
static_assert(asset_id("a") == AssetId{0xe40c292c});
static_assert(asset_id("foobar") == AssetId{0xbf9cf968});
static_assert(asset_id("plane.airliner") != asset_id("plane.airliner2"));
static_assert(asset_id("").is_valid());
static_assert(!AssetId{}.is_valid());

[[nodiscard]] std::string read_catalog(std::string_view name) {
    platform::FileLoader loader{std::string(G2T_TEST_DATA_DIR) + "catalog"};
    const auto           request = loader.request(name);
    REQUIRE(request.has_value());
    const platform::FileRequest id = request.value_or(platform::FileRequest{});
    loader.update();
    const auto bytes = loader.take(id);
    REQUIRE(bytes.has_value());
    std::string text(bytes ? bytes->size() : 0, '\0');
    if (bytes) {
        std::memcpy(text.data(), bytes->data(), bytes->size());
    }
    return text;
}

// A catalog with one model, whose fields can be replaced one by one.
struct Fields {
    std::string_view id        = R"("building.mid")";
    std::string_view category  = R"("building")";
    std::string_view file      = R"("models/building-mid.glb")";
    std::string_view bounds    = R"({"min": [-10, 0, -10], "max": [10, 40, 10]})";
    std::string_view triangles = "120";
    // More fields for the model. The braces keep -Wmissing-designated-field-initializers quiet.
    std::string_view extra{}; // NOLINT(readability-redundant-member-init)
};

[[nodiscard]] std::string catalog_with(const Fields& f) {
    return std::format(R"({{"version": 2, "silhouettes": "models/silhouettes.glb", "assets": [
        {{"id": {}, "category": {}, "variants": [
            {{"file": {}, "silhouette": "building.mid", "bounds": {}, "triangles": {}{}}}
        ]}}
    ]}})",
                       f.id, f.category, f.file, f.bounds, f.triangles, f.extra);
}

[[nodiscard]] std::string error_of(std::string_view json) {
    const auto catalog = Catalog::parse(json, "catalog.json");
    REQUIRE_FALSE(catalog.has_value());
    return catalog.has_value() ? std::string{} : catalog.error().message;
}

} // namespace

TEST_CASE("catalog: a valid catalog") {
    const std::string text    = read_catalog("valid.json");
    const auto        catalog = Catalog::parse(text, "valid.json");
    REQUIRE(catalog.has_value());
    CHECK(catalog->silhouettes() == "models/silhouettes.glb");

    const auto entries = catalog->entries();
    REQUIRE(entries.size() == 3);
    CHECK(entries[0].name == "plane.airliner"); // in the order of the file
    CHECK(entries[1].name == "building.mid");
    CHECK(entries[2].name == "obstacle.crane");

    const assets::Entry* plane = catalog->find(asset_id("plane.airliner"));
    REQUIRE(plane != nullptr);
    CHECK(plane->id == asset_id("plane.airliner"));
    CHECK(plane->category == Category::Plane);
    CHECK(plane->essential);
    REQUIRE(plane->variants.size() == 1);
    CHECK(plane->variants[0].file == "models/plane.glb");
    CHECK(plane->variants[0].silhouette == "plane.airliner");
    CHECK(plane->variants[0].triangles == 5626);
    CHECK(g2t::testing::near(plane->variants[0].bounds.min, Vec3{-5.16f, 0.245f, -2013.54f}));

    const assets::Entry* building = catalog->find(asset_id("building.mid"));
    REQUIRE(building != nullptr);
    CHECK(building->category == Category::Building);
    REQUIRE(building->variants.size() == 2);
    const assets::Model& a = building->variants[0];
    const assets::Model& b = building->variants[1];
    CHECK(a.collision == std::vector<Box>{a.bounds}); // measured box by default
    CHECK(b.bounds == Box{.min = {-12, 0, -8}, .max = {12, 36, 8}});
    CHECK(b.collision == std::vector<Box>{Box{.min = {-11, 0, -7}, .max = {11, 34, 7}}});

    const assets::Entry* crane = catalog->find(asset_id("obstacle.crane"));
    REQUIRE(crane != nullptr);
    CHECK_FALSE(crane->essential); // the default

    CHECK(catalog->find(asset_id("building.tall")) == nullptr);
    CHECK(catalog->find(AssetId{}) == nullptr);
}

TEST_CASE("catalog: lookups do not allocate") {
    const auto catalog = Catalog::parse(read_catalog("valid.json"), "valid.json");
    REQUIRE(catalog.has_value());
    const usize before = g2t::testing::allocation_count();
    const bool  found  = catalog->find(asset_id("obstacle.crane")) != nullptr;
    CHECK(g2t::testing::allocation_count() == before);
    CHECK(found);
}

TEST_CASE("catalog: an invalid catalog file is refused, naming the entry and the field") {
    CHECK(error_of(read_catalog("invalid.json")) ==
          R"(catalog.json: assets[1] "building.tall": category: unknown category "skyscraper" )"
          "(expected plane, building, obstacle, scenery or pickup)");
}

TEST_CASE("catalog: syntax errors give a line and a column") {
    const std::string message = error_of("{\n  \"version\": 2,\n  \"assets\": [,]\n}");
    CHECK(message.starts_with("catalog.json:3:14: invalid JSON ("));
}

TEST_CASE("catalog: the minimal catalog is valid") {
    CHECK(Catalog::parse(catalog_with({}), "catalog.json").has_value());
}

TEST_CASE("catalog: every category is read by its name, pickups included (C11)") {
    for (const Category category : {
             Category::Plane,
             Category::Building,
             Category::Obstacle,
             Category::Scenery,
             Category::Pickup,
         }) {
        const std::string quoted  = std::format("\"{}\"", assets::name(category));
        const auto        catalog = Catalog::parse(catalog_with({.category = quoted}), "c.json");
        REQUIRE(catalog.has_value());
        CHECK(catalog->entries()[0].category == category);
    }
    CHECK(assets::name(Category::Pickup) == "pickup");
}

TEST_CASE("catalog: structure errors") {
    CHECK(error_of("[]") == "catalog.json: top level: expected an object, got an array");
    CHECK(error_of(R"({"version": 1, "silhouettes": "s.glb", "assets": []})") ==
          "catalog.json: version: unsupported version (this game reads version 2)");
    CHECK(error_of(R"({"version": 2, "assets": []})") == "catalog.json: silhouettes: missing");
    CHECK(error_of(R"({"version": 2, "silhouettes": "s.glb", "assets": []})") ==
          "catalog.json: assets: empty array");
    CHECK(error_of(R"({"version": 2, "silhouettes": "s.glb", "assets": [], "extra": 0})") ==
          "catalog.json: extra: unknown field");
}

TEST_CASE("catalog: entry errors") {
    CHECK(error_of(catalog_with({.id = R"("Building Mid")"})) ==
          R"(catalog.json: assets[0].id: "Building Mid" is not a valid id )"
          "(lowercase letters and digits, separated by . - or _)");
    CHECK(error_of(catalog_with({.id = R"("building..mid")"})).contains("is not a valid id"));
    CHECK(error_of(catalog_with({.id = "3"})) ==
          "catalog.json: assets[0].id: expected a string, got a number");
    CHECK(error_of(catalog_with({.category = "null"})) ==
          R"(catalog.json: assets[0] "building.mid": category: expected a string, got null)");
}

TEST_CASE("catalog: model errors") {
    const std::string_view entry = R"(catalog.json: assets[0] "building.mid": )";
    const auto             check = [&](const Fields& fields, std::string_view expected) {
        CHECK(error_of(catalog_with(fields)) == std::string(entry) + std::string(expected));
    };
    check(
        {.file = R"("../secret.glb")"},
        R"(variants[0].file: "../secret.glb" must be a relative path inside the asset folder, with /)");
    check(
        {.file = R"("/models/a.glb")"},
        R"(variants[0].file: "/models/a.glb" must be a relative path inside the asset folder, with /)");
    check({.file = R"("models/a.obj")"}, R"(variants[0].file: "models/a.obj" is not a .glb file)");
    check({.bounds = R"({"min": [0, 0], "max": [1, 1, 1]})"},
          "variants[0].bounds.min: expected 3 numbers");
    check({.bounds = R"({"min": [0, 0, 0], "max": [1, -1, 1]})"},
          "variants[0].bounds: min is greater than max");
    check({.bounds = R"({"min": [0, 0, 0]})"}, "variants[0].bounds.max: missing");
    check({.triangles = "-4"}, "variants[0].triangles: expected a whole number");
    check({.triangles = "0"}, "variants[0].triangles: 0 is out of range");
    check({.extra = R"(, "colision": {"min": [0, 0, 0], "max": [1, 1, 1]})"},
          "variants[0].colision: unknown field");
    check({.extra = R"(, "collision": [{"min": [0, 0, 0], "max": [1, 1]}])"},
          "variants[0].collision[0].max: expected 3 numbers");
    check({.extra = R"(, "collision": {"min": [0, 0, 0], "max": [1, 1, 1]})"},
          "variants[0].collision: expected an array, got an object");
    check({.extra = R"(, "collision": [])"}, "variants[0].collision: empty array");
    const std::string nine_boxes = [] {
        std::string boxes;
        for (usize i = 0; i < 9; ++i) {
            boxes += std::string(i == 0 ? "" : ", ") + R"({"min": [0, 0, 0], "max": [1, 1, 1]})";
        }
        return R"(, "collision": [)" + boxes + "]";
    }();
    check({.extra = nine_boxes}, "variants[0].collision: more than 8 boxes");
}

TEST_CASE("catalog: an entry needs variants") {
    CHECK(error_of(R"({"version": 2, "silhouettes": "s.glb", "assets": [
                       {"id": "a", "category": "scenery", "variants": []}]})") ==
          R"(catalog.json: assets[0] "a": variants: empty array)");
    CHECK(error_of(R"({"version": 2, "silhouettes": "s.glb", "assets": [
                       {"id": "a", "category": "scenery", "essential": "yes", "variants": []}]})") ==
          R"(catalog.json: assets[0] "a": essential: expected true or false, got a string)");
}

TEST_CASE("catalog: a model may be loaded on demand, never if essential") {
    constexpr std::string_view kVariants = R"([{"file": "m.glb", "silhouette": "s", "triangles": 1,
                                               "bounds": {"min": [0, 0, 0], "max": [1, 1, 1]}}])";
    const auto                 one       = [&](std::string_view flags) {
        return std::format(R"({{"version": 2, "silhouettes": "s.glb", "assets": [
            {{"id": "a", "category": "plane", {} "variants": {}}}]}})",
                           flags, kVariants);
    };
    const auto lazy = Catalog::parse(one(R"("on_demand": true,)"), "catalog.json");
    REQUIRE(lazy.has_value());
    CHECK(lazy->entries()[0].on_demand);
    const auto plain = Catalog::parse(one(""), "catalog.json");
    REQUIRE(plain.has_value());
    CHECK_FALSE(plain->entries()[0].on_demand); // the default
    CHECK(
        error_of(one(R"("essential": true, "on_demand": true,)")) ==
        R"(catalog.json: assets[0] "a": on_demand: an essential model is loaded at startup, not on demand)");
}

TEST_CASE("catalog: ids must be unique, as names and as AssetIds") {
    const auto two = [](std::string_view first, std::string_view second) {
        constexpr std::string_view kVariants =
            R"([{"file": "m.glb", "silhouette": "s", "triangles": 1,
                 "bounds": {"min": [0, 0, 0], "max": [1, 1, 1]}}])";
        return std::format(R"({{"version": 2, "silhouettes": "s.glb", "assets": [
            {{"id": "{}", "category": "scenery", "variants": {}}},
            {{"id": "{}", "category": "scenery", "variants": {}}}]}})",
                           first, kVariants, second, kVariants);
    };
    CHECK(Catalog::parse(two("a", "b"), "catalog.json").has_value());
    CHECK(error_of(two("a", "a")) ==
          R"(catalog.json: assets[1] "a": id: duplicate id, already used by assets[0])");
    // Two names with the same 32-bit FNV-1a hash.
    static_assert(asset_id("prop.539599") == asset_id("prop.722382"));
    CHECK(
        error_of(two("prop.539599", "prop.722382")) ==
        R"(catalog.json: assets[1] "prop.722382": id: same AssetId as "prop.539599" (assets[0]): rename one of them)");
}

TEST_CASE("catalog: an entry says its biomes (C16), every biome when it does not") {
    const auto with_biomes = [](std::string_view biomes) {
        return std::format(R"({{"version": 2, "silhouettes": "s.glb", "assets": [
            {{"id": "building.mid", "category": "building", "biomes": {}, "variants": [
                {{"file": "m.glb", "silhouette": "building.mid",
                  "bounds": {{"min": [-1, 0, -1], "max": [1, 2, 1]}}, "triangles": 12}}
            ]}}
        ]}})",
                           biomes);
    };
    const auto catalog = Catalog::parse(with_biomes(R"(["cimes", "ville"])"), "catalog.json");
    REQUIRE(catalog.has_value());
    CHECK(catalog->entries()[0].biomes == std::vector<std::string>{"cimes", "ville"});
    const auto plain = Catalog::parse(catalog_with({}), "catalog.json");
    REQUIRE(plain.has_value());
    CHECK(plain->entries()[0].biomes == std::vector<std::string>{"*"});
    CHECK(error_of(with_biomes("[]")) ==
          R"(catalog.json: assets[0] "building.mid": biomes: empty array)");
    CHECK(error_of(with_biomes("[3]")) ==
          R"(catalog.json: assets[0] "building.mid": biomes[0]: expected a string, got a number)");
}
