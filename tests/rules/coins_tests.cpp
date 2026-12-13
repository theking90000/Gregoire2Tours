#include <g2t/core/fixed_step.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/world/world.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/world_data.hpp>

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

// The coins in the game (C11 T3): what the rules pick up along the plane's
// flight, in the generated world.

using namespace g2t;
using sim::Command;

namespace {

// A steady 200 m/s: the world is placed at the speed the plane flies.
constexpr sim::FlightSettings kSteady{.start_speed = 200.0f, .top_speed = 200.0f};

[[nodiscard]] world::WorldSettings forced(const world::SegmentLibrary& library) {
    world::WorldSettings settings;
    settings.forced_segment = library.find("coins").value_or(0);
    return settings;
}

// The flight starts at once, without the take-off (C13 T3).
[[nodiscard]] rules::RulesSettings without_takeoff(rules::RulesSettings rules) noexcept {
    rules.takeoff_time = 0.0;
    return rules;
}

// One segment in a loop (with its junctions), a game in it.
class CoinCourse {
public:
    explicit CoinCourse(std::string grid, rules::RulesSettings rules = {})
        : library_(testing::test_library({{"coins", std::move(grid)}})),
          world_(library_, testing::game_shapes().table, kSteady, forced(library_)),
          game_(7, kSteady, world_, {.plane_box = testing::game_shapes().plane_box},
                without_takeoff(rules)) {}

    [[nodiscard]] rules::Game&        game() noexcept { return game_; }
    [[nodiscard]] const world::World& world() const noexcept { return world_; }

    // Starts the game, then steps until the plane's centre is `distance`
    // metres along; an Up at each arc's take-off when `jump`, at every step
    // (jumping again as soon as it lands) when `hop`. Notes each coin the
    // plane has passed, and whether the game took it.
    void fly_to(f64 distance, bool jump = false, bool hop = false) {
        if (game_.state().phase == rules::Phase::Ready) {
            REQUIRE(game_.push({.command = Command::Action, .time = game_.state().time}));
        }
        for (int i = 0; i < 20'000 && plane().distance < distance; ++i) {
            if ((jump && arc_ahead()) || hop) {
                REQUIRE(game_.push({.command = Command::Up, .time = game_.state().time}));
            }
            game_.step(kStep);
            note(plane().distance - 40.0); // behind the capture volume: settled
        }
    }

    // The coins of `paths` (any when empty) passed so far, higher than
    // `above`, and how many of
    // them the game took.
    struct Count {
        u32 placed = 0;
        u32 taken  = 0;
    };
    [[nodiscard]] Count count(const std::vector<world::CoinPath>& paths = {},
                              f64                                 above = 0.0) const {
        Count result;
        for (const Passed& coin : passed_) {
            if ((paths.empty() || std::ranges::find(paths, coin.path) != paths.end()) &&
                coin.y > above) {
                result.placed += 1;
                result.taken += coin.taken ? 1 : 0;
            }
        }
        return result;
    }

    // A new game: the coins passed are forgotten.
    void forget() noexcept { passed_.clear(); }

    [[nodiscard]] const sim::Flight& plane() const noexcept {
        return game_.simulation().current().flight;
    }

private:
    struct Passed {
        world::CoinRef  ref;
        world::CoinPath path  = world::CoinPath::Line;
        f64             y     = 0.0;
        bool            taken = false;
    };

    void note(f64 behind) {
        world_.for_each_coin(
            behind - 60.0, behind, [&](world::CoinRef ref, const world::Coin& coin) {
                if (coin.centre.z >= behind ||
                    std::ranges::any_of(passed_, [&](const Passed& p) { return p.ref == ref; })) {
                    return;
                }
                passed_.push_back({
                    .ref   = ref,
                    .path  = coin.path,
                    .y     = coin.centre.y,
                    .taken = game_.state().taken.contains(ref),
                });
            });
    }

    // An arc of the plane's lane starts within this step (the validator's
    // pilot jumps there too).
    [[nodiscard]] bool arc_ahead() const {
        const f64 at   = plane().distance;
        const f64 step = static_cast<f64>(plane().speed) * kStep;
        bool      due  = false;
        world_.for_each_block([&](const world::Block& block) {
            for (const world::CoinRoute& route : block.coin_routes()) {
                due = due || (route.path == world::CoinPath::Arc &&
                              std::cmp_equal(route.lane, plane().lane) &&
                              route.from > at + (0.5 * step) && route.from <= at + (1.5 * step));
            }
        });
        return due;
    }

    world::SegmentLibrary library_;
    world::World          world_;
    rules::Game           game_;
    std::vector<Passed>   passed_;
};

} // namespace

TEST_CASE("pickup: a line ridden over is taken whole, coin by coin") {
    CoinCourse course("+1.0  .. ..o ..\n+1.5  .. ..o ..");
    course.fly_to(4000.0);
    const CoinCourse::Count line = course.count();
    CHECK(line.placed > 20);
    CHECK(line.taken == line.placed);
    CHECK(course.game().state().coins >= line.taken);
    CHECK(course.game().state().score.points() > 0.0); // the score is apart
    CHECK(course.game().state().score.distance > 3900.0);
}

TEST_CASE("pickup: a coin in another lane is missed, taken from its lane") {
    CoinCourse stay("+1.0  ..o .. ..\n+1.5  ..o .. ..");
    stay.fly_to(4000.0);
    CHECK(stay.count().placed > 20);
    CHECK(stay.game().state().coins == 0);

    CoinCourse moved("+1.0  ..o .. ..\n+1.5  ..o .. ..");
    REQUIRE(moved.game().push({.command = Command::Left, .time = 0.0})); // starts the game
    moved.fly_to(4000.0);
    const CoinCourse::Count line = moved.count();
    CHECK(line.taken > 15);                          // all but those passed while changing lanes
    CHECK(moved.game().state().coins >= line.taken); // and those not yet passed
}

