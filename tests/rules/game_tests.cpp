#include <g2t/anim/interpolate.hpp>
#include <g2t/core/fixed_step.hpp>
#include <g2t/core/random.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/sim/collision.hpp>

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
#include <span>
#include <utility>
#include <vector>

using namespace g2t;
using rules::Ending;
using rules::Phase;
using sim::Command;

namespace {

// A steady 200 m/s, so that distances and times are easy to place.
constexpr sim::FlightSettings    kSteady{.start_speed = 200.0f, .top_speed = 200.0f};
constexpr sim::CollisionSettings kCollision{};
constexpr f64                    kFront = kCollision.plane_box.max.z;

constexpr Box kBlock{.min = {-11.0f, 0.0f, -9.0f}, .max = {11.0f, 44.0f, 9.0f}};
constexpr Box kLow{.min = {-8.0f, 0.0f, -7.0f}, .max = {8.0f, 17.0f, 7.0f}};
constexpr Box kLongLow{.min = {-11.0f, 0.0f, -60.0f}, .max = {11.0f, 17.0f, 60.0f}};
constexpr Box kBalloon{.min = {-4.35f, 0.0f, -4.35f}, .max = {4.35f, 15.9f, 4.35f}};

// Obstacles placed by hand along lanes.
class Course final : public sim::Obstacles {
public:
    sim::ShapeTable            shapes;
    std::vector<sim::Obstacle> all;

    void place(const Box& box, i32 lane, f64 z, f64 y = 0.0) {
        const auto shape =
            shapes
                .add(asset_id("test"), static_cast<u32>(all.size()), std::span<const Box>{&box, 1})
                .value_or(0);
        const f64 x = sim::lane_x(lane);
        all.push_back({
            .id       = sim::ObstacleId{static_cast<u32>(all.size() + 1)},
            .shape    = shape,
            .position = {x, y, z},
            .turn     = sim::QuarterTurn::None,
            .velocity = {},
            .epoch    = 0.0,
            .lanes =
                sim::lane_mask(static_cast<f32>(x) + box.min.x, static_cast<f32>(x) + box.max.x),
        });
    }

    [[nodiscard]] usize gather(f64 from, f64 to, Seconds /*time*/,
                               std::span<sim::Obstacle> out) const noexcept override {
        usize count = 0;
        for (const sim::Obstacle& obstacle : all) {
            if (obstacle.position.z > from - 80.0 && obstacle.position.z < to + 80.0 &&
                count < out.size()) {
                out[count++] = obstacle;
            }
        }
        return count;
    }
};

// The flight's rules start at once, without the take-off (C13 T3), unless
// `takeoff` is given.
[[nodiscard]] rules::Game make_game(const Course& course, rules::RulesSettings settings = {},
                                    f64 start = 0.0, Seconds takeoff = 0.0) {
    settings.takeoff_time = takeoff;
    return rules::Game(
        7, kSteady, {.ground = &sim::kFlatGround, .obstacles = &course, .shapes = &course.shapes},
        kCollision, settings, start);
}

// Pushes `commands` and steps `seconds`.
void play(rules::Game& game, std::initializer_list<sim::TimedCommand> commands, Seconds seconds) {
    struct Supply final : rules::CarpetSupply {
        bool take_carpet() override { return true; }
    } supply;
    for (const sim::TimedCommand& command : commands) {
        REQUIRE(game.push(command));
    }
    const auto steps = static_cast<int>(std::lround(seconds / kStep));
    for (int i = 0; i < steps; ++i) {
        game.step(kStep, &supply);
    }
}

// The take-off (C13 T3): its steps, from the command's.
[[nodiscard]] int takeoff_steps() {
    return static_cast<int>(std::lround(rules::RulesSettings{}.takeoff_time / kStep));
}

// Steps until the plane's centre is `distance` metres along.
void reach(rules::Game& game, f64 distance) {
    for (int i = 0; i < 6000 && game.simulation().current().flight.distance < distance; ++i) {
        game.step(kStep);
    }
}

// When the plane's nose, started at once at 200 m/s, reaches the front of
// an obstacle whose front face is at `face`.
[[nodiscard]] Seconds contact_time(f64 face) {
    return (face - kFront) / 200.0;
}

} // namespace

TEST_CASE("rules: ready until the first command, which starts the game") {
    const Course course;
    rules::Game  game = make_game(course);
    play(game, {{.command = Command::Pause, .time = 0.1}}, 1.0);
    CHECK(game.state().phase == Phase::Ready);
    CHECK(game.simulation().current().flight.distance == 0.0); // waiting, still

    play(game, {{.command = Command::Left, .time = game.state().time}}, 1.0);
    CHECK(game.state().phase == Phase::Flying);
    CHECK(game.simulation().current().flight.lane == 0); // the first move also moves
    CHECK(game.simulation().current().flight.distance == doctest::Approx(200.0).epsilon(0.02));
    CHECK(game.state().score.distance == game.simulation().current().flight.distance);
}

TEST_CASE("rules: the take-off, a fixed time, then the flight (C13 T3)") {
    const Course course;
    rules::Game  game = make_game(course, {}, 1000.0, rules::RulesSettings{}.takeoff_time);
    CHECK(rules::RulesSettings{}.takeoff_time == doctest::Approx(1.2));
    play(game, {{.command = Command::Action, .time = 0.0}}, kStep);
    CHECK(game.state().phase == Phase::TakingOff);
    CHECK(game.state().phase_time == kStep); // the command's step is its first
    CHECK_FALSE(game.paused());

    // The simulation waits: the flight, its speed curve and the score start
    // as the take-off ends, at the world's start.
    const u64 tick = game.simulation().current().tick;
    for (int i = 2; i < takeoff_steps(); ++i) {
        game.step(kStep);
        REQUIRE(game.state().phase == Phase::TakingOff);
    }
    CHECK(game.state().phase_time == doctest::Approx(1.2 - kStep));
    CHECK(game.simulation().current().tick == tick);
    CHECK(game.state().score.distance == 0.0);
    CHECK(game.state().chase == rules::Chase::Absent);
    game.step(kStep);
    CHECK(game.state().phase == Phase::Flying);
    CHECK(game.state().phase_time == 0.0);
    CHECK(game.simulation().current().flight.distance == 1000.0);
    CHECK(game.simulation().current().play_time == 0.0);
    CHECK(game.blend_alpha(0.5f) == 0.5f);

    // The player has the plane: a move moves.
    play(game, {{.command = Command::Left, .time = game.state().time}}, 1.0);
    CHECK(game.simulation().current().flight.lane == 0);
    CHECK(game.simulation().current().flight.distance == doctest::Approx(1200.0).epsilon(0.02));
    CHECK(game.state().score.distance == doctest::Approx(200.0).epsilon(0.02));
}

