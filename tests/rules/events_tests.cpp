#include <g2t/core/fixed_step.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/world/world.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/world_data.hpp>

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

// The game's events (C17 T3): each appears once, at the step it happens.

using namespace g2t;
using rules::EventKind;
using sim::Command;
using world::PowerUp;

namespace {

constexpr sim::FlightSettings  kSteady{.start_speed = 200.0f, .top_speed = 200.0f};
constexpr rules::RulesSettings kDefaults{};

[[nodiscard]] rules::RulesSettings rules_with(std::optional<PowerUp> start = std::nullopt) {
    rules::RulesSettings rules;
    rules.takeoff_time    = 0.0;
    rules.power_ups.start = start ? world::power_up_bit(*start) : world::PowerUps{0};
    return rules;
}

[[nodiscard]] world::WorldSettings forced(const world::SegmentLibrary& library,
                                          world::PowerUps kinds, Seconds first) {
    world::WorldSettings settings;
    settings.forced_segment    = library.find("course").value_or(0);
    settings.power_ups.first   = first;
    settings.power_ups.gap_min = 1.0;
    settings.power_ups.gap_max = 1.0;
    settings.power_ups.kinds   = kinds;
    return settings;
}

struct Logged {
    rules::Event event;
    u64          tick = 0; // the game's step
};

// One segment in a loop, a game in it; every event noted with its step.
class Course {
public:
    explicit Course(std::string grid, rules::RulesSettings rules = rules_with(),
                    world::PowerUps kinds = 0, Seconds first = 0.0)
        : library_(testing::test_library({{"course", std::move(grid)}})),
          world_(library_, testing::game_shapes().table, kSteady, forced(library_, kinds, first)),
          game_(7, kSteady, world_, {.plane_box = testing::game_shapes().plane_box}, rules) {}

    [[nodiscard]] const rules::GameState& state() const noexcept { return game_.state(); }
    [[nodiscard]] const rules::Game&      game() const noexcept { return game_; }
    [[nodiscard]] Seconds played() const noexcept { return game_.simulation().current().play_time; }
    [[nodiscard]] u64     tick() const noexcept { return game_.state().tick; }

    void step() {
        game_.step(kStep);
        for (const rules::Event& event : game_.events().view()) {
            log_.push_back({.event = event, .tick = game_.state().tick});
        }
    }
    void start() {
        if (game_.state().phase == rules::Phase::Ready) {
            REQUIRE(game_.push({.command = Command::Action, .time = game_.state().time}));
            step();
        }
    }
    // The command, applied in the next step, which this returns.
    u64 push(Command command) {
        start();
        REQUIRE(game_.push({.command = command, .time = game_.state().time}));
        step();
        return tick();
    }
    void fly(Seconds seconds) {
        start();
        const Seconds until = played() + seconds;
        while (played() < until - 1e-9 && game_.state().phase == rules::Phase::Flying) {
            step();
        }
    }
    void fly_until(const auto& done, Seconds at_most) {
        start();
        const Seconds until = played() + at_most;
        while (!done() && played() < until && game_.state().phase == rules::Phase::Flying) {
            step();
        }
    }

    [[nodiscard]] std::vector<Logged> of(EventKind kind) const {
        std::vector<Logged> found;
        std::ranges::copy_if(log_, std::back_inserter(found),
                             [&](const Logged& logged) { return logged.event.kind == kind; });
        return found;
    }
    [[nodiscard]] usize                      count(EventKind kind) const { return of(kind).size(); }
    [[nodiscard]] const std::vector<Logged>& log() const noexcept { return log_; }

private:
    world::SegmentLibrary library_;
    world::World          world_;
    rules::Game           game_;
    std::vector<Logged>   log_;
};

constexpr auto kEmpty = "+1.5  .. .. ..\n+1.0  .. .. ..";

} // namespace

