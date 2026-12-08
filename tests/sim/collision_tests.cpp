#include <g2t/core/fixed_step.hpp>
#include <g2t/sim/collision.hpp>
#include <g2t/sim/simulation.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

using namespace g2t;
using sim::Command;
using sim::ContactSource;
using sim::Face;
using sim::ObstacleId;

namespace {

// A steady 200 m/s, so that distances and times are easy to place.
constexpr sim::FlightSettings    kSteady{.start_speed = 200.0f, .top_speed = 200.0f};
constexpr f32                    kSpacing = kSteady.lanes.lane_spacing;
constexpr sim::CollisionSettings kCollision{};
// Something to duck under hovers this high over the surface (the world's
// helicopters and crane jibs: tools/assets/cimes.mjs).
constexpr f64 kDuckBase = 14.5;

// Shapes in their models' coordinates (base centred at the origin).
constexpr Box kBlock{.min = {-11.0f, 0.0f, -9.0f}, .max = {11.0f, 44.0f, 9.0f}}; // fills a lane
constexpr Box kLow{.min = {-8.0f, 0.0f, -7.0f}, .max = {8.0f, 17.0f, 7.0f}};     // to jump
constexpr Box kBalloon{.min = {-4.35f, 0.0f, -4.35f}, .max = {4.35f, 15.9f, 4.35f}};
constexpr Box kThin{.min = {-5.0f, 0.0f, -0.25f}, .max = {5.0f, 40.0f, 0.25f}};
// Beside the plane's lane: in reach of its wing tips (23.2 m), not its box.
constexpr Box kBeside{.min = {-5.0f, 0.0f, -9.0f}, .max = {45.0f, 44.0f, 9.0f}};
// A crane: mast and jib along x (as obstacle.crane).
constexpr std::array<Box, 2> kCrane{
    Box{.min = {-15.0f, 0.0f, -2.0f}, .max = {-11.0f, 56.0f, 2.0f}},
    Box{.min = {-13.0f, 48.0f, -1.0f}, .max = {27.0f, 51.0f, 1.0f}},
};

// Hung kDuckBase over the surface: a helicopter's module (a lane wide,
// 13.5 m deep, as obstacle.helicopter) and a crane's jib across the grid.
constexpr Box kModule{.min = {-12.0f, 0.0f, 0.0f}, .max = {12.0f, 13.2f, 13.5f}};
constexpr Box kJib{.min = {-60.0f, 0.0f, -2.3f}, .max = {60.0f, 3.5f, 2.3f}};

struct Shapes {
    sim::ShapeTable table;
    sim::ShapeId    module  = add("test.module", kModule);
    sim::ShapeId    jib     = add("test.jib", kJib);
    sim::ShapeId    block   = add("test.block", kBlock);
    sim::ShapeId    low     = add("test.low", kLow);
    sim::ShapeId    balloon = add("test.balloon", kBalloon);
    sim::ShapeId    thin    = add("test.thin", kThin);
    sim::ShapeId    beside  = add("test.beside", kBeside);
    sim::ShapeId    crane   = table.add(asset_id("test.crane"), 0, kCrane).value_or(0);

    sim::ShapeId add(std::string_view name, const Box& box) {
        return table.add(asset_id(name), 0, std::span<const Box>{&box, 1}).value_or(0);
    }
};

// Obstacles placed by hand, kept in id order.
class TestObstacles final : public sim::Obstacles {
public:
    std::vector<sim::Obstacle> all;

    // An obstacle of `shape` in `lane`, its base at `y` and `z`.
    void place(sim::ShapeId shape, const sim::ShapeTable& table, i32 lane, f64 z, f64 y = 0.0,
               sim::QuarterTurn turn = sim::QuarterTurn::None, Vec3 velocity = {},
               f64 x_offset = 0.0) {
        const f64 x      = sim::lane_x(lane, kSteady.lanes) + x_offset;
        const Box bounds = quarter_turned(table.bounds(shape), static_cast<u32>(turn));
        all.push_back({
            .id       = ObstacleId{static_cast<u32>(all.size() + 1)},
            .shape    = shape,
            .position = {x, y, z},
            .turn     = turn,
            .velocity = velocity,
            .epoch    = 0.0,
            .lanes    = velocity == Vec3{} ? sim::lane_mask(static_cast<f32>(x) + bounds.min.x,
                                                            static_cast<f32>(x) + bounds.max.x)
                                           : u8{0b111},
        });
    }

