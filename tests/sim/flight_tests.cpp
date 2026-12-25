#include <g2t/core/fixed_step.hpp>
#include <g2t/sim/flight.hpp>
#include <g2t/sim/simulation.hpp>

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace g2t;
using sim::Command;

namespace {

constexpr sim::FlightSettings kSettings{};

// A roof's height over the floor (44 m).
constexpr f32 kRoofTop = kSettings.lanes.upper_height - kSettings.lanes.ground_height;

// A ground with one ramp in lane 0: a slope from z = 100 to 300 up to a
// roof, which ends at z = 600; and a roof of the same height in lane 1 from
// z = 2000 to 2200.
class TestGround final : public sim::Ground {
public:
    [[nodiscard]] f32 surface(i32 lane, f64 z) const noexcept override {
        if (lane == 0 && z >= 100.0 && z < 600.0) {
            return z < 300.0 ? kRoofTop * static_cast<f32>((z - 100.0) / 200.0) : kRoofTop;
        }
        return lane == 1 && z >= 2000.0 && z < 2200.0 ? kRoofTop : 0.0f;
    }
};

constexpr TestGround kRamps{};

// Flies `seconds` (whole steps, rounded up).
void fly(sim::Flight& flight, Seconds seconds, const sim::FlightSettings& settings = kSettings,
         const sim::Ground& ground = sim::kFlatGround) {
    const auto steps = static_cast<int>(std::ceil((seconds / kStep) - 1e-9));
    for (int i = 0; i < steps; ++i) {
        flight.advance(kStep, settings, ground);
    }
}

f32 lane_x(i32 lane) {
    return sim::lane_x(lane, kSettings.lanes);
}

constexpr f32 kGround = kSettings.lanes.ground_height;
constexpr f32 kUpper  = kSettings.lanes.upper_height;
constexpr f32 kJump   = kSettings.lanes.jump_height;
constexpr f32 kDuck   = kSettings.lanes.duck_depth;
constexpr f32 kRoof   = kRoofTop + kGround; // riding on TestGround's roofs

constexpr f32 kDuckTime =
    kSettings.duck_down_time + kSettings.duck_hold_time + kSettings.duck_up_time;

// Flies step by step, calling `visit(flight)` after each.
template <typename Visit>
void fly_watching(sim::Flight& flight, Seconds seconds, const Visit& visit,
                  const sim::Ground& ground = sim::kFlatGround) {
    const auto steps = static_cast<int>(std::ceil((seconds / kStep) - 1e-9));
    for (int i = 0; i < steps; ++i) {
        flight.advance(kStep, kSettings, ground);
        visit(flight);
    }
}

// Flies at a constant speed (so that distances are easy to place).
constexpr sim::FlightSettings kSteady{.start_speed = 100.0f, .top_speed = 100.0f};

void fly_to(sim::Flight& flight, f64 z, const sim::Ground& ground = kRamps) {
    while (flight.distance < z) {
        flight.advance(kStep, kSteady, ground);
    }
}

} // namespace