TEST_CASE("rules: orders during the take-off are ignored (C13 decision 2)") {
    const Course course;
    rules::Game  game = make_game(course, {}, 0.0, 1.5);
    // A move starts the take-off too, without moving.
    play(game,
         {
             {.command = Command::Left, .time = 0.0},
             {.command = Command::Up, .time = 0.5},
             {.command = Command::Action, .time = 1.0},
             {.command = Command::Right, .time = 1.4},
         },
         1.5);
    CHECK(game.state().phase == Phase::Flying);
    const sim::State& state = game.simulation().current();
    CHECK(state.command_count == 0);
    CHECK(state.flight.lane == 1);
    CHECK(state.flight.hop == sim::Hop::None);
}

TEST_CASE("rules: a pause during the take-off stops it there (C13 choice 22)") {
    const Course course;
    rules::Game  game = make_game(course, {}, 0.0, 1.5);
    play(game,
         {
             {.command = Command::Action, .time = 0.0},
             {.command = Command::Pause, .time = 0.5},
         },
         2.0);
    CHECK(game.state().phase == Phase::TakingOff);
    CHECK(game.paused());
    CHECK(game.state().phase_time == doctest::Approx(0.5).epsilon(0.05));
    // A move does not resume (it is ignored); Resume does.
    play(game, {{.command = Command::Left, .time = game.state().time}}, 0.5);
    CHECK(game.paused());
    play(game, {{.command = Command::Resume, .time = game.state().time}}, 0.9);
    CHECK(game.state().phase == Phase::TakingOff);
    CHECK_FALSE(game.paused());
    play(game, {}, 0.2);
    CHECK(game.state().phase == Phase::Flying);
    CHECK(game.simulation().current().flight.lane == 1);
}

TEST_CASE("rules: each new game takes off again, the same for the same commands") {
    Course course;
    course.place(kBlock, 1, 300.0);
    const auto run = [&] {
        rules::Game game = make_game(course, {}, 0.0, 1.5);
        play(game, {{.command = Command::Action, .time = 0.0}}, 5.5);
        REQUIRE(game.state().phase == Phase::Over);
        // « Rejouer »: two Actions at once (app::GameFlow), a new game that
        // takes off at once.
        play(game,
             {
                 {.command = Command::Action, .time = game.state().time},
                 {.command = Command::Action, .time = game.state().time},
             },
             kStep);
        CHECK(game.state().game == 1);
        CHECK(game.state().phase == Phase::TakingOff);
        play(game, {}, 1.5);
        CHECK(game.state().phase == Phase::Flying);
        play(game, {{.command = Command::Right, .time = game.state().time}}, 0.5);
        return game.simulation().current().flight;
    };
    const sim::Flight a = run();
    const sim::Flight b = run();
    CHECK(a.lane == 2);
    CHECK(a.distance == b.distance);
    CHECK(a.x == b.x);
}

TEST_CASE("rules: Abandon gives the game up from any phase, paused or not (C13 T5)") {
    Course course;
    course.place(kBlock, 1, 300.0);

    SUBCASE("a game still waiting has nothing to give up") {
        rules::Game game = make_game(course, {}, 0.0, 1.5);
        play(game, {{.command = Command::Abandon, .time = 0.0}}, 0.5);
        CHECK(game.state().phase == Phase::Ready);
        CHECK(game.state().game == 0);
    }
    SUBCASE("paused in the take-off: « Menu », a new game waits") {
        rules::Game game = make_game(course, {}, 0.0, 1.5);
        play(game,
             {
                 {.command = Command::Action, .time = 0.0},
                 {.command = Command::Pause, .time = 0.5},
             },
             1.0);
        REQUIRE(game.paused());
        play(game, {{.command = Command::Abandon, .time = game.state().time}}, kStep);
        CHECK(game.state().phase == Phase::Ready);
        CHECK(game.state().game == 1);
        CHECK_FALSE(game.paused());
        CHECK(game.state().phase_time == 0.0);
    }
    SUBCASE("paused in flight: « Rejouer », a new game takes off at once") {
        rules::Game game = make_game(course, {}, 0.0, 1.5);
        play(game,
             {
                 {.command = Command::Action, .time = 0.0},
                 {.command = Command::Pause, .time = 1.7},
             },
             2.0);
        REQUIRE(game.state().phase == Phase::Flying);
        REQUIRE(game.paused());
        const u64 first_seed = game.state().seed;
        play(game,
             {
                 {.command = Command::Abandon, .time = game.state().time},
                 {.command = Command::Action, .time = game.state().time},
             },
             kStep);
        CHECK(game.state().phase == Phase::TakingOff);
        CHECK(game.state().game == 1);
        CHECK(game.state().seed != first_seed);
        CHECK_FALSE(game.paused());
        CHECK(game.state().score.distance == 0.0);
        CHECK(game.simulation().current().flight.distance == 0.0);
    }
    SUBCASE("during the crash and at the end, guard or not") {
        rules::Game game = make_game(course);
        play(game, {{.command = Command::Action, .time = 0.0}}, 2.0);
        REQUIRE(game.state().phase == Phase::Crashing);
        play(game, {{.command = Command::Abandon, .time = game.state().time}}, kStep);
        CHECK(game.state().phase == Phase::Ready);
        CHECK(game.state().ending == Ending::None);
        CHECK(game.state().chase == rules::Chase::Absent);

        play(game, {{.command = Command::Action, .time = game.state().time}}, 3.4);
        REQUIRE(game.state().phase == Phase::Over);
        play(game, {{.command = Command::Abandon, .time = game.state().time}}, kStep);
        CHECK(game.state().phase == Phase::Ready);
        CHECK(game.state().game == 2);
    }
}

TEST_CASE("rules: a game abandoned then replayed is the same for the same commands") {
    Course course;
    course.place(kBlock, 1, 300.0);
    const auto run = [&] {
        rules::Game game = make_game(course, {}, 0.0, 1.5);
        play(game,
             {
                 {.command = Command::Action, .time = 0.0},
                 {.command = Command::Left, .time = 1.6},
                 {.command = Command::Abandon, .time = 1.8},
                 {.command = Command::Action, .time = 1.8},
                 {.command = Command::Right, .time = 3.5},
             },
             4.0);
        return game.simulation().current().flight;
    };
    const sim::Flight a = run();
    const sim::Flight b = run();
    CHECK(a.lane == 2);
    CHECK(a.distance == b.distance);
    CHECK(a.x == b.x);
}