    [[nodiscard]] usize gather(f64 from, f64 to, Seconds time,
                               std::span<sim::Obstacle> out) const noexcept override {
        usize count = 0;
        for (const sim::Obstacle& obstacle : all) {
            const f64 z = obstacle.position_at(time).z;
            if (z > from - 60.0 && z < to + 60.0 && count < out.size()) {
                out[count++] = obstacle;
            }
        }
        return count;
    }
};

// A world, a simulation through it, and every contact it reports.
struct Run {
    Shapes                    shapes;
    TestObstacles             obstacles;
    const sim::Ground*        ground    = &sim::kFlatGround;
    sim::CollisionSettings    collision = kCollision;
    std::vector<sim::Contact> contacts;

    [[nodiscard]] sim::Simulation start(f64 distance = 0.0) const {
        return sim::Simulation(1, kSteady, distance,
                               {.ground = ground, .obstacles = &obstacles, .shapes = &shapes.table},
                               collision);
    }

    // Steps until the plane reaches `z` (or `max_steps`), noting contacts.
    void fly_to(sim::Simulation& simulation, f64 z, int max_steps = 4000) {
        for (int i = 0; i < max_steps && simulation.current().flight.distance < z; ++i) {
            step(simulation);
        }
    }
    void step(sim::Simulation& simulation, int steps = 1) {
        for (int i = 0; i < steps; ++i) {
            simulation.step(kStep);
            for (const sim::Contact& contact : simulation.current().contacts.view()) {
                contacts.push_back(contact);
            }
        }
    }
};

// The time at which a 200 m/s plane started at `from` reaches `z`.
[[nodiscard]] Seconds when_at(f64 z, f64 from = 0.0) {
    return (z - from) / 200.0;
}

// The front of the plane's box, from its centre.
constexpr f64 kFront = kCollision.plane_box.max.z;

} // namespace

// ---------------------------------------------------------------- shapes, lanes

TEST_CASE("collision: the shape table finds models and wraps their variants") {
    sim::ShapeTable  table;
    const Box        a{.min = {-1, 0, -1}, .max = {1, 2, 1}};
    const Box        b{.min = {-3, 0, -1}, .max = {3, 1, 1}};
    const std::array two{a, b};
    REQUIRE(table.add(asset_id("one"), 0, std::span<const Box>{&a, 1}) == sim::ShapeId{0});
    REQUIRE(table.add(asset_id("two"), 0, two) == sim::ShapeId{1});
    REQUIRE(table.add(asset_id("two"), 1, std::span<const Box>{&b, 1}) == sim::ShapeId{2});
    CHECK(table.find(asset_id("one")) == sim::ShapeId{0});
    CHECK(table.find(asset_id("two"), 1) == sim::ShapeId{2});
    CHECK(table.find(asset_id("two"), 3) == sim::ShapeId{2}); // wrapped like the view does
    CHECK_FALSE(table.find(asset_id("three")));
    CHECK(table.boxes(1).size() == 2);
    CHECK(table.bounds(1) == Box{.min = {-3, 0, -1}, .max = {3, 2, 1}});

    sim::ShapeTable full;
    for (usize i = 0; i < sim::kMaxShapes; ++i) {
        REQUIRE(full.add(asset_id("x"), static_cast<u32>(i), std::span<const Box>{&a, 1}));
    }
    CHECK_FALSE(full.add(asset_id("y"), 0, std::span<const Box>{&a, 1}));
}

TEST_CASE("collision: lane masks and quarter turns") {
    CHECK(sim::lane_mask(-9.0f, 9.0f) == 0b010);
    CHECK(sim::lane_mask(20.0f, 30.0f) == 0b011); // across the line between lanes 0 and 1
    CHECK(sim::lane_mask(-100.0f, 100.0f) == 0b111);
    CHECK(sim::lane_mask(80.0f, 90.0f) == 0); // outside the grid
    CHECK(sim::quarter_turn(0.0f) == sim::QuarterTurn::None);
    CHECK(sim::quarter_turn(kPi / 2.0f) == sim::QuarterTurn::Quarter);
    CHECK(sim::quarter_turn(kPi) == sim::QuarterTurn::Half);
    CHECK(sim::quarter_turn(-kPi / 2.0f) == sim::QuarterTurn::ThreeQuarters);
}