TEST_CASE("flight: starts on the floor in the middle lane, at the start speed") {
    const sim::Flight flight = sim::Flight::start(kSettings, 1234.0);
    CHECK(flight.lane == 1);
    CHECK(flight.hop == sim::Hop::None);
    CHECK(flight.x == lane_x(1));
    CHECK(flight.y == kGround);
    CHECK(flight.floor_y == kGround);
    CHECK(kSettings.lanes.lane_spacing == 46.0f); // chosen at the first pause
    CHECK(flight.distance == 1234.0);
    CHECK(flight.speed == 200.0f);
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

TEST_CASE("flight: the grid's wall: the move is refused, the plane hits it and comes back") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Left, kSettings));
    fly(flight, kSettings.lane_change_time);
    CHECK_FALSE(flight.apply(Command::Left, kSettings)); // into the wall
    CHECK(flight.lane == 0);
    CHECK(flight.edge_bumps == 1);
    CHECK(flight.last_bump == Command::Left);

    // Out of its lane towards the wall (+x) by almost half a lane, quickly,
    // and straight back with a slight overshoot.
    const f32 depth   = kSettings.impact_depth * kSettings.lanes.lane_spacing;
    const f32 wall    = lane_x(0) + depth;
    f32       nearest = flight.x;
    Seconds   time    = 0.0;
    Seconds   reached = 0.0; // the wall
    Seconds   back    = 0.0; // back in the lane (within a metre)
    fly_watching(flight, 2.0, [&](const sim::Flight& f) {
        time += kStep;
        if (std::fabs(f.x - wall) < 0.5f) {
            reached = reached == 0.0 ? time : reached;
        }
        if (back == 0.0 && reached > 0.0 && std::fabs(f.x - lane_x(0)) < 1.0f) {
            back = time;
        }
        nearest = std::fmin(nearest, f.x);
    });
    CHECK(depth > 0.4f * kSettings.lanes.lane_spacing);
    CHECK(reached <= kSettings.impact_out_time + 0.02);
    CHECK(back > kSettings.impact_out_time + 0.1);
    CHECK(back < kSettings.impact_out_time + kSettings.impact_back_time);
    CHECK(back < 0.5);                            // quick: no stop against the wall
    CHECK(nearest < lane_x(0) - 0.5f);            // the overshoot...
    CHECK(nearest > lane_x(0) - (0.25f * depth)); // ...slight
    CHECK(flight.x == doctest::Approx(lane_x(0)));

    REQUIRE(flight.apply(Command::Right, kSettings));
    REQUIRE(flight.apply(Command::Right, kSettings));
    CHECK_FALSE(flight.apply(Command::Right, kSettings));
    CHECK(flight.edge_bumps == 2);
    CHECK(flight.last_bump == Command::Right);
    CHECK_FALSE(flight.apply(Command::Pause, kSettings));
    CHECK(flight.edge_bumps == 2);
    fly(flight, 0.08);
    CHECK(flight.impact.value() < 0.0f); // towards the right wall
}

namespace {

// The heights of a jump, step by step, from take-off to landing.
std::vector<f32> watch_jump(sim::Flight& flight) {
    std::vector<f32> heights{flight.y};
    while (heights.size() < 120) {
        flight.advance(kStep, kSettings);
        heights.push_back(flight.y);
        if (flight.hop != sim::Hop::Air) {
            break;
        }
    }
    return heights;
}

} // namespace

TEST_CASE("flight: up jumps along an arc: up fast, over the top without stopping, down") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Up, kSettings));
    CHECK(flight.hop == sim::Hop::Air);
    CHECK(flight.air_phase == sim::AirPhase::Rise);
    CHECK(kSettings.jump_speed() > 120.0f); // an abrupt take-off

    const std::vector<f32> heights = watch_jump(flight);
    const auto             top     = std::ranges::max_element(heights);
    const Seconds          rise    = static_cast<f64>(top - heights.begin()) * kStep;
    const Seconds          landed  = static_cast<f64>(heights.size() - 1) * kStep;
    CHECK(*top == doctest::Approx(kGround + kJump).epsilon(0.01));
    CHECK(rise == doctest::Approx(kSettings.jump_rise_time).epsilon(0.1));
    CHECK(landed == doctest::Approx(kSettings.jump_time()).epsilon(0.05));
    CHECK(landed > 0.8); // C06 T5: 0.84 s
    CHECK(landed < 0.9);
    CHECK(rise < landed - rise); // up quicker than down
    CHECK(flight.y == kGround);  // stays on the street

    // No plateau: over any 0.15 s, the height changes by at least 3 m, but
    // right around the top.
    const auto window = static_cast<usize>(std::lround(0.15 / kStep));
    const auto peak   = static_cast<usize>(top - heights.begin());
    for (usize i = 0; i + window < heights.size(); ++i) {
        const bool around_top = i + window + 6 > peak && i < peak + 6;
        if (!around_top) {
            CAPTURE(i);
            CHECK(std::fabs(heights[i + window] - heights[i]) > 3.0f);
        }
    }
}