TEST_CASE("rules: a crash, its animation, the end, and a new game") {
    Course course;
    course.place(kBlock, 1, 300.0);
    rules::Game game = make_game(course);
    play(game, {{.command = Command::Action, .time = 0.0}}, 2.0);
    CHECK(game.state().phase == Phase::Crashing);
    CHECK(game.state().ending == Ending::Crash);
    CHECK(game.state().score.distance == doctest::Approx(300.0 - 9.0 - kFront).epsilon(1e-4));
    CHECK(game.state().score.points() == doctest::Approx(game.state().score.distance * 0.1));

    while (game.state().phase == Phase::Crashing) {
        game.step(kStep);
    }
    CHECK(game.state().phase == Phase::Over);
    // Too soon after the end: a panicked tap does nothing.
    play(game, {{.command = Command::Action, .time = game.state().time}}, 0.1);
    CHECK(game.state().phase == Phase::Over);
    const u64 first_seed = game.state().seed;
    play(game, {{.command = Command::Action, .time = game.state().time + 0.5}}, 0.6);
    CHECK(game.state().phase == Phase::Ready);
    CHECK(game.state().game == 1);
    CHECK(game.state().seed != first_seed);
    CHECK(game.simulation().current().flight.distance == 0.0);
    CHECK(game.state().score.distance == 0.0);
}

TEST_CASE("rules: with no order, a front contact is a crash after the grace time") {
    Course course;
    course.place(kBlock, 1, 300.0);
    rules::Game game = make_game(course);
    REQUIRE(game.push({.command = Command::Action, .time = 0.0}));
    u64 held_at = 0;
    while (game.state().phase == Phase::Flying || game.state().phase == Phase::Ready) {
        game.step(kStep);
        if (held_at == 0 && game.simulation().current().flight.held) {
            held_at = game.state().tick;
        }
        REQUIRE(game.state().tick < 1000);
    }
    const auto grace = static_cast<u64>(std::lround(rules::RulesSettings{}.grace_time / kStep));
    CHECK(game.state().tick - held_at == grace - 1); // the contact's step is the first held
}

TEST_CASE("rules: two late orders forgiven within the bump window end the game") {
    // Each forgiven contact is a light bump (C25, decision 22).
    Course course;
    course.place(kLow, 1, 300.0);
    course.place(kLow, 1, 1100.0);
    rules::Game game = make_game(course);
    play(game, {{.command = Command::Action, .time = 0.0}}, 0.0);
    for (const f64 face : {300.0 + kLow.min.z, 1100.0 + kLow.min.z}) {
        // 2 m before the nose touches (10 ms), the jump 40 ms after.
        reach(game, face - kFront - 2.0);
        play(game, {{.command = Command::Up, .time = game.state().time + 0.05}}, 1.5);
    }
    CHECK(game.state().forgiven == 2);
    CHECK(game.state().phase != Phase::Flying);
    CHECK(game.state().ending == Ending::Bumps);
}

TEST_CASE("carpet: the shield goes first, each rescue crosses the obstacle and buys a second") {
    Course course;
    for (const f64 z : {300.0, 390.0, 730.0, 1060.0}) {
        course.place(kBlock, 1, z);
    }
    for (const bool shield : {false, true}) {
        for (const bool carpet : {false, true}) {
            CAPTURE(shield);
            CAPTURE(carpet);
            auto game = make_game(course);
            play(game, {{.command = Command::Action}}, kStep);
            if (shield) {
                game.activate(world::PowerUp::Shield);
            }
            if (carpet) {
                REQUIRE(game.push({.command = Command::Carpet}));
            }
            play(game, {}, 2.4);
            const auto& state = game.state();
            if (!shield && !carpet) {
                CHECK(state.ending == Ending::Crash);
                CHECK(state.contacts == 1);
                continue;
            }
            REQUIRE(state.phase == Phase::Flying);
            CHECK(state.contacts == 2);
            CHECK(state.held_steps == 0);
            CHECK(state.forgiven == 0);
            CHECK((state.shield_broke > 0) == shield);
            CHECK((state.carpet.left > 0) == (shield && carpet));
            const Seconds rescue = shield ? state.shield_broke : state.carpet.broke;
            CHECK(state.untouchable_until == doctest::Approx(rescue + 1.0));

            play(game, {}, 2.0);
            CHECK((state.phase == Phase::Flying) == (shield && carpet));
            if (carpet) {
                CHECK(state.carpet.broke > state.shield_broke);
            }
            play(game, {}, 2.0);
            CHECK(state.ending == Ending::Crash);
        }
    }
}

TEST_CASE("carpet: a long obstacle stays passable even beyond the rescue grace") {
    Course course;
    course.place(kLongLow, 1, 300.0);
    rules::RulesSettings settings;
    settings.power_ups.shield_grace = 0.1;
    auto game                       = make_game(course, settings);
    play(game, {{.command = Command::Action}, {.command = Command::Carpet, .time = 1.0}}, 2.5);
    CHECK(game.state().carpet.broke > 1.0);
    CHECK(game.state().contacts == 1);
    CHECK(game.state().score.distance > 400);
}

TEST_CASE("carpet: a late jump still costs a bump, the next distinct bump breaks the carpet") {
    Course course;
    course.place(kLow, 1, 300.0);
    auto game = make_game(course);
    play(game,
         {{.command = Command::Action},
          {.command = Command::Carpet, .time = 0.1},
          {.command = Command::Up, .time = contact_time(300.0 + kLow.min.z) + 0.05}},
         1.6);
    REQUIRE(game.state().forgiven == 1);
    CHECK(game.state().speed_scale < 1);
    game.bump_now(); // still merging
    play(game, {}, 1.0);
    REQUIRE(game.state().carpet.left > 0);
    REQUIRE(rules::jets_present(game.state()));
    game.bump_now();
    game.step(kStep);
    CHECK(game.state().phase == Phase::Flying);
    CHECK(game.state().bumps == 1);
    CHECK(game.state().carpet.left == 0);
    CHECK(game.state().chase == rules::Chase::Leaving);
    const auto events = game.events().view();
    REQUIRE(events.size() == 2);
    CHECK(events.front().kind == rules::EventKind::CarpetBroken);
    CHECK(events.back().kind == rules::EventKind::JetsLeave);
    play(game, {}, 1.1);
    game.bump_now();
    game.step(kStep);
    CHECK(game.state().phase == Phase::Flying);
    CHECK(game.state().chase == rules::Chase::Arriving);
}

