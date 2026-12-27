#include <g2t/assets/catalog.hpp>
#include <g2t/progress/crafts.hpp>
#include <g2t/view/collision_shapes.hpp>
#include <g2t/view/craft_look.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/approx.hpp>
#include <support/shop_data.hpp>

#include <format>
#include <set>
#include <string>
#include <string_view>

// The hangar's crafts (C33 T3): assets/crafts.json as `just assets` writes
// it from tools/assets/crafts.mjs, what is refused, and decision 2: every
// craft flies in the airliner's box.

using namespace g2t;
using progress::CraftCatalog;
using testing::near;

namespace {

// The first craft of the game's file, with a second whose fields are
// `fields`.
[[nodiscard]] std::string with_second(std::string_view fields) {
    return std::format(
        R"({{"version": 1, "crafts": [
            {{"id": "airliner", "name": "Avion de ligne", "price": 0, "centre": [0, 7.747, 0],
              "trails": [], "explosion": [0, 7.747, 0], "nozzles": [], "parts": [],
              "liveries": [{{"id": "aerolis", "name": "Aerolis", "tier": "free",
                "tier_name": "Offerte", "price": 0, "model": "plane.airliner",
                "colors": {{"main": "#0E7C86", "accent": "#C22314", "body": "#C8CCD2"}},
                "parts": []}}]}},
            {{{}}}]}})",
        fields);
}

constexpr std::string_view kRotor =
    R"({"name": "rotor", "at": [0, 12, 6], "pivot": [-4, 0.4, 0], "axis": [0, 1, 0], "speed": 9})";

[[nodiscard]] std::string helicopter(std::string_view parts, std::string_view livery_parts,
                                     std::string_view livery_id = "azur") {
    return std::format(
        R"("id": "helicopter", "name": "Hélicoptère", "price": 3000, "centre": [0, 7.747, 0],
           "trails": [[9, 4, 5], [-9, 4, 5]], "explosion": [0, 5, 8], "nozzles": [],
           "parts": [{}],
           "liveries": [{{"id": "{}", "name": "Azur", "tier": "free", "tier_name": "Offerte",
             "price": 0, "model": "plane.helicopter.azur",
             "colors": {{"main": "#F4F6F8", "accent": "#FFC21A", "body": "#2B7BD6"}},
             "parts": [{}]}}])",
        parts, livery_id, livery_parts);
}

[[nodiscard]] std::string error_of(std::string_view json) {
    const auto catalog = CraftCatalog::parse(json, "crafts.json");
    REQUIRE_FALSE(catalog.has_value());
    return catalog ? std::string{} : catalog.error();
}

} // namespace

TEST_CASE("crafts: the airliner first and free, its liveries C15's") {
    const CraftCatalog& catalog = testing::game_crafts();
    REQUIRE(catalog.size() == 11);
    CHECK(catalog.standard().id == "airliner");
    CHECK(catalog.standard().price == 0);
    CHECK(catalog.standard().livery_key == "livery"); // C15's key: old saves read as they were
    CHECK(catalog.index_of("biplane") == 1);
    CHECK(catalog.index_of("helicopter") == 2);
    CHECK(catalog.index_of("flying-wing") == 3);
    CHECK(catalog.find("biplane")->livery_key == "livery.biplane");
    // The prices proposed in T1 (to be confirmed by the user).
    CHECK(catalog.find("biplane")->price == 2000);
    CHECK(catalog.find("helicopter")->price == 3000);
    CHECK(catalog.find("flying-wing")->price == 4500);

    // The airliner's liveries are liveries.json's, unchanged.
    const progress::LiveryCatalog& liveries = testing::game_liveries();
    REQUIRE(catalog.standard().liveries.size() == liveries.size());
    for (usize i = 0; i < liveries.size(); ++i) {
        CHECK(catalog.standard().liveries[i].id == liveries.liveries()[i].id);
        CHECK(catalog.standard().liveries[i].model_id == liveries.liveries()[i].model_id);
        CHECK(catalog.standard().liveries[i].price == liveries.liveries()[i].price);
    }

    // The first livery is included, even on a craft with just one look.
    std::set<std::string> ids;
    for (const progress::Craft& craft : catalog.crafts()) {
        CAPTURE(craft.id);
        CHECK(craft.liveries.front().price == 0);
        CHECK(near(craft.centre, catalog.standard().centre)); // decision 2: the same centre
        for (const progress::Livery& livery : craft.liveries) {
            CHECK(ids.insert(livery.id).second); // unique across all crafts
            CHECK(livery.parts.size() == craft.parts.size());
            CHECK(catalog.craft_of(livery.id) == &craft);
        }
        if (craft.id != "airliner") {
            CHECK(craft.price > 0);
            CHECK(craft.trails.size() == 2);
            CHECK(craft.nozzles.size() == 2);
        }
    }
    for (const auto* id : {"biplane", "helicopter", "flying-wing"}) {
        CHECK(catalog.find(id)->liveries.size() == 3);
    }
    CHECK(catalog.find("helicopter")->parts.size() == 2);
    CHECK(catalog.find("helicopter")->parts[0].name == "rotor");
    CHECK(catalog.find("biplane")->parts.size() == 1);
    CHECK(catalog.find("flying-wing")->parts.empty());
    CHECK(catalog.craft_of("concorde") == nullptr);
}