TEST_CASE("pickup: an arc is taken by jumping at its take-off, missed riding under it") {
    constexpr auto    kGrid = "+1.4  .. .Ao ..\n+1.6  .. ..  ..";
    const std::vector arcs{world::CoinPath::Arc};

    CoinCourse jumped(kGrid);
    jumped.fly_to(4000.0, true);
    const CoinCourse::Count taken = jumped.count(arcs);
    CHECK(taken.placed > 10);
    CHECK(taken.taken == taken.placed);
    CHECK(jumped.game().state().phase == rules::Phase::Flying);

    // Invincible, riding through the masts: the arcs' high coins are missed
    // (their ends, near the riding height, are taken), the contacts counted.
    CoinCourse ridden(kGrid, {.invincible = true});
    ridden.fly_to(4000.0);
    const f64 high = kSteady.lanes.ground_height + 15.0;
    CHECK(ridden.count(arcs, high).placed > 5);
    CHECK(ridden.count(arcs, high).taken == 0);
    CHECK(ridden.game().state().contacts > 0);
}

TEST_CASE("pickup: a line jumped over is taken, whatever the height") {
    // Jumping again and again down a line: most coins are passed far under
    // the plane (up to 34 m), all taken (decision 4, adjusted in T5).
    constexpr auto kGrid = "+1.0  .. ..o ..\n+1.5  .. ..o ..";
    CoinCourse     hopped(kGrid);
    hopped.fly_to(4000.0, false, true);
    const CoinCourse::Count line = hopped.count();
    CHECK(line.placed > 20);
    CHECK(line.taken == line.placed);

    // The same flight with the volume capped below as above (as before T5):
    // the coins passed high over are missed.
    rules::RulesSettings capped;
    capped.coins.capture.min.y = -capped.coins.capture.max.y;
    CoinCourse low(kGrid, capped);
    low.fly_to(4000.0, false, true);
    CHECK(low.count().taken < low.count().placed);
}

TEST_CASE("pickup: when invincible, coins are picked as usual") {
    // Through a mast without jumping: the line after it is still taken.
    CoinCourse course("+1.4  .. .A ..\n+0.8  .. ..o ..\n+1.0  .. ..o ..", {.invincible = true});
    course.fly_to(4000.0);
    const CoinCourse::Count line = course.count();
    CHECK(course.game().state().contacts > 0);
    CHECK(course.game().state().phase == rules::Phase::Flying);
    CHECK(line.placed > 10);
    CHECK(line.taken == line.placed);
}

TEST_CASE("pickup: nothing is picked while crashing or captured, all again after a restart") {
    CoinCourse course("+1.0  .. ..o ..\n+1.5  .. ..o ..");
    course.fly_to(1000.0);
    const u32 first_coins = course.game().state().coins;
    // Two bumps within the window: the jets catch the plane (C10).
    course.game().bump_now();
    course.fly_to(course.plane().distance + 300.0); // past the bump's merging
    course.game().bump_now();
    course.game().step(kStep);
    REQUIRE(course.game().state().phase == rules::Phase::Crashing);
    const u32 coins = course.game().state().coins;
    CHECK(coins > 0);
    for (int i = 0; i < 200; ++i) {
        course.game().step(kStep);
    }
    CHECK(course.game().state().coins == coins);
    REQUIRE(course.game().state().phase == rules::Phase::Over);

    // A new game: from nothing, its coins taken again.
    REQUIRE(course.game().push({.command = Command::Action, .time = course.game().state().time}));
    course.game().step(kStep);
    CHECK(course.game().state().phase == rules::Phase::Ready);
    CHECK(course.game().state().coins == 0);
    u32 recent = 0;
    course.game().state().taken.for_each_recent(
        [&](const world::TakenCoins::Taking&) { ++recent; });
    CHECK(recent == 0);
    course.forget();
    course.fly_to(1000.0);
    CHECK(course.game().state().coins == first_coins);
}

TEST_CASE("pickup: the same game played again takes the same coins, without allocating") {
    const auto play = [](usize* allocations) {
        const world::SegmentLibrary library = testing::game_library();
        world::World                world(library, testing::game_shapes().table, kSteady);
        rules::Game game(0x2a, kSteady, world, {.plane_box = testing::game_shapes().plane_box},
                         {.invincible = true});
        for (const sim::TimedCommand& command : {
                 sim::TimedCommand{.command = Command::Action, .time = 0.5},
                 sim::TimedCommand{.command = Command::Left, .time = 3.0},
                 sim::TimedCommand{.command = Command::Up, .time = 6.1},
                 sim::TimedCommand{.command = Command::Right, .time = 9.0},
                 sim::TimedCommand{.command = Command::Down, .time = 12.0},
             }) {
            REQUIRE(game.push(command));
        }
        const usize before = testing::allocation_count();
        for (int i = 0; i < 60 * 60; ++i) {
            game.step(kStep);
        }
        *allocations = testing::allocation_count() - before;
        std::vector<world::CoinRef> taken;
        game.state().taken.for_each_recent(
            [&](const world::TakenCoins::Taking& taking) { taken.push_back(taking.coin); });
        return std::pair{game.state().coins, taken};
    };
    usize      allocations = 0;
    const auto first       = play(&allocations);
    CHECK(allocations == 0);
    const auto again = play(&allocations);
    CHECK(first.first > 0);
    CHECK(again.first == first.first);
    CHECK(again.second == first.second);
}