// ---------------------------------------------------------------- the cases of the fiche

TEST_CASE("collision: running into an obstacle is a front contact that holds the plane") {
    Run run;
    run.obstacles.place(run.shapes.block, run.shapes.table, 1, 300.0);
    sim::Simulation simulation = run.start();
    run.fly_to(simulation, 400.0, 200);

    REQUIRE(run.contacts.size() == 1);
    const sim::Contact& contact = run.contacts[0];
    CHECK(contact.source == ContactSource::Obstacle);
    CHECK(contact.face == Face::Front);
    CHECK(contact.obstacle == ObstacleId{1});
    CHECK(contact.normal == Vec3{0.0f, 0.0f, -1.0f});
    CHECK(contact.distance == doctest::Approx(300.0 - 9.0 - kFront).epsilon(1e-6));

    // Held against the face: no further along, the same contact not repeated.
    const sim::State& state = simulation.current();
    CHECK(state.flight.held);
    CHECK(state.blocker.obstacle == ObstacleId{1});
    CHECK(state.flight.distance == doctest::Approx(contact.distance).epsilon(1e-5));
    CHECK(state.flight.distance + kFront <= 291.0);
}

TEST_CASE("collision: a held plane that gets clear flies on") {
    Run run;
    run.obstacles.place(run.shapes.block, run.shapes.table, 1, 300.0);
    sim::Simulation simulation = run.start();
    run.fly_to(simulation, 400.0, 100);
    REQUIRE(simulation.current().flight.held);
    const f64 stopped = simulation.current().flight.distance;

    REQUIRE(simulation.push({.command = Command::Left, .time = simulation.current().time}));
    run.step(simulation, 30);
    CHECK_FALSE(simulation.current().flight.held);
    CHECK(simulation.current().flight.distance > stopped + 50.0);
    CHECK(run.contacts.size() == 1); // sliding out along the face is not a bump
}

TEST_CASE("collision: a jump at the right time clears a low obstacle") {
    for (const bool jump : {true, false}) {
        CAPTURE(jump);
        Run run;
        run.obstacles.place(run.shapes.low, run.shapes.table, 1, 400.0);
        sim::Simulation simulation = run.start();
        if (jump) {
            // At the top of the jump (0.35 s after take-off) over the obstacle.
            REQUIRE(simulation.push({.command = Command::Up, .time = when_at(400.0) - 0.35}));
        }
        run.fly_to(simulation, 500.0, 200);
        if (jump) {
            CHECK(run.contacts.empty());
            CHECK(simulation.current().flight.distance >= 500.0);
        } else {
            REQUIRE(run.contacts.size() == 1);
            CHECK(run.contacts[0].face == Face::Front);
        }
    }
}

TEST_CASE("collision: ducking passes under a high obstacle") {
    for (const bool duck : {true, false}) {
        CAPTURE(duck);
        Run run;
        run.obstacles.place(run.shapes.balloon, run.shapes.table, 1, 400.0, kDuckBase);
        sim::Simulation simulation = run.start();
        if (duck) {
            // Down before the plane's nose reaches it.
            const f64 reach = 400.0 - 4.35 - kFront;
            REQUIRE(simulation.push({.command = Command::Down, .time = when_at(reach) - 0.15}));
        }
        run.fly_to(simulation, 500.0, 200);
        if (duck) {
            CHECK(run.contacts.empty());
        } else {
            REQUIRE(run.contacts.size() == 1);
            CHECK(run.contacts[0].face == Face::Front);
        }
    }
}

TEST_CASE("collision: changing lanes into an obstacle's side is a bump back") {
    Run run;
    run.obstacles.place(run.shapes.block, run.shapes.table, 0, 300.0);
    sim::Simulation simulation = run.start();
    // Alongside it: the plane's box already overlaps it along z.
    REQUIRE(simulation.push({.command = Command::Left, .time = when_at(290.0)}));
    run.fly_to(simulation, 400.0, 200);

    REQUIRE(run.contacts.size() == 1);
    const sim::Contact& contact = run.contacts[0];
    CHECK(contact.face == Face::Side);
    CHECK(contact.normal == Vec3{-1.0f, 0.0f, 0.0f}); // the block's face towards the plane
    const sim::Flight& flight = simulation.current().flight;
    CHECK(flight.side_bumps == 1);
    CHECK(flight.lane == 1); // back to the lane it came from
    CHECK(flight.x == doctest::Approx(sim::lane_x(1)).epsilon(1e-3));
    CHECK_FALSE(flight.held);
}