TEST_CASE("carpet: one use lasts 15 seconds of flight, excluding pause and the entire jetpack") {
    const Course course;
    auto         game = make_game(course);
    play(game, {{.command = Command::Action}}, kStep);
    const auto& carpet = game.state().carpet;
    SUBCASE("a command during the jetpack does not spend the reserve") {
        game.activate(world::PowerUp::Afterburner);
        play(game, {{.command = Command::Carpet}}, 1.0);
        CHECK(carpet.left == 0);
        CHECK_FALSE(game.can_deploy_carpet());
    }
    SUBCASE("a deployed carpet waits through a pause and the descent") {
        play(game, {{.command = Command::Carpet}}, 1.0);
        CHECK(carpet.left == doctest::Approx(14.0));
        game.activate(world::PowerUp::Afterburner);
        play(game, {{.command = Command::Pause}}, 2.0);
        REQUIRE(game.push({.command = Command::Resume}));
        while (game.simulation().current().flight.soar != sim::Soar::None) {
            game.step(kStep);
            REQUIRE(game.state().time < 20.0);
        }
        CHECK(carpet.left == doctest::Approx(14.0));
        play(game, {{.command = Command::Carpet}}, 14.0);
        CHECK(carpet.left == 0);
        CHECK(carpet.broke < 0);
        REQUIRE(game.events().view().size() == 1);
        CHECK(game.events().view().front().kind == rules::EventKind::CarpetExpired);
        CHECK(game.can_deploy_carpet());
        play(game, {{.command = Command::Abandon}, {.command = Command::Action}}, kStep);
        CHECK(game.can_deploy_carpet());
    }
}

TEST_CASE("rules: an order a hair late is forgiven, a little later it is not") {
    struct Case {
        const char* name;
        Command     command;
        const Box*  box;
        f64         y;
        Seconds     in_time;
        Seconds     too_late;
    };
    // The block is cleared sideways, the low building by a jump, the
    // balloon by ducking under it (design §8: the late margins).
    const std::array cases{
        Case{"lane change", Command::Left, &kBlock, 0.0, 0.06, 0.16},
        Case{"jump", Command::Up, &kLow, 0.0, 0.05, 0.13},
        Case{"duck", Command::Down, &kBalloon, 14.5, 0.08, 0.14},
    };
    for (const Case& c : cases) {
        for (const bool late : {false, true}) {
            CAPTURE(c.name);
            CAPTURE(late);
            Course course;
            course.place(*c.box, 1, 300.0, c.y);
            rules::Game   game  = make_game(course);
            const Seconds touch = contact_time(300.0 + static_cast<f64>(c.box->min.z));
            play(game,
                 {
                     {.command = Command::Action, .time = 0.0},
                     {.command = c.command, .time = touch + (late ? c.too_late : c.in_time)},
                 },
                 3.0);
            if (late) {
                CHECK(game.state().ending == Ending::Crash);
            } else {
                CHECK(game.state().phase == Phase::Flying);
                CHECK(game.state().forgiven == 1);
                CHECK(game.simulation().current().flight.distance > 400.0);
                // Forgiven as a light bump (C25, decision 22): counted,
                // slowed down, the jets after the plane.
                CHECK(game.state().bumps == 1);
                CHECK(game.state().last_bump_time > touch);
                CHECK(game.state().chase != rules::Chase::Absent);
            }
        }
    }
}

TEST_CASE("rules: an order into the wall while held, then the side: one bump (decision 23)") {
    Course course;
    course.place(kBlock, 2, 300.0);
    rules::Game   game  = make_game(course);
    const Seconds touch = contact_time(291.0);
    play(game,
         {
             {.command = Command::Right, .time = 0.0},
             {.command = Command::Right, .time = touch + 0.05},
         },
         3.0);
    // The wall throws the plane out of its lane (C05): off the block's
    // front, so it flies on, then bounces back into the block's side: the
    // same bump.
    CHECK(game.state().bumps == 1);
    CHECK(game.state().phase == Phase::Flying);
    // Wedged between the wall and the block, it may knock the block's side
    // more than once: all the same bump.
    CHECK(game.simulation().current().flight.side_bumps >= 1);
    CHECK(game.simulation().current().flight.edge_bumps == 1);
}

TEST_CASE("rules: bumps further apart than bump_merge are two") {
    Course course;
    course.place(kBlock, 1, 400.0);
    rules::Game game = make_game(course);
    // Into the wall, then, more than a second later, into the block's
    // side from lane 2 (its nose past the block's front).
    play(game,
         {
             {.command = Command::Right, .time = 0.0},
             {.command = Command::Right, .time = 0.3},
         },
         0.5);
    reach(game, 372.0);
    play(game, {{.command = Command::Left, .time = game.state().time}}, 1.0);
    CHECK(game.state().bumps == 2);
    CHECK(game.state().ending == Ending::Bumps);
}

TEST_CASE("rules: falling onto a low obstacle lands on it, and off its end (decision 21)") {
    Course course;
    course.place(kLongLow, 1, 400.0);
    rules::Game game = make_game(course);
    // Over its front at the top of the jump, then down onto it.
    const Seconds over = contact_time(340.0);
    REQUIRE(game.push({.command = Command::Action, .time = 0.0}));
    REQUIRE(game.push({.command = Command::Up, .time = over - 0.3}));
    bool rode = false;
    for (int i = 0; i < 240; ++i) {
        game.step(kStep);
        const sim::Flight& flight = game.simulation().current().flight;
        if (flight.perch.active) {
            rode = true;
            // Resting on it: the box's bottom on the top, 17 m.
            CHECK(flight.y + kCollision.plane_box.min.y == doctest::Approx(17.0).epsilon(1e-3));
            CHECK(flight.distance < 460.0 - static_cast<f64>(kCollision.plane_box.min.z));
        }
    }
    CHECK(rode);
    CHECK(game.state().phase == Phase::Flying);
    CHECK(game.state().bumps == 0);
    CHECK(game.state().contacts == 1);
    CHECK(game.simulation().current().flight.y == doctest::Approx(18.0)); // back on the street
    CHECK(game.simulation().current().flight.distance > 700.0);
}

TEST_CASE("rules: the top or the bottom of something floating is a bump (decision 22)") {
    SUBCASE("falling onto it bounces up") {
        Course course;
        course.place(kLongLow, 1, 400.0, 1.5); // floating 1.5 m up
        rules::Game game = make_game(course);
        play(game,
             {
                 {.command = Command::Action, .time = 0.0},
                 {.command = Command::Up, .time = contact_time(340.0) - 0.3},
             },
             3.0);
        CHECK(game.state().phase == Phase::Flying);
        CHECK(game.state().bumps == 1);
        CHECK_FALSE(game.simulation().current().flight.perch.active);
    }
    SUBCASE("jumping into it from below throws down") {
        Course course;
        course.place(kLongLow, 1, 400.0, 30.0);
        rules::Game game = make_game(course);
        play(game,
             {
                 {.command = Command::Action, .time = 0.0},
                 {.command = Command::Up, .time = contact_time(380.0)},
             },
             3.0);
        CHECK(game.state().phase == Phase::Flying);
        CHECK(game.state().bumps == 1);
        CHECK(game.simulation().current().flight.distance > 500.0);
    }
}