TEST_CASE("flight: jump_lift is the arc the flight flies (C11: the coins' arcs)") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Up, kSettings));
    f32 time = 0.0f;
    while (time < kSettings.jump_time() - 0.02f) {
        flight.advance(kStep, kSettings);
        time += static_cast<f32>(kStep);
        CAPTURE(time);
        CHECK(flight.y - kGround == doctest::Approx(kSettings.jump_lift(time)).epsilon(0.01));
    }
    CHECK(kSettings.jump_lift(kSettings.jump_rise_time) == doctest::Approx(kJump));
    CHECK(kSettings.jump_lift(-0.1f) == 0.0f);
    CHECK(kSettings.jump_lift(kSettings.jump_time() + 0.1f) == 0.0f);
}

TEST_CASE("flight: a flight may start in any lane, riding its surface") {
    const sim::Flight flight = sim::Flight::start(kSettings, 1100.0, kRamps, 0.0, 1);
    const sim::Flight roof   = sim::Flight::start(kSettings, 400.0, kRamps, 0.0, 0);
    CHECK(flight.lane == 1);
    CHECK(roof.lane == 0);
    CHECK(roof.from_lane == 0);
    CHECK(roof.x == lane_x(0));
    CHECK(roof.y == kRoof);
    CHECK(sim::Flight::start(kSettings, 0.0, kRamps, 0.0, 7).lane == 2); // clamped
}

TEST_CASE("flight: no jumping in mid-air") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Up, kSettings));
    fly(flight, 0.1);
    CHECK_FALSE(flight.apply(Command::Up, kSettings));
    fly(flight, 0.5);
    CHECK_FALSE(flight.apply(Command::Up, kSettings));
    CHECK(flight.edge_bumps == 0);
}

TEST_CASE("flight: down ducks under the riding height for a moment, then comes back") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Down, kSettings));
    f32 lowest = flight.y;
    // (Plus a step or two: each phase starts on the step after the last.)
    fly_watching(flight, kDuckTime + (2.0 * kStep),
                 [&](const sim::Flight& f) { lowest = std::fmin(lowest, f.y); });
    CHECK(lowest == doctest::Approx(kGround - kDuck));
    CHECK(flight.y == doctest::Approx(kGround));
    // Never under the street: the plane's centre is 7.75 m above its wheels.
    CHECK(kGround - kDuck > 7.75f + 3.0f);
}

TEST_CASE("flight: down during a jump throws the plane down, then it ducks") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Up, kSettings));
    fly(flight, kSettings.jump_rise_time);
    REQUIRE(flight.apply(Command::Down, kSettings));
    CHECK(flight.hop == sim::Hop::Air);
    Seconds landed = 0.0;
    Seconds time   = 0.0;
    f32     lowest = flight.y;
    fly_watching(flight, 1.0, [&](const sim::Flight& f) {
        time += kStep;
        if (landed == 0.0 && f.hop != sim::Hop::Air) {
            landed = time;
        }
        lowest = std::fmin(lowest, f.y);
    });
    CHECK(landed < 0.5 * kSettings.jump_fall_time); // well before a plain fall
    CHECK(lowest == doctest::Approx(kGround - kDuck));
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
    CHECK(flight.hop == sim::Hop::Air);
    flight.advance(kStep, kSettings);
    CHECK(flight.y > low);
    fly(flight, 2.0);
    CHECK(flight.y == doctest::Approx(kGround));
}

TEST_CASE("flight: the plane rides up a ramp, along its roof, and falls off its end") {
    sim::Flight flight = sim::Flight::start(kSteady, 0.0, kRamps);
    REQUIRE(flight.apply(Command::Left, kSteady)); // lane 0, where the ramp is
    fly_to(flight, 200.0);
    CHECK(flight.hop == sim::Hop::None);
    CHECK(flight.y == doctest::Approx(kGround + (kRoofTop / 2.0f)).epsilon(0.01)); // halfway up
    CHECK(flight.surface_speed == doctest::Approx(kRoofTop / 2.0f).epsilon(0.01)); // in 2 s
    CHECK(flight.velocity.y == doctest::Approx(kRoofTop / 2.0f).epsilon(0.01));

    fly_to(flight, 400.0);
    CHECK(flight.y == doctest::Approx(kRoof));
    CHECK(flight.floor_y == doctest::Approx(kRoof));

    // The end of the roof: falls by gravity, not all at once.
    fly_to(flight, 600.0 + 0.05);
    CHECK(flight.hop == sim::Hop::Air);
    CHECK(flight.y > kRoof - 1.0f);
    f32 landing_speed = 0.0f;
    while (flight.hop == sim::Hop::Air) {
        flight.advance(kStep, kSteady, kRamps);
        landing_speed = std::fmin(landing_speed, flight.velocity.y);
    }
    CHECK(flight.y == doctest::Approx(kGround));
    CHECK(landing_speed < -100.0f);
}