TEST_CASE("collision: a wing brushing the next lane's obstacle is no contact") {
    Run run;
    run.obstacles.place(run.shapes.beside, run.shapes.table, 0, 300.0, 0.0, sim::QuarterTurn::None,
                        {}, 25.0 - kSpacing); // from x = 20
    const sim::Obstacle& beside = run.obstacles.all[0];
    // The wing tips (23.2 m out) would reach it, the forgiving box (9 m) does not.
    CHECK(beside.position.x - 5.0 < 23.2);
    sim::Simulation simulation = run.start();
    run.fly_to(simulation, 400.0, 200);
    CHECK(run.contacts.empty());
}

TEST_CASE("collision: a corner counts as the kinder face, a side") {
    // Where the plane's box is as it changes lanes, without obstacles.
    const Run       free_run;
    sim::Simulation probe = free_run.start();
    REQUIRE(probe.push({.command = Command::Left, .time = when_at(250.0)}));
    f64 corner_z = 0.0;
    for (int i = 0; i < 200; ++i) {
        const f32 before = probe.current().flight.x + kCollision.plane_box.max.x;
        probe.step(kStep);
        const f32 after = probe.current().flight.x + kCollision.plane_box.max.x;
        if (before < 30.0f && after >= 30.0f) {
            // The side crosses x = 30 during this step: put a front face
            // where the nose is 0.2 m later (within corner_margin), so that
            // the front is entered last, by a hair.
            const f64 f = (30.0 - before) / (after - before);
            corner_z = probe.previous().flight.distance +
                       (f * (probe.current().flight.distance - probe.previous().flight.distance)) +
                       kFront + 0.2;
            break;
        }
    }
    REQUIRE(corner_z > 0.0);

    for (const f32 margin : {kCollision.corner_margin, 0.0f}) {
        CAPTURE(margin);
        Run run;
        run.collision.corner_margin = margin;
        // A block from x = 30 outwards, its front face at corner_z.
        run.obstacles.place(run.shapes.beside, run.shapes.table, 0, corner_z + 9.0, 0.0,
                            sim::QuarterTurn::None, {}, 35.0 - kSpacing);
        sim::Simulation simulation = run.start();
        REQUIRE(simulation.push({.command = Command::Left, .time = when_at(250.0)}));
        run.fly_to(simulation, corner_z + 100.0, 300);
        REQUIRE_FALSE(run.contacts.empty());
        // Without the margin, the front, entered last, would be a crash.
        CHECK(run.contacts[0].face == (margin > 0.0f ? Face::Side : Face::Front));
    }
}

namespace {

// Lane 0 has a roof 36 m high from z = 200 to 2000; lane 1 a roof without
// a ramp from z = 3000 on, and a ramp from z = 5000 (240 m up to 36 m).
class Roofs final : public sim::Ground {
public:
    [[nodiscard]] f32 surface(i32 lane, f64 z) const noexcept override {
        if (lane == 0 && z >= 200.0 && z < 2000.0) {
            return 36.0f;
        }
        if (lane == 1 && z >= 3000.0 && z < 4000.0) {
            return 36.0f;
        }
        if (lane == 1 && z >= 5000.0 && z < 6000.0) {
            return z < 5240.0 ? 36.0f * static_cast<f32>((z - 5000.0) / 240.0) : 36.0f;
        }
        if (lane <= 1 && z >= 7000.0 && z < 8000.0) {
            return 36.0f; // two roofs side by side
        }
        return 0.0f;
    }
};

constexpr Roofs kRoofs{};

// A roof under every lane, everywhere: the plane rides on the upper floor.
class UpperFloor final : public sim::Ground {
public:
    [[nodiscard]] f32 surface(i32 /*lane*/, f64 /*z*/) const noexcept override {
        return kSteady.lanes.upper_height - kSteady.lanes.ground_height;
    }
};

constexpr UpperFloor kUpperFloor{};

} // namespace

