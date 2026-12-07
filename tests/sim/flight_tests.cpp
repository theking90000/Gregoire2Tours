#include <g2t/core/fixed_step.hpp>
#include <g2t/sim/flight.hpp>
#include <g2t/sim/simulation.hpp>

#include <doctest/doctest.h>

#include <cmath>

using namespace g2t;
using sim::Command;

namespace {

constexpr sim::FlightSettings kSettings{};

// Flies `seconds` (whole steps, rounded up).
void fly(sim::Flight& flight, Seconds seconds, const sim::FlightSettings& settings = kSettings) {
    const auto steps = static_cast<int>(std::ceil((seconds / kStep) - 1e-9));
    for (int i = 0; i < steps; ++i) {
        flight.advance(kStep, settings);
    }
}

f32 lane_x(i32 lane) {
    return sim::lane_x(lane, kSettings.lanes);
}

constexpr f32 kGround = kSettings.ground_height;
constexpr f32 kUpper  = kSettings.upper_height;
constexpr f32 kJump   = kSettings.jump_height;
constexpr f32 kDuck   = kSettings.duck_depth;

// The jump's or the duck's whole time.
constexpr f32 kJumpTime = kSettings.jump_rise_time + kSettings.jump_fall_time;
constexpr f32 kDuckTime =
    kSettings.duck_down_time + kSettings.duck_hold_time + kSettings.duck_up_time;

// Flies step by step, calling `visit(flight)` after each.
template <typename Visit>
void fly_watching(sim::Flight& flight, Seconds seconds, const Visit& visit) {
    const auto steps = static_cast<int>(std::ceil((seconds / kStep) - 1e-9));
    for (int i = 0; i < steps; ++i) {
        flight.advance(kStep, kSettings);
        visit(flight);
    }
}

} // namespace

TEST_CASE("flight: starts on the ground floor in the middle lane, at the start speed") {
    const sim::Flight flight = sim::Flight::start(kSettings, 1234.0);
    CHECK(flight.lane == 1);
    CHECK(flight.floor == sim::kGroundFloor);
    CHECK(flight.hop == sim::Hop::None);
    CHECK(flight.x == lane_x(1));
    CHECK(flight.y == kGround);
    CHECK(flight.floor_y == kGround);
    CHECK(kSettings.lanes.lane_spacing == 46.0f); // chosen at the first pause
    CHECK(flight.distance == 1234.0);
    CHECK(flight.speed == kSettings.start_speed);
    CHECK(flight.position().z == 1234.0);
}

TEST_CASE("flight: a lane change is short, fast at the start and soft on arrival") {
    sim::Flight flight = sim::Flight::start(kSettings);
    CHECK(flight.apply(Command::Left, kSettings));
    CHECK(flight.lane == 0);

    // Halfway through the time, well past halfway across (ease out).
    fly(flight, 0.5 * kSettings.lane_change_time);
    const f32 halfway = (flight.x - lane_x(1)) / (lane_x(0) - lane_x(1));
    CHECK(halfway > 0.6f);
    CHECK(halfway < 1.0f);
    CHECK(flight.velocity.x > 0.0f); // towards +x: the left, seen from behind

    fly(flight, 0.5 * kSettings.lane_change_time);
    CHECK(flight.x == doctest::Approx(lane_x(0)));
    flight.advance(kStep, kSettings);
    CHECK(flight.velocity.x == doctest::Approx(0.0f));
}

TEST_CASE("flight: two commands in a row cross two lanes without stopping in between") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Right, kSettings));
    fly(flight, kSettings.lane_change_time); // now in lane 2
    REQUIRE(flight.x == doctest::Approx(lane_x(2)));

    REQUIRE(flight.apply(Command::Left, kSettings));
    fly(flight, 0.05);
    REQUIRE(flight.apply(Command::Left, kSettings)); // before reaching lane 1
    CHECK(flight.lane == 0);
    f32 previous = flight.x;
    f32 slowest  = 1e9f;
    for (int i = 0; i < 30; ++i) {
        flight.advance(kStep, kSettings);
        CHECK(flight.x >= previous); // never turns back
        if (std::fabs(flight.x - lane_x(1)) < 10.0f) {
            slowest = std::fmin(slowest, flight.velocity.x);
        }
        previous = flight.x;
    }
    CHECK(slowest > 100.0f); // no stop in the middle lane
    CHECK(flight.x == doctest::Approx(lane_x(0)));
}

