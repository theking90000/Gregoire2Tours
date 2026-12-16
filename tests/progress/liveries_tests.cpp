#include <g2t/assets/catalog.hpp>
#include <g2t/platform/file.hpp>
#include <g2t/progress/liveries.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

#include <cstring>
#include <format>
#include <string>
#include <string_view>

// The shop's livery catalog (C15 T3): assets/liveries.json as `just
// assets` writes it from tools/assets/liveries.mjs, and what is refused.

using namespace g2t;
using progress::LiveryCatalog;

namespace {

[[nodiscard]] std::string read_asset(std::string_view path) {
    platform::FileLoader loader; // the game's asset root
    const auto           request = loader.request(path);
    REQUIRE(request.has_value());
    loader.update();
    auto bytes = loader.take(request.value_or(platform::FileRequest{}));
    REQUIRE_MESSAGE(bytes.has_value(), (bytes ? std::string{} : bytes.error().message()));
    std::string text(bytes ? bytes->size() : 0, '\0');
    if (bytes) {
        std::memcpy(text.data(), bytes->data(), bytes->size());
    }
    return text;
}

[[nodiscard]] LiveryCatalog game_liveries() {
    auto catalog = LiveryCatalog::parse(read_asset("liveries.json"), "liveries.json");
    REQUIRE_MESSAGE(catalog.has_value(), (catalog ? std::string{} : catalog.error()));
    return std::move(*catalog); // NOLINT(bugprone-unchecked-optional-access): REQUIRE stops before
}

// A catalog with one livery after Aerolis, whose fields are `fields`.
[[nodiscard]] std::string with_second(std::string_view fields) {
    return std::format(
        R"({{"version": 1, "liveries": [
            {{"id": "aerolis", "name": "Aerolis", "tier": "free", "tier_name": "Offerte",
              "price": 0, "model": "plane.airliner",
              "colors": {{"main": "#0E7C86", "accent": "#C22314", "body": "#C8CCD2"}}}},
            {{{}}}]}})",
        fields);
}

constexpr std::string_view kSecond =
    R"("id": "pivoine", "name": "Pivoine", "tier": "common", "tier_name": "Commune",
       "price": 400, "model": "plane.airliner.pivoine",
       "colors": {"main": "#C2185B", "accent": "#3A0CA3", "body": "#C8CCD2"})";

[[nodiscard]] std::string error_of(std::string_view json) {
    const auto catalog = LiveryCatalog::parse(json, "liveries.json");
    REQUIRE_FALSE(catalog.has_value());
    return catalog ? std::string{} : catalog.error();
}

} // namespace

TEST_CASE("liveries: the game's eight, Aerolis first and free, prices by tier") {
    const LiveryCatalog catalog = game_liveries();
    REQUIRE(catalog.size() == 8);
    const progress::Livery& aerolis = catalog.standard();
    CHECK(aerolis.id == "aerolis");
    CHECK(aerolis.name == "Aerolis");
    CHECK(aerolis.price == 0);
    CHECK(aerolis.model_id == asset_id("plane.airliner")); // today's plane, as it was
    CHECK(aerolis.colors[0] == 0x0E7C86u);

    // Decision 4, validated: common 400, fine 1200, rare 3500; the shop goes up.
    u64 last = 0;
    for (const progress::Livery& livery : catalog.liveries()) {
        CAPTURE(livery.id);
        u64 price = 0; // free
        if (livery.tier == "common") {
            price = 400;
        } else if (livery.tier == "fine") {
            price = 1200;
        } else if (livery.tier == "rare") {
            price = 3500;
        }
        CHECK(livery.price == price);
        CHECK(livery.price >= last);
        last = livery.price;
        CHECK_FALSE(livery.name.empty());
        CHECK_FALSE(livery.tier_name.empty());
    }
    const progress::Livery* obsidia = catalog.find("obsidia");
    REQUIRE(obsidia != nullptr);
    CHECK(obsidia->tier_name == "Rare");
    CHECK(obsidia->model == "plane.airliner.obsidia");
    CHECK(catalog.index_of("obsidia") == 6);
    CHECK(catalog.find("concorde") == nullptr);
    CHECK_FALSE(catalog.index_of("concorde").has_value());
}

TEST_CASE("liveries: each model is in the game's catalog, the others loaded on demand") {
    const LiveryCatalog catalog = game_liveries();
    const auto          models = assets::Catalog::parse(read_asset("catalog.json"), "catalog.json");
    REQUIRE(models.has_value());
    for (const progress::Livery& livery : catalog.liveries()) {
        CAPTURE(livery.id);
        const assets::Entry* entry = models->find(livery.model_id);
        REQUIRE(entry != nullptr);
        CHECK(entry->category == assets::Category::Plane);
        // Decision 3: never at startup but Aerolis, the plane of every game.
        CHECK(entry->on_demand == (livery.price > 0));
        CHECK(entry->essential == (livery.price == 0));
    }
}

TEST_CASE("liveries: lookups do not allocate") {
    const LiveryCatalog catalog = game_liveries();
    const usize         before  = g2t::testing::allocation_count();
    const bool          found   = catalog.find("dorane") != nullptr && catalog.index_of("altivo");
    CHECK(g2t::testing::allocation_count() == before);
    CHECK(found);
}

TEST_CASE("liveries: a faulty catalog is refused, naming the livery and the field") {
    CHECK(LiveryCatalog::parse(with_second(kSecond), "liveries.json").has_value());
    CHECK(error_of("{").starts_with("liveries.json: invalid JSON"));
    CHECK(error_of(R"({"version": 2, "liveries": []})") == "liveries.json: version: expected 1");
    CHECK(error_of(R"({"version": 1, "liveries": []})") ==
          "liveries.json: liveries: expected a list of liveries");
    CHECK(error_of(R"({"version": 1, "liveries": [], "shop": 1})") ==
          R"(liveries.json: unknown field "shop")");
    CHECK(error_of(with_second(R"("id": "pivoine")")) ==
          R"(liveries.json: liveries[1] "pivoine": name: expected a word)");
    std::string text = with_second(kSecond);
    text.replace(text.find("400"), 3, "-4");
    CHECK(error_of(text) ==
          R"(liveries.json: liveries[1] "pivoine": price: expected a whole number of coins)");
    text = with_second(kSecond);
    text.replace(text.find("#3A0CA3"), 7, "indigo");
    CHECK(error_of(text) ==
          R"(liveries.json: liveries[1] "pivoine": colors.accent: expected #RRGGBB)");
    text = with_second(kSecond);
    text.replace(text.find("\"pivoine\""), 9, "\"aerolis\"");
    CHECK(error_of(text) == R"(liveries.json: liveries[1] "aerolis": id: listed twice)");
    CHECK(error_of(with_second(std::string(kSecond) + R"(, "prise": 3)")) ==
          R"(liveries.json: liveries[1] "pivoine": unknown field "prise")");
    // The first is worn by default: it must be free.
    text = with_second(kSecond);
    text.replace(text.find("\"price\": 0"), 10, "\"price\": 5");
    CHECK(error_of(text) == R"(liveries.json: liveries[0] "aerolis": price: the first livery is )"
                            "worn by default, it must be free");
}