TEST_CASE("flight: a fast climb follows a continuous slope but still smooths a real step") {
    constexpr sim::FlightSettings kFast{.start_speed = 825.0f, .top_speed = 825.0f};
    sim::Flight                   flight = sim::Flight::start(kFast, 99.0, kRamps, 0.0, 0);
    while (flight.distance < 300.0) {
        flight.advance(kStep, kFast, kRamps);
        CHECK(flight.y == doctest::Approx(kGround + kRamps.surface(0, flight.distance)));
        CHECK(flight.surface_speed > 0.0f);
    }
    flight = sim::Flight::start(kFast, 1999.0, kRamps, 0.0, 1);
    flight.advance(kStep, kFast, kRamps);
    CHECK(flight.floor_y == kRoof);
    CHECK(flight.surface_speed == 0.0f);
    CHECK(flight.y < kRoof);
    CHECK(flight.step_up.value() < 0.0f);
}

TEST_CASE("flight: a jump on a ramp follows it, and lands cleanly on it") {
    sim::Flight flight = sim::Flight::start(kSteady, 0.0, kRamps);
    REQUIRE(flight.apply(Command::Left, kSteady));
    fly_to(flight, 150.0);
    const f32 take_off = flight.y;
    REQUIRE(flight.apply(Command::Up, kSteady));
    f32 top_above = 0.0f; // above the slope, all along
    while (flight.hop == sim::Hop::Air || flight.distance < 160.0) {
        flight.advance(kStep, kSteady, kRamps);
        top_above = std::fmax(top_above, flight.y - flight.floor_y);
    }
    CHECK(top_above == doctest::Approx(kJump).epsilon(0.02)); // the same arc over the slope
    CHECK(flight.y > take_off);
    CHECK(flight.y == doctest::Approx(flight.floor_y));          // on the slope
    CHECK(flight.step_up.value() > -kSettings.lanes.duck_depth); // no lift after landing
}

TEST_CASE("flight: a duck on a roof stays relative to it") {
    sim::Flight flight = sim::Flight::start(kSteady, 0.0, kRamps);
    REQUIRE(flight.apply(Command::Left, kSteady));
    fly_to(flight, 350.0);
    REQUIRE(flight.apply(Command::Down, kSteady));
    fly(flight, 0.2, kSteady, kRamps);
    CHECK(flight.y == doctest::Approx(kRoof - kDuck));
}

TEST_CASE("flight: changing lanes onto a roof steps up, off a roof falls down") {
    sim::Flight flight = sim::Flight::start(kSteady, 0.0, kRamps);
    fly_to(flight, 400.0); // lane 1, beside lane 0's roof
    CHECK(flight.y == kGround);
    REQUIRE(flight.apply(Command::Left, kSteady));
    f32 biggest_rise = 0.0f;
    for (int i = 0; i < 90; ++i) {
        const f32 before = flight.y;
        flight.advance(kStep, kSteady, kRamps);
        biggest_rise = std::fmax(biggest_rise, flight.y - before);
    }
    CHECK(flight.y == doctest::Approx(kRoof));
    CHECK(biggest_rise < 5.0f); // lifted smoothly, not in one go

    REQUIRE(flight.apply(Command::Right, kSteady)); // back over the street
    fly(flight, 0.15, kSteady, kRamps);
    CHECK(flight.hop == sim::Hop::Air);
    fly(flight, 1.5, kSteady, kRamps);
    CHECK(flight.y == doctest::Approx(kGround));
}

