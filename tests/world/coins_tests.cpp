#include <g2t/core/fixed_step.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/world/feasibility.hpp>
#include <g2t/world/world.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/world_data.hpp>

#include <algorithm>
#include <cmath>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

using namespace g2t;
using world::CoinPath;

namespace {

// A constant speed: distances are easy to work out.
constexpr f32                 kSpeed = 200.0f;
constexpr sim::FlightSettings kSteady{.start_speed = kSpeed, .top_speed = kSpeed};
constexpr f32                 kRide = kSteady.lanes.ground_height;
// The coins' spacing along z (decision 6).
constexpr f64 kSpacing = world::CoinSettings{}.spacing;

// The coins' capture volume of the rules (C11, decision 4).
constexpr Box kCapture = rules::CoinRules{}.capture;

[[nodiscard]] world::SegmentIndex index_of(const world::SegmentLibrary& library,
                                           std::string_view             id) {
    const auto index = library.find(id);
    REQUIRE(index.has_value());
    return index.value_or(0);
}

// The block of the script's first segment (rank 1, after the lead-in).
[[nodiscard]] const world::Block& first_block(world::World& world) {
    world.advance(world.start_distance());
    const world::Block* found = nullptr;
    world.for_each_block([&](const world::Block& block) {
        if (block.rank == 1) {
            found = &block;
        }
    });
    REQUIRE(found != nullptr);
    return *found;
}

// The coins of a block in one lane, along z.
[[nodiscard]] std::vector<world::Coin> lane_coins(const world::Block& block, i32 lane) {
    std::vector<world::Coin> coins;
    for (const world::Coin& coin : block.placed_coins()) {
        if (std::cmp_equal(coin.lane, lane)) {
            coins.push_back(coin);
        }
    }
    std::ranges::sort(coins, {}, [](const world::Coin& coin) { return coin.centre.z; });
    return coins;
}

[[nodiscard]] world::CheckSettings check_settings() {
    world::CheckSettings with;
    with.collision.plane_box = testing::game_shapes().plane_box;
    return with;
}

} // namespace

TEST_CASE("coins: a line over a free lane, one every spacing at the riding height, centred") {
    const world::SegmentLibrary library =
        testing::test_library({{"line", "+1.0  .. .. ..\n+1.5  .. ..o .."}});
    world::World     world(library, testing::game_shapes().table, kSteady);
    const std::array script{index_of(library, "line")};
    world.reset_script(script, 0.0);
    const world::Block& block = first_block(world);
    const usize         row   = block.junction_rows;

    const std::vector<world::Coin> coins = lane_coins(block, 1);
    REQUIRE(coins.size() >= 5); // 1.5 s at 200 m/s, every 40 m
    CHECK(coins.size() == block.coin_count);
    CHECK(coins.front().centre.z >= block.z(row));
    CHECK(coins.front().centre.z < block.z(row) + kSpacing);
    for (usize i = 0; i < coins.size(); ++i) {
        CAPTURE(i);
        CHECK(coins[i].path == CoinPath::Line);
        CHECK(coins[i].centre.x == doctest::Approx(sim::lane_x(1)));
        CHECK(coins[i].centre.y == doctest::Approx(kRide));
        if (i > 0) {
            CHECK(coins[i].centre.z - coins[i - 1].centre.z == doctest::Approx(kSpacing));
        }
    }
    // Its stretch only: up to the next row, nothing in the other lanes.
    CHECK(coins.back().centre.z < block.z(row + 1));
    CHECK(lane_coins(block, 0).empty());
    CHECK(lane_coins(block, 2).empty());
}

TEST_CASE("coins: a coin never leads into something, the line ends a reaction time before") {
    const world::SegmentLibrary library = testing::test_library({
        {"to-a-tower", "+1.5  .. ## ..\n+1.5  .. ..o .."},
        {"to-a-mast", "+1.5  .. .A ..\n+1.5  .. ..o .."},
    });
    for (const std::string_view id : {"to-a-tower", "to-a-mast"}) {
        CAPTURE(id);
        world::World     world(library, testing::game_shapes().table, kSteady);
        const std::array script{index_of(library, id)};
        world.reset_script(script, 0.0);
        const world::Block& block = first_block(world);
        const f64           next  = block.z(block.junction_rows + 1);
        const auto          coins = lane_coins(block, 1);
        REQUIRE_FALSE(coins.empty());
        // 0.7 s before the plane must act: before its nose reaches the tower,
        // before its take-off over the mast.
        const f64 act = id == "to-a-tower" ? next - 25.0 : next - (kSpeed * 0.34);
        CHECK(coins.back().centre.z <= act - (0.7 * kSpeed) + 1.0);
    }
}