TEST_CASE("collision: a roof's flank is a bump, landing on it from above is not") {
    Run run;
    run.ground                 = &kRoofs;
    sim::Simulation simulation = run.start();
    REQUIRE(simulation.push({.command = Command::Left, .time = when_at(500.0)}));
    run.fly_to(simulation, 700.0);
    REQUIRE(run.contacts.size() == 1);
    CHECK(run.contacts[0].source == ContactSource::Roof);
    CHECK(run.contacts[0].face == Face::Side);
    CHECK(run.contacts[0].lane == 0);
    CHECK(simulation.current().flight.lane == 1);

    // From a roof beside it, at the same height: the plane rides onto it.
    Run             beside;
    sim::Simulation across = [&] {
        beside.ground = &kRoofs;
        return beside.start(7000.0);
    }();
    REQUIRE(across.push({.command = Command::Left, .time = 0.3}));
    beside.fly_to(across, 7600.0);
    CHECK(beside.contacts.empty());
    CHECK(across.current().flight.lane == 0);
}

TEST_CASE("collision: a roof rising ahead without a ramp is a front contact, a ramp is not") {
    Run run;
    run.ground                 = &kRoofs;
    sim::Simulation simulation = run.start(2500.0);
    run.fly_to(simulation, 3100.0, 300);
    REQUIRE(run.contacts.size() == 1);
    CHECK(run.contacts[0].source == ContactSource::Roof);
    CHECK(run.contacts[0].face == Face::Front);
    CHECK(run.contacts[0].distance == doctest::Approx(3000.0 - kFront).epsilon(1e-6));
    CHECK(simulation.current().flight.held);

    Run             ramp;
    sim::Simulation up = [&] {
        ramp.ground = &kRoofs;
        return ramp.start(4500.0);
    }();
    ramp.fly_to(up, 5800.0);
    CHECK(ramp.contacts.empty());
    CHECK(up.current().flight.floor_y == doctest::Approx(36.0f + kSteady.lanes.ground_height));
}

TEST_CASE("collision: the grid's wall is a contact too") {
    Run             run;
    sim::Simulation simulation = run.start();
    REQUIRE(simulation.push({.command = Command::Right, .time = 0.1}));
    REQUIRE(simulation.push({.command = Command::Right, .time = 0.5}));
    run.fly_to(simulation, 300.0);
    REQUIRE(run.contacts.size() == 1);
    CHECK(run.contacts[0].source == ContactSource::Wall);
    CHECK(run.contacts[0].face == Face::Side);
    CHECK(run.contacts[0].normal == Vec3{1.0f, 0.0f, 0.0f}); // the right wall faces left (+x)
}

TEST_CASE("collision: a turned crane, its mast in the lane, its jib overhead") {
    // Turned a quarter: the mast (x -15 to -11) goes to z +11 to +15, the
    // jib (x -13 to 27) to z -27 to +13, high up.
    for (const bool upper : {false, true}) {
        CAPTURE(upper);
        Run run;
        run.obstacles.place(run.shapes.crane, run.shapes.table, 1, 400.0, 0.0,
                            sim::QuarterTurn::Quarter);
        if (upper) {
            run.ground = &kUpperFloor;
        }
        sim::Simulation simulation = run.start();
        run.fly_to(simulation, 500.0, 200);
        REQUIRE(run.contacts.size() == 1);
        CHECK(run.contacts[0].face == Face::Front);
        // Riding: under the jib, into the mast; on the upper floor: into the jib.
        const f64 face = upper ? 400.0 - 27.0 : 400.0 + 11.0;
        CHECK(run.contacts[0].distance == doctest::Approx(face - kFront).epsilon(1e-6));
    }
}

TEST_CASE("collision: moving obstacles hit at the right time, by their relative motion") {
    // Coming the other way at 200 m/s, thin: 400 m/s together, 6.7 m a
    // step, never jumped over.
    Run run;
    run.obstacles.place(run.shapes.thin, run.shapes.table, 1, 600.0, 0.0, sim::QuarterTurn::None,
                        {0.0f, 0.0f, -200.0f});
    sim::Simulation simulation = run.start();
    run.fly_to(simulation, 400.0, 200);
    REQUIRE_FALSE(run.contacts.empty());
    CHECK(run.contacts[0].face == Face::Front);
    // Meeting when 200 t + front = 600 - 200 t - 0.25.
    const f64 t = (600.0 - 0.25 - kFront) / 400.0;
    CHECK(run.contacts[0].distance == doctest::Approx(200.0 * t).epsilon(1e-5));

    // Drifting across into the plane's lane: a bump from the side.
    Run drift;
    drift.obstacles.place(drift.shapes.balloon, drift.shapes.table, 0, 300.0,
                          kSteady.lanes.ground_height - 8.0, sim::QuarterTurn::None,
                          {-30.0f, 0.0f, 0.0f}, 10.85); // its side meets the plane's at 1.45 s
    sim::Simulation across = drift.start();
    drift.fly_to(across, 400.0, 200);
    REQUIRE_FALSE(drift.contacts.empty());
    CHECK(drift.contacts[0].face == Face::Side);
    CHECK(across.current().flight.side_bumps == 1);
}

