#include <g2t/progress/progress.hpp>
#include <g2t/progress/shop.hpp>
#include <g2t/save/documents.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/save_data.hpp>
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

TEST_CASE("carpet: offline use of the same last carpet never swallows the next purchase") {
    auto first = with_coins(150);
    REQUIRE(progress::carpets(first) == 0);
    REQUIRE(progress::buy_carpet(first, kDevice));
    auto other = first;
    REQUIRE(progress::use_carpet(first, kDevice));
    REQUIRE(progress::use_carpet(other, kOther));
    auto both = save::merge(first, other);
    CHECK(progress::carpets(both) == 0);
    REQUIRE(progress::buy_carpet(both, kDevice));
    CHECK(progress::carpets(both) == 1);
    CHECK(progress::standing(both).coins == 50);
    CHECK(progress::carpets(save::merge(both, other)) == 1);
    auto concurrent = save::merge(first, other);
    REQUIRE(progress::buy_carpet(concurrent, kOther));
    const auto merged = save::merge(both, concurrent);
    CHECK(progress::carpets(merged) == 2);
    CHECK(progress::standing(merged).coins == 0);
}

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

// The hangar's crafts (C33 T4): bought once with their first livery, each
// keeping the livery it wears; a save from before them flies the airliner
// as it was.

namespace {

[[nodiscard]] const progress::Craft& craft(std::string_view id) {
    const progress::Craft* found = g2t::testing::game_crafts().find(id);
    REQUIRE(found != nullptr);
    return found != nullptr ? *found : g2t::testing::game_crafts().standard();
}

[[nodiscard]] const progress::Livery& livery_of(std::string_view craft_id, std::string_view id) {
    const progress::Livery* found = craft(craft_id).find(id);
    REQUIRE(found != nullptr);
    return found != nullptr ? *found : craft(craft_id).liveries.front();
}

} // namespace

TEST_CASE("shop: the airliner is owned and flown from the start, the others to buy") {
    const save::Profile profile;
    const auto&         crafts = g2t::testing::game_crafts();
    CHECK(progress::flown(profile, crafts).id == "airliner");
    CHECK(progress::worn(profile, crafts.standard()).id == "aerolis");
    CHECK(progress::owns(profile, crafts.standard()));
    CHECK_FALSE(progress::owns(profile, craft("biplane")));
    // Its first livery is free, but flown only with the craft.
    CHECK(progress::owns(profile, livery_of("biplane", "coquelicot")));
    CHECK_FALSE(progress::owns(profile, craft("biplane"), livery_of("biplane", "coquelicot")));
    CHECK(progress::worn(profile, craft("biplane")).id == "coquelicot");
}

TEST_CASE("shop: a craft is bought once, with its first livery, then flown") {
    save::Profile profile = with_coins(2500);
    CHECK(progress::buy(profile, kDevice, craft("helicopter")) == Purchase::TooPoor); // 3000
    CHECK_FALSE(progress::fly(profile, kDevice, craft("biplane"),
                              livery_of("biplane", "coquelicot"), kNow)); // not owned
    CHECK(profile.latest_of(keys::kCraft).empty());

    CHECK(progress::buy(profile, kDevice, craft("biplane")) == Purchase::Bought); // 2000
    CHECK(progress::buy(profile, kDevice, craft("biplane")) == Purchase::AlreadyOwned);
    CHECK(profile.total(keys::kCoinsSpent) == 2000);
    CHECK(profile.has(keys::kCrafts, "biplane"));
    CHECK(progress::flown(profile, g2t::testing::game_crafts()).id == "airliner"); // not yet
    REQUIRE(progress::fly(profile, kDevice, craft("biplane"), livery_of("biplane", "coquelicot"),
                          kNow));
    CHECK(progress::flown(profile, g2t::testing::game_crafts()).id == "biplane");
    CHECK(progress::worn(profile, craft("biplane")).id == "coquelicot");
    // Its other liveries are bought as the airliner's.
    CHECK_FALSE(progress::fly(profile, kDevice, craft("biplane"), livery_of("biplane", "mimosa"),
                              kNow + 1));
    REQUIRE(progress::buy(profile, kDevice, livery_of("biplane", "mimosa")) == Purchase::Bought);
    CHECK(progress::standing(profile).coins == 100);
    REQUIRE(progress::fly(profile, kDevice, craft("biplane"), livery_of("biplane", "mimosa"),
                          kNow + 1));
    // Another craft's livery is never flown on it.
    CHECK_FALSE(progress::fly(profile, kDevice, craft("biplane"), livery("aerolis"), kNow + 2));
}

