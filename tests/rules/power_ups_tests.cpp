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

// The power-ups in the game (C25 T3): taken along the plane's flight, timed,
// and what the magnet, the x2, the super-jump and the shield do.

using namespace g2t;
using sim::Command;
using world::PowerUp;

namespace {

constexpr sim::FlightSettings kSteady{.start_speed = 200.0f, .top_speed = 200.0f};

// The flight starts at once, without the take-off (C13 T3); `start` from
// its first step, if any.
[[nodiscard]] rules::RulesSettings rules_with(std::optional<PowerUp> start = std::nullopt,
                                              rules::RulesSettings   rules = {}) noexcept {
    rules.takeoff_time    = 0.0;
    rules.power_ups.start = start ? world::power_up_bit(*start) : world::PowerUps{0};
    return rules;
}

// Power-ups of `kinds` lit as often as the places come (each is lit once a
// second has passed since the last).
[[nodiscard]] world::WorldSettings lit_often(const world::SegmentLibrary& library,
                                             world::PowerUps              kinds) {
    world::WorldSettings settings;
    settings.forced_segment    = library.find("course").value_or(0);
    settings.power_ups.first   = 0.0;
    settings.power_ups.gap_min = 1.0;
    settings.power_ups.gap_max = 1.0;
    settings.power_ups.kinds   = kinds;
    return settings;
}

// One segment in a loop, a game in it.
class Course {
public:
    explicit Course(std::string grid, rules::RulesSettings rules = rules_with(),
                    world::PowerUps kinds = 0)
        : library_(testing::test_library({{"course", std::move(grid)}})),
          world_(library_, testing::game_shapes().table, kSteady, lit_often(library_, kinds)),
          game_(7, kSteady, world_, {.plane_box = testing::game_shapes().plane_box}, rules) {}

    [[nodiscard]] rules::Game&            game() noexcept { return game_; }
    [[nodiscard]] const rules::GameState& state() const noexcept { return game_.state(); }
    [[nodiscard]] const world::World&     world() const noexcept { return world_; }
    [[nodiscard]] const sim::Flight&      plane() const noexcept {
        return game_.simulation().current().flight;
    }
    [[nodiscard]] Seconds played() const noexcept { return game_.simulation().current().play_time; }

    void start() {
        if (game_.state().phase == rules::Phase::Ready) {
            REQUIRE(game_.push({.command = Command::Action, .time = game_.state().time}));
            game_.step(kStep);
        }
    }
    void push(Command command) {
        start();
        REQUIRE(game_.push({.command = command, .time = game_.state().time}));
    }
    // Steps until `distance` metres along (or the game stops flying);
    // `each` after every step.
    template <typename Each>
    void fly_to(f64 distance, const Each& each) {
        start();
        for (int i = 0; i < 40'000 && plane().distance < distance &&
                        game_.state().phase == rules::Phase::Flying;
             ++i) {
            game_.step(kStep);
            each();
        }
    }
    void fly_to(f64 distance) {
        fly_to(distance, [] {});
    }
    void fly_for(Seconds seconds) { fly_to(plane().distance + (seconds * kSteady.start_speed)); }

    [[nodiscard]] u32 power_ups_taken() const {
        u32 count = 0;
        game_.state().taken_power_ups.for_each_recent(
            [&](const world::TakenPowerUps::Taking&) { ++count; });
        return count;
    }
    [[nodiscard]] Seconds left(PowerUp power_up) const {
        return game_.state().power_ups.at(static_cast<usize>(power_up));
    }

private:
    world::SegmentLibrary library_;
    world::World          world_;
    rules::Game           game_;
};

constexpr world::PowerUps bit(PowerUp power_up) noexcept {
    return world::power_up_bit(power_up);
}

constexpr rules::PowerUpRules kRules{};

} // namespace