TEST_CASE("collision: the same contact far from the origin") {
    std::vector<f64> found;
    for (const f64 start : {0.0, 1'000'000.0, 100'000'000.0}) {
        CAPTURE(start);
        Run run;
        run.obstacles.place(run.shapes.balloon, run.shapes.table, 1, start + 300.0,
                            kSteady.lanes.ground_height - 8.0);
        sim::Simulation simulation = run.start(start);
        run.fly_to(simulation, start + 400.0, 200);
        REQUIRE(run.contacts.size() == 1);
        CHECK(run.contacts[0].face == Face::Front);
        found.push_back(run.contacts[0].distance - start);
    }
    CHECK(found[1] == doctest::Approx(found[0]).epsilon(1e-4)); // within a centimetre
    CHECK(found[2] == doctest::Approx(found[0]).epsilon(1e-4));
}

TEST_CASE("collision: of two obstacles met in one step, the first counts") {
    Run run;
    run.obstacles.place(run.shapes.thin, run.shapes.table, 1, 300.6);
    run.obstacles.place(run.shapes.thin, run.shapes.table, 1, 300.0);
    sim::Simulation simulation = run.start();
    run.fly_to(simulation, 400.0, 200);
    REQUIRE(run.contacts.size() == 1);
    CHECK(run.contacts[0].obstacle == ObstacleId{2}); // the nearer, whatever the order
}

TEST_CASE("collision: starting inside an obstacle is reported once, by its shortest way out") {
    Run run;
    // Overlapping the plane's right side by 1 m, all along.
    run.obstacles.place(run.shapes.block, run.shapes.table, 1, 0.0, 0.0, sim::QuarterTurn::None, {},
                        -19.0);
    sim::Simulation simulation = run.start();
    run.step(simulation, 3);
    REQUIRE(run.contacts.size() == 1);
    CHECK(run.contacts[0].face == Face::Side);
    CHECK(run.contacts[0].normal == Vec3{1.0f, 0.0f, 0.0f});
}

TEST_CASE("collision: released obstacles are passed through") {
    Run run;
    run.obstacles.place(run.shapes.block, run.shapes.table, 1, 300.0);
    sim::Simulation simulation = run.start();
    run.fly_to(simulation, 400.0, 100);
    REQUIRE(simulation.current().flight.held);
    simulation.release(ObstacleId{1});
    CHECK_FALSE(simulation.current().flight.held);
    run.fly_to(simulation, 500.0, 200);
    CHECK(run.contacts.size() == 1);
    CHECK(simulation.current().flight.distance >= 500.0);
    CHECK_FALSE(simulation.current().ghosts[0].is_valid()); // forgotten once left behind
}

// ---------------------------------------------------------------- a course

