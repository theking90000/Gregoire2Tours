#include <g2t/core/fixed_step.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/world/world.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/world_data.hpp>

#include <algorithm>
#include <string>
#include <tuple>
#include <type_traits>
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
                                             world::PowerUps kinds, Seconds first = 0.0) {
    world::WorldSettings settings;
    settings.forced_segment    = library.find("course").value_or(0);
    settings.power_ups.first   = first;
    settings.power_ups.gap_min = 1.0;
    settings.power_ups.gap_max = 1.0;
    settings.power_ups.kinds   = kinds;
    return settings;
}

// One segment in a loop, a game in it.
class Course {
public:
    explicit Course(std::string grid, rules::RulesSettings rules = rules_with(),
                    world::PowerUps kinds = 0, Seconds first = 0.0)
        : library_(testing::test_library({{"course", std::move(grid)}})),
          world_(library_, testing::game_shapes().table, kSteady,
                 lit_often(library_, kinds, first)),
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
    // By the play time (the afterburner changes the speed).
    void fly_time(Seconds seconds) {
        start();
        const Seconds until = played() + seconds;
        while (played() < until - 1e-9 && game_.state().phase == rules::Phase::Flying) {
            game_.step(kStep);
        }
    }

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

TEST_CASE("power-ups: the x2 multiplies the score's base (C31: ×4 and ×2 give ×8)") {
    constexpr auto kGrid = "+1.5  .. ..o ..\n+1.0  .. ..o ..";
    Course         doubled(kGrid, rules_with(PowerUp::Double));
    doubled.game().set_score_base(4.0f);
    doubled.fly_for(5.0);
    CHECK(doubled.state().score.multiplier == 8.0f);
    doubled.fly_for(kRules.duration(PowerUp::Double));
    CHECK(doubled.state().score.multiplier == 4.0f);
}

TEST_CASE("power-ups: play_seed gives the waiting game the world of that seed (C31)") {
    Course course("+1.5  .. ..o ..\n+1.0  .. ..o ..");
    course.game().play_seed(0x5eed);
    CHECK(course.world().seed() == 0x5eed);
    CHECK(course.state().seed == 0x5eed);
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

// ------------------------------------------------------------ afterburner (T5)

namespace {

constexpr sim::FlightSettings kFlight = kSteady;

// Part of the rules' state, copied as a value (decision 9).
static_assert(std::is_trivially_copyable_v<world::SkyCoins>);
static_assert(std::is_trivially_copyable_v<rules::GameState>);

[[nodiscard]] u32 sky_taken(const rules::GameState& state) {
    u32 taken = 0;
    for (u32 i = 0; i < state.sky_coins.count(); ++i) {
        taken += state.sky_coins.taken(i) ? 1 : 0;
    }
    return taken;
}

} // namespace

TEST_CASE("power-ups: the afterburner climbs over everything, flies by itself, comes back down") {
    Course course("+1.5  .. .. ..\n+1.0  .. .. ..", rules_with(PowerUp::Afterburner));
    course.start();
    CHECK(course.plane().soar == sim::Soar::Rise);
    course.fly_time(static_cast<Seconds>(kFlight.soar_rise_time) + 0.1);
    CHECK(course.plane().soar == sim::Soar::Cruise);
    CHECK(course.plane().y == doctest::Approx(kFlight.soar_height));
    // Up there, a jump or a duck does nothing; a lane change, as usual.
    course.push(Command::Up);
    course.fly_time(0.2);
    CHECK(course.plane().y == doctest::Approx(kFlight.soar_height));
    course.push(Command::Down);
    course.fly_time(0.2);
    CHECK(course.plane().y == doctest::Approx(kFlight.soar_height));
    course.push(Command::Left);
    course.fly_time(0.5);
    CHECK(course.plane().lane == 0);
    // Its time over, back down to the riding height, riding again.
    course.fly_time(kRules.duration(PowerUp::Afterburner));
    CHECK_FALSE(course.state().acts(PowerUp::Afterburner));
    course.fly_time(static_cast<Seconds>(kFlight.soar_fall_time) + 0.1);
    CHECK(course.plane().soar == sim::Soar::None);
    CHECK(course.plane().y == doctest::Approx(kFlight.lanes.ground_height));
    CHECK(course.state().phase == rules::Phase::Flying);
}

TEST_CASE("power-ups: the afterburner flies faster up there, eased in and out") {
    Course course("+1.5  .. .. ..\n+1.0  .. .. ..", rules_with(PowerUp::Afterburner));
    course.start();
    const f32 usual = kFlight.start_speed;
    // Climbing: faster and faster, never a jump.
    f32 last = course.plane().speed;
    while (course.plane().soar == sim::Soar::Rise) {
        course.fly_time(kStep);
        CHECK(course.plane().speed >= last - 1e-3f);
        CHECK(course.plane().speed - last < usual * 0.1f);
        last = course.plane().speed;
    }
    // Up there, the boost.
    course.fly_time(0.5);
    CHECK(course.plane().speed == doctest::Approx(usual * kRules.soar_speed));
    // Coming down: slower and slower, back to its speed once riding. The
    // coins up there end about where it starts down.
    while (course.plane().soar != sim::Soar::Fall) {
        course.fly_time(kStep);
    }
    const world::SkyCoins& sky    = course.state().sky_coins;
    const f64              last_z = sky.z(sky.count() - 1);
    CHECK(last_z <= course.plane().distance);
    CHECK(last_z > course.plane().distance - (3.0 * kRules.sky_coin_spacing));
    last = course.plane().speed;
    while (course.plane().soar == sim::Soar::Fall) {
        course.fly_time(kStep);
        CHECK(course.plane().speed <= last + 1e-3f);
        last = course.plane().speed;
    }
    course.fly_time(0.1);
    CHECK(course.plane().speed == doctest::Approx(usual));
}

TEST_CASE(
    "power-ups: under the afterburner, the plane is untouchable, and lands through anything") {
    // A mast in the middle lane every loop: without it, a crash.
    constexpr auto kGrid = "+1.5  .. .A ..\n+1.0  .. .. ..";
    Course         plain(kGrid);
    plain.fly_time(10.0);
    CHECK(plain.state().phase != rules::Phase::Flying);

    Course        soaring(kGrid, rules_with(PowerUp::Afterburner));
    const Seconds up   = kRules.duration(PowerUp::Afterburner);
    const auto    down = static_cast<Seconds>(kFlight.soar_fall_time);
    soaring.fly_time(up + down);
    CHECK(soaring.state().phase == rules::Phase::Flying);
    // Landed: untouchable for the landing grace, through what it landed in.
    CHECK(soaring.state().untouchable_until >= soaring.played());
    CHECK(soaring.state().untouchable_until ==
          doctest::Approx(up + down + kRules.landing_grace).epsilon(0.02));
    soaring.fly_time(kRules.landing_grace - 0.1);
    CHECK(soaring.state().phase == rules::Phase::Flying);
    CHECK(soaring.state().bumps == 0);
    // Then the masts count again.
    soaring.fly_time(10.0);
    CHECK(soaring.state().phase != rules::Phase::Flying);
}

TEST_CASE("power-ups: coins wait up there, in lines along the lanes, and are taken") {
    Course course("+1.5  .. .. ..\n+1.0  .. .. ..", rules_with(PowerUp::Afterburner));
    course.start();
    const world::SkyCoins& sky = course.state().sky_coins;
    REQUIRE(sky.count() > 10);
    for (u32 i = 0; i < sky.count(); ++i) {
        const Vec3d at = sky.centre(i);
        CHECK(at.y == doctest::Approx(kFlight.soar_height));
        CHECK(sky.lane(i) >= 0);
        CHECK(sky.lane(i) <= 2);
        if (i % world::SkyCoins::kRun != 0) {
            CHECK(sky.lane(i) == sky.lane(i - 1)); // a run in one lane
        } else if (i > 0) {
            CHECK(std::abs(sky.lane(i) - sky.lane(i - 1)) == 1); // the next beside it
        }
    }
    // Following the lines takes them all.
    i32 lane = course.plane().lane;
    course.fly_to(sky.z(sky.count() - 1) + 50.0, [&] {
        // A player's glance: 0.15 s ahead, at its speed.
        const f64 ahead = course.plane().distance + (course.plane().speed * 0.15);
        for (u32 i = 0; i < sky.count(); ++i) {
            if (sky.z(i) > course.plane().distance && sky.z(i) < ahead && sky.lane(i) != lane) {
                course.push(sky.lane(i) < lane ? Command::Left : Command::Right);
                lane = sky.lane(i);
                break;
            }
        }
    });
    CHECK(sky_taken(course.state()) == sky.count());
    CHECK(course.state().coins == sky.count());
}

TEST_CASE("power-ups: up there, the afterburner takes the coins up there only, never the coins "
          "or the power-ups of its lane on the ground (T6)") {
    // Coins in every lane, a x2 lit every loop in the middle one, where the
    // plane flies: 250 m under it while it soars.
    constexpr auto kGrid = "+1.0  ..o ..o ..o\n+1.5  ..o ..o ..o\n+1.0  ..o ..* ..o";
    const auto     soar  = [&](world::PowerUps start) {
        rules::RulesSettings rules = rules_with();
        rules.power_ups.start      = start;
        Course course(kGrid, rules, bit(PowerUp::Double));
        course.start();
        for (int i = 0; i < 600 && course.plane().soar != sim::Soar::Cruise; ++i) {
            course.fly_time(kStep);
        }
        REQUIRE(course.plane().soar == sim::Soar::Cruise);
        const u32 coins = course.state().coins;
        const u32 sky   = sky_taken(course.state());
        const u32 taken = course.power_ups_taken();
        const f64 from  = course.plane().distance;
        for (int i = 0; i < 1200 && course.plane().soar == sim::Soar::Cruise; ++i) {
            course.fly_time(kStep);
        }
        REQUIRE(course.plane().soar == sim::Soar::Fall);
        // Several loops passed under it: only the coins up there were taken.
        CHECK(course.plane().distance - from > 2000.0);
        CHECK(sky_taken(course.state()) > sky);
        CHECK(course.state().coins - coins == sky_taken(course.state()) - sky);
        CHECK(course.power_ups_taken() == taken);
        CHECK_FALSE(course.state().acts(PowerUp::Double));
        // Down, then back on the ground: the ground's coins and power-ups
        // again.
        const u32 up = course.state().coins;
        course.fly_time(static_cast<Seconds>(kFlight.soar_fall_time) + 4.0);
        CHECK(course.plane().soar == sim::Soar::None);
        CHECK(course.state().coins > up + 5);
        CHECK(course.power_ups_taken() > taken);
        CHECK(course.state().acts(PowerUp::Double));
    };
    soar(bit(PowerUp::Afterburner));
    // The magnet's volume as well.
    soar(bit(PowerUp::Afterburner) | bit(PowerUp::Magnet));
}

TEST_CASE("power-ups: the afterburner makes the jets fall back, and wipes the bump window") {
    // An afterburner in the right lane, lit from 1.5 s; a bump into the
    // right wall first.
    Course course("+1.5  .. .. ..*\n+1.0  .. .. ..", rules_with(),
                  world::power_up_bit(PowerUp::Afterburner), 1.5);
    course.push(Command::Right);
    course.fly_time(0.3);
    course.push(Command::Right); // the wall
    course.fly_time(0.3);
    REQUIRE(course.state().bumps == 1);
    while (!course.state().acts(PowerUp::Afterburner) && course.played() < 8.0) {
        course.fly_time(0.05);
    }
    REQUIRE(course.state().acts(PowerUp::Afterburner));
    course.fly_time(0.1);
    CHECK(course.state().chase == rules::Chase::Leaving);
    // Another bump (the wall, up there too): never the second one.
    course.push(Command::Left);
    course.fly_time(0.3);
    course.push(Command::Left);
    course.fly_time(0.3);
    course.push(Command::Left);
    course.fly_time(0.3);
    CHECK(course.state().phase == rules::Phase::Flying);
}

TEST_CASE("power-ups: the afterburner taken again while it acts: its full time, more coins") {
    // Taken at the start (--bonus), then again from the place in its lane
    // as it climbs past it. Up there, it reaches no power-up on the ground
    // (T6): only near the surface, in the first instants of its climb; here
    // its reach goes down to the ground, to take one again for sure.
    rules::RulesSettings rules = rules_with(PowerUp::Afterburner);
    rules.power_ups.soar_reach = rules::CoinRules::kCoinsBelowAny;
    Course course("+0.6  .. ..* ..\n+0.6  .. .. ..", rules,
                  world::power_up_bit(PowerUp::Afterburner));
    course.start();
    const u32 first = course.state().sky_coins.count();
    Seconds   left  = 0.0;
    course.fly_to(2000.0, [&] {
        if (course.power_ups_taken() > 0 && left == 0.0) {
            left = course.left(PowerUp::Afterburner);
        }
    });
    REQUIRE(course.power_ups_taken() > 0);
    CHECK(left == kRules.duration(PowerUp::Afterburner));
    CHECK(course.state().sky_coins.count() > first);
}

TEST_CASE("power-ups: an afterburner game played again is the same game, without allocating") {
    const auto play = [](usize* allocations) {
        Course course("+1.5  .. .A ..\n+1.0  .. .. ..o", rules_with(PowerUp::Afterburner));
        course.start();
        const usize before = testing::allocation_count();
        course.push(Command::Right);
        course.fly_time(3.0);
        course.push(Command::Left);
        course.fly_time(6.0);
        *allocations = testing::allocation_count() - before;
        return std::tuple{course.state().coins, sky_taken(course.state()), course.plane().distance,
                          course.state().phase};
    };
    usize      allocations = 0;
    const auto first       = play(&allocations);
    CHECK(allocations == 0);
    CHECK(std::get<1>(first) > 0);
    CHECK(play(&allocations) == first);
}

TEST_CASE(
    "power-ups: three times as fast, the world is laid out ahead in time, without allocating") {
    const world::SegmentLibrary library = testing::game_library();
    world::World                world(library, testing::game_shapes().table, kSteady);
    rules::Game game(0x2a, kSteady, world, {.plane_box = testing::game_shapes().plane_box},
                     rules_with(PowerUp::Afterburner));
    REQUIRE(game.push({.command = Command::Action, .time = 0.0}));
    game.step(kStep);
    const auto& plane = game.simulation().current().flight;
    REQUIRE(plane.soar == sim::Soar::Rise);
    constexpr f64 kSeen  = 1200.0; // world::Ambiance::fog_end: how far it is drawn
    const usize   before = testing::allocation_count();
    f64           top    = 0.0;
    for (int i = 0; i < 60 * 16; ++i) {
        game.step(kStep);
        const f64 at  = plane.distance;
        f64       end = 0.0;
        world.for_each_block([&](const world::Block& block) { end = std::max(end, block.end); });
        CHECK(world.block_at(at) != nullptr);
        CHECK(end >= at + kSeen); // never laid out in view
        top = std::max(top, static_cast<f64>(plane.speed));
    }
    CHECK(testing::allocation_count() == before);
    CHECK(top == doctest::Approx(kSteady.start_speed * kRules.soar_speed));
    CHECK(plane.soar == sim::Soar::None);
    // The world's plan runs ahead of the play time by what the boost added
    // (decision 23: the progression follows the distance).
    const world::Block* here = world.block_at(plane.distance);
    REQUIRE(here != nullptr);
    // About 22 s ahead at level one (12 s including the climb).
    const Seconds ahead = here->time - game.simulation().current().play_time;
    CHECK(ahead > 17.0);
    CHECK(ahead < 27.0);
}

TEST_CASE("power-ups: at every level, the afterburner's coins fit up there, at the top speed "
          "(the shop, C15)") {
    // The levels the shop will sell (2 to 6) last longer: the lines up
    // there must still cover the flight, within world::SkyCoins::kMax.
    constexpr sim::FlightSettings kTop{.start_speed = 275.0f, .top_speed = 275.0f};
    const world::SegmentLibrary   library =
        testing::test_library({{"course", "+1.0  .. .. ..\n+1.0  .. .. .."}});
    world::WorldSettings settings;
    settings.forced_segment = library.find("course").value_or(0);
    for (u32 level = 1; level <= rules::kPowerUpLevels; ++level) {
        CAPTURE(level);
        world::World         world(library, testing::game_shapes().table, kTop, settings);
        rules::RulesSettings rules = rules_with(PowerUp::Afterburner);
        rules.power_ups.levels.at(static_cast<usize>(PowerUp::Afterburner)) = level;
        rules::Game game(3, kTop, world, {.plane_box = testing::game_shapes().plane_box}, rules);
        REQUIRE(game.push({.command = Command::Action, .time = 0.0}));
        game.step(kStep);
        const world::SkyCoins& sky   = game.state().sky_coins;
        const sim::Flight&     plane = game.simulation().current().flight;
        CHECK(sky.count() < world::SkyCoins::kMax);
        for (int i = 0; i < 60 * 45 && plane.soar != sim::Soar::Fall; ++i) {
            game.step(kStep);
        }
        REQUIRE(plane.soar == sim::Soar::Fall);
        // The last line ends where the plane starts down, give or take a
        // run's gap.
        const f64 last = sky.z(sky.count() - 1);
        const f64 gap  = static_cast<f64>(kRules.sky_coin_spacing) * (world::SkyCoins::kGap + 1);
        CHECK(last > plane.distance - gap);
        CHECK(last < plane.distance + gap);
    }
}

TEST_CASE("power-ups: with the magnet, the afterburner takes the coins up there in every lane, "
          "never those of the ground, without allocating (T7)") {
    // Coins in every lane, a x2 lit every loop in the middle one, where the
    // plane flies and stays: the magnet brings it the lines of the lanes
    // beside it (the user's wish of 2026-12-14), the ground stays out of
    // reach.
    rules::RulesSettings rules = rules_with();
    rules.power_ups.start      = bit(PowerUp::Afterburner) | bit(PowerUp::Magnet);
    Course course("+1.0  ..o ..o ..o\n+1.5  ..o ..o ..o\n+1.0  ..o ..* ..o", rules,
                  bit(PowerUp::Double));
    course.start();
    for (int i = 0; i < 600 && course.plane().soar != sim::Soar::Cruise; ++i) {
        course.fly_time(kStep);
    }
    REQUIRE(course.plane().soar == sim::Soar::Cruise);
    const i32   lane   = course.plane().lane;
    const u32   coins  = course.state().coins;
    const u32   sky    = sky_taken(course.state());
    const u32   taken  = course.power_ups_taken();
    const usize before = testing::allocation_count();
    for (int i = 0; i < 1200 && course.plane().soar == sim::Soar::Cruise; ++i) {
        course.fly_time(kStep);
    }
    CHECK(testing::allocation_count() == before);
    REQUIRE(course.plane().soar == sim::Soar::Fall);
    // Every coin up there passed is taken, those of the other lanes too,
    // flying in.
    const world::SkyCoins& up     = course.state().sky_coins;
    u32                    beside = 0;
    for (u32 i = 0; i < up.count(); ++i) {
        if (up.z(i) < course.plane().distance - 100.0) {
            CHECK(up.taken(i));
            beside += up.lane(i) != lane ? 1 : 0;
        }
    }
    CHECK(beside > 5);
    bool attracted = false;
    up.for_each_recent(
        [&](const world::SkyCoins::Taking& taking) { attracted = attracted || taking.attracted; });
    CHECK(attracted);
    // Only those: none of the ground, no power-up.
    CHECK(course.state().coins - coins == sky_taken(course.state()) - sky);
    CHECK(course.power_ups_taken() == taken);
}

TEST_CASE(
    "power-ups: levels change each bonus independently, including simultaneous timers (C43)") {
    constexpr std::array<Seconds, 5> kBases{12, 20, 20, 20, 30};
    for (usize i = 0; i < world::kPowerUpCount; ++i) {
        const auto power = static_cast<PowerUp>(i);
        CHECK(kRules.duration(power) == kBases.at(i));
        for (u32 level = 1; level <= rules::kPowerUpLevels; ++level) {
            const u32 gain = power == PowerUp::Afterburner ? 2 : level;
            CHECK(kRules.duration(power, level) == kBases.at(i) + gain * (level - 1));
        }
    }
    auto rules            = rules_with();
    rules.power_ups.start = bit(PowerUp::Magnet) | bit(PowerUp::Double);
    Course course("+1.5  .. .. ..\n+1.0  .. .. ..", rules);
    course.game().set_power_up_levels({1, 3, 6, 2, 4});
    course.fly_time(27);
    CHECK_FALSE(course.state().acts(PowerUp::Magnet));
    CHECK(course.left(PowerUp::Double) == doctest::Approx(23).epsilon(0.001));
    CHECK(course.state().score.multiplier == 2);
}

TEST_CASE("power-ups: a level 6 burn keeps supplying coins while accelerating and lands (C45)") {
    const auto library = testing::test_library({{"course", "+1.0  .. .. ..\n+1.0  .. .. .."}});
    world::WorldSettings settings;
    settings.forced_segment = library.find("course").value_or(0);
    const sim::FlightSettings flight{};
    world::World              world(library, testing::game_shapes().table, flight, settings);
    auto                      rules = rules_with(PowerUp::Afterburner);
    rules.power_ups.levels.front()  = 6;
    rules::Game game(3, flight, world, {.plane_box = testing::game_shapes().plane_box}, rules, 0,
                     240);
    REQUIRE(game.push({.command = Command::Action, .time = 0}));
    game.step(kStep);
    const auto& plane  = game.simulation().current().flight;
    const auto& sky    = game.state().sky_coins;
    const usize before = testing::allocation_count();
    for (int i = 0; i < 60 * 23 && plane.soar != sim::Soar::Fall; ++i) {
        game.step(kStep);
    }
    CHECK(testing::allocation_count() == before);
    REQUIRE(plane.soar == sim::Soar::Fall);
    CHECK(game.simulation().current().play_time == doctest::Approx(22).epsilon(0.001));
    REQUIRE(sky.count() > 128);
    CHECK(sky.count() < world::SkyCoins::kMax);
    CHECK(std::abs(sky.z(sky.count() - 1) - plane.distance) <
          (world::SkyCoins::kGap + 1) * kRules.sky_coin_spacing);
    for (int i = 0; i < 120; ++i) {
        game.step(kStep);
    }
    CHECK(plane.soar == sim::Soar::None);
    CHECK(game.state().phase == rules::Phase::Flying);
    REQUIRE(game.push({.command = Command::Left, .time = game.state().time}));
    for (int i = 0; i < 30; ++i) {
        game.step(kStep);
    }
    CHECK(plane.lane == 0);
}