TEST_CASE("rules: a bump slows down for a while, two close bumps end the game") {
    for (const Seconds gap : {7.9, 8.1}) {
        CAPTURE(gap);
        const Course course;
        rules::Game  game = make_game(course);
        // Lane 2, then into the right wall, twice.
        play(game,
             {
                 {.command = Command::Right, .time = 0.0},
                 {.command = Command::Right, .time = 0.5},
                 {.command = Command::Right, .time = 0.5 + gap},
             },
             0.6);
        CHECK(game.state().bumps == 1);
        CHECK(game.state().speed_scale == doctest::Approx(0.85f).epsilon(0.01));
        play(game, {}, 2.5);
        CHECK(game.state().speed_scale == doctest::Approx(1.0f));
        play(game, {}, gap);
        if (gap < 8.0) {
            CHECK(game.state().ending == Ending::Bumps);
            CHECK(game.state().phase != Phase::Flying);
        } else {
            CHECK(game.state().phase == Phase::Flying);
            CHECK(game.state().bumps == 2);
        }
    }
}

TEST_CASE("rules: the score is the distance of this game, times its points per metre and its "
          "multiplier") {
    Course course;
    course.place(kBlock, 1, 5300.0);
    rules::Game game = make_game(course, {}, 5000.0);
    play(game, {{.command = Command::Action, .time = 0.0}}, 2.0);
    REQUIRE(game.state().ending == Ending::Crash);
    const rules::Score& score = game.state().score;
    CHECK(score.distance == doctest::Approx(300.0 - 9.0 - kFront).epsilon(1e-4));
    CHECK(score.multiplier == 1.0f);
    CHECK(score.points_per_metre == rules::RulesSettings{}.points_per_metre);
    CHECK(score.points() == doctest::Approx(score.distance * 0.1));

    // The rules' setting, and a multiplier on top (C15, C25).
    rules::Game tuned = make_game(course, {.points_per_metre = 0.5}, 5000.0);
    play(tuned, {{.command = Command::Action, .time = 0.0}}, 2.0);
    REQUIRE(tuned.state().ending == Ending::Crash);
    rules::Score doubled = tuned.state().score;
    CHECK(doubled.points() == doctest::Approx(doubled.distance * 0.5));
    // A multiplier counts for the metres flown while it holds (C25: the
    // x2), never for those before.
    doubled.multiplier = 2.0f;
    const f64 before   = doubled.points();
    doubled.fly_to(doubled.distance + 100.0);
    CHECK(doubled.points() == doctest::Approx(before + 100.0));
}

TEST_CASE("rules: the score's base multiplier (C31) counts from the next game, at once before "
          "the flight") {
    Course course;
    course.place(kBlock, 1, 5300.0);
    rules::Game game = make_game(course, {}, 5000.0, 1.5);
    // While the game waits, and during its take-off: at once.
    game.set_score_base(3.0f);
    CHECK(game.state().score.base == 3.0f);
    CHECK(game.state().score.multiplier == 3.0f);
    play(game, {{.command = Command::Action, .time = 0.0}}, 0.5);
    REQUIRE(game.state().phase == Phase::TakingOff);
    game.set_score_base(4.0f);
    CHECK(game.state().score.multiplier == 4.0f);
    play(game, {}, 3.5);
    REQUIRE(game.state().ending == Ending::Crash);
    const rules::Score& score = game.state().score;
    CHECK(score.multiplier == 4.0f);
    CHECK(score.points() == doctest::Approx(score.distance * 0.1 * 4.0));

    // Once flown: from the next game on, the ended one keeps its points.
    const f64 points = score.points();
    game.set_score_base(5.0f);
    CHECK(game.state().score.base == 4.0f);
    CHECK(game.state().score.points() == points);
    play(game, {{.command = Command::Abandon, .time = game.state().time}}, kStep);
    REQUIRE(game.state().game == 1);
    CHECK(game.state().score.base == 5.0f);
    CHECK(game.state().score.multiplier == 5.0f);
}

TEST_CASE("rules: play_seed, the next game's world (C31: the daily challenge's)") {
    Course course;
    course.place(kBlock, 1, 300.0);
    rules::Game game = make_game(course, {}, 0.0, 1.5);
    CHECK(game.state().seed == 7);
    // Waiting: the game starts again on that world, the same game.
    game.play_seed(0xc0ffee);
    CHECK(game.state().seed == 0xc0ffee);
    CHECK(game.state().game == 0);
    CHECK(game.state().phase == Phase::Ready);
    // Under way: the next game, once; then the usual seeds.
    play(game, {{.command = Command::Action, .time = 0.0}}, 2.0);
    REQUIRE(game.state().phase != Phase::Ready);
    game.play_seed(0xbeef);
    CHECK(game.state().seed == 0xc0ffee);
    play(game,
         {
             {.command = Command::Abandon, .time = game.state().time},
             {.command = Command::Action, .time = game.state().time},
         },
         kStep);
    CHECK(game.state().game == 1);
    CHECK(game.state().seed == 0xbeef);
    CHECK(game.state().phase == Phase::TakingOff);
    play(game, {{.command = Command::Abandon, .time = game.state().time}}, kStep);
    CHECK(game.state().game == 2);
    CHECK(game.state().seed == mix64(7 + 2));
}

TEST_CASE("rules: at x1, the score climbs 15 to 28 points a second") {
    // The plane's speed (C05, C09): the HUD's digits must roll slowly
    // enough to read (C12, T5).
    const f64                 per_metre = rules::RulesSettings{}.points_per_metre;
    const sim::FlightSettings flight;
    CHECK(static_cast<f64>(flight.start_speed) * per_metre >= 15.0);
    CHECK(static_cast<f64>(flight.top_speed) * per_metre <= 28.0);
}

TEST_CASE("rules: invincible counts the contacts and never ends") {
    Course course;
    course.place(kBlock, 1, 300.0);
    course.place(kBalloon, 1, 600.0, 10.0);
    rules::Game game = make_game(course, {.invincible = true});
    play(game,
         {
             {.command = Command::Action, .time = 0.0},
             {.command = Command::Right, .time = 4.0},
             {.command = Command::Right, .time = 4.5},
             {.command = Command::Right, .time = 5.0},
         },
         6.0);
    CHECK(game.state().phase == Phase::Flying);
    CHECK(game.state().contacts == 4); // two fronts, two walls
    CHECK(game.simulation().current().flight.distance > 1000.0);
}