TEST_CASE("power-ups: one is taken in its lane, missed from another, and lasts its duration") {
    constexpr auto kGrid = "+1.5  .. .. .A\n+1.0  .. ..* ..";
    Course         taken(kGrid, rules_with(), bit(PowerUp::Magnet));
    taken.fly_to(4000.0);
    CHECK(taken.power_ups_taken() > 3);
    CHECK(taken.state().acts(PowerUp::Magnet));
    CHECK(taken.left(PowerUp::Magnet) <= kRules.duration(PowerUp::Magnet));
    CHECK(taken.left(PowerUp::Magnet) > kRules.duration(PowerUp::Magnet) - 4.0);

    Course missed(kGrid, rules_with(), bit(PowerUp::Magnet));
    missed.push(Command::Left);
    missed.fly_to(4000.0);
    CHECK(missed.power_ups_taken() == 0);
    CHECK_FALSE(missed.state().acts(PowerUp::Magnet));

    // Its time runs out with the time played.
    Course timed("+1.5  .. .. .A\n+1.0  .. .. ..", rules_with(PowerUp::Magnet));
    timed.fly_for(4.0);
    CHECK(timed.left(PowerUp::Magnet) ==
          doctest::Approx(kRules.duration(PowerUp::Magnet) - timed.played()).epsilon(0.01));
    timed.fly_for(kRules.duration(PowerUp::Magnet));
    CHECK(timed.left(PowerUp::Magnet) == 0.0);
}

TEST_CASE("power-ups: the same one taken again gets its full duration back, never more") {
    Course  course("+1.5  .. .. .A\n+1.0  .. ..* ..", rules_with(), bit(PowerUp::Double));
    u32     takings = 0;
    Seconds most    = 0.0;
    course.fly_to(6000.0, [&] {
        const u32 now = course.power_ups_taken();
        if (now != takings) {
            takings = now;
            // Taken this step: exactly its duration, whatever was left.
            CHECK(course.left(PowerUp::Double) == kRules.duration(PowerUp::Double));
        }
        most = std::max(most, course.left(PowerUp::Double));
    });
    CHECK(takings > 3);
    CHECK(most == kRules.duration(PowerUp::Double));
}

TEST_CASE("power-ups: two different ones act together") {
    Course course("+1.5  .. .. .A\n+1.0  .. ..* ..", rules_with(PowerUp::Shield),
                  bit(PowerUp::Magnet));
    course.fly_to(2000.0);
    REQUIRE(course.power_ups_taken() > 0);
    CHECK(course.state().acts(PowerUp::Shield));
    CHECK(course.state().acts(PowerUp::Magnet));
}

TEST_CASE("power-ups: the magnet takes the three lanes' coins, which fly to the plane") {
    constexpr auto kGrid = "+1.5  ..o .. ..o\n+1.0  ..o .. ..o";
    Course         plain(kGrid);
    plain.fly_to(1800.0);
    CHECK(plain.state().coins == 0);

    Course magnet(kGrid, rules_with(PowerUp::Magnet));
    magnet.fly_to(1800.0);
    CHECK(magnet.state().coins > 25);
    u32 attracted = 0;
    magnet.state().taken.for_each_recent(
        [&](const world::TakenCoins::Taking& taking) { attracted += taking.attracted ? 1 : 0; });
    CHECK(attracted == world::TakenCoins::kRecent);

    // In their own lane, the same coins as without it (drawn in from
    // further ahead).
    Course own("+1.5  .. ..o ..\n+1.0  .. ..o ..", rules_with(PowerUp::Magnet));
    Course without("+1.5  .. ..o ..\n+1.0  .. ..o ..");
    own.fly_to(1800.0);
    without.fly_to(1800.0);
    CHECK(own.state().coins > 12);
    CHECK(own.state().coins >= without.state().coins);
}