namespace {

// A course of every kind of obstacle, one after the other, flown with a
// fixed list of commands; the states of every step.
std::vector<sim::State> fly_course(int steps) {
    Run run;
    for (int i = 0; i < 12; ++i) {
        const f64 z = 300.0 + (i * 160.0);
        switch (i % 4) {
        case 0: run.obstacles.place(run.shapes.block, run.shapes.table, i % 3, z); break;
        case 1: run.obstacles.place(run.shapes.low, run.shapes.table, (i + 1) % 3, z); break;
        case 2:
            run.obstacles.place(run.shapes.balloon, run.shapes.table, i % 3, z, kDuckBase);
            break;
        default:
            run.obstacles.place(run.shapes.crane, run.shapes.table, 1, z, 0.0,
                                sim::QuarterTurn::Quarter);
            break;
        }
    }
    sim::Simulation  simulation = run.start();
    const std::array commands{
        sim::TimedCommand{.command = Command::Left, .time = 0.5},
        sim::TimedCommand{.command = Command::Up, .time = 1.3},
        sim::TimedCommand{.command = Command::Right, .time = 2.1},
        sim::TimedCommand{.command = Command::Down, .time = 2.9},
        sim::TimedCommand{.command = Command::Right, .time = 3.4},
        sim::TimedCommand{.command = Command::Left, .time = 4.4},
    };
    for (const sim::TimedCommand& command : commands) {
        REQUIRE(simulation.push(command));
    }
    std::vector<sim::State> states;
    states.reserve(static_cast<usize>(steps));
    for (int i = 0; i < steps; ++i) {
        simulation.step(kStep);
        // Never stuck for the test: let go of what holds the plane.
        if (simulation.current().flight.held) {
            simulation.release(simulation.current().blocker.obstacle);
        }
        states.push_back(simulation.current());
    }
    return states;
}

} // namespace

TEST_CASE("collision: a course of obstacles collides, the same way every time") {
    const auto a        = fly_course(800);
    const auto b        = fly_course(800);
    usize      contacts = 0;
    for (usize i = 0; i < a.size(); ++i) {
        CAPTURE(i);
        REQUIRE(a[i].flight.distance == b[i].flight.distance);
        REQUIRE(a[i].flight.x == b[i].flight.x);
        REQUIRE(a[i].flight.y == b[i].flight.y);
        REQUIRE(a[i].contacts.count == b[i].contacts.count);
        for (usize c = 0; c < a[i].contacts.count; ++c) {
            CHECK(a[i].contacts.items.at(c).obstacle == b[i].contacts.items.at(c).obstacle);
            CHECK(a[i].contacts.items.at(c).distance == b[i].contacts.items.at(c).distance);
        }
        contacts += a[i].contacts.count;
    }
    CHECK(contacts > 0); // the course does run into things
}

TEST_CASE("collision: a step never allocates") {
    Run run;
    for (int i = 0; i < 12; ++i) {
        run.obstacles.place(i % 2 == 0 ? run.shapes.block : run.shapes.low, run.shapes.table, i % 3,
                            300.0 + (i * 120.0));
    }
    run.obstacles.place(run.shapes.module, run.shapes.table, 1, 250.0, kDuckBase);
    sim::Simulation simulation = run.start();
    REQUIRE(simulation.push({.command = Command::Down, .time = when_at(250.0 - kFront) - 0.55}));
    const usize before = g2t::testing::allocation_count();
    for (int i = 0; i < 1000; ++i) {
        simulation.step(kStep);
        if (simulation.current().flight.held) {
            simulation.release(simulation.current().blocker.obstacle);
        }
    }
    CHECK(g2t::testing::allocation_count() == before);
}

// ---------------------------------------------------------------- ducking longer (C07 T7)

namespace {

// Ducks at `when`, then flies to z 600, noting how long the plane stays
// under (in a duck's hold) and every contact.
struct DuckRun {
    std::vector<sim::Contact> contacts;
    Seconds                   held = 0.0;   // in DuckHold
    bool                      rose = false; // back to riding by z 600
};

[[nodiscard]] DuckRun duck_under(Run& run, Seconds when) {
    sim::Simulation simulation = run.start();
    REQUIRE(simulation.push({.command = Command::Down, .time = when}));
    DuckRun result;
    for (int i = 0; i < 400 && simulation.current().flight.distance < 600.0; ++i) {
        run.step(simulation);
        result.held += simulation.current().flight.hop == sim::Hop::DuckHold ? kStep : 0.0;
    }
    const sim::Flight& flight = simulation.current().flight;
    result.rose               = flight.hop == sim::Hop::None && flight.y == flight.floor_y;
    result.contacts           = run.contacts;
    return result;
}

} // namespace