TEST_CASE("coins: an arc follows the plane's real jump, over what is jumped") {
    const world::SegmentLibrary library = testing::test_library({
        {"arc", "+1.2  .. ..o ..\n+1.2  .. .Ao ..\n+1.5  .. ..o .."},
    });
    world::World                world(library, testing::game_shapes().table, kSteady);
    const std::array            script{index_of(library, "arc")};
    world.reset_script(script, 0.0);
    const world::Block& block = first_block(world);
    const f64           mast  = block.z(block.junction_rows + 1);

    const std::vector<world::Coin> coins = lane_coins(block, 1);
    std::vector<world::Coin>       arc;
    std::ranges::copy_if(coins, std::back_inserter(arc),
                         [](const world::Coin& coin) { return coin.path == CoinPath::Arc; });
    REQUIRE(arc.size() >= 4); // 0.84 s at 200 m/s: 168 m
    const world::CoinRoute* route = nullptr;
    for (const world::CoinRoute& r : block.coin_routes()) {
        route = r.path == CoinPath::Arc ? &r : route;
    }
    REQUIRE(route != nullptr);
    for (const world::Coin& coin : arc) {
        const auto time = static_cast<f32>((coin.centre.z - route->from) / kSpeed);
        CHECK(coin.centre.y == doctest::Approx(kRide + kSteady.jump_lift(time)).epsilon(0.001));
    }
    const auto top = std::ranges::max_element(arc, {}, [](const auto& c) { return c.centre.y; });
    CHECK(top->centre.y > kRide + 25.0);
    CHECK(std::fabs(top->centre.z - mast) < 25.0); // over the mast, a little before its middle

    // One run: the line, the arc, the line again, one spacing all along.
    for (usize i = 1; i < coins.size(); ++i) {
        CAPTURE(i);
        CHECK(coins[i].centre.z - coins[i - 1].centre.z == doctest::Approx(kSpacing));
    }
    CHECK(coins.front().path == CoinPath::Line);
    CHECK(coins.back().path == CoinPath::Line);
}

TEST_CASE("coins: an arc and a low line keep at least 3 coins, closer than the spacing") {
    const world::SegmentLibrary library = testing::test_library({
        {"shapes", "+1.5  .. .Ao ..\n+1.5  .Po .. .."},
    });
    for (const f32 spacing : {40.0f, 120.0f}) { // 120 m: fewer than 3 on the grid
        CAPTURE(spacing);
        world::WorldSettings settings;
        settings.coins.spacing = spacing;
        world::World     world(library, testing::game_shapes().table, kSteady, settings);
        const std::array script{index_of(library, "shapes")};
        world.reset_script(script, 0.0);
        world.advance(world.start_distance() + 500.0); // the next block: the last row's coins
        const world::Block& block = first_block(world);
        for (const auto& [lane, path] : {std::pair{0, CoinPath::Under}, {1, CoinPath::Arc}}) {
            const world::CoinRoute* route = nullptr;
            for (const world::CoinRoute& r : block.coin_routes()) {
                route = std::cmp_equal(r.lane, lane) && r.path == path ? &r : route;
            }
            REQUIRE(route != nullptr);
            usize count = 0;
            for (const world::Coin& coin : lane_coins(block, lane)) {
                if (coin.path != path) {
                    continue;
                }
                count += 1;
                CHECK(coin.centre.z >= route->from);
                CHECK(coin.centre.z < route->to);
                if (path == CoinPath::Arc) { // on the real jump, whatever the spacing
                    const auto time = static_cast<f32>((coin.centre.z - route->from) / kSpeed);
                    CHECK(coin.centre.y ==
                          doctest::Approx(kRide + kSteady.jump_lift(time)).epsilon(0.001));
                }
            }
            CHECK(count >= 3);
        }
        // And the validator takes them all, the plane flying the shapes.
        world.reset_script(script, 0.0);
        const world::CoinCheck check =
            world::check_coins(world, 6000.0, kCapture, check_settings());
        for (const world::CoinProblem& problem : check.problems) {
            MESSAGE(problem.reason);
        }
        CHECK(check.problems.empty());
    }
}

