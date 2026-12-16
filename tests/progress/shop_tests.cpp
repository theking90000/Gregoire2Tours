#include <g2t/progress/progress.hpp>
#include <g2t/progress/shop.hpp>
#include <g2t/save/documents.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/shop_data.hpp>

#include <string>

// Buying and wearing liveries (C15 T4): only with enough coins, once, only
// what is owned; a damaged save or an unknown livery falls back on Aerolis
// without losing what it held.

using namespace g2t;
using progress::Purchase;
namespace keys = progress::keys;

namespace {

constexpr std::string_view kDevice = "0123456789abcdef";
constexpr std::string_view kOther  = "fedcba9876543210";
constexpr i64              kNow    = 1'797'271'407;

// A profile with `earned` coins on this device.
[[nodiscard]] save::Profile with_coins(u64 earned) {
    save::Profile profile;
    profile.counters[std::string(keys::kCoinsEarned)].add(kDevice, earned);
    return profile;
}

[[nodiscard]] const progress::Livery& livery(std::string_view id) {
    const progress::Livery* found = g2t::testing::game_liveries().find(id);
    REQUIRE(found != nullptr);
    return found != nullptr ? *found : g2t::testing::game_liveries().standard();
}

} // namespace

TEST_CASE("shop: Aerolis is owned and worn from the start") {
    const save::Profile profile;
    const auto&         catalog = g2t::testing::game_liveries();
    CHECK(progress::owns(profile, catalog.standard()));
    CHECK_FALSE(progress::owns(profile, livery("pivoine")));
    CHECK(progress::worn(profile, catalog).id == "aerolis");
}

TEST_CASE("shop: buying spends the price once, and only with enough coins") {
    save::Profile profile = with_coins(500);
    CHECK(progress::buy(profile, kDevice, livery("lavandine")) == Purchase::TooPoor); // 1200
    CHECK(profile.total(keys::kCoinsSpent) == 0);
    CHECK_FALSE(progress::owns(profile, livery("lavandine")));

    CHECK(progress::buy(profile, kDevice, livery("pivoine")) == Purchase::Bought); // 400
    CHECK(progress::owns(profile, livery("pivoine")));
    CHECK(profile.total(keys::kCoinsSpent) == 400);
    CHECK(progress::standing(profile).coins == 100);
    // Not worn by buying: the shop wears it next.
    CHECK(progress::worn(profile, g2t::testing::game_liveries()).id == "aerolis");

    CHECK(progress::buy(profile, kDevice, livery("pivoine")) == Purchase::AlreadyOwned);
    CHECK(profile.total(keys::kCoinsSpent) == 400);
    CHECK(progress::buy(profile, kDevice, livery("aerolis")) == Purchase::AlreadyOwned); // free
    CHECK(progress::buy(profile, kDevice, livery("altivo")) == Purchase::TooPoor);

    // Exactly the price is enough.
    save::Profile exact = with_coins(400);
    CHECK(progress::buy(exact, kDevice, livery("altivo")) == Purchase::Bought);
    CHECK(progress::standing(exact).coins == 0);
}

TEST_CASE("shop: coins spent on two devices add up") {
    save::Profile profile = with_coins(1000);
    CHECK(progress::buy(profile, kDevice, livery("pivoine")) == Purchase::Bought);
    profile.counters[std::string(keys::kCoinsSpent)].add(kOther, 400); // the other device's
    CHECK(progress::standing(profile).coins == 200);
    CHECK(progress::buy(profile, kDevice, livery("altivo")) == Purchase::TooPoor);
}