TEST_CASE("flight: a change of mind turns back at once") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Left, kSettings));
    fly(flight, 0.08);
    const f32 furthest = flight.x;
    CHECK(furthest > lane_x(1));

    REQUIRE(flight.apply(Command::Right, kSettings));
    CHECK(flight.lane == 1);
    flight.advance(kStep, kSettings);
    CHECK(flight.x < furthest); // the very next step goes back
    CHECK(flight.velocity.x < 0.0f);

    fly(flight, kSettings.lane_change_time);
    CHECK(flight.x == doctest::Approx(lane_x(1)));
}

TEST_CASE("flight: the grid's edge refuses the move, counts a bump and bounces off the wall") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Left, kSettings));
    CHECK_FALSE(flight.apply(Command::Left, kSettings)); // already heading for lane 0
    CHECK(flight.lane == 0);
    CHECK(flight.edge_bumps == 1);
    CHECK(flight.last_bump == Command::Left);
    // Into the wall (+x), then back into the lane: no wrapping around.
    fly(flight, kSettings.lane_change_time);
    flight.apply(Command::Left, kSettings);
    CHECK(flight.edge_bumps == 2);
    f32 furthest = flight.x;
    f32 nearest  = flight.x;
    fly_watching(flight, 2.0, [&](const sim::Flight& f) {
        furthest = std::fmax(furthest, f.x);
        nearest  = std::fmin(nearest, f.x);
    });
    CHECK(furthest > lane_x(0) + 2.0f);
    CHECK(furthest < lane_x(0) + 8.0f);
    CHECK(nearest > lane_x(0) - 4.0f); // a small rebound at most
    CHECK(flight.x == doctest::Approx(lane_x(0)).epsilon(1e-3));
    CHECK(flight.lane == 0);

    REQUIRE(flight.apply(Command::Right, kSettings));
    REQUIRE(flight.apply(Command::Right, kSettings));
    CHECK_FALSE(flight.apply(Command::Right, kSettings));
    CHECK(flight.edge_bumps == 3);
    CHECK(flight.last_bump == Command::Right);
    CHECK_FALSE(flight.apply(Command::Pause, kSettings));
    CHECK(flight.edge_bumps == 3);
}

TEST_CASE("flight: up jumps, quick up and quicker down, back onto the floor") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Up, kSettings));
    CHECK(flight.hop == sim::Hop::Rise);
    CHECK(flight.floor == sim::kGroundFloor); // a jump is not a floor

    f32 top           = flight.y;
    f32 rise_speed    = 0.0f;
    f32 landing_speed = 0.0f;
    fly_watching(flight, kJumpTime, [&](const sim::Flight& f) {
        top           = std::fmax(top, f.y);
        rise_speed    = std::fmax(rise_speed, f.velocity.y);
        landing_speed = std::fmin(landing_speed, f.velocity.y);
    });
    CHECK(top == doctest::Approx(kGround + kJump));
    CHECK(rise_speed > 80.0f);
    CHECK(landing_speed < -80.0f); // falls like a ball, fast at the end
    CHECK(flight.y == doctest::Approx(kGround));
    CHECK(kJumpTime == doctest::Approx(0.6f).epsilon(0.1));

    flight.advance(kStep, kSettings);
    CHECK(flight.hop == sim::Hop::None);
    fly(flight, 3.0);
    CHECK(flight.y == kGround); // stays on its floor
}

TEST_CASE("flight: no jumping in mid-air") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Up, kSettings));
    fly(flight, 0.1);
    CHECK_FALSE(flight.apply(Command::Up, kSettings));
    fly(flight, kSettings.jump_rise_time);
    CHECK(flight.hop == sim::Hop::Fall);
    CHECK_FALSE(flight.apply(Command::Up, kSettings));
    CHECK(flight.edge_bumps == 0);
}