TEST_CASE("coins: a low line under what is ducked under, at the ducked height") {
    const world::SegmentLibrary library = testing::test_library({
        {"under", "+1.5  .. .. ..\n+1.2  .Po .. .."},
    });
    world::World                world(library, testing::game_shapes().table, kSteady);
    const std::array            script{index_of(library, "under")};
    world.reset_script(script, 0.0);
    const world::Block& block  = first_block(world);
    const f64           bridge = block.z(block.junction_rows);

    const std::vector<world::Coin> coins = lane_coins(block, 0);
    REQUIRE_FALSE(coins.empty());
    usize under = 0;
    for (const world::Coin& coin : coins) {
        if (coin.path == CoinPath::Under) {
            under += 1;
            CHECK(coin.centre.y == doctest::Approx(kRide - kSteady.lanes.duck_depth));
            CHECK(coin.centre.z > bridge - 30.0);
        }
    }
    CHECK(under >= world::CoinSettings{}.min_shape_coins); // 3, closer if need be
    CHECK(coins.front().path == CoinPath::Under);
}

TEST_CASE("coins: a line follows a ramp up to its roof") {
    const world::SegmentLibrary library = testing::test_library({
        {"up", "+1.2  == ==o ==\n+1.0  .. //o .."},
    });
    world::World                world(library, testing::game_shapes().table, kSteady);
    const std::array            script{index_of(library, "up")};
    world.reset_script(script, 0.0);
    const world::Block& block = first_block(world);
    const f64           foot  = block.z(block.junction_rows);
    for (const world::Coin& coin : lane_coins(block, 1)) {
        CAPTURE(coin.centre.z - foot);
        CHECK(coin.centre.y == doctest::Approx(world.surface(1, coin.centre.z) + kRide));
    }
    CHECK(lane_coins(block, 1).back().centre.y == doctest::Approx(world.heights().roof + kRide));
}

TEST_CASE("coins: the same seed gives the same coins, recycled with the blocks without "
          "allocating") {
    const world::SegmentLibrary library  = testing::test_library({
        {"line", "+1.0  .. .. ..\n+1.5  .. ..o .."},
        {"arc", "+1.2  ..o .. ..\n+1.2  .Ao .. ..\n+1.5  ..o .. ..", "steady"},
        {"under", "+1.5  .. .. ..\n+1.2  .. .. .So", "steady"},
    });
    const auto                  coins_of = [&](u64 seed) {
        world::World world(library, testing::game_shapes().table, sim::FlightSettings{});
        world.reset(seed, 0.0);
        std::vector<Vec3d> coins;
        u64                next = 0;
        for (int k = 0; k < 300; ++k) {
            world.advance(100.0 * k);
            world.for_each_block([&](const world::Block& block) {
                if (block.rank >= next) {
                    next = block.rank + 1;
                    for (const world::Coin& coin : block.placed_coins()) {
                        coins.push_back(coin.centre);
                    }
                }
            });
        }
        return coins;
    };
    const std::vector<Vec3d> a = coins_of(7);
    CHECK(a.size() > 200);
    CHECK(a == coins_of(7));
    CHECK(a != coins_of(8));

    world::World world(library, testing::game_shapes().table, sim::FlightSettings{});
    const usize  before = testing::allocation_count();
    world.reset(7, 0.0);
    usize seen = 0;
    for (int step = 0; step < 6'000; ++step) {
        const f64 d = step * 250.0 * kStep;
        world.advance(d);
        world.for_each_coin(d, d + 100.0, [&](world::CoinRef, const world::Coin&) { seen += 1; });
    }
    CHECK(testing::allocation_count() == before);
    CHECK(seen > 0);
}