TEST_CASE("collision: a duck a little early lasts while something is over the plane") {
    // The plane's nose reaches the obstacle 0.55 s after the duck: its hold
    // would end 0.07 s before, and its rise run into it.
    for (const bool jib : {false, true}) {
        CAPTURE(jib);
        Run run;
        run.obstacles.place(jib ? run.shapes.jib : run.shapes.module, run.shapes.table, 1, 400.0,
                            kDuckBase);
        const f64     front = 400.0 + (jib ? kJib.min.z : kModule.min.z);
        const DuckRun duck  = duck_under(run, when_at(front - kFront) - 0.55);
        CHECK(duck.contacts.empty());
        CHECK(duck.rose);
        // Held until the plane's rear is past the obstacle's back.
        const f64 back = 400.0 + (jib ? kJib.max.z : kModule.max.z);
        const f64 past = back - kCollision.plane_box.min.z;
        CHECK(duck.held > kSteady.duck_hold_time + 0.05);
        CHECK(duck.held < when_at(past) - (when_at(front - kFront) - 0.55));
    }
}

TEST_CASE("collision: nothing over the plane, a duck lasts its set time") {
    // An obstacle in the next lane changes nothing: the same flight, step by
    // step, as without any ceiling.
    Run run;
    run.obstacles.place(run.shapes.module, run.shapes.table, 0, 400.0, kDuckBase);
    sim::Simulation simulation = run.start();
    const Seconds   when       = when_at(400.0 - kFront) - 0.55;
    REQUIRE(simulation.push({.command = Command::Down, .time = when}));
    sim::Flight alone   = sim::Flight::start(kSteady);
    bool        applied = false;
    for (int i = 0; i < 200; ++i) {
        simulation.step(kStep);
        if (!applied && simulation.current().time >= when) {
            alone.apply(Command::Down, kSteady);
            applied = true;
        }
        alone.advance(kStep, kSteady);
        REQUIRE(simulation.current().flight.y == alone.y);
        REQUIRE(simulation.current().flight.hop == alone.hop);
    }
    CHECK(simulation.current().contacts.empty());
}

TEST_CASE("collision: a duck held longer ends when the plane moves out from under") {
    // Under the module, the plane changes lanes: it stays under while its
    // box is under the module, rises once out from under it, sideways, long
    // before the module's back. Nothing touched.
    Run run;
    run.obstacles.place(run.shapes.module, run.shapes.table, 1, 400.0, kDuckBase);
    const Seconds   nose       = when_at(400.0 - kFront);
    sim::Simulation simulation = run.start();
    REQUIRE(simulation.push({.command = Command::Down, .time = nose - 0.55}));
    REQUIRE(simulation.push({.command = Command::Left, .time = nose + 0.05}));
    f64 rose_at = 0.0;
    for (int i = 0; i < 400 && simulation.current().flight.distance < 600.0; ++i) {
        const sim::Hop was = simulation.current().flight.hop;
        run.step(simulation);
        const sim::Flight& flight = simulation.current().flight;
        if (was == sim::Hop::DuckHold && flight.hop == sim::Hop::DuckUp) {
            rose_at = flight.distance;
            // Out from under: its box's side past the module's.
            CHECK(flight.x + kCollision.plane_box.min.x >= kModule.max.x - 0.01f);
        }
    }
    CHECK(run.contacts.empty());
    CHECK(rose_at > 400.0 - kFront);
    CHECK(rose_at < 400.0 + kModule.max.z - kCollision.plane_box.min.z);
}

TEST_CASE("collision: what counts as over the plane") {
    Run run;
    run.obstacles.place(run.shapes.module, run.shapes.table, 1, 400.0, kDuckBase); // over
    run.obstacles.place(run.shapes.low, run.shapes.table, 1, 600.0);               // in front
    run.obstacles.place(run.shapes.module, run.shapes.table, 0, 800.0, kDuckBase); // beside
    const sim::Environment environment{
        .ground    = &sim::kFlatGround,
        .obstacles = &run.obstacles,
        .shapes    = &run.shapes.table,
    };
    const sim::Overhead overhead(environment, kCollision, 0.0);
    const f64           ducked = kSteady.lanes.ground_height - kSteady.lanes.duck_depth;
    CHECK(overhead.over({0.0, ducked, 400.0}, 0.0));
    CHECK(overhead.over({0.0, ducked, 400.0 - kFront - 10.0}, 20.0)); // ahead, within reach
    CHECK_FALSE(overhead.over({0.0, ducked, 400.0 - kFront - 10.0}, 5.0));
    CHECK_FALSE(overhead.over({0.0, ducked, 600.0}, 0.0)); // a box from the ground: not over
    CHECK_FALSE(overhead.over({0.0, ducked, 800.0}, 0.0));
    CHECK(overhead.over({kSpacing, ducked, 800.0}, 0.0));
}
