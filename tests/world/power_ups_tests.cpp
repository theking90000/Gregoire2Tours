#include <g2t/rules/game.hpp>
#include <g2t/world/feasibility.hpp>
#include <g2t/world/power_ups.hpp>
#include <g2t/world/world.hpp>

#include <doctest/doctest.h>
#include <support/world_data.hpp>

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

// The power-ups in the world (C25 T2): places written `*` in the segments,
// lit by the world at a frequency in seconds of flight, seeded.

using namespace g2t;

namespace {

constexpr f32                 kSpeed = 200.0f;
constexpr sim::FlightSettings kSteady{.start_speed = kSpeed, .top_speed = kSpeed};

// A place in the middle lane, a mast in it 1.5 s later.
constexpr std::string_view kGrid = "+1.5  .. .A ..\n+1.0  .. ..* ..";

[[nodiscard]] world::WorldSettings forced(const world::SegmentLibrary& library) {
    world::WorldSettings settings;
    settings.forced_segment = library.find("bonus").value_or(0);
    return settings;
}

struct Lit {
    world::PowerUpRef  ref;
    world::PowerUpSpot spot;
};

// The lit power-ups of `seed`'s world over `seconds` of flight, in order.
[[nodiscard]] std::vector<Lit> lit_power_ups(const world::SegmentLibrary& library, u64 seed,
                                             f64 seconds, const world::WorldSettings& settings) {
    world::World world(library, testing::game_shapes().table, kSteady, settings);
    world.reset(seed, 0.0);
    std::vector<Lit> lit;
    const auto       steps = static_cast<i32>(seconds * kSpeed / 150.0);
    for (i32 k = 0; k < steps; ++k) {
        const f64 d = 150.0 * k;
        world.advance(d);
        world.for_each_power_up(
            d - 400.0, d + 400.0, [&](world::PowerUpRef ref, const world::PowerUpSpot& spot) {
                if (std::ranges::none_of(lit, [&](const Lit& l) { return l.ref == ref; })) {
                    lit.push_back({ref, spot});
                }
            });
    }
    std::ranges::sort(lit, {}, [](const Lit& l) { return l.spot.time; });
    return lit;
}

} // namespace

TEST_CASE("power-ups: a place is written * in a free cell only") {
    const auto cell = world::parse_cell("==*");
    REQUIRE(cell.has_value());
    CHECK(cell->extra == world::Extra::PowerUp);
    CHECK(world::notation(*cell) == "==*");
    const auto refused = world::SegmentLibrary::parse(
        testing::segments_json({{"bonus", "+1.0  .. .A* .."}}), "segments.json");
    REQUIRE_FALSE(refused.has_value());
    CHECK(refused.error().message.find("a power-up waits in a free cell only") !=
          std::string::npos);
}

TEST_CASE("power-ups: their names and models") {
    for (usize k = 0; k < world::kPowerUpCount; ++k) {
        const auto kind = static_cast<world::PowerUp>(k);
        CHECK(world::parse_power_up(world::name(kind)) == kind);
    }
    CHECK(world::parse_power_up("super-jump") == world::PowerUp::SuperJump);
    CHECK_FALSE(world::parse_power_up("rocket").has_value());
    CHECK(world::power_up_model(world::PowerUp::Shield) == asset_id("pickup.shield"));
}

TEST_CASE("power-ups: the world lights its places by seconds of flight, seeded, never the same "
          "twice in a row") {
    const world::SegmentLibrary   library  = testing::test_library({{"bonus", std::string(kGrid)}});
    const world::WorldSettings    settings = forced(library);
    const world::PowerUpSettings& every    = settings.power_ups;
    const std::vector<Lit>        lit      = lit_power_ups(library, 7, 400.0, settings);
    REQUIRE(lit.size() >= 8);

    // Where the author wrote it: the middle lane, at the riding height,
    // between its row and the mast.
    for (const Lit& l : lit) {
        CHECK(l.spot.lane == 1);
        CHECK(l.spot.centre.x == doctest::Approx(0.0));
        CHECK(l.spot.centre.y == doctest::Approx(kSteady.lanes.ground_height));
    }
    // The first after `first`; then never closer than the least gap, and
    // not much further than the most (a place comes every 2.5 s here).
    CHECK(lit.front().spot.time >= every.first);
    CHECK(lit.front().spot.time < every.first + 4.0);
    std::set<world::PowerUp> kinds;
    for (usize i = 0; i < lit.size(); ++i) {
        kinds.insert(lit[i].spot.kind);
        if (i > 0) {
            const Seconds gap = lit[i].spot.time - lit[i - 1].spot.time;
            CHECK(gap >= every.gap_min);
            CHECK(gap < every.gap_max + 4.0);
            CHECK(lit[i].spot.kind != lit[i - 1].spot.kind);
        }
    }
    CHECK(kinds.size() == world::kPowerUpCount); // the afterburner too (T5)

    // The same seed, the same power-ups; another seed, others.
    const std::vector<Lit> again = lit_power_ups(library, 7, 400.0, settings);
    REQUIRE(again.size() == lit.size());
    for (usize i = 0; i < lit.size(); ++i) {
        CHECK(again[i].ref == lit[i].ref);
        CHECK(again[i].spot.kind == lit[i].spot.kind);
    }
    const std::vector<Lit> other   = lit_power_ups(library, 8, 400.0, settings);
    bool                   differs = other.size() != lit.size();
    for (usize i = 0; !differs && i < lit.size(); ++i) {
        differs = other[i].ref != lit[i].ref || other[i].spot.kind != lit[i].spot.kind;
    }
    CHECK(differs);

    // Only the kinds the settings allow.
    world::WorldSettings shields = settings;
    shields.power_ups.kinds      = world::power_up_bit(world::PowerUp::Shield);
    for (const Lit& l : lit_power_ups(library, 7, 200.0, shields)) {
        CHECK(l.spot.kind == world::PowerUp::Shield);
    }
}