TEST_CASE("shop: each craft keeps the livery it wears") {
    save::Profile profile = with_coins(10'000);
    REQUIRE(progress::buy(profile, kDevice, livery("pivoine")) == Purchase::Bought);
    REQUIRE(progress::fly(profile, kDevice, g2t::testing::game_crafts().standard(),
                          livery("pivoine"), kNow));
    REQUIRE(progress::buy(profile, kDevice, craft("helicopter")) == Purchase::Bought);
    REQUIRE(progress::buy(profile, kDevice, livery_of("helicopter", "menthe")) == Purchase::Bought);
    REQUIRE(progress::fly(profile, kDevice, craft("helicopter"), livery_of("helicopter", "menthe"),
                          kNow + 1));
    CHECK(progress::flown(profile, g2t::testing::game_crafts()).id == "helicopter");
    CHECK(progress::worn(profile, craft("helicopter")).id == "menthe");
    // The airliner still wears pivoine, under C15's own key.
    CHECK(progress::worn(profile, g2t::testing::game_crafts().standard()).id == "pivoine");
    CHECK(profile.latest_of(keys::kLivery) == "pivoine");
    CHECK(profile.latest_of("livery.helicopter") == "menthe");
    // Back to the airliner: in pivoine.
    REQUIRE(progress::fly(profile, kDevice, g2t::testing::game_crafts().standard(),
                          progress::worn(profile, g2t::testing::game_crafts().standard()),
                          kNow + 2));
    CHECK(progress::flown(profile, g2t::testing::game_crafts()).id == "airliner");
    CHECK(progress::worn(profile, craft("helicopter")).id == "menthe");
}

TEST_CASE("shop: a save from before the crafts flies the airliner as it was (C33 decision 8)") {
    // The sample of format 1 (C30): no crafts, no livery.
    const auto sample = save::read_profile(g2t::testing::test_data("save/profile.v1.json"));
    REQUIRE(sample.has_value());
    CHECK(progress::flown(sample->content, g2t::testing::game_crafts()).id == "airliner");
    CHECK(progress::worn(sample->content, g2t::testing::game_crafts().standard()).id == "aerolis");

    // A C15 save: liveries bought, pivoine worn; written and read back, as
    // a player's device has it.
    save::Profile c15 = with_coins(1300);
    REQUIRE(progress::buy(c15, kDevice, livery("pivoine")) == Purchase::Bought);
    REQUIRE(progress::wear(c15, kDevice, livery("pivoine"), kNow));
    const save::DocumentInfo info{.version = 1, .device = std::string(kDevice)};
    const auto               read = save::read_profile(save::write_profile(c15, info));
    REQUIRE(read.has_value());
    const save::Profile& kept = read->content;
    CHECK(progress::flown(kept, g2t::testing::game_crafts()).id == "airliner");
    CHECK(progress::worn(kept, g2t::testing::game_crafts().standard()).id == "pivoine");
    CHECK(progress::owns(kept, livery("pivoine")));
    CHECK(progress::standing(kept).coins == 900);
    // Nothing to migrate: the crafts' keys come with the first choice.
    CHECK(kept == c15);
}

TEST_CASE("shop: an unknown or unowned craft in the save falls back on the airliner, kept") {
    save::Profile profile = with_coins(0);
    profile.latest[std::string(keys::kCraft)].set("zeppelin", kNow, kOther);
    CHECK(progress::flown(profile, g2t::testing::game_crafts()).id == "airliner");
    CHECK(profile.latest_of(keys::kCraft) == "zeppelin");
    profile.latest[std::string(keys::kCraft)].set("biplane", kNow + 1, kOther); // never bought
    CHECK(progress::flown(profile, g2t::testing::game_crafts()).id == "airliner");
    // Its livery worn but never bought: its first.
    profile.sets[std::string(keys::kCrafts)].add("biplane");
    profile.latest["livery.biplane"].set("vermeil", kNow, kOther);
    CHECK(progress::flown(profile, g2t::testing::game_crafts()).id == "biplane");
    CHECK(progress::worn(profile, craft("biplane")).id == "coquelicot");
}

TEST_CASE("shop: crafts bought on two devices merge, the latest choice wins") {
    save::Profile one = with_coins(3000);
    REQUIRE(progress::buy(one, kDevice, craft("biplane")) == Purchase::Bought);
    REQUIRE(
        progress::fly(one, kDevice, craft("biplane"), livery_of("biplane", "coquelicot"), kNow));
    save::Profile two;
    two.counters[std::string(keys::kCoinsEarned)].add(kOther, 3000);
    REQUIRE(progress::buy(two, kOther, craft("helicopter")) == Purchase::Bought);
    REQUIRE(
        progress::fly(two, kOther, craft("helicopter"), livery_of("helicopter", "azur"), kNow + 5));
    const save::Profile merged = save::merge(one, two);
    CHECK(progress::owns(merged, craft("biplane")));
    CHECK(progress::owns(merged, craft("helicopter")));
    CHECK(progress::flown(merged, g2t::testing::game_crafts()).id == "helicopter");
    CHECK(progress::standing(merged).coins == 1000);
}

TEST_CASE("shop: the craft flown and its livery are read without allocating") {
    save::Profile profile = with_coins(2000);
    REQUIRE(progress::buy(profile, kDevice, craft("biplane")) == Purchase::Bought);
    REQUIRE(progress::fly(profile, kDevice, craft("biplane"), livery_of("biplane", "coquelicot"),
                          kNow));
    const auto&            crafts = g2t::testing::game_crafts();
    const usize            before = g2t::testing::allocation_count();
    const progress::Craft& flown  = progress::flown(profile, crafts);
    const bool ok = flown.id == "biplane" && progress::worn(profile, flown).id == "coquelicot" &&
                    progress::owns(profile, flown, progress::worn(profile, flown));
    CHECK(g2t::testing::allocation_count() == before);
    CHECK(ok);
}

TEST_CASE("shop: all 25 upgrades cost the quoted price exactly once (C43)") {
    save::Profile                profile = with_coins(17500);
    constexpr std::array<u64, 5> kPrices{150, 300, 550, 1000, 1500};
    u64                          balance = 17500;
    for (usize i = 0; i < world::kPowerUpCount; ++i) {
        const auto power = static_cast<world::PowerUp>(i);
        CHECK(progress::power_up_levels(profile).at(i) == 1);
        for (u32 level = 1; level <= 5; ++level) {
            CAPTURE(i);
            CAPTURE(level);
            const auto price = kPrices.at(level - 1);
            REQUIRE(progress::upgrade_price(level) == price);
            REQUIRE(progress::buy(profile, kDevice, power, level + 1) == Purchase::Bought);
            balance -= price;
            CHECK(progress::standing(profile).coins == balance);
            CHECK(progress::power_up_levels(profile).at(i) == level + 1);
            const save::Profile copy = profile;
            CHECK(progress::buy(profile, kDevice, power, level + 1) == Purchase::AlreadyOwned);
            CHECK(profile == copy);
        }
        CHECK(progress::upgrade_price(6) == 0);
        const auto before = profile;
        CHECK(progress::buy(profile, kDevice, power, 7) == Purchase::InvalidLevel);
        CHECK(profile == before);
    }
    CHECK(balance == 0);
    const save::DocumentInfo info{.version = 1, .device = std::string(kDevice)};
    const auto               loaded = save::read_profile(save::write_profile(profile, info));
    REQUIRE(loaded.has_value());
    CHECK(loaded->content == profile);
}

TEST_CASE("shop: levels from old or newer saves are safe, rejected orders leave no trace (C43)") {
    const auto sample = save::read_profile(g2t::testing::test_data("save/profile.v1.json"));
    REQUIRE(sample.has_value());
    const auto levels = progress::power_up_levels(sample->content);
    for (const auto level : levels) {
        CHECK(level == 1);
    }
    auto profile = with_coins(149);
    profile.best["power.shield"].offer(31);
    profile.best["power.future"].offer(7);
    CHECK(progress::power_up_levels(profile).at(static_cast<usize>(world::PowerUp::Shield)) == 6);
    const auto before = profile;
    CHECK(progress::buy(profile, kDevice, world::PowerUp::Magnet, 2) == Purchase::TooPoor);
    CHECK(progress::buy(profile, kDevice, world::PowerUp::Magnet, 3) == Purchase::InvalidLevel);
    CHECK(profile == before);
    profile.counters[std::string(keys::kCoinsEarned)].add(kDevice, 1);
    REQUIRE(progress::buy(profile, kDevice, world::PowerUp::Magnet, 2) == Purchase::Bought);
    CHECK(profile.best_of("power.magnet") == 2);
    CHECK(profile.best_of("power.future") == 7);
    CHECK(progress::standing(profile).coins == 0);
    CHECK(save::merge(profile, before).best_of("power.magnet") == 2);
}