TEST_CASE("events: moves taken, once each at their step; refused ones never") {
    Course course(kEmpty);
    course.fly(0.5);
    REQUIRE(course.log().empty());

    const u64 left = course.push(Command::Left);
    REQUIRE(course.count(EventKind::Lane) == 1);
    CHECK(course.of(EventKind::Lane).front().tick == left);
    CHECK(course.of(EventKind::Lane).front().event.lane == 0);
    course.fly(0.5);
    const u64 right = course.push(Command::Right);
    REQUIRE(course.count(EventKind::Lane) == 2);
    CHECK(course.of(EventKind::Lane).back().tick == right);
    CHECK(course.of(EventKind::Lane).back().event.lane == 1);
    course.fly(0.5);

    const u64 jump = course.push(Command::Up);
    course.push(Command::Up); // in mid-air: refused
    REQUIRE(course.count(EventKind::Jump) == 1);
    CHECK(course.of(EventKind::Jump).front().tick == jump);
    course.fly(2.0);
    const u64 duck = course.push(Command::Down);
    REQUIRE(course.count(EventKind::Duck) == 1);
    CHECK(course.of(EventKind::Duck).front().tick == duck);
    course.fly(1.0);

    // Paused: the resuming command never moves, nor makes a sound.
    course.push(Command::Pause);
    course.push(Command::Left);
    course.fly(0.5);
    CHECK(course.count(EventKind::Lane) == 2);
    CHECK(course.log().size() == 4);
}

TEST_CASE("events: a jump says whether the super-jump boosts it") {
    Course plain(kEmpty);
    plain.fly(0.5);
    plain.push(Command::Up);
    REQUIRE(plain.count(EventKind::Jump) == 1);
    CHECK_FALSE(plain.of(EventKind::Jump).front().event.boosted);

    Course super(kEmpty, rules_with(PowerUp::SuperJump));
    super.fly(0.5);
    REQUIRE(super.state().acts(PowerUp::SuperJump));
    super.push(Command::Up);
    REQUIRE(super.count(EventKind::Jump) == 1);
    CHECK(super.of(EventKind::Jump).front().event.boosted);
    // Its time over, the next jump is a plain one again.
    super.fly_until([&] { return !super.state().acts(PowerUp::SuperJump); }, 60.0);
    REQUIRE_FALSE(super.state().acts(PowerUp::SuperJump));
    super.fly_until([&] { return super.game().simulation().current().flight.hop != sim::Hop::Air; },
                    5.0);
    super.fly(0.1);
    super.push(Command::Up);
    REQUIRE(super.count(EventKind::Jump) == 2);
    CHECK_FALSE(super.of(EventKind::Jump).back().event.boosted);
}

TEST_CASE("events: a step's list is emptied by the next") {
    Course course(kEmpty);
    course.push(Command::Left);
    CHECK_FALSE(course.game().events().empty());
    course.fly(kStep);
    CHECK(course.game().events().empty());
    CHECK(course.game().events().dropped() == 0);
}

TEST_CASE("events: a bump into the wall, the jets arriving then leaving, once each") {
    Course course(kEmpty);
    course.push(Command::Left);
    course.fly(0.5);
    CHECK_FALSE(rules::jets_present(course.state()));
    const u64 wall = course.push(Command::Left); // into the wall: no lane change
    CHECK(course.count(EventKind::Lane) == 1);
    REQUIRE(course.count(EventKind::Bump) == 1);
    CHECK(course.of(EventKind::Bump).front().tick == wall);
    REQUIRE(course.count(EventKind::JetsArrive) == 1);
    CHECK(course.of(EventKind::JetsArrive).front().tick == wall);
    CHECK(rules::jets_present(course.state()));

    course.fly(kDefaults.bump_window - 0.1);
    CHECK(course.count(EventKind::JetsLeave) == 0);
    CHECK(rules::jets_present(course.state()));
    course.fly(0.2);
    REQUIRE(course.count(EventKind::JetsLeave) == 1);
    CHECK(course.state().chase == rules::Chase::Leaving);
    CHECK_FALSE(rules::jets_present(course.state()));
    CHECK(course.game().previous().chase == rules::Chase::Leaving); // the step it changed
    course.fly(kDefaults.chase_leave + 1.0);
    CHECK(course.count(EventKind::JetsLeave) == 1);
    CHECK(course.count(EventKind::JetsArrive) == 1);
    CHECK(course.count(EventKind::Crash) == 0);
}