TEST_CASE("flight: down ducks under the floor for a moment, then comes back") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Down, kSettings));
    f32 lowest = flight.y;
    // (Plus a step or two: each phase starts on the step after the last.)
    fly_watching(flight, kDuckTime + (2.0 * kStep),
                 [&](const sim::Flight& f) { lowest = std::fmin(lowest, f.y); });
    CHECK(lowest == doctest::Approx(kGround - kDuck));
    CHECK(flight.y == doctest::Approx(kGround));
    CHECK(kDuckTime == doctest::Approx(0.6f).epsilon(0.1));
    // Never under the ground: the plane's centre is 7.75 m above its wheels.
    CHECK(kGround - kDuck > 7.75f + 3.0f);
}

TEST_CASE("flight: down during a jump slams down, then ducks") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Up, kSettings));
    fly(flight, kSettings.jump_rise_time);
    const f32 high = flight.y;
    REQUIRE(flight.apply(Command::Down, kSettings));
    CHECK(flight.hop == sim::Hop::Duck);
    flight.advance(kStep, kSettings);
    CHECK(flight.y < high);

    // Down sooner than a fall from there, all the way under the floor.
    fly(flight, kSettings.duck_down_time + kSettings.slam_time);
    CHECK(flight.y == doctest::Approx(kGround - kDuck));
    CHECK(kSettings.duck_down_time + kSettings.slam_time < kSettings.jump_fall_time + 0.1f);
    fly(flight, kSettings.duck_hold_time + kSettings.duck_up_time);
    CHECK(flight.y == doctest::Approx(kGround));
}

TEST_CASE("flight: up during a duck jumps at once; down again stays under longer") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Down, kSettings));
    fly(flight, 0.3);
    REQUIRE(flight.apply(Command::Down, kSettings)); // the hold starts over
    fly(flight, kSettings.duck_hold_time - 0.05);
    CHECK(flight.y == doctest::Approx(kGround - kDuck));

    const f32 low = flight.y;
    REQUIRE(flight.apply(Command::Up, kSettings));
    CHECK(flight.hop == sim::Hop::Rise);
    flight.advance(kStep, kSettings);
    CHECK(flight.y > low);
    // From under the floor: a longer way up, in proportion, to the same top.
    f32 top = flight.y;
    fly_watching(flight, kJumpTime, [&](const sim::Flight& f) { top = std::fmax(top, f.y); });
    CHECK(top == doctest::Approx(kGround + kJump));
}

TEST_CASE("flight: the plane stays on the floor it is moved to, and jumps from there") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::SwitchFloor, kSettings)); // the provisional test control
    CHECK(flight.floor == sim::kUpperFloor);
    flight.advance(kStep, kSettings);
    CHECK(flight.y > kGround);
    CHECK(flight.y < kUpper);
    fly(flight, kSettings.floor_rise_time);
    CHECK(flight.y == doctest::Approx(kUpper));
    fly(flight, 5.0);
    CHECK(flight.y == doctest::Approx(kUpper)); // no return on its own

    REQUIRE(flight.apply(Command::Up, kSettings));
    fly(flight, kSettings.jump_rise_time);
    CHECK(flight.y == doctest::Approx(kUpper + kJump));
    fly(flight, kSettings.jump_fall_time + kStep);

    flight.set_floor(sim::kGroundFloor, kSettings); // what the world will do
    f32 landing_speed = 0.0f;
    fly_watching(flight, kSettings.floor_fall_time, [&](const sim::Flight& f) {
        landing_speed = std::fmin(landing_speed, f.velocity.y);
    });
    CHECK(flight.y == doctest::Approx(kGround));
    CHECK(landing_speed < -100.0f);                 // dropped, gravity-like
    flight.set_floor(sim::kGroundFloor, kSettings); // already there: nothing
    CHECK(flight.climb.finished());
}