TEST_CASE("crafts: the airliner's entry is the view's default (kAirlinerLook)") {
    // Drawn until crafts.json has arrived: no jump when it does.
    const progress::Craft& airliner = testing::game_crafts().standard();
    const view::CraftLook& look     = view::kAirlinerLook;
    CHECK(airliner.liveries.front().model_id == look.model);
    CHECK(near(airliner.centre, look.centre));
    CHECK(near(airliner.explosion, look.explosion));
    REQUIRE(airliner.trails.size() == look.trail_count);
    REQUIRE(airliner.nozzles.size() == look.nozzle_count);
    for (usize i = 0; i < 2; ++i) {
        CHECK(near(airliner.trails[i], look.trails.at(i)));
        CHECK(near(airliner.nozzles[i], look.nozzles.at(i)));
    }
    CHECK(airliner.parts.empty());
}

TEST_CASE("crafts: every model in the game's catalog, loaded on demand") {
    const auto models = assets::Catalog::parse(testing::game_asset("catalog.json"), "catalog.json");
    REQUIRE(models.has_value());
    for (const progress::Craft& craft : testing::game_crafts().crafts()) {
        for (const progress::Livery& livery : craft.liveries) {
            CAPTURE(livery.id);
            std::vector<AssetId> ids = livery.parts;
            ids.push_back(livery.model_id);
            for (const AssetId id : ids) {
                const assets::Entry* entry = models->find(id);
                REQUIRE(entry != nullptr);
                CHECK(entry->category == assets::Category::Plane);
                // Only the airliner in Aerolis at startup (C15 decision 3).
                CHECK(entry->essential == (id == view::kAirlinerLook.model));
                CHECK(entry->on_demand == (id != view::kAirlinerLook.model));
            }
        }
    }
}

TEST_CASE("crafts: decision 2, every craft flies in the airliner's box") {
    // The simulation's box comes from plane.airliner alone (app/main.cpp:
    // view::collision_shapes(catalog, kPlaneModel)), whatever the craft:
    // the same games, the same records. Each craft fits in it, centred on
    // the same point (tools/assets/tests/crafts.test.mjs measures the fit).
    const auto models = assets::Catalog::parse(testing::game_asset("catalog.json"), "catalog.json");
    REQUIRE(models.has_value());
    const auto shapes = view::collision_shapes(*models, view::kAirlinerLook.model);
    REQUIRE(shapes.has_value());
    const assets::Entry* airliner = models->find(view::kAirlinerLook.model);
    REQUIRE(airliner != nullptr);
    const Box bounds = airliner->variants.front().bounds;
    for (const progress::Craft& craft : testing::game_crafts().crafts()) {
        CAPTURE(craft.id);
        CHECK(near(craft.centre, bounds.center()));
        for (const progress::Livery& livery : craft.liveries) {
            const assets::Entry* entry = models->find(livery.model_id);
            REQUIRE(entry != nullptr);
            const Box own = entry->variants.front().bounds;
            CHECK(own.min.x >= bounds.min.x - 0.01f);
            CHECK(own.max.x <= bounds.max.x + 0.01f);
            CHECK(own.max.y <= bounds.max.y + 0.01f);
            CHECK(own.min.z >= bounds.min.z - 0.01f);
            CHECK(own.max.z <= bounds.max.z + 0.01f);
        }
    }
}

TEST_CASE("crafts: lookups do not allocate") {
    const CraftCatalog& catalog = testing::game_crafts();
    const usize         before  = testing::allocation_count();
    const bool found = catalog.find("biplane") != nullptr &&
                       catalog.craft_of("eclipse") != nullptr && catalog.index_of("helicopter") &&
                       catalog.standard().find("dorane") != nullptr;
    CHECK(testing::allocation_count() == before);
    CHECK(found);
}