TEST_CASE("flight: a jump from a roof rises as high above it, and the roof's end drops it") {
    sim::Flight flight = sim::Flight::start(kSettings, 2000.0, kRamps); // on lane 1's roof
    CHECK(flight.y == doctest::Approx(kUpper));
    REQUIRE(flight.apply(Command::Up, kSettings));
    fly(flight, kSettings.jump_rise_time + (2.0 * kStep), kSettings, kRamps);
    CHECK(flight.y == doctest::Approx(kUpper + kJump).epsilon(0.01));

    fly(flight, 2.5, kSettings, kRamps); // past the roof's end (2200)
    CHECK(flight.distance > 2200.0);
    CHECK(flight.y == doctest::Approx(kGround));
}

TEST_CASE("flight: lanes and jumps move independently") {
    sim::Flight flight = sim::Flight::start(kSettings);
    REQUIRE(flight.apply(Command::Up, kSettings));
    REQUIRE(flight.apply(Command::Right, kSettings));
    fly(flight, kSettings.jump_rise_time + (2.0 * kStep));
    CHECK(flight.x == doctest::Approx(lane_x(2)));
    CHECK(flight.y == doctest::Approx(kGround + kJump).epsilon(0.01));
}

TEST_CASE("flight: the same commands on the same ground give the same flight") {
    const auto play = [] {
        sim::Flight       flight    = sim::Flight::start(kSteady, 0.0, kRamps);
        constexpr Command kScript[] = {
            Command::Left, Command::Up, Command::Down, Command::Left, Command::Right, Command::Up,
        };
        for (const Command command : kScript) {
            flight.apply(command, kSteady);
            fly(flight, 0.37, kSteady, kRamps);
        }
        fly_to(flight, 650.0);
        return flight;
    };
    const sim::Flight a = play();
    const sim::Flight b = play();
    CHECK(a.x == b.x);
    CHECK(a.y == b.y);
    CHECK(a.distance == b.distance);
    CHECK(a.hop == b.hop);
}

TEST_CASE("flight: the standard speed keeps rising past the last key") {
    sim::Flight flight = sim::Flight::start(kSettings);
    CHECK(flight.speed_factor(kSettings) == doctest::Approx(0.4f));
    f32 last  = flight.speed;
    f64 flown = 0.0;
    for (int second = 1; second <= 360; ++second) {
        const f64 before = flight.distance;
        fly(flight, 1.0);
        CHECK(flight.speed > last);
        CHECK(flight.distance - before > last);
        CHECK(flight.distance - before <= flight.speed);
        flown += flight.distance - before;
        last = flight.speed;
    }
    CHECK(flight.speed == doctest::Approx(825.0 + 30.0 * std::log1p(2.0)));
    CHECK(flight.speed_factor(kSettings) == doctest::Approx(1.0f));
    CHECK(flown == doctest::Approx(flight.distance));
    CHECK(kSettings.speed_at(30.0) == 250.0f);
    CHECK(kSettings.speed_at(60.0) == 275.0f);
    CHECK(kSettings.speed_at(120.0) == 350.0f);
    CHECK(kSettings.speed_at(180.0) == 500.0f);
    CHECK(kSettings.speed_at(240.0) == 660.0f);
    CHECK(kSettings.speed_at(300.0) == 825.0f);
}

TEST_CASE("flight: a custom speed ramp still levels off at the configured top speed") {
    constexpr sim::FlightSettings kCustom{.speed_ramp_time = 60.0f};
    sim::Flight                   flight = sim::Flight::start(kCustom);
    CHECK(flight.speed == kCustom.start_speed);
    CHECK(flight.speed_factor(kCustom) == 0.0f);
    fly(flight, 60.0, kCustom);
    CHECK(flight.speed == doctest::Approx(kCustom.top_speed));
    fly(flight, 60.0, kCustom);
    CHECK(flight.speed == doctest::Approx(kCustom.top_speed));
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
    CHECK(&simulation.ground() == &sim::kFlatGround);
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