TEST_CASE("power-ups: the x2 doubles the score while it acts, never the coins") {
    constexpr auto kGrid = "+1.5  .. ..o ..\n+1.0  .. ..o ..";
    const f64      per   = rules::RulesSettings{}.points_per_metre;
    Course         doubled(kGrid, rules_with(PowerUp::Double));
    Course         plain(kGrid);
    doubled.fly_for(5.0);
    plain.fly_for(5.0);
    const rules::Score& score = doubled.state().score;
    CHECK(score.multiplier == 2.0f);
    CHECK(score.points() == doctest::Approx(score.distance * per * 2.0).epsilon(0.01));
    CHECK(doubled.state().coins == plain.state().coins);

    // Over: x1 again, the metres flown at x2 keep their points.
    doubled.fly_for(kRules.duration(PowerUp::Double));
    const f64 at_two = kRules.duration(PowerUp::Double) * kSteady.start_speed;
    CHECK(doubled.state().score.multiplier == 1.0f);
    CHECK(doubled.state().score.points() ==
          doctest::Approx((doubled.state().score.distance + at_two) * per).epsilon(0.01));
}

TEST_CASE("power-ups: the super-jump jumps higher and longer, onto a roof from the floor") {
    constexpr auto kFlat = "+1.5  .. .. ..o\n+1.0  .. .. ..o";
    // The simulation's jumps are boosted while it acts.
    const auto boost = [&](std::optional<PowerUp> start) {
        Course course(kFlat, rules_with(start));
        course.fly_for(0.5);
        return course.game().simulation().jump_boost();
    };
    CHECK(boost(std::nullopt) == sim::JumpBoost{});
    CHECK(boost(PowerUp::SuperJump) == kRules.super_jump);

    // The jump itself: its top and its time in the air.
    const auto measure = [&](std::optional<PowerUp> start) {
        Course course(kFlat, rules_with(start));
        course.fly_for(0.5);
        const f32 ride = course.plane().y;
        course.push(Command::Up);
        f32     top    = ride;
        Seconds in_air = 0.0;
        course.fly_to(course.plane().distance + 400.0, [&] {
            top = std::max(top, course.plane().y);
            in_air += course.plane().hop == sim::Hop::Air ? kStep : 0.0;
        });
        return std::pair{top - ride, in_air};
    };
    const auto plain = measure(std::nullopt);
    const auto super = measure(PowerUp::SuperJump);
    CHECK(plain.first == doctest::Approx(kSteady.lanes.jump_height).epsilon(0.02));
    CHECK(super.first == doctest::Approx(kSteady.lanes.jump_height * 1.6f).epsilon(0.02));
    CHECK(super.second == doctest::Approx(plain.second * 1.25).epsilon(0.05));

    // A roof's face (44 m) from the floor: some take-off clears it with
    // the super-jump and lands on the roof; none without.
    constexpr auto kRoof   = "+1.5  .. == ..\n+1.5  .. .. ..";
    const auto     on_roof = [&](std::optional<PowerUp> start) {
        for (i32 step = 4; step <= 26; ++step) {
            const f64 before = 10.0 * step;
            Course    course(kRoof, rules_with(start));
            course.fly_for(0.1);
            f64 face = 0.0;
            course.world().for_each_block([&](const world::Block& block) {
                for (usize row = 0;
                     face == 0.0 && block.segment != world::kNoSegment && row < block.row_count;
                     ++row) {
                    if (block.rows.at(row).at(1).surface == world::Surface::Roof) {
                        face = block.z(row);
                    }
                }
            });
            REQUIRE(face > 0.0);
            course.fly_to(face - before);
            course.push(Command::Up);
            bool rode = false; // on the roof (it ends soon after: the junction)
            course.fly_to(face + 300.0, [&] {
                rode = rode || course.plane().floor_y > kSteady.lanes.upper_height - 1.0f;
            });
            if (course.state().phase == rules::Phase::Flying && rode) {
                return true;
            }
        }
        return false;
    };
    CHECK(on_roof(PowerUp::SuperJump));
    CHECK_FALSE(on_roof(std::nullopt));
}

