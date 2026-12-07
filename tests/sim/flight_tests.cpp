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

f32 altitude_y(i32 altitude) {
    return sim::altitude_y(altitude, kSettings.lanes);
}

} // namespace

TEST_CASE("flight: starts cruising in the middle lane, at the start speed") {
    const sim::Flight flight = sim::Flight::start(kSettings, 1234.0);
    CHECK(flight.lane == 1);
    CHECK(flight.altitude == sim::kCruiseAltitude);
    CHECK(flight.x == lane_x(1));
    CHECK(flight.y == altitude_y(1));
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

TEST_CASE("flight: the grid's edge refuses the move and counts a bump towards it") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Left, kSettings));
    CHECK_FALSE(flight.apply(Command::Left, kSettings)); // already heading for lane 0
    CHECK(flight.lane == 0);
    CHECK(flight.edge_bumps == 1);
    CHECK(flight.last_bump == Command::Left);
    fly(flight, 0.5);
    CHECK(flight.x == doctest::Approx(lane_x(0))); // no wrapping around

    REQUIRE(flight.apply(Command::Right, kSettings));
    REQUIRE(flight.apply(Command::Right, kSettings));
    CHECK_FALSE(flight.apply(Command::Right, kSettings));
    CHECK(flight.edge_bumps == 2);
    CHECK(flight.last_bump == Command::Right);
    CHECK_FALSE(flight.apply(Command::Pause, kSettings));
    CHECK(flight.edge_bumps == 2);
}

TEST_CASE("flight: up climbs one altitude, holds, then comes back to the cruise on its own") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Up, kSettings));
    CHECK(flight.altitude == 2);

    fly(flight, kSettings.climb_time);
    CHECK(flight.y == doctest::Approx(altitude_y(2)));

    fly(flight, kSettings.hold_time - (2.0 * kStep));
    CHECK(flight.altitude == 2); // still holding
    CHECK(flight.y == doctest::Approx(altitude_y(2)));

    fly(flight, 3.0 * kStep);
    CHECK(flight.altitude == sim::kCruiseAltitude); // on the way back
    CHECK(flight.y < altitude_y(2));
    CHECK(flight.velocity.y < 0.0f);

    fly(flight, kSettings.return_time);
    CHECK(flight.y == doctest::Approx(altitude_y(1)));
    CHECK(flight.velocity.y == doctest::Approx(0.0f));
}

TEST_CASE("flight: down dives one altitude below the cruise and comes back too") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Down, kSettings));
    fly(flight, kSettings.climb_time);
    CHECK(flight.y == doctest::Approx(altitude_y(0)));
    fly(flight, kSettings.hold_time + kSettings.return_time + (2.0 * kStep));
    CHECK(flight.y == doctest::Approx(altitude_y(1)));
}

TEST_CASE("flight: down during a climb dives at once, up during a dive climbs") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Up, kSettings));
    fly(flight, 0.1);
    const f32 highest = flight.y;
    REQUIRE(flight.apply(Command::Down, kSettings));
    CHECK(flight.altitude == 0);
    flight.advance(kStep, kSettings);
    CHECK(flight.y < highest);
    fly(flight, 2.0 * kSettings.climb_time);
    CHECK(flight.y == doctest::Approx(altitude_y(0)));

    REQUIRE(flight.apply(Command::Up, kSettings));
    CHECK(flight.altitude == 2);
    fly(flight, 2.0 * kSettings.climb_time);
    CHECK(flight.y == doctest::Approx(altitude_y(2)));
}

TEST_CASE("flight: up again once up stays up a little longer; up during the return climbs again") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Up, kSettings));
    fly(flight, kSettings.climb_time + (0.5 * kSettings.hold_time));
    REQUIRE(flight.apply(Command::Up, kSettings)); // the hold starts over
    fly(flight, kSettings.hold_time - (2.0 * kStep));
    CHECK(flight.altitude == 2);
    CHECK(flight.y == doctest::Approx(altitude_y(2)));

    fly(flight, 0.15); // on the way back
    REQUIRE(flight.altitude == sim::kCruiseAltitude);
    const f32 lowest = flight.y;
    REQUIRE(flight.apply(Command::Up, kSettings));
    flight.advance(kStep, kSettings);
    CHECK(flight.y > lowest);
}

TEST_CASE("flight: lanes and altitudes move independently") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Up, kSettings));
    REQUIRE(flight.apply(Command::Right, kSettings));
    fly(flight, 0.3);
    CHECK(flight.x == doctest::Approx(lane_x(2)));
    CHECK(flight.y == doctest::Approx(altitude_y(2)));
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

    const sim::Flight fresh = sim::Flight::start(kSettings);
    CHECK(fresh.speed_factor(kSettings) == 0.0f);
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
    for (int i = 0; i < 30; ++i) {
        simulation.step(kStep);
    }
    CHECK(simulation.current().flight.x == doctest::Approx(lane_x(0)));
    CHECK(simulation.current().flight.y == doctest::Approx(altitude_y(2)));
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