TEST_CASE("coins: the capture volume sweeps the plane's step, however fast, however high") {
    const Vec3d plane{0.0, 100.0, 1000.0};
    // A step at 275 m/s is 4.6 m: a coin passed within it is taken, before
    // it and after it too (the volume reaches 24 m back, 26 m ahead).
    const Vec3 step{0.0f, 0.0f, 275.0f * static_cast<f32>(kStep)};
    CHECK(world::captures(kCapture, plane, step, plane + Vec3d{0.0, 0.0, 2.0}));
    CHECK(world::captures(kCapture, plane, step, plane + Vec3d{0.0, 0.0, 28.0}));
    CHECK_FALSE(world::captures(kCapture, plane, step, plane + Vec3d{0.0, 0.0, 40.0}));
    // A whole second in one step: nothing passed is missed.
    CHECK(world::captures(kCapture, plane, {0.0f, 0.0f, 275.0f}, plane + Vec3d{0.0, 0.0, 150.0}));
    // Under the plane whatever the height (decision 4, T5), not far over it.
    CHECK(world::captures(kCapture, plane, step, plane - Vec3d{0.0, 90.0, 0.0}));
    CHECK(world::captures(kCapture, plane, step, plane + Vec3d{0.0, 11.0, 0.0}));
    CHECK_FALSE(world::captures(kCapture, plane, step, plane + Vec3d{0.0, 13.0, 0.0}));
    // Its lane, not the next one (46 m away), even while changing lanes.
    CHECK_FALSE(world::captures(kCapture, plane, step, plane + Vec3d{46.0, 0.0, 0.0}));
    CHECK(world::captures(kCapture, plane, {40.0f, 0.0f, 4.6f}, plane + Vec3d{46.0, 0.0, 0.0}));
}

TEST_CASE("coins: taken coins, a bit per coin of each placed block, in fixed memory") {
    world::TakenCoins    taken;
    const world::CoinRef a{.block = 3, .index = 7};
    const world::CoinRef b{.block = 3, .index = 130};
    CHECK_FALSE(taken.contains(a));
    taken.take(a, 1.0);
    taken.take(b, 1.5);
    CHECK(taken.contains(a));
    CHECK(taken.contains(b));
    CHECK_FALSE(taken.contains({.block = 3, .index = 8}));
    // A block placed later in the same ring slot starts with none taken.
    const world::CoinRef later{.block = 3 + world::kRingSize, .index = 7};
    CHECK_FALSE(taken.contains(later));
    taken.take(later, 2.0);
    CHECK(taken.contains(later));
    CHECK_FALSE(taken.contains(a));

    std::vector<Seconds> times;
    taken.for_each_recent([&](const world::TakenCoins::Taking& t) { times.push_back(t.time); });
    CHECK(times == std::vector<Seconds>{1.0, 1.5, 2.0});
    for (u16 i = 0; i < 40; ++i) {
        taken.take({.block = 20, .index = i}, 3.0 + i);
    }
    times.clear();
    taken.for_each_recent([&](const world::TakenCoins::Taking& t) { times.push_back(t.time); });
    CHECK(times.size() == world::TakenCoins::kRecent);
    CHECK(times.back() == 42.0);
    taken.clear();
    CHECK_FALSE(taken.contains(later));
}

TEST_CASE("coins: the validator flies each run of coins and takes every coin") {
    const world::SegmentLibrary library = testing::test_library({
        {"line", "+1.0  .. .. ..\n+1.5  .. ..o .."},
        {"arc", "+1.2  .. ..o ..\n+1.2  .. .Ao ..\n+1.5  .. ..o .."},
        {"under", "+1.5  .. .. ..\n+1.2  .Po .. .."},
        {"tank", "+1.0  ==o == ==\n+1.2  =Wo == ==\n+1.6  ==o == =="},
        {"up", "+1.2  == ==o ==\n+1.0  .. //o .."},
    });
    for (const f32 speed : {150.0f, 275.0f}) {
        const sim::FlightSettings flight{.start_speed = speed, .top_speed = speed};
        for (const world::Segment& segment : library.segments()) {
            CAPTURE(segment.id);
            CAPTURE(speed);
            world::World     world(library, testing::game_shapes().table, flight);
            const std::array script{index_of(library, segment.id)};
            world.reset_script(script, 0.0);
            const world::CoinCheck check =
                world::check_coins(world, 6000.0, kCapture, check_settings());
            CHECK(check.coins > 2);
            CHECK(check.runs >= 1);
            for (const world::CoinProblem& problem : check.problems) {
                MESSAGE(problem.reason);
            }
            CHECK(check.problems.empty());
        }
    }
}