TEST_CASE("events: two bumps close together, a crash by the jets, no leaving") {
    Course course(kEmpty);
    course.push(Command::Left);
    course.fly(0.5);
    course.push(Command::Left);
    course.fly(1.0);
    const u64 second = course.push(Command::Left);
    REQUIRE(course.count(EventKind::Crash) == 1);
    CHECK(course.of(EventKind::Crash).front().tick == second);
    CHECK(course.of(EventKind::Crash).front().event.ending == rules::Ending::Bumps);
    CHECK(course.count(EventKind::Bump) == 1); // the second is the crash
    course.fly(3.0);
    CHECK(course.count(EventKind::JetsLeave) == 0);
    CHECK(rules::jets_present(course.state())); // the capture
}

TEST_CASE("events: a crash into a mast, once; the jets there fall back") {
    // A mast in the middle lane every loop, never jumped; a bump first.
    Course course("+1.5  .. .A ..\n+1.0  .. .. ..");
    course.push(Command::Left);
    course.push(Command::Left); // the wall
    course.push(Command::Right);
    REQUIRE(course.count(EventKind::JetsArrive) == 1);
    course.fly_until([&] { return course.count(EventKind::Crash) > 0; }, 6.0);
    REQUIRE(course.count(EventKind::Crash) == 1);
    const Logged crash = course.of(EventKind::Crash).front();
    CHECK(crash.event.ending == rules::Ending::Crash);
    REQUIRE(course.count(EventKind::JetsLeave) == 1);
    CHECK(course.of(EventKind::JetsLeave).front().tick == crash.tick);
    for (int i = 0; i < 300; ++i) {
        course.step();
    }
    CHECK(course.count(EventKind::Crash) == 1);
    CHECK(course.count(EventKind::JetsLeave) == 1);
}

TEST_CASE("events: coins, each with its rank in its row") {
    Course course("+1.5  .. ..o ..\n+1.0  .. ..o ..");
    course.fly(12.0);
    const std::vector<Logged> coins = course.of(EventKind::Coin);
    REQUIRE(coins.size() == course.state().coins);
    REQUIRE(coins.size() > 15);
    CHECK(coins.front().event.rank == 0);
    u16 highest = 0;
    u32 rows    = 0;
    for (usize i = 0; i < coins.size(); ++i) {
        const rules::Event& coin = coins[i].event;
        CHECK_FALSE(coin.attracted);
        CHECK(coin.x == doctest::Approx(sim::lane_x(1)));
        if (coin.rank == 0) {
            rows += 1;
        } else {
            REQUIRE(i > 0);
            CHECK(coin.rank == coins[i - 1].event.rank + 1);
        }
        highest = std::max(highest, coin.rank);
    }
    CHECK(highest >= 2);
    CHECK(rows >= 2); // the rows of each loop start again from the bottom note
}

TEST_CASE("events: a power-up taken, then its end, once each") {
    Course course("+1.5  .. .. .A\n+1.0  .. ..* ..", rules_with(),
                  world::power_up_bit(PowerUp::Double));
    course.fly_until([&] { return course.count(EventKind::PowerUp) > 0; }, 6.0);
    REQUIRE(course.count(EventKind::PowerUp) == 1);
    const Logged taken = course.of(EventKind::PowerUp).front();
    CHECK(taken.event.power_up == PowerUp::Double);
    CHECK(course.state().acts(PowerUp::Double));
    CHECK_FALSE(course.game().previous().acts(PowerUp::Double));
    CHECK(course.count(EventKind::PowerUpEnd) == 0);

    // Given at the start (--bonus=): taken at the first step; it runs out.
    Course given(kEmpty, rules_with(PowerUp::Magnet));
    given.start();
    REQUIRE(given.count(EventKind::PowerUp) == 1);
    CHECK(given.of(EventKind::PowerUp).front().event.power_up == PowerUp::Magnet);
    given.fly(kDefaults.power_ups.duration(PowerUp::Magnet) + 1.0);
    REQUIRE(given.count(EventKind::PowerUpEnd) == 1);
    const Logged ended = given.of(EventKind::PowerUpEnd).front();
    CHECK(ended.event.power_up == PowerUp::Magnet);
    CHECK_FALSE(given.state().acts(PowerUp::Magnet));
}