TEST_CASE("shop: only an owned livery is worn") {
    save::Profile profile = with_coins(400);
    const auto&   catalog = g2t::testing::game_liveries();
    CHECK_FALSE(progress::wear(profile, kDevice, livery("sapinia"), kNow));
    CHECK(profile.latest_of(keys::kLivery).empty()); // nothing written
    REQUIRE(progress::buy(profile, kDevice, livery("sapinia")) == Purchase::Bought);
    CHECK(progress::wear(profile, kDevice, livery("sapinia"), kNow));
    CHECK(progress::worn(profile, catalog).id == "sapinia");
    CHECK(profile.latest.at(std::string(keys::kLivery)).device == kDevice);
    // Back to Aerolis (always owned), even with a clock set back.
    CHECK(progress::wear(profile, kDevice, catalog.standard(), kNow - 100));
    CHECK(progress::worn(profile, catalog).id == "aerolis");
    CHECK(profile.latest.at(std::string(keys::kLivery)).at > kNow);
}

TEST_CASE("shop: a later choice wins over another device's, whatever their ids") {
    save::Profile profile = with_coins(800);
    REQUIRE(progress::buy(profile, kDevice, livery("pivoine")) == Purchase::Bought);
    profile.latest[std::string(keys::kLivery)].set("aerolis", kNow, "ffffffffffffffff");
    CHECK(progress::wear(profile, "0000000000000000", livery("pivoine"), kNow));
    CHECK(progress::worn(profile, g2t::testing::game_liveries()).id == "pivoine");
}

TEST_CASE("shop: an unknown or unowned livery in the save falls back on Aerolis, kept") {
    const auto& catalog = g2t::testing::game_liveries();
    // A newer game's livery, bought and worn there.
    save::Profile profile = with_coins(0);
    profile.sets[std::string(keys::kLiveries)].add("aurora");
    profile.latest[std::string(keys::kLivery)].set("aurora", kNow, kOther);
    CHECK(progress::worn(profile, catalog).id == "aerolis");
    CHECK(profile.latest_of(keys::kLivery) == "aurora"); // untouched
    CHECK(profile.has(keys::kLiveries, "aurora"));

    // A damaged (or edited) save: worn but never bought.
    save::Profile edited;
    edited.latest[std::string(keys::kLivery)].set("dorane", kNow, kDevice);
    CHECK(progress::worn(edited, catalog).id == "aerolis");

    // Buying another keeps the unknown one in the set.
    save::Profile rich = with_coins(400);
    rich.sets[std::string(keys::kLiveries)].add("aurora");
    REQUIRE(progress::buy(rich, kDevice, livery("pivoine")) == Purchase::Bought);
    CHECK(rich.has(keys::kLiveries, "aurora"));
    CHECK(rich.has(keys::kLiveries, "pivoine"));
}

TEST_CASE("shop: what is bought and worn survives the save, and merges") {
    save::Profile profile = with_coins(1300);
    REQUIRE(progress::buy(profile, kDevice, livery("cerisaie")) == Purchase::Bought);
    REQUIRE(progress::wear(profile, kDevice, livery("cerisaie"), kNow));
    const save::DocumentInfo info{.version = 1, .device = std::string(kDevice)};
    const auto               read = save::read_profile(save::write_profile(profile, info));
    REQUIRE(read.has_value());
    CHECK(read->content == profile);
    CHECK(progress::worn(read->content, g2t::testing::game_liveries()).id == "cerisaie");

    // Another device bought pivoine: both are owned after a merge.
    save::Profile other = with_coins(400);
    REQUIRE(progress::buy(other, kOther, livery("pivoine")) == Purchase::Bought);
    const save::Profile merged = save::merge(profile, other);
    CHECK(progress::owns(merged, livery("cerisaie")));
    CHECK(progress::owns(merged, livery("pivoine")));
}

TEST_CASE("shop: what is worn is read without allocating") {
    save::Profile profile = with_coins(400);
    REQUIRE(progress::buy(profile, kDevice, livery("altivo")) == Purchase::Bought);
    REQUIRE(progress::wear(profile, kDevice, livery("altivo"), kNow));
    const auto& catalog = g2t::testing::game_liveries();
    const usize before  = g2t::testing::allocation_count();
    const bool  ok      = progress::worn(profile, catalog).id == "altivo" &&
                          progress::owns(profile, livery("altivo"));
    CHECK(g2t::testing::allocation_count() == before);
    CHECK(ok);
}