TEST_CASE("flight: a jump during a floor change adds to it") {
    sim::Flight flight = sim::Flight::start(kSettings);
    flight.set_floor(sim::kUpperFloor, kSettings);
    REQUIRE(flight.apply(Command::Up, kSettings));
    fly(flight, kSettings.jump_rise_time);
    CHECK(flight.y == doctest::Approx(flight.floor_y + kJump));
    fly(flight, 2.0);
    CHECK(flight.y == doctest::Approx(kUpper));
}

TEST_CASE("flight: lanes and jumps move independently") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Up, kSettings));
    REQUIRE(flight.apply(Command::Right, kSettings));
    fly(flight, kSettings.jump_rise_time);
    CHECK(flight.x == doctest::Approx(lane_x(2)));
    CHECK(flight.y == doctest::Approx(kGround + kJump));
}

TEST_CASE("flight: the speed rises with the time flown, then levels off at the top speed") {
    sim::Flight flight = sim::Flight::start(kSettings);
    f32         last   = flight.speed;
    f64         flown  = 0.0;
    for (int second = 0; second < 240; ++second) {
        const f64 before = flight.distance;
        fly(flight, 1.0);
        CHECK(flight.speed >= last);
        flown += flight.distance - before;
        last = flight.speed;
    }
    CHECK(flight.speed == doctest::Approx(kSettings.top_speed));
    CHECK(flight.speed_factor(kSettings) == doctest::Approx(1.0f));
    CHECK(flown == doctest::Approx(flight.distance));
    // Faster than the start speed alone, slower than the top speed alone.
    CHECK(flight.distance > 240.0 * kSettings.start_speed);
    CHECK(flight.distance < 240.0 * kSettings.top_speed);

    sim::Flight fresh = sim::Flight::start(kSettings);
    CHECK(fresh.speed_factor(kSettings) == 0.0f);
    CHECK(fresh.speed == doctest::Approx(130.0f)); // decision 20
    fly(fresh, 60.0);
    CHECK(fresh.speed > 200.0f); // most of the way after a minute
    fly(fresh, 60.0);
    CHECK(fresh.speed == doctest::Approx(240.0f)); // the top after two
}

TEST_CASE("flight: other lanes move the plane less far") {
    const sim::FlightSettings narrow{.lanes = {.lane_spacing = 40.0f}};
    sim::Flight               flight = sim::Flight::start(narrow);
    REQUIRE(flight.apply(Command::Left, narrow));
    fly(flight, narrow.lane_change_time, narrow);
    CHECK(flight.x == doctest::Approx(40.0f));
}

TEST_CASE("flight: a pause freezes a move halfway, the game resumes it where it was") {
    sim::Simulation simulation(5);
    const auto      play = [&](Command command) {
        REQUIRE(simulation.push({.command = command, .time = simulation.current().time}));
        simulation.step(kStep);
    };
    play(Command::Left);
    play(Command::Up);
    simulation.step(kStep);
    play(Command::Pause);
    const sim::Flight frozen = simulation.current().flight;
    CHECK(frozen.x > lane_x(1));
    CHECK(frozen.x < lane_x(0));

    for (int i = 0; i < 120; ++i) {
        simulation.step(kStep);
    }
    CHECK(simulation.current().flight.x == frozen.x);
    CHECK(simulation.current().flight.y == frozen.y);
    CHECK(simulation.current().flight.distance == frozen.distance);
    CHECK(simulation.current().flight.speed == frozen.speed);

    play(Command::Right); // resumes, without moving
    CHECK(simulation.current().flight.lane == 0);
    for (int i = 0; i < 60; ++i) {
        simulation.step(kStep);
    }
    CHECK(simulation.current().flight.x == doctest::Approx(lane_x(0)));
    CHECK(simulation.current().flight.y == doctest::Approx(kGround));
}

TEST_CASE("flight: the simulation flies with its settings, from its start distance") {
    const sim::FlightSettings constant{.start_speed = 50.0f, .top_speed = 50.0f};
    sim::Simulation           simulation(1, constant, 10'000.0);
    for (int i = 0; i < 60; ++i) {
        simulation.step(kStep);
    }
    CHECK(simulation.current().flight.distance == doctest::Approx(10'050.0));
    CHECK(simulation.settings().start_speed == 50.0f);
}