TEST_CASE("crafts: duck poses require valid angles, offsets and references to earlier parts") {
    CHECK(error_of(with_second(helicopter("", "") + R"(, "duck_pitch": -181)"))
              .ends_with("duck_pitch: expected an angle between -180 and 180 degrees"));
    CHECK(error_of(with_second(helicopter("", "") + R"(, "duck_shift": [0, null, 0])"))
              .ends_with("duck_shift: expected [x, y, z]"));

    const auto part_error = [](std::string_view fields) {
        std::string rotor(kRotor);
        rotor.insert(1, fields);
        return error_of(with_second(helicopter(rotor, R"("plane.helicopter.azur.rotor")")));
    };
    CHECK(part_error(R"("fold": [0, 0, 181], )")
              .ends_with("fold: expected angles between -180 and 180 degrees"));
    CHECK(part_error(R"("slide": [0, 1], )").ends_with("slide: expected [x, y, z]"));
    for (const auto* parent : {"-1", "0.5", "1", "2", "4294967296"}) {
        CAPTURE(parent);
        CHECK(part_error(std::format(R"("parent": {}, )", parent))
                  .ends_with(
                      "parts[0]: parent: expected zero or the one-based index of an earlier part"));
    }
}

TEST_CASE("crafts: a faulty catalog is refused, naming the craft, the livery and the field") {
    CHECK(CraftCatalog::parse(with_second(helicopter(kRotor, R"("plane.helicopter.azur.rotor")")),
                              "crafts.json")
              .has_value());
    CHECK(error_of("{").starts_with("crafts.json: invalid JSON"));
    CHECK(error_of(R"({"version": 2, "crafts": []})") == "crafts.json: version: expected 1");
    CHECK(error_of(R"({"version": 1, "crafts": []})") ==
          "crafts.json: crafts: expected a list of crafts");
    CHECK(error_of(R"({"version": 1, "crafts": [], "hangar": 1})") ==
          R"(crafts.json: unknown field "hangar")");
    // A livery without its part's model.
    CHECK(error_of(with_second(helicopter(kRotor, ""))) ==
          R"(crafts.json: crafts[1] "helicopter": liveries[0] "azur": parts: expected the )"
          "models of its craft's 1 parts");
    // A part's axis must be a unit vector.
    std::string rotor(kRotor);
    rotor.replace(rotor.find("[0, 1, 0]"), 9, "[0, 2, 0]");
    CHECK(error_of(with_second(helicopter(rotor, R"("plane.helicopter.azur.rotor")"))) ==
          R"(crafts.json: crafts[1] "helicopter": parts[0]: axis: expected a unit vector)");
    rotor = kRotor;
    rotor.insert(1, R"("swing": -3.2, )");
    CHECK(
        error_of(with_second(helicopter(rotor, R"("plane.helicopter.azur.rotor")"))) ==
        R"(crafts.json: crafts[1] "helicopter": parts[0]: swing: expected an angle between -pi and pi radians)");
    CHECK(
        error_of(with_second(helicopter("", "") + R"(, "preview_yaw": 181)")) ==
        R"(crafts.json: crafts[1] "helicopter": preview_yaw: expected an angle between -180 and 180 degrees)");
    // One more part than the view can draw.
    std::string too_many(kRotor);
    for (usize i = 0; i < progress::kMaxCraftParts; ++i) {
        too_many += std::format(", {}", kRotor);
    }
    CHECK(error_of(with_second(helicopter(too_many, ""))) ==
          std::format(
              R"(crafts.json: crafts[1] "helicopter": parts: expected a list of at most {} parts)",
              progress::kMaxCraftParts));
    // A livery of two crafts.
    CHECK(
        error_of(with_second(helicopter(kRotor, R"("plane.helicopter.azur.rotor")", "aerolis"))) ==
        R"(crafts.json: crafts[1] "helicopter": livery "aerolis": another craft's)");
    // An unknown field.
    CHECK(error_of(with_second(helicopter(kRotor, R"("plane.helicopter.azur.rotor")") +
                               R"(, "seats": 2)")) ==
          R"(crafts.json: crafts[1] "helicopter": unknown field "seats")");
    // One trail point only.
    std::string text = with_second(helicopter(kRotor, R"("plane.helicopter.azur.rotor")"));
    text.replace(text.find("[[9, 4, 5], [-9, 4, 5]]"), 23, "[[9, 4, 5]]");
    CHECK(error_of(text) ==
          R"(crafts.json: crafts[1] "helicopter": trails: expected none or 2 points [x, y, z])");
    // The first craft is flown by default: free.
    text = with_second(helicopter(kRotor, R"("plane.helicopter.azur.rotor")"));
    text.replace(text.find(R"("price": 0, "centre")"), 10, R"("price": 9)");
    CHECK(error_of(text) == R"(crafts.json: crafts[0] "airliner": price: the first craft is )"
                            "flown by default, it must be free");
}