TEST_CASE("rules: pause holds everything, the grace time and the crash too") {
    Course course;
    course.place(kBlock, 1, 300.0);
    rules::Game   game  = make_game(course);
    const Seconds touch = contact_time(291.0);
    play(game,
         {
             {.command = Command::Action, .time = 0.0},
             {.command = Command::Pause, .time = touch + 0.05},
         },
         touch + 1.0);
    CHECK(game.state().phase == Phase::Flying); // held, paused: no crash yet
    CHECK(game.simulation().current().paused);
    // Resuming does not move; the grace time goes on, then the crash.
    play(game, {{.command = Command::Up, .time = game.state().time}}, 0.5);
    CHECK(game.state().phase == Phase::Crashing);

    play(game, {{.command = Command::Pause, .time = game.state().time}}, 3.0);
    CHECK(game.state().phase == Phase::Crashing); // the crash waits
    play(game, {{.command = Command::Down, .time = game.state().time}}, 2.0);
    CHECK(game.state().phase == Phase::Over);
    // A focus loss once it is over never plays again.
    play(game, {{.command = Command::Pause, .time = game.state().time + 1.0}}, 1.5);
    CHECK(game.state().phase == Phase::Over);
}

TEST_CASE("rules: Resume brings the game back from a pause, and never starts one (C12)") {
    Course course;
    course.place(kBlock, 1, 2000.0);
    rules::Game game = make_game(course);
    play(game, {{.command = Command::Resume, .time = 0.0}}, 0.5);
    CHECK(game.state().phase == Phase::Ready); // nothing to resume: still waiting
    CHECK_FALSE(game.paused());

    play(game, {{.command = Command::Action, .time = game.state().time}}, 0.5);
    play(game, {{.command = Command::Pause, .time = game.state().time}}, 1.0);
    CHECK(game.state().phase == Phase::Flying);
    CHECK(game.paused());
    const f64 frozen = game.simulation().current().flight.distance;
    play(game, {{.command = Command::Resume, .time = game.state().time}}, 0.5);
    CHECK_FALSE(game.paused());
    CHECK(game.simulation().current().flight.lane == 1); // resumed, not moved
    CHECK(game.simulation().current().flight.distance > frozen);
}

TEST_CASE("rules: paused() during the crash, Resume lets it play out") {
    Course course;
    course.place(kBlock, 1, 300.0);
    rules::Game game = make_game(course);
    play(game, {{.command = Command::Action, .time = 0.0}}, contact_time(291.0) + 0.5);
    REQUIRE(game.state().phase == Phase::Crashing);
    play(game, {{.command = Command::Pause, .time = game.state().time}}, 3.0);
    CHECK(game.paused());
    CHECK(game.state().phase == Phase::Crashing);
    play(game, {{.command = Command::Resume, .time = game.state().time}}, 2.0);
    CHECK_FALSE(game.paused());
    CHECK(game.state().phase == Phase::Over);
}

TEST_CASE("rules: in flight, the action does nothing (C07, decision 12)") {
    const Course course;
    rules::Game  game = make_game(course);
    play(game,
         {
             {.command = Command::Action, .time = 0.0},
             {.command = Command::Action, .time = 0.5},
         },
         1.0);
    const sim::Flight& flight = game.simulation().current().flight;
    CHECK(game.state().phase == Phase::Flying);
    CHECK(flight.hop == sim::Hop::None);
    CHECK(flight.lane == 1);
    CHECK(flight.y == doctest::Approx(kSteady.lanes.ground_height));
}

namespace {

// A whole game of a course, its states at every step.
std::vector<rules::GameState> replay(const Course& course, bool all_at_once) {
    const std::array commands{
        sim::TimedCommand{.command = Command::Action, .time = 0.2},
        sim::TimedCommand{.command = Command::Left, .time = 1.1},
        sim::TimedCommand{.command = Command::Up, .time = 2.0},
        sim::TimedCommand{.command = Command::Right, .time = 2.7},
        sim::TimedCommand{.command = Command::Right, .time = 3.3},
        sim::TimedCommand{.command = Command::Down, .time = 4.1},
        sim::TimedCommand{.command = Command::Right, .time = 5.0},
    };
    rules::Game game = make_game(course);
    usize       next = 0;
    if (all_at_once) {
        for (const sim::TimedCommand& command : commands) {
            REQUIRE(game.push(command));
        }
        next = commands.size();
    }
    std::vector<rules::GameState> states;
    for (int i = 0; i < 600; ++i) {
        // Pushed during the frame before they are due, as the app does.
        while (next < commands.size() && commands.at(next).time < game.state().time + kStep) {
            REQUIRE(game.push(commands.at(next++)));
        }
        game.step(kStep);
        states.push_back(game.state());
    }
    return states;
}

} // namespace

TEST_CASE("rules: a game replayed gives the same game") {
    Course course;
    course.place(kBlock, 0, 700.0);
    course.place(kLow, 1, 900.0);
    course.place(kBalloon, 2, 1100.0, 14.5);
    course.place(kBlock, 1, 1300.0);
    const auto a = replay(course, true);
    const auto b = replay(course, false);
    REQUIRE(a.size() == b.size());
    for (usize i = 0; i < a.size(); ++i) {
        CAPTURE(i);
        REQUIRE(a[i].phase == b[i].phase);
        REQUIRE(a[i].score.distance == b[i].score.distance);
        REQUIRE(a[i].bumps == b[i].bumps);
        REQUIRE(a[i].contacts == b[i].contacts);
        REQUIRE(a[i].chase == b[i].chase);
        REQUIRE(a[i].chase_time == b[i].chase_time);
    }
    CHECK(a.back().contacts > 0);
}