TEST_CASE("events: the shield breaks on a bump: no bump, no jets, no end") {
    Course course(kEmpty, rules_with(PowerUp::Shield));
    course.push(Command::Left);
    course.fly(0.5);
    const u64 wall = course.push(Command::Left);
    REQUIRE(course.count(EventKind::ShieldBroken) == 1);
    CHECK(course.of(EventKind::ShieldBroken).front().tick == wall);
    course.fly(2.0);
    CHECK(course.count(EventKind::ShieldBroken) == 1);
    CHECK(course.count(EventKind::Bump) == 0);
    CHECK(course.count(EventKind::JetsArrive) == 0);
    CHECK(course.count(EventKind::PowerUpEnd) == 0);
}

TEST_CASE("events: the afterburner lights with its power-up, the jets fall back, it ends") {
    Course course("+1.5  .. .. ..*\n+1.0  .. .. ..", rules_with(),
                  world::power_up_bit(PowerUp::Afterburner), 1.5);
    course.push(Command::Right);
    course.fly(0.3);
    course.push(Command::Right); // the wall: the jets come
    REQUIRE(course.count(EventKind::JetsArrive) == 1);
    course.fly_until([&] { return course.count(EventKind::Afterburner) > 0; }, 8.0);
    REQUIRE(course.count(EventKind::Afterburner) == 1);
    const Logged lit = course.of(EventKind::Afterburner).front();
    REQUIRE(course.count(EventKind::PowerUp) == 1);
    CHECK(course.of(EventKind::PowerUp).front().tick == lit.tick);
    CHECK(course.of(EventKind::PowerUp).front().event.power_up == PowerUp::Afterburner);
    course.step();
    REQUIRE(course.count(EventKind::JetsLeave) == 1);
    CHECK(course.of(EventKind::JetsLeave).front().tick <= lit.tick + 1);

    course.fly_until([&] { return course.count(EventKind::PowerUpEnd) > 0; },
                     kDefaults.power_ups.duration(PowerUp::Afterburner) + 1.0);
    REQUIRE(course.count(EventKind::PowerUpEnd) == 1);
    CHECK(course.of(EventKind::PowerUpEnd).front().event.power_up == PowerUp::Afterburner);
}

TEST_CASE("events: a long game fills its lists without allocating, and never drops any") {
    const world::SegmentLibrary library = testing::game_library();
    world::World                world(library, testing::game_shapes().table, kSteady);
    rules::Game game(0x2a, kSteady, world, {.plane_box = testing::game_shapes().plane_box},
                     {.invincible = true});
    for (const sim::TimedCommand& command : {
             sim::TimedCommand{.command = Command::Action, .time = 0.5},
             sim::TimedCommand{.command = Command::Right, .time = 9.0},
             sim::TimedCommand{.command = Command::Up, .time = 20.0},
             sim::TimedCommand{.command = Command::Left, .time = 30.0},
             sim::TimedCommand{.command = Command::Down, .time = 40.0},
         }) {
        REQUIRE(game.push(command));
    }
    usize       events = 0;
    const usize before = testing::allocation_count();
    for (int i = 0; i < 60 * 60; ++i) {
        game.step(kStep);
        events += game.events().view().size();
    }
    CHECK(testing::allocation_count() == before);
    CHECK(events > 10);
    CHECK(game.events().dropped() == 0);
}