TEST_CASE("power-ups: the shield absorbs a bump: no slowdown, no jets") {
    const auto bump_wall = [](std::optional<PowerUp> start) {
        Course course("+1.5  .. .. .A\n+1.0  .. .. ..", rules_with(start));
        course.push(Command::Left);
        course.fly_for(0.5);
        course.push(Command::Left); // into the grid's wall
        course.fly_for(0.5);
        return std::pair{course.state(), course.played()};
    };
    const auto [plain, plain_time] = bump_wall(std::nullopt);
    CHECK(plain.bumps == 1);
    CHECK(plain.speed_scale < 1.0f);

    const auto [shielded, time] = bump_wall(PowerUp::Shield);
    CHECK(shielded.bumps == 0);
    CHECK(shielded.chase == rules::Chase::Absent);
    CHECK(shielded.speed_scale == 1.0f);
    CHECK_FALSE(shielded.acts(PowerUp::Shield)); // broken
    CHECK(shielded.shield_broke > 0.0);
    CHECK(shielded.shield_broke < time);
}

TEST_CASE("power-ups: the shield takes a crash: through it, untouchable a second, then over") {
    // A mast in the middle lane every loop (about 2.5 s apart), never jumped.
    Course course("+1.5  .. .A ..\n+1.0  .. .. ..", rules_with(PowerUp::Shield));
    course.start();
    while (course.state().shield_broke < 0.0 && course.played() < 10.0 &&
           course.state().phase == rules::Phase::Flying) {
        course.fly_for(0.05);
    }
    REQUIRE(course.state().shield_broke > 0.0);
    CHECK(course.state().untouchable_until ==
          doctest::Approx(course.state().shield_broke + kRules.shield_grace));
    CHECK_FALSE(course.state().acts(PowerUp::Shield));
    course.fly_for(0.9);
    CHECK(course.state().phase == rules::Phase::Flying); // through the mast
    CHECK(course.state().contacts > 0);
    // The next mast: a crash.
    course.fly_for(5.0);
    CHECK(course.state().phase != rules::Phase::Flying);
    CHECK(course.state().ending == rules::Ending::Crash);
}

TEST_CASE("power-ups: the same game played again takes the same ones, without allocating") {
    const auto play = [](usize* allocations) {
        const world::SegmentLibrary library = testing::game_library();
        world::World                world(library, testing::game_shapes().table, kSteady);
        rules::Game game(0x2a, kSteady, world, {.plane_box = testing::game_shapes().plane_box},
                         {.invincible = true});
        for (const sim::TimedCommand& command : {
                 sim::TimedCommand{.command = Command::Action, .time = 0.5},
                 sim::TimedCommand{.command = Command::Right, .time = 9.0},
                 sim::TimedCommand{.command = Command::Up, .time = 20.0},
                 sim::TimedCommand{.command = Command::Left, .time = 30.0},
                 sim::TimedCommand{.command = Command::Left, .time = 50.0},
                 sim::TimedCommand{.command = Command::Right, .time = 70.0},
             }) {
            REQUIRE(game.push(command));
        }
        const usize before = testing::allocation_count();
        for (int i = 0; i < 60 * 120; ++i) {
            game.step(kStep);
        }
        *allocations = testing::allocation_count() - before;
        std::vector<std::pair<world::PowerUpRef, PowerUp>> taken;
        game.state().taken_power_ups.for_each_recent(
            [&](const world::TakenPowerUps::Taking& taking) {
                taken.emplace_back(taking.power_up, taking.kind);
            });
        return std::tuple{game.state().power_ups, taken, game.state().score.points()};
    };
    usize      allocations = 0;
    const auto first       = play(&allocations);
    CHECK(allocations == 0);
    const auto again = play(&allocations);
    CHECK(std::get<0>(again) == std::get<0>(first));
    CHECK(std::get<1>(again) == std::get<1>(first));
    CHECK(std::get<2>(again) == std::get<2>(first));
}