TEST_CASE("power-ups: the validator flies each place, and reports one without room") {
    const world::SegmentLibrary library = testing::test_library({
        {"bonus", std::string(kGrid)},
        {"cramped", "+0.5  .. .A ..\n+1.0  .. ..* .."},
    });
    world::CheckSettings        settings;
    settings.coins = rules::CoinRules{}.capture;
    for (const f32 speed : {150.0f, 275.0f}) {
        const world::SegmentCheck good = world::check_segments(
            library, testing::game_shapes().table,
            std::vector<world::SegmentIndex>{library.find("bonus").value_or(0)}, speed, settings);
        CHECK(good.coins.power_ups == 1);
        CHECK(good.coins.problems.empty());
        const world::SegmentCheck bad = world::check_segments(
            library, testing::game_shapes().table,
            std::vector<world::SegmentIndex>{library.find("cramped").value_or(0)}, speed, settings);
        REQUIRE_FALSE(bad.coins.problems.empty());
        CHECK(bad.coins.problems.front().reason.find("a power-up") != std::string::npos);
    }
}

TEST_CASE("power-ups: the coins up there seen along a stretch are those computed one by one") {
    world::SkyCoins sky(0x5eed, 1000.0, 260.0f, 120.0f, 0, 2, 46.0f);
    sky.extend_to(1000.0 + (120.0 * 90.0));
    REQUIRE(sky.count() > 3 * world::SkyCoins::kRun);
    sky.take(4, 1.0);
    sky.take(13, 2.0);
    const f64        from = sky.z(3) - 1.0;
    const f64        to   = sky.z(sky.count() - 5) + 1.0;
    std::vector<u32> seen;
    sky.for_each_between(from, to, [&](u32 index, Vec3d centre) {
        seen.push_back(index);
        CHECK(centre.x == doctest::Approx(sky.centre(index).x));
        CHECK(centre.y == doctest::Approx(sky.centre(index).y));
        CHECK(centre.z == doctest::Approx(sky.centre(index).z));
    });
    std::vector<u32> expected;
    for (u32 i = 3; i <= sky.count() - 5; ++i) {
        if (!sky.taken(i)) {
            expected.push_back(i);
        }
    }
    CHECK(seen == expected);
}

TEST_CASE("power-ups: at high speed the pickup shifts back on the same lane before a manoeuvre") {
    const auto  library = testing::game_library();
    const auto& shapes  = testing::game_shapes();
    for (const std::string_view name : {"ramp-trial", "skybridge-trial", "scaffold-trial"}) {
        CAPTURE(name);
        world::WorldSettings settings;
        const auto           index = library.find(name);
        REQUIRE(index.has_value());
        settings.forced_segment = *index;
        world::World world(library, shapes.table, {}, settings);
        world.reset(1, 0.0, 180.0);
        bool seen = false;
        world.for_each_block([&](const world::Block& block) {
            if (block.rank == 1) {
                seen = true;
                CHECK(block.dropped_power_ups == 0);
                REQUIRE(block.power_up_spots().size() == 1);
                const auto& spot = block.power_up_spots().front();
                CHECK(spot.lane == 2);
                CHECK(spot.centre.z >= block.start);
                CHECK(spot.centre.z < block.z(block.junction_rows));
                CHECK(spot.time + settings.coins.clearance < block.last_row_time);
            }
        });
        CHECK(seen);
        world::CheckSettings check;
        check.collision.plane_box = shapes.plane_box;
        const auto result         = world::check_coins(world, world.planned_distance(12.0),
                                                       rules::CoinRules{}.capture, check);
        CHECK(result.problems.empty());
    }
}