namespace {

// What the view draws of the plane in a frame (the app's blend).
struct Drawn {
    Seconds play_time = 0.0;
    f64     distance  = 0.0;
    f32     x         = 0.0f;
    f32     y         = 0.0f;
};

[[nodiscard]] Drawn drawn(const rules::Game& game, f32 alpha) {
    const anim::StateBlend blend{game.blend_alpha(alpha)};
    const sim::State&      previous = game.simulation().previous();
    const sim::State&      current  = game.simulation().current();
    return {
        .play_time = blend(previous.play_time, current.play_time),
        .distance  = blend(previous.flight.distance, current.flight.distance),
        .x         = blend(previous.flight.x, current.flight.x),
        .y         = blend(previous.flight.y, current.flight.y),
    };
}

// Plays `commands` frame by frame, at uneven frame rates, until the game
// is over, and checks that the plane drawn never jumps: no step back in
// time or along z, nothing faster sideways or up than the plane moves.
void check_drawn_crash(const Course& course, std::initializer_list<sim::TimedCommand> commands) {
    rules::Game game = make_game(course);
    for (const sim::TimedCommand& command : commands) {
        REQUIRE(game.push(command));
    }
    constexpr std::array<Seconds, 5> kFrames{
        1.0 / 60.0, 1.0 / 144.0, 1.0 / 30.0, 1.0 / 90.0, 1.0 / 47.0,
    };
    FixedStepClock clock;
    Drawn          last    = drawn(game, clock.alpha());
    bool           crashed = false;
    for (usize frame = 0; frame < 2000 && game.state().phase != Phase::Over; ++frame) {
        const Seconds frame_time = kFrames.at(frame % kFrames.size());
        const u32     steps      = clock.advance(frame_time);
        for (u32 i = 0; i < steps; ++i) {
            game.step(kStep);
        }
        crashed         = crashed || game.state().phase == Phase::Crashing;
        const Drawn now = drawn(game, clock.alpha());
        CAPTURE(frame);
        REQUIRE(now.play_time >= last.play_time);
        REQUIRE(now.distance >= last.distance);
        // Across and up: never faster than 700 m/s (a lane change starts at
        // about 460, the wall's impact at about 350), over at most the
        // frame and the step it is late.
        const auto reach = static_cast<f32>(700.0 * (frame_time + kStep));
        REQUIRE(std::fabs(now.x - last.x) <= reach);
        REQUIRE(std::fabs(now.y - last.y) <= reach);
        last = now;
    }
    CHECK(crashed);
    CHECK(game.state().phase == Phase::Over);
}

} // namespace

TEST_CASE("rules: the plane drawn never jumps through a crash, whatever the frame rate") {
    SUBCASE("head on during a lane change") {
        Course course;
        course.place(kBlock, 0, 300.0);
        check_drawn_crash(course, {
                                      {.command = Command::Action, .time = 0.0},
                                      {.command = Command::Left, .time = contact_time(291.0) - 0.1},
                                  });
    }
    SUBCASE("against the wall") {
        Course course;
        course.place(kBlock, 2, 300.0);
        course.place(kBlock, 2, 600.0);
        check_drawn_crash(course,
                          {
                              {.command = Command::Right, .time = 0.0},
                              {.command = Command::Right, .time = contact_time(291.0) + 0.02},
                          });
    }
    SUBCASE("after a bump") {
        Course course;
        course.place(kBlock, 1, 500.0);
        check_drawn_crash(course, {
                                      {.command = Command::Action, .time = 0.0},
                                      {.command = Command::Right, .time = 0.5},
                                      {.command = Command::Right, .time = 0.8},
                                      {.command = Command::Left, .time = 1.0},
                                  });
    }
}

// The fighter jets' chase (C10).

namespace {

// Lane 2, then into the right wall at `at` (a bump), on an empty course.
Seconds bump_into_wall(rules::Game& game, Seconds at = 0.5) {
    play(game,
         {
             {.command = Command::Right, .time = 0.0},
             {.command = Command::Right, .time = at},
         },
         at + 0.1);
    REQUIRE(game.state().bumps == 1);
    return game.state().last_bump_time;
}

} // namespace

TEST_CASE("rules: the chase follows the bump window") {
    using rules::Chase;
    constexpr rules::RulesSettings kSettings{};
    const Course                   course;
    rules::Game                    game = make_game(course);
    CHECK(game.state().chase == Chase::Absent); // at the take-off, no jets
    play(game, {{.command = Command::Action, .time = 0.0}}, 0.3);
    CHECK(game.state().chase == Chase::Absent);

    const Seconds bumped = bump_into_wall(game);
    CHECK(game.state().chase == Chase::Arriving);
    // Steps until the play time is `t` after the bump.
    const auto until = [&](Seconds t) {
        while (game.simulation().current().play_time < bumped + t - 1e-9) {
            game.step(kStep);
        }
    };
    until(kSettings.chase_arrival - 0.05);
    CHECK(game.state().chase == Chase::Arriving);
    until(kSettings.chase_arrival + 0.05);
    CHECK(game.state().chase == Chase::Present);
    CHECK(game.state().chase_time == doctest::Approx(0.05).epsilon(0.5));
    until(kSettings.bump_window - 0.05);
    CHECK(game.state().chase == Chase::Present);
    until(kSettings.bump_window + 0.05);
    CHECK(game.state().chase == Chase::Leaving); // a clean flight: they fall back
    until(kSettings.bump_window + kSettings.chase_leave + 0.05);
    CHECK(game.state().chase == Chase::Absent);
    CHECK(game.state().phase == Phase::Flying);
}

TEST_CASE("rules: a second close bump is the capture, then the end") {
    using rules::Chase;
    const Course course;
    rules::Game  game = make_game(course);
    bump_into_wall(game);
    play(game, {}, 3.0);
    REQUIRE(game.state().chase == Chase::Present);
    // Back into the wall from lane 1: lane 2, then the wall again.
    play(game, {{.command = Command::Right, .time = game.state().time}}, 1.0);
    CHECK(game.state().ending == Ending::Bumps);
    CHECK(game.state().phase == Phase::Crashing);
    CHECK(game.state().chase == Chase::Capture);
    while (game.state().phase == Phase::Crashing) {
        CHECK(game.state().chase_time == game.state().phase_time);
        game.step(kStep);
    }
    CHECK(game.state().phase == Phase::Over);
    CHECK(game.state().chase == Chase::Capture);

    // A new game starts without them.
    play(game, {{.command = Command::Action, .time = game.state().time + 0.6}}, 0.7);
    REQUIRE(game.state().phase == Phase::Ready);
    CHECK(game.state().chase == Chase::Absent);
    CHECK(game.state().chase_time == 0.0);
}

TEST_CASE("rules: a pause holds the chase, its capture too") {
    using rules::Chase;
    const Course course;
    rules::Game  game = make_game(course);
    bump_into_wall(game);
    play(game, {}, 2.0);
    REQUIRE(game.state().chase == Chase::Present);
    const Seconds held = game.state().chase_time;
    play(game, {{.command = Command::Pause, .time = game.state().time}}, 10.0);
    CHECK(game.state().chase == Chase::Present);
    CHECK(game.state().chase_time == doctest::Approx(held).epsilon(0.01));
    play(game, {{.command = Command::Up, .time = game.state().time}}, 0.5);
    CHECK(game.state().chase_time > held);

    game.bump_now(); // the second bump
    play(game, {}, 0.1);
    REQUIRE(game.state().chase == Chase::Capture);
    play(game, {{.command = Command::Pause, .time = game.state().time}}, 0.1);
    const Seconds capture = game.state().chase_time;
    play(game, {}, 5.0);
    CHECK(game.state().phase == Phase::Crashing);
    CHECK(game.state().chase_time == capture);
}