TEST_CASE("coins: no arc for a plane that cannot jump there, still in the air from before") {
    // Two masts 0.5 s apart: the second take-off comes before the first
    // jump is over. Its arc would lead into the second mast: none is laid.
    const world::SegmentLibrary library = testing::test_library({
        {"too-close", "+0.5  .. .Ao ..\n+1.0  .. .A .."},
    });
    world::World                world(library, testing::game_shapes().table, kSteady);
    const std::array            script{index_of(library, "too-close")};
    world.reset_script(script, 0.0);
    for (const world::Coin& coin : lane_coins(first_block(world), 1)) {
        CHECK(coin.path == CoinPath::Line); // the line once landed, if any
    }
    world.reset_script(script, 0.0);
    CHECK(world::check_coins(world, 6000.0, kCapture, check_settings()).problems.empty());
}

TEST_CASE("coins: the validator finds coins that lead into something, and says where") {
    // A jump too low for the mast: the arc along it leads into the mast,
    // the validator flies it.
    sim::FlightSettings low             = kSteady;
    low.lanes.jump_height               = 4.0f;
    const world::SegmentLibrary library = testing::test_library({
        {"low-jump", "+1.0  .. .Ao ..\n+1.0  .. .. .."},
    });
    world::World                world(library, testing::game_shapes().table, low);
    const std::array            script{index_of(library, "low-jump")};
    world.reset_script(script, 0.0);
    const world::CoinCheck check = world::check_coins(world, 6000.0, kCapture, check_settings());
    REQUIRE(check.problems.size() == 1);
    const world::CoinProblem& problem = check.problems.front();
    CHECK(problem.row == 2);
    CHECK(problem.lane == 1);
    CHECK(problem.reason.starts_with("\"low-jump\": row 2, lane C: coins at"));
    CHECK(problem.reason.find("its arc leads into a mast") != std::string::npos);
}

TEST_CASE("coins: a line stops before a skipped jump even when the obstacle is marked") {
    const auto           library = testing::game_library();
    world::WorldSettings settings;
    settings.forced_segment = index_of(library, "gate-carrier");
    world::World world(library, testing::game_shapes().table, {}, settings);
    world.reset(1, 0.0, 180.0);
    const auto& block = first_block(world);
    // The compressed double jump no longer fits. Do not lead a pilot
    // straight through the gate into the load, but keep the open route.
    CHECK(lane_coins(block, 1).empty());
    CHECK_FALSE(lane_coins(block, 2).empty());
    const auto check = world::check_coins(world, block.end, kCapture, check_settings());
    CHECK(check.problems.empty());
}

TEST_CASE("coins: the standard fast flight can follow the marked lanes to the end of the run") {
    const auto           library = testing::game_library();
    sim::FlightSettings  flight;
    world::WorldSettings settings;
    REQUIRE(world::read_difficulty(testing::read_source_file("assets/world/difficulty.json"),
                                   "difficulty", flight, settings));
    settings.biomes = testing::playable_biomes(library);
    world::World world(library, testing::game_shapes().table, flight, settings);
    // Tower clearance, successive jumps a tick apart, a pickup after
    // a roof, a fast ramp, and two late pickups behind towers.
    for (const u64 seed : {2u, 38u, 62u, 127u, 307u, 315u, 855u}) {
        CAPTURE(seed);
        world.reset(seed, 0.0);
        const auto check =
            world::check_coins(world, world.planned_distance(240.0), kCapture, check_settings());
        CHECK(check.coins > 0);
        CHECK(check.power_ups > 0);
        CHECK(check.problems.empty());
    }
}
