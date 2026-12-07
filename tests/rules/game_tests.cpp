#include <g2t/core/fixed_step.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/sim/collision.hpp>

#include <doctest/doctest.h>

#include <array>
#include <cmath>
#include <initializer_list>
#include <span>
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

[[nodiscard]] rules::Game make_game(const Course& course, rules::RulesSettings settings = {},
                                    f64 start = 0.0) {
    return rules::Game(
        7, kSteady, {.ground = &sim::kFlatGround, .obstacles = &course, .shapes = &course.shapes},
        kCollision, settings, start);
}

// Pushes `commands` and steps `seconds`.
void play(rules::Game& game, std::initializer_list<sim::TimedCommand> commands, Seconds seconds) {
    for (const sim::TimedCommand& command : commands) {
        REQUIRE(game.push(command));
    }
    const auto steps = static_cast<int>(std::lround(seconds / kStep));
    for (int i = 0; i < steps; ++i) {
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

TEST_CASE("rules: a crash, its animation, the end, and a new game") {
    Course course;
    course.place(kBlock, 1, 300.0);
    rules::Game game = make_game(course);
    play(game, {{.command = Command::Action, .time = 0.0}}, 2.0);
    CHECK(game.state().phase == Phase::Crashing);
    CHECK(game.state().ending == Ending::Crash);
    CHECK(game.state().score.distance == doctest::Approx(300.0 - 9.0 - kFront).epsilon(1e-4));
    CHECK(game.state().score.points() == game.state().score.distance);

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
            }
        }
    }
}

TEST_CASE("rules: an order into the wall while held is a bump, and the end") {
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
    // front, so it flies on, then bounces back into the block's side: a
    // second bump within the window.
    CHECK(game.state().bumps == 2);
    CHECK(game.state().ending == Ending::Bumps);
}

TEST_CASE("rules: falling onto an obstacle is a crash at once") {
    Course course;
    course.place(kLongLow, 1, 400.0);
    rules::Game game = make_game(course);
    // Over its front at the top of the jump, then down onto it.
    const Seconds over = contact_time(340.0);
    play(game,
         {
             {.command = Command::Action, .time = 0.0},
             {.command = Command::Up, .time = over - 0.3},
         },
         3.0);
    CHECK(game.state().ending == Ending::Crash);
    CHECK(game.state().held_steps == 0); // no grace time on top
    CHECK(game.simulation().current().contacts.view().front().face == sim::Face::Top);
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

TEST_CASE("rules: the score is the distance of this game, times its multiplier") {
    Course course;
    course.place(kBlock, 1, 5300.0);
    rules::Game game = make_game(course, {}, 5000.0);
    play(game, {{.command = Command::Action, .time = 0.0}}, 2.0);
    REQUIRE(game.state().ending == Ending::Crash);
    CHECK(game.state().score.distance == doctest::Approx(300.0 - 9.0 - kFront).epsilon(1e-4));
    CHECK(game.state().score.multiplier == 1.0f);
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

TEST_CASE("rules: in flight, the action switches floors (C05's test control)") {
    const Course course;
    rules::Game  game = make_game(course);
    play(game,
         {
             {.command = Command::Action, .time = 0.0},
             {.command = Command::Action, .time = 0.5},
         },
         1.0);
    CHECK(game.simulation().current().flight.floor == sim::kUpperFloor);
}

namespace {

// A whole game of the demo-like course, its states at every step.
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
    }
    CHECK(a.back().contacts > 0);
}