TEST_CASE("rules: a bump while the jets leave brings them back") {
    using rules::Chase;
    constexpr rules::RulesSettings kSettings{};
    const Course                   course;
    rules::Game                    game = make_game(course);
    bump_into_wall(game);
    play(game, {}, kSettings.bump_window + 0.3);
    REQUIRE(game.state().chase == Chase::Leaving);
    game.bump_now();
    play(game, {}, 0.1);
    CHECK(game.state().phase == Phase::Flying); // the window had closed: a first bump
    CHECK(game.state().bumps == 2);
    CHECK(game.state().chase == Chase::Arriving);
}

TEST_CASE("rules: bump_now, the debug bump") {
    using rules::Chase;
    const Course course;
    SUBCASE("ignored before the take-off") {
        rules::Game game = make_game(course);
        game.bump_now();
        play(game, {{.command = Command::Action, .time = game.state().time}}, 1.0);
        CHECK(game.state().bumps == 0);
        CHECK(game.state().chase == Chase::Absent);
    }
    SUBCASE("a bump like any other: slowed down, the jets come") {
        rules::Game game = make_game(course);
        play(game, {{.command = Command::Action, .time = 0.0}}, 1.0);
        game.bump_now();
        play(game, {}, 0.1);
        CHECK(game.state().bumps == 1);
        CHECK(game.state().speed_scale < 0.9f);
        CHECK(game.state().chase == Chase::Arriving);
    }
    SUBCASE("invincible: a second close bump starts the window again") {
        rules::Game game = make_game(course, {.invincible = true});
        play(game, {{.command = Command::Action, .time = 0.0}}, 1.0);
        game.bump_now();
        play(game, {}, 5.0);
        REQUIRE(game.state().chase == Chase::Present);
        game.bump_now();
        play(game, {}, 0.1);
        CHECK(game.state().phase == Phase::Flying);
        CHECK(game.state().bumps == 2);
        CHECK(game.state().chase == Chase::Arriving);
        play(game, {}, 7.0);
        CHECK(game.state().chase == Chase::Present); // the window counts from the last bump
    }
}

TEST_CASE("rules: crash_now, the debug crash") {
    const Course course;
    SUBCASE("ignored before the take-off") {
        rules::Game game = make_game(course);
        game.crash_now();
        play(game, {{.command = Command::Action, .time = game.state().time}}, 1.0);
        CHECK(game.state().phase == Phase::Flying);
    }
    SUBCASE("a crash, even invincible: the game ends, crashing then over") {
        rules::Game game = make_game(course, {.invincible = true});
        play(game, {{.command = Command::Action, .time = 0.0}}, 1.0);
        REQUIRE(game.state().phase == Phase::Flying);
        game.crash_now();
        play(game, {}, 0.1);
        CHECK(game.state().phase == Phase::Crashing);
        CHECK(game.state().ending == rules::Ending::Crash);
        CHECK(game.state().chase == rules::Chase::Absent);
        play(game, {}, game.settings().crash_time);
        CHECK(game.state().phase == Phase::Over);
    }
}

TEST_CASE("rules: chase_at, the chase from the last bump") {
    using rules::Chase;
    constexpr rules::RulesSettings kSettings{
        .bump_window   = 8.0,
        .chase_arrival = 1.0,
        .chase_leave   = 1.5,
    };
    CHECK(rules::chase_at(0, 0.0, 100.0, kSettings).chase == Chase::Absent);
    const auto at = [&](Seconds since) {
        return rules::chase_at(1, 10.0, 10.0 + since, kSettings);
    };
    CHECK(at(0.0).chase == Chase::Arriving);
    CHECK(at(0.5).time == doctest::Approx(0.5));
    CHECK(at(1.0).chase == Chase::Present);
    CHECK(at(3.0).time == doctest::Approx(2.0));
    CHECK(at(8.0).chase == Chase::Leaving);
    CHECK(at(9.0).time == doctest::Approx(1.0));
    CHECK(at(9.5).chase == Chase::Absent);
}

TEST_CASE("rules: a game replayed gives the same chase") {
    using rules::Chase;
    const auto chases = [] {
        const Course course;
        rules::Game  game = make_game(course);
        REQUIRE(game.push({.command = Command::Right, .time = 0.0}));
        REQUIRE(game.push({.command = Command::Right, .time = 0.5}));  // the wall: a bump
        REQUIRE(game.push({.command = Command::Left, .time = 11.0}));  // after the window
        REQUIRE(game.push({.command = Command::Right, .time = 12.0})); // lane 2
        REQUIRE(game.push({.command = Command::Right, .time = 12.5})); // the wall again
        REQUIRE(game.push({.command = Command::Left, .time = 14.0}));
        REQUIRE(game.push({.command = Command::Right, .time = 14.5}));
        REQUIRE(game.push({.command = Command::Right, .time = 15.0})); // and again: caught
        std::vector<std::pair<Chase, Seconds>> states;
        for (int i = 0; i < 1200; ++i) {
            game.step(kStep);
            states.emplace_back(game.state().chase, game.state().chase_time);
        }
        return states;
    };
    const auto a = chases();
    const auto b = chases();
    CHECK(a == b);
    const auto seen = [&](Chase chase) {
        return std::ranges::any_of(a, [&](const auto& state) { return state.first == chase; });
    };
    CHECK(seen(Chase::Arriving));
    CHECK(seen(Chase::Present));
    CHECK(seen(Chase::Leaving));
    CHECK(seen(Chase::Capture));
    CHECK(a.back().first == Chase::Capture);
}

TEST_CASE("rules: a crash while the jets are there: they fall back, the crash stays a crash") {
    using rules::Chase;
    constexpr rules::RulesSettings kSettings{};
    Course                         course;
    course.place(kBlock, 1, 1000.0); // ahead in lane 1
    rules::Game game = make_game(course);
    play(game, {{.command = Command::Action, .time = 0.0}}, 1.0);
    game.bump_now();
    play(game, {}, 2.0);
    REQUIRE(game.state().chase == Chase::Present);
    while (game.state().phase == Phase::Flying) {
        game.step(kStep);
    }
    CHECK(game.state().ending == Ending::Crash);
    CHECK(game.state().chase == Chase::Leaving);
    CHECK(game.state().chase_time == 0.0);
    play(game, {}, kSettings.chase_leave - 0.1);
    CHECK(game.state().chase == Chase::Leaving);
    play(game, {}, 0.2);
    CHECK(game.state().chase == Chase::Absent);
    while (game.state().phase == Phase::Crashing) {
        game.step(kStep);
    }
    CHECK(game.state().phase == Phase::Over);
    CHECK(game.state().chase == Chase::Absent);
}
