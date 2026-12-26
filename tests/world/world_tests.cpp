#include <g2t/core/fixed_step.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/sim/simulation.hpp>
#include <g2t/world/decor.hpp>
#include <g2t/world/world.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/world_data.hpp>

#include <cmath>
#include <format>
#include <initializer_list>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

using namespace g2t;
using sim::Command;
using world::Surface;

namespace {

// A small library: one segment per motif of the design (A4).
world::SegmentLibrary motifs() {
    return testing::test_library({
        {"gate", "+0.9  ## .. ##", "calm", "normal", 1, "gate"},
        {"slalom", "+1.4  ## ## ..\n+0.9  .. ## ##", "steady", "tight", 2, "slalom"},
        {"barrier", "+1.0  .A .A .A", "steady", "normal", 1, "barrier"},
        {"helicopters", "+1.0  .H .H ##", "steady", "normal", 1, "helicopters"},
        {"wave", "+1.5  .H .H .H\n+1.0  .A .A .A", "intense", "tight", 3, "wave"},
        {"climb", "+1.4  == == ==\n+1.0  .. // ..", "calm", "normal", 1, "climb"},
        {
            "roofs",
            "+1.0  == =A ==\n+1.0  =H == =W\n+1.0  == == ==",
            "steady",
            "normal",
            2,
            "roofs",
        },
        {
            "stairs",
            "+0.5  .. == ..\n+0.5  .. 3. ..\n+0.5  .. 2. ..\n+1.0  .. 1. ..",
            "calm",
            "normal",
            1,
            "stairs",
        },
        {
            "dive",
            "+1.3  .A ## ##\n+0.5  .. .. ..\n+1.0  == == ==",
            "intense",
            "normal",
            2,
            "dive",
        },
        {"carrier", "+0.9  .. .h ..", "calm", "normal", 1, "carrier"},
        {"crane", "+1.2  .G .G ..", "calm", "normal", 1, "crane"},
    });
}

constexpr sim::FlightSettings kFlight{};

[[nodiscard]] world::SegmentIndex index_of(const world::SegmentLibrary& library,
                                           std::string_view             id) {
    const auto index = library.find(id);
    REQUIRE(index.has_value());
    return index.value_or(0);
}

// One line per block as it is placed: its segment, where, its obstacles.
std::vector<std::string> trace(world::World& world, f64 until, f64 origin = 0.0) {
    std::vector<std::string> lines;
    u64                      next = 0;
    for (int step = 0; world.start_distance() + (step * 50.0) < until; ++step) {
        world.advance(world.start_distance() + (step * 50.0));
        world.for_each_block([&](const world::Block& block) {
            if (block.rank < next) {
                return;
            }
            next = block.rank + 1;
            std::string line =
                std::format("{} {} {:.2f}", block.rank, block.segment, block.start - origin);
            for (usize i = 0; i < block.obstacle_count; ++i) {
                const sim::Obstacle& o = block.obstacles.at(i);
                line += std::format(" [{} {} {:.2f} {:.2f} {:.2f}]", o.id.value, o.shape,
                                    o.position.x, o.position.y, o.position.z - origin);
            }
            lines.push_back(line);
        });
    }
    return lines;
}

// Flies `world` in a simulation, the plane given `commands`, for `seconds`;
// every contact on the way.
struct Flown {
    std::vector<sim::Contact> contacts;
    sim::State                last;
    f32                       highest = 0.0f; // the plane's centre
};

Flown fly(world::World& world, std::initializer_list<sim::TimedCommand> commands, Seconds seconds,
          const sim::FlightSettings& flight = kFlight) {
    sim::Simulation simulation(1, flight, world.start_distance(), world.environment(),
                               {.plane_box = testing::game_shapes().plane_box});
    for (const sim::TimedCommand& command : commands) {
        REQUIRE(simulation.push(command));
    }
    Flown flown;
    for (int i = 0; i < static_cast<int>(std::lround(seconds / kStep)); ++i) {
        world.advance(simulation.current().flight.distance);
        simulation.step(kStep);
        for (const sim::Contact& contact : simulation.current().contacts.view()) {
            flown.contacts.push_back(contact);
        }
        flown.highest = std::max(flown.highest, simulation.current().flight.y);
    }
    flown.last = simulation.current();
    return flown;
}

// The first block that holds a segment.
const world::Block& segment_block(const world::World& world) {
    const world::Block* found = nullptr;
    world.for_each_block([&](const world::Block& block) {
        if (found == nullptr && block.segment != world::kNoSegment) {
            found = &block;
        }
    });
    REQUIRE(found != nullptr);
    return *found;
}

} // namespace

TEST_CASE("world: the same seed gives the same world, another seed another one") {
    const world::SegmentLibrary library = motifs();
    const auto&                 shapes  = testing::game_shapes().table;
    world::World                a(library, shapes, kFlight);
    world::World                b(library, shapes, kFlight);

    a.reset(42, 0.0);
    b.reset(42, 0.0);
    const auto first = trace(a, 30'000.0);
    CHECK(first.size() > 20);
    CHECK(first == trace(b, 30'000.0));

    b.reset(43, 0.0);
    CHECK(first != trace(b, 30'000.0));

    a.reset(42, 0.0); // a new game with the same seed: the same world again
    CHECK(first == trace(a, 30'000.0));
}

TEST_CASE("world: exact far from the origin (100 and 1 000 km)") {
    const world::SegmentLibrary library = motifs();
    const auto&                 shapes  = testing::game_shapes().table;
    world::World                near_world(library, shapes, kFlight);
    near_world.reset(7, 0.0);
    const auto reference = trace(near_world, 8'000.0);

    for (const f64 start : {100'000.0, 1'000'000.0}) {
        world::World far_world(library, shapes, kFlight);
        far_world.reset(7, start);
        CHECK(trace(far_world, start + 8'000.0, start) == reference); // to the centimetre

        near_world.reset(7, 0.0);
        far_world.reset(7, start);
        for (int step = 0; step < 820; ++step) {
            const f64 z = step * 7.3;
            near_world.advance(z);
            far_world.advance(start + z);
            for (i32 lane = 0; lane < sim::kLaneCount; ++lane) {
                CHECK(std::fabs(near_world.surface(lane, z) - far_world.surface(lane, start + z)) <
                      0.01f);
            }
        }
    }
}

TEST_CASE("world: a step never allocates, and the ring covers the view") {
    const world::SegmentLibrary library = motifs();
    world::World                world(library, testing::game_shapes().table, kFlight);
    std::array<sim::Obstacle, sim::kMaxNearObstacles> near{};

    const usize before = testing::allocation_count();
    world.reset(3, 0.0);
    bool covered = true;
    f32  ground  = 0.0f;
    // Three minutes at the top speed and more.
    for (int step = 0; step < 13'200; ++step) {
        const f64 d = step * 275.0 * kStep;
        world.advance(d);
        const usize count = world.gather(d - 50.0, d + 80.0, 0.0, near);
        ground += world.surface(1, d) + static_cast<f32>(count);
        const world::Block* behind = world.block_at(d - world.settings().behind + 1.0);
        f64                 end    = 0.0;
        world.for_each_block([&](const world::Block& block) { end = block.end; });
        covered = covered && behind != nullptr && end >= d + world.settings().ahead;
    }
    CHECK(testing::allocation_count() == before);
    CHECK(covered);
    CHECK(ground > 0.0f);
}

TEST_CASE("world: roofs, ramps, steps and the end of a roof on the ground") {
    const world::SegmentLibrary library = motifs();
    world::World                world(library, testing::game_shapes().table, kFlight);
    const f32                   roof = world.heights().roof;

    SUBCASE("a ramp then three roofs: a wall in the outer lanes") {
        const std::array script{index_of(library, "climb")};
        world.reset_script(script, 0.0);
        const world::Block& block = segment_block(world);
        const usize         ramp  = block.junction_rows; // the segment's first row
        const f64           foot  = block.z(ramp);
        CHECK(block.rows.at(ramp).at(1).surface == Surface::Ramp);
        CHECK(world.surface(1, foot - 1.0) == 0.0f);
        CHECK(world.surface(1, foot + 45.0) == doctest::Approx(roof / 4.0f).epsilon(0.01));
        CHECK(world.surface(1, foot + 90.0) == doctest::Approx(roof / 2.0f).epsilon(0.01));
        const f64 top = block.z(ramp + 1);
        CHECK(top - foot >= 180.0);
        CHECK(world.surface(1, top + 1.0) == roof);
        CHECK(world.surface(0, top - 1.0) == 0.0f); // the front of a long building
        CHECK(world.surface(0, top + 1.0) == roof);
        // After the segment, a rest: the roofs end, the plane falls.
        CHECK(world.surface(0, block.end + 600.0) == 0.0f);
    }

    SUBCASE("a stair: 11, 22, 33, then the roof") {
        const std::array script{index_of(library, "stairs")};
        world.reset_script(script, 0.0);
        const world::Block& block = segment_block(world);
        const usize         first = block.junction_rows;
        CHECK(world.surface(1, block.z(first) + 1.0) == doctest::Approx(roof / 4.0f));
        CHECK(world.surface(1, block.z(first + 1) + 1.0) == doctest::Approx(roof / 2.0f));
        CHECK(world.surface(1, block.z(first + 2) + 1.0) == doctest::Approx(3.0f * roof / 4.0f));
        CHECK(world.surface(1, block.z(first + 3) + 1.0) == roof);
        CHECK(world.surface(0, block.z(first + 3) + 1.0) == 0.0f);
        // Climbed from its front only: its sides are walls up to the roof.
        CHECK(world.flank(1, block.z(first) + 1.0) == roof);
        CHECK(world.flank(0, block.z(first) + 1.0) == 0.0f);
    }

    SUBCASE("a segment that starts on the roofs: a ramp in the junction") {
        const std::array script{index_of(library, "roofs")};
        world.reset_script(script, 0.0);
        const world::Block& block = segment_block(world);
        const usize         first = block.junction_rows;
        for (usize lane = 0; lane < 3; ++lane) {
            CHECK(block.rows.at(first - 1).at(lane).surface == Surface::Ramp);
        }
        CHECK(block.z(first) - block.z(first - 1) >= 180.0);
    }
}

namespace {

// The rules of the assembly and the junctions (A5, B2, B3), checked over
// one game's world, block after block.
struct AssemblyRules {
    explicit AssemblyRules(const world::SegmentLibrary& segments) : library(&segments) {}

    const world::SegmentLibrary* library;
    u32                          blocks  = 0;
    u32                          ramps   = 0;
    u32                          drops   = 0;
    u32                          onwards = 0; // roofs that go on from one segment to the next
    u32                          wrong   = 0; // broken rules (counted: millions of checks)

    std::vector<i32>                  families; // this game's, so far
    u32                               intense = 0;
    std::array<bool, sim::kLaneCount> was_roof{};

    void new_game() {
        families.clear();
        intense  = 0;
        was_roof = {};
    }

    void expect(bool rule) { wrong += rule ? 0 : 1; }

    void check(const world::Block& block) {
        if (block.rank <= families.size() || block.segment == world::kNoSegment) {
            return; // seen already, or the lead-in
        }
        const world::Segment& segment = (*library)[static_cast<world::SegmentIndex>(block.segment)];
        const auto            family  = static_cast<i32>(library->find(segment.family).value_or(0));
        ++blocks;
        if (families.empty()) {
            expect(segment.intensity == world::Intensity::Calm); // a gentle start
        }
        // Never one of the last six again (the library has eleven).
        for (usize back = 0; back < 6 && back < families.size(); ++back) {
            expect(families.at(families.size() - 1 - back) != family);
        }
        families.push_back(family);
        intense = segment.intensity == world::Intensity::Intense ? intense + 1 : 0;
        expect(intense <= 2); // a calm one after two intense ones
        for (usize lane = 0; lane < sim::kLaneCount; ++lane) {
            check_lane(block, lane);
        }
    }

    // No wall at a segment's start: its roofs are reached; a roof that goes
    // on is one long building.
    void check_lane(const world::Block& block, usize lane) {
        const usize   first  = block.junction_rows;
        const Surface entry  = block.rows.at(first).at(lane).surface;
        const Surface before = block.rows.at(first - 1).at(lane).surface;
        if (entry == Surface::Roof) {
            expect(before == Surface::Roof || before == Surface::Ramp);
            ramps += before == Surface::Ramp ? 1 : 0;
        }
        if (was_roof.at(lane) && entry == Surface::Roof) {
            onwards += 1;
            for (usize row = 0; row < first; ++row) {
                expect(block.rows.at(row).at(lane).surface == Surface::Roof);
            }
        }
        drops += was_roof.at(lane) && entry != Surface::Roof ? 1 : 0;
        was_roof.at(lane) = block.rows.at(block.row_count - 1).at(lane).surface == Surface::Roof;
    }
};

} // namespace

TEST_CASE("world: junctions keep the routes and the rhythm, over many seeds") {
    const world::SegmentLibrary library = motifs();
    world::World                world(library, testing::game_shapes().table, kFlight);
    AssemblyRules               rules(library);
    for (u64 seed = 0; seed < 10'000; ++seed) {
        world.reset(seed, 0.0);
        rules.new_game();
        for (int step = 0; step < 23; ++step) {
            world.advance(step * 400.0);
            world.for_each_block([&](const world::Block& block) { rules.check(block); });
        }
    }
    MESSAGE(std::format("{} segments placed: {} ramps, {} roofs ended, {} roofs went on",
                        rules.blocks, rules.ramps, rules.drops, rules.onwards));
    CHECK(rules.wrong == 0);
    CHECK(rules.blocks > 100'000);
    CHECK(rules.ramps > 0);
    CHECK(rules.drops > 0);
    CHECK(rules.onwards > 0);
}

TEST_CASE("world: the simulation flies over its roofs and into its obstacles") {
    const world::SegmentLibrary library = motifs();
    world::World                world(library, testing::game_shapes().table, kFlight);
    const sim::Lanes&           lanes = kFlight.lanes;

    SUBCASE("a gate: through the middle, into a tower from the side lanes") {
        const std::array script{index_of(library, "gate")};
        world.reset_script(script, 0.0);
        CHECK(fly(world, {}, 6.0).contacts.empty());
        world.reset_script(script, 0.0);
        const Flown left = fly(world, {{.command = Command::Left, .time = 0.1}}, 6.0);
        REQUIRE_FALSE(left.contacts.empty());
        CHECK(left.contacts.front().source == sim::ContactSource::Obstacle);
        CHECK(left.contacts.front().face == sim::Face::Front);
    }

    SUBCASE("up the ramp onto the roof; into a long building's front from the floor") {
        const std::array script{index_of(library, "climb")};
        world.reset_script(script, 0.0);
        const Flown middle = fly(world, {}, 6.0);
        CHECK(middle.contacts.empty());
        CHECK(middle.highest == doctest::Approx(lanes.upper_height).epsilon(0.001));

        world.reset_script(script, 0.0);
        const Flown left = fly(world, {{.command = Command::Left, .time = 0.1}}, 6.0);
        REQUIRE_FALSE(left.contacts.empty());
        CHECK(left.contacts.front().source == sim::ContactSource::Roof);
        CHECK(left.contacts.front().face == sim::Face::Front);
    }
}

// Two points the design left to T3 (questions 2 and 3), settled here.
TEST_CASE("world: the plane rides up a stair of 11 m steps from the front, at any speed") {
    const world::SegmentLibrary library = motifs();
    const std::array            script{index_of(library, "stairs")};
    for (const f32 speed : {150.0f, 275.0f}) {
        CAPTURE(speed);
        sim::FlightSettings flight;
        flight.start_speed = speed;
        flight.top_speed   = speed;
        world::World world(library, testing::game_shapes().table, flight);
        world.reset_script(script, 0.0);
        const Flown flown = fly(world, {}, 8.0, flight);
        CHECK(flown.contacts.empty());
        CHECK(flown.highest == doctest::Approx(flight.lanes.upper_height).epsilon(0.001));
    }
}

TEST_CASE("world: falling onto a mast from below the floor is landing on it") {
    const world::SegmentLibrary library = motifs();
    const std::array            script{index_of(library, "barrier")};
    world::World                world(library, testing::game_shapes().table, kFlight);
    world.reset_script(script, 0.0);
    const world::Block& block  = segment_block(world);
    const Seconds       row    = block.first_row_time;
    u32                 landed = 0;
    u32                 jumped = 0;
    for (int step = 0; step < 60; ++step) {
        const Seconds jump = row - 1.2 + (step * 0.02);
        world.reset_script(script, 0.0);
        const Flown flown = fly(world, {{.command = Command::Up, .time = jump}}, row + 2.0);
        if (flown.contacts.empty()) {
            ++jumped;
        } else if (flown.contacts.front().landed) {
            CHECK(flown.contacts.front().face == sim::Face::Top);
            ++landed;
        }
    }
    MESSAGE(std::format("jumps over the masts: {}, landings on them: {}", jumped, landed));
    CHECK(jumped > 0);
    CHECK(landed > 0);
}

TEST_CASE("world: a lone helicopter is ducked under, never jumped over (C07 T6)") {
    // Its highest box tops the belly at a jump's top with a margin.
    const view::CollisionShapes& shapes = testing::game_shapes();
    const auto                   shape  = shapes.table.find(world::models::kHelicopter);
    REQUIRE(shape.has_value());
    const f32 top = shapes.table.bounds(shape.value_or(0)).max.y + 14.5f; // over the surface
    const f32 belly =
        kFlight.lanes.ground_height + kFlight.lanes.jump_height + shapes.plane_box.min.y;
    CHECK(top > belly + 3.0f);

    const world::SegmentLibrary library = testing::test_library({
        {"helicopters", "+1.0  .H .H .H", "steady", "normal", 1, "helicopters"},
    });
    const std::array            script{index_of(library, "helicopters")};
    for (const f32 speed : {150.0f, 275.0f}) {
        CAPTURE(speed);
        sim::FlightSettings flight;
        flight.start_speed = speed;
        flight.top_speed   = speed;
        world::World world(library, shapes.table, flight);
        world.reset_script(script, 0.0);
        const world::Block& block = segment_block(world);
        const Seconds       row =
            (block.z(block.junction_rows) - world.start_distance()) / static_cast<f64>(speed);
        u32 jumped = 0;
        u32 ducked = 0;
        for (int step = 0; step < 60; ++step) {
            const Seconds when = row - 1.2 + (step * 0.02);
            world.reset_script(script, 0.0);
            jumped += fly(world, {{.command = Command::Up, .time = when}}, row + 2.0, flight)
                              .contacts.empty()
                          ? 1
                          : 0;
            world.reset_script(script, 0.0);
            ducked += fly(world, {{.command = Command::Down, .time = when}}, row + 2.0, flight)
                              .contacts.empty()
                          ? 1
                          : 0;
        }
        MESSAGE(
            std::format("at {:.0f} m/s, jumps over: {}, ducks under: {}", speed, jumped, ducked));
        CHECK(jumped == 0);
        CHECK(ducked > 0);
    }
}

TEST_CASE("world: a skybridge spans its lanes from beside the grid, ducked under, never jumped "
          "over (C08)") {
    const view::CollisionShapes& shapes  = testing::game_shapes();
    const world::SegmentLibrary  library = testing::test_library({
        {"wide", "+1.2  .P .P .P", "calm", "normal", 2, "skybridge"},
        {"left", "+1.2  .P .P ..", "calm", "normal", 1, "skybridge"},
        {"right", "+1.2  .. .. .P", "calm", "normal", 1, "skybridge"},
        {"roof", "+1.2  == =P =P", "calm", "normal", 1, "skybridge"},
    });
    // Where it stands: its box over exactly its lanes, its underside where
    // the helicopter's module is, its top at the roof's height.
    for (const auto& [id, lanes, surface] : {
             std::tuple{"wide", 0b111u, 0.0f},
             std::tuple{"left", 0b011u, 0.0f},
             std::tuple{"right", 0b100u, 0.0f},
             std::tuple{"roof", 0b110u, 44.0f},
         }) {
        CAPTURE(id);
        world::World     world(library, shapes.table, kFlight);
        const std::array script{index_of(library, id)};
        world.reset_script(script, 0.0);
        const world::Block& block = segment_block(world);
        u32                 found = 0;
        for (usize i = 0; i < block.obstacle_count; ++i) {
            const sim::Obstacle& obstacle = block.obstacles.at(i);
            const Box box = translated(quarter_turned(shapes.table.bounds(obstacle.shape),
                                                      static_cast<u32>(obstacle.turn)),
                                       Vec3{
                                           static_cast<f32>(obstacle.position.x),
                                           static_cast<f32>(obstacle.position.y),
                                           0.0f,
                                       });
            if (box.min.y < surface) {
                continue; // a roof's section
            }
            found += 1;
            CHECK(obstacle.lanes == lanes);
            CHECK(box.min.y == doctest::Approx(surface + 14.5f).epsilon(0.001));
            CHECK(box.max.y == doctest::Approx(surface + 44.0f).epsilon(0.001));
            const f32 edge = 1.5f * kFlight.lanes.lane_spacing;
            CHECK(((lanes & 0b001u) == 0 || box.max.x == doctest::Approx(edge).epsilon(0.001)));
            CHECK(((lanes & 0b100u) == 0 || box.min.x == doctest::Approx(-edge).epsilon(0.001)));
        }
        CHECK(found == 1);
    }

    // Over the three lanes: no way but under it.
    const std::array script{index_of(library, "wide")};
    for (const f32 speed : {150.0f, 275.0f}) {
        CAPTURE(speed);
        sim::FlightSettings flight;
        flight.start_speed = speed;
        flight.top_speed   = speed;
        world::World world(library, shapes.table, flight);
        world.reset_script(script, 0.0);
        const world::Block& block = segment_block(world);
        const Seconds       row =
            (block.z(block.junction_rows) - world.start_distance()) / static_cast<f64>(speed);
        u32 jumped = 0;
        u32 ducked = 0;
        for (int step = 0; step < 60; ++step) {
            const Seconds when = row - 1.2 + (step * 0.02);
            world.reset_script(script, 0.0);
            jumped += fly(world, {{.command = Command::Up, .time = when}}, row + 2.0, flight)
                              .contacts.empty()
                          ? 1
                          : 0;
            world.reset_script(script, 0.0);
            ducked += fly(world, {{.command = Command::Down, .time = when}}, row + 2.0, flight)
                              .contacts.empty()
                          ? 1
                          : 0;
        }
        MESSAGE(std::format("skybridge at {:.0f} m/s, jumps over: {}, ducks under: {}", speed,
                            jumped, ducked));
        CHECK(jumped == 0);
        CHECK(ducked > 0);
    }
}

TEST_CASE("world: a scaffold spans its lanes from beside the grid; the low one is jumped, the "
          "high one ducked under (C08 T3)") {
    const view::CollisionShapes& shapes  = testing::game_shapes();
    const world::SegmentLibrary  library = testing::test_library({
        {"low-wide", "+1.3  .s .s .s", "calm", "normal", 2, "low-scaffold"},
        {"low-left", "+1.3  .s .s ..", "calm", "normal", 1, "low-scaffold"},
        {"high-wide", "+1.3  .S .S .S", "calm", "normal", 2, "high-scaffold"},
        {"high-right", "+1.3  .. .. .S", "calm", "normal", 1, "high-scaffold"},
        {"high-roof", "+1.3  == =S =S", "calm", "normal", 1, "high-scaffold"},
    });
    // Where it stands: its box over exactly its lanes, between the heights
    // already played (the load's bottom, the duck's, the roof's).
    for (const auto& [id, lanes, bottom, top] : {
             std::tuple{"low-wide", 0b111u, 2.0f, 14.5f},
             std::tuple{"low-left", 0b011u, 2.0f, 14.5f},
             std::tuple{"high-wide", 0b111u, 14.5f, 44.0f},
             std::tuple{"high-right", 0b100u, 14.5f, 44.0f},
             std::tuple{"high-roof", 0b110u, 44.0f + 14.5f, 88.0f},
         }) {
        CAPTURE(id);
        world::World     world(library, shapes.table, kFlight);
        const std::array script{index_of(library, id)};
        world.reset_script(script, 0.0);
        const world::Block& block = segment_block(world);
        u32                 found = 0;
        for (usize i = 0; i < block.obstacle_count; ++i) {
            const sim::Obstacle& obstacle = block.obstacles.at(i);
            const Box box = translated(quarter_turned(shapes.table.bounds(obstacle.shape),
                                                      static_cast<u32>(obstacle.turn)),
                                       Vec3{
                                           static_cast<f32>(obstacle.position.x),
                                           static_cast<f32>(obstacle.position.y),
                                           0.0f,
                                       });
            if (box.min.y < bottom - 1.0f) {
                continue; // a roof's section
            }
            found += 1;
            CHECK(obstacle.lanes == lanes);
            CHECK(box.min.y == doctest::Approx(bottom).epsilon(0.001));
            CHECK(box.max.y == doctest::Approx(top).epsilon(0.001));
            const f32 edge = 1.5f * kFlight.lanes.lane_spacing;
            CHECK(((lanes & 0b001u) == 0 || box.max.x == doctest::Approx(edge).epsilon(0.001)));
            CHECK(((lanes & 0b100u) == 0 || box.min.x == doctest::Approx(-edge).epsilon(0.001)));
        }
        CHECK(found == 1);
    }

    // Over the three lanes: the low one only jumped, the high one only ducked under.
    for (const auto& [id, high] : {std::pair{"low-wide", false}, std::pair{"high-wide", true}}) {
        const std::array script{index_of(library, id)};
        for (const f32 speed : {150.0f, 275.0f}) {
            CAPTURE(id);
            CAPTURE(speed);
            sim::FlightSettings flight;
            flight.start_speed = speed;
            flight.top_speed   = speed;
            world::World world(library, shapes.table, flight);
            world.reset_script(script, 0.0);
            const world::Block& block = segment_block(world);
            const Seconds       row =
                (block.z(block.junction_rows) - world.start_distance()) / static_cast<f64>(speed);
            world.reset_script(script, 0.0);
            CHECK_FALSE(fly(world, {}, row + 2.0, flight).contacts.empty()); // riding on: a crash
            u32 jumped = 0;
            u32 ducked = 0;
            for (int step = 0; step < 60; ++step) {
                const Seconds when = row - 1.2 + (step * 0.02);
                world.reset_script(script, 0.0);
                jumped += fly(world, {{.command = Command::Up, .time = when}}, row + 2.0, flight)
                                  .contacts.empty()
                              ? 1
                              : 0;
                world.reset_script(script, 0.0);
                ducked += fly(world, {{.command = Command::Down, .time = when}}, row + 2.0, flight)
                                  .contacts.empty()
                              ? 1
                              : 0;
            }
            MESSAGE(std::format("{} at {:.0f} m/s, jumps over: {}, ducks under: {}", id, speed,
                                jumped, ducked));
            CHECK((high ? jumped : ducked) == 0);
            CHECK((high ? ducked : jumped) > 0);
        }
    }
}

TEST_CASE("world: a duck a little early under a helicopter or a jib is no crash (C07 T7)") {
    // The duck lasts while something is over the plane: the instants a
    // duck passes under make one stretch, longer than a duck (0.62 s) before
    // the plane reaches the row; much earlier, the plane is up again.
    const view::CollisionShapes& shapes  = testing::game_shapes();
    const world::SegmentLibrary  library = testing::test_library({
        {"helicopters", "+1.0  .H .H .H", "steady", "normal", 1, "helicopters"},
        {"crane", "+1.2  .G .G ..", "calm", "normal", 1, "crane"},
        {"skybridge", "+1.2  .P .P .P", "calm", "normal", 2, "skybridge"},
    });
    for (const std::string_view id : {"helicopters", "crane", "skybridge"}) {
        const std::array script{index_of(library, id)};
        for (const f32 speed : {150.0f, 275.0f}) {
            CAPTURE(id);
            CAPTURE(speed);
            sim::FlightSettings flight;
            flight.start_speed = speed;
            flight.top_speed   = speed;
            world::World world(library, shapes.table, flight);
            world.reset_script(script, 0.0);
            const world::Block& block = segment_block(world);
            // When the plane's nose reaches the row.
            const Seconds      nose = (block.z(block.junction_rows) - world.start_distance() -
                                       static_cast<f64>(shapes.plane_box.max.z)) /
                                      static_cast<f64>(speed);
            std::optional<f64> first;
            f64                last  = 0.0;
            u32                count = 0;
            for (int step = 0; step <= 200; ++step) {
                const f64 before = 2.0 - (step * 0.01); // seconds before the nose
                world.reset_script(script, 0.0);
                const Flown flown = fly(world, {{.command = Command::Down, .time = nose - before}},
                                        nose + 2.0, flight);
                if (flown.contacts.empty()) {
                    first = first.value_or(before);
                    last  = before;
                    count += 1;
                }
            }
            REQUIRE(first.has_value());
            const f64 earliest = first.value_or(0.0);
            MESSAGE(std::format("{} at {:.0f} m/s: a duck from {:.2f} to {:.2f} s before the "
                                "nose reaches it passes under",
                                id, speed, earliest, last));
            CHECK(static_cast<f64>(count) * 0.01 == doctest::Approx(earliest - last + 0.01));
            CHECK(earliest >= 0.6);
            CHECK(earliest < 1.0);
            CHECK(last <= 0.1);
        }
    }
}

namespace {

// Flies `world` with `commands`, step by step, up to `seconds`: the
// contacts other than landings, the steps perched on a mast, whether the
// plane ever rode on a roof.
struct Ride {
    std::vector<sim::Contact> bumps;
    std::vector<Seconds>      perched; // times
    bool                      on_roof = false;
};

Ride ride(world::World& world, std::span<const sim::TimedCommand> commands, Seconds seconds,
          const sim::FlightSettings& flight) {
    world.restart();
    sim::Simulation simulation(1, flight, world.start_distance(), world.environment(),
                               {.plane_box = testing::game_shapes().plane_box});
    for (const sim::TimedCommand& command : commands) {
        REQUIRE(simulation.push(command));
    }
    Ride       result;
    const auto roof  = flight.lanes.upper_height;
    const auto steps = static_cast<int>(std::lround(seconds / kStep));
    for (int i = 0; i < steps; ++i) {
        world.advance(simulation.current().flight.distance);
        simulation.step(kStep);
        const sim::State& state = simulation.current();
        for (const sim::Contact& contact : state.contacts.view()) {
            if (!contact.landed) {
                result.bumps.push_back(contact);
            }
        }
        if (state.flight.perch.active) {
            result.perched.push_back(state.time);
        }
        const bool riding = state.flight.hop == sim::Hop::None && !state.flight.perch.active;
        result.on_roof    = result.on_roof || (riding && state.flight.floor_y > roof - 0.5f);
    }
    return result;
}

[[nodiscard]] sim::FlightSettings at_speed(f32 speed) {
    sim::FlightSettings flight;
    flight.start_speed = speed;
    flight.top_speed   = speed;
    return flight;
}

// When the plane's centre reaches the segment's row `row` (from 0).
[[nodiscard]] Seconds row_time(const world::World& world, usize row, f32 speed) {
    const world::Block& block = segment_block(world);
    return (block.z(block.junction_rows + row) - world.start_distance()) / static_cast<f64>(speed);
}

} // namespace

TEST_CASE("world: ducking into a climb from the front still carries the plane onto the roof") {
    const world::SegmentLibrary library = motifs();
    const sim::FlightSettings   flight  = at_speed(500.0f);
    world::World                world(library, testing::game_shapes().table, flight);
    // The slope, the first step, and the final rise from the top step to the roof.
    using Entry = std::pair<std::string_view, usize>;
    for (const auto& [id, row] : {Entry{"climb", 0}, Entry{"stairs", 0}, Entry{"stairs", 3}}) {
        CAPTURE(id);
        CAPTURE(row);
        const std::array script{index_of(library, id)};
        world.reset_script(script, 0.0);
        const Seconds    when = row_time(world, row, flight.start_speed);
        const std::array down{sim::TimedCommand{.command = Command::Down, .time = when - 0.25}};
        const Ride       result = ride(world, down, when + 2.0, flight);
        CHECK(result.bumps.empty());
        CHECK(result.on_roof);
    }
}

TEST_CASE("world: changing lanes into a climb from the front or against its side") {
    const world::SegmentLibrary library = testing::test_library({
        {"ramp", "+1.4  == .. ..\n+1.0  // .. .."},
        {"stairs", "+0.5  == .. ..\n+0.5  3. .. ..\n+0.5  2. .. ..\n+1.0  1. .. .."},
    });
    const sim::FlightSettings   flight  = at_speed(200.0f);
    world::World                world(library, testing::game_shapes().table, flight);
    // The nose enters the climb while the centre is still in the starting lane.
    for (const std::string_view id : {"ramp", "stairs"}) {
        CAPTURE(id);
        const std::array script{index_of(library, id)};
        world.reset_script(script, 0.0);
        const Seconds    when = row_time(world, 0, flight.start_speed);
        const Seconds    roof = row_time(world, id == "stairs" ? 3 : 1, flight.start_speed);
        const std::array early{sim::TimedCommand{.command = Command::Left, .time = when - 0.15}};
        const Ride       climb = ride(world, early, when + 2.0, flight);
        CHECK(climb.bumps.empty());
        CHECK(climb.on_roof);

        const std::array late{sim::TimedCommand{.command = Command::Left, .time = roof}};
        const Ride       side = ride(world, late, roof + 0.5, flight);
        REQUIRE(side.bumps.size() == 1);
        CHECK(side.bumps.front().face == sim::Face::Side);
        CHECK_FALSE(side.on_roof);
    }
}

TEST_CASE("world: no jump from the floor reaches a roof, from the front or the side (C07 T7b)") {
    // The roof is over a jump's top from the floor: the belly tops out at
    // 38.5 m, the roof is at 44 m.
    const auto& lanes = kFlight.lanes;
    const f32   belly =
        lanes.ground_height + lanes.jump_height + testing::game_shapes().plane_box.min.y;
    CHECK(lanes.upper_height - lanes.ground_height > belly + 4.0f);

    const world::SegmentLibrary library = testing::test_library({
        {"front", "+2.0  .. == ..\n+1.0  .. .. .."},                // a wall ahead in C
        {"side", "+2.0  == .. ..\n+1.4  == .. ..\n+1.0  // .. .."}, // a roof beside C
    });
    for (const f32 speed : {150.0f, 275.0f}) {
        CAPTURE(speed);
        const sim::FlightSettings flight = at_speed(speed);
        world::World              world(library, testing::game_shapes().table, flight);
        u32                       tries = 0;
        for (const std::string_view id : {"front", "side"}) {
            CAPTURE(id);
            const std::array script{index_of(library, id)};
            world.reset_script(script, 0.0);
            const Seconds row = row_time(world, 1, speed);
            for (int step = 0; step < 60; ++step) {
                const Seconds                  when = row - 1.5 + (step * 0.025);
                std::vector<sim::TimedCommand> commands{{.command = Command::Up, .time = when}};
                if (id == "side") {
                    commands.push_back({.command = Command::Left, .time = when + 0.1});
                }
                const Ride jump = ride(world, commands, row + 2.5, flight);
                CHECK_FALSE(jump.on_roof);
                tries += 1;
            }
        }
        CHECK(tries == 120);
    }
}

TEST_CASE("world: from a mast, a jump reaches the roof that starts behind it (C07 T7b)") {
    // The foothold: onto the mast with a first jump, then up onto the roof
    // with a second, from its front (same lane) or its side (the next one).
    const world::SegmentLibrary library = testing::test_library({
        {"front", "+2.0  .. == ..\n+0.6  .. == ..\n+1.0  .. .A .."},
        {"side", "+2.0  == .. ..\n+0.6  == .. ..\n+1.0  .. .A .."},
    });
    for (const f32 speed : {150.0f, 275.0f}) {
        for (const std::string_view id : {"front", "side"}) {
            CAPTURE(speed);
            CAPTURE(id);
            const sim::FlightSettings flight = at_speed(speed);
            world::World              world(library, testing::game_shapes().table, flight);
            const std::array          script{index_of(library, id)};
            world.reset_script(script, 0.0);
            const Seconds mast = row_time(world, 0, speed);
            u32           up   = 0;
            for (int first = 0; first < 40 && up == 0; ++first) {
                const Seconds    onto = mast - 1.0 + (first * 0.025);
                const std::array first_jump{
                    sim::TimedCommand{.command = Command::Up, .time = onto},
                };
                const Ride perch = ride(world, first_jump, mast + 1.0, flight);
                for (const Seconds when : perch.perched) {
                    std::vector<sim::TimedCommand> commands{
                        {.command = Command::Up, .time = onto},
                        {.command = Command::Up, .time = when},
                    };
                    if (id == "side") {
                        commands.push_back({.command = Command::Left, .time = when + 0.05});
                    }
                    const Ride jump = ride(world, commands, mast + 3.0, flight);
                    up += jump.on_roof && jump.bumps.empty() ? 1 : 0;
                }
            }
            CHECK(up > 0);
        }
    }
}

TEST_CASE("world: a ramp is climbed from its foot only, its sides are walls (C07 T7b)") {
    // Beside a ramp, on the floor: moving onto it is a bump back, no crash;
    // from the ramp beside it, at the same height, the plane rides across.
    const world::SegmentLibrary library = testing::test_library({
        {"ramp", "+1.4  == .. ..\n+1.0  // .. .."},
        {"ramps", "+1.4  == == ..\n+1.0  // // .."},
    });
    for (const f32 speed : {150.0f, 275.0f}) {
        CAPTURE(speed);
        const sim::FlightSettings flight = at_speed(speed);
        world::World              world(library, testing::game_shapes().table, flight);
        const std::array          one{index_of(library, "ramp")};
        world.reset_script(one, 0.0);
        // Halfway up the ramp (the ramp is 180 m long).
        const Seconds    half = row_time(world, 0, speed) + (90.0 / static_cast<f64>(speed));
        const std::array left{sim::TimedCommand{.command = Command::Left, .time = half}};
        const Ride       onto = ride(world, left, half + 1.0, flight);
        REQUIRE(onto.bumps.size() == 1);
        CHECK(onto.bumps[0].source == sim::ContactSource::Roof);
        CHECK(onto.bumps[0].face == sim::Face::Side);
        CHECK_FALSE(onto.on_roof);

        const std::array two{index_of(library, "ramps")};
        world.reset_script(two, 0.0);
        const Ride across = ride(world, left, half + 3.0, flight);
        CHECK(across.bumps.empty());
        CHECK(across.on_roof);
    }
}

TEST_CASE("rules: a game in the world, and a new game in a new world") {
    const world::SegmentLibrary rests = testing::test_library({
        {"nothing", "+2.0  .. .. ..", "calm", "normal", 1, "breather"},
        {"nothing-2", "+1.5  .. .. ..", "calm", "normal", 1, "breather"},
    });
    world::World                quiet(rests, testing::game_shapes().table, kFlight);
    // Without the take-off (C13 T3): the first move moves at once.
    constexpr rules::RulesSettings kAtOnce{.takeoff_time = 0.0};
    rules::Game calm(5, kFlight, quiet, {.plane_box = testing::game_shapes().plane_box}, kAtOnce);
    REQUIRE(calm.push({.command = Command::Action, .time = 0.0}));
    for (int i = 0; i < static_cast<int>(180.0 / kStep); ++i) {
        calm.step(kStep);
    }
    CHECK(calm.state().phase == rules::Phase::Flying);
    CHECK(calm.state().contacts == 0);
    CHECK(calm.state().score.distance > 40'000.0);

    // A world of gates: into the left tower, then a new game.
    const world::SegmentLibrary gates = testing::test_library({
        {"gate", "+0.9  ## .. ##"},
        {"gate-2", "+1.2  ## .. ##"},
    });
    world::World                world(gates, testing::game_shapes().table, kFlight);
    rules::Game game(9, kFlight, world, {.plane_box = testing::game_shapes().plane_box}, kAtOnce);
    CHECK(world.seed() == 9);
    REQUIRE(game.push({.command = Command::Left, .time = 0.0}));
    for (int i = 0; i < 600 && game.state().phase != rules::Phase::Over; ++i) {
        game.step(kStep);
    }
    REQUIRE(game.state().phase == rules::Phase::Over);
    const f64 crashed_at = game.simulation().current().flight.distance;
    for (int i = 0; i < 60; ++i) { // past the restart guard
        game.step(kStep);
    }
    REQUIRE(game.push({.command = Command::Action, .time = game.state().time}));
    game.step(kStep);
    CHECK(game.state().game == 1);
    CHECK(world.seed() == game.state().seed);
    CHECK(world.seed() != 9);
    CHECK(world.block_at(0.0) != nullptr); // back at the start
    CHECK(crashed_at > 0.0);
}

TEST_CASE("decor: the same for a seed, never where the world stands, never allocating") {
    const world::SegmentLibrary library = testing::game_library();
    world::World                world(library, testing::game_shapes().table, kFlight);
    world::DecorSettings        decor;
    decor.decor_variants   = 6;
    decor.skyline_variants = 3;
    const auto collect     = [&](u64 seed) {
        world.reset(seed, 0.0);
        std::vector<world::DecorTower> towers;
        world::for_each_decor_tower(world, 0.0, 1500.0, decor, [&](const world::DecorTower& tower) {
            towers.push_back(tower);
        });
        return towers;
    };
    const auto a = collect(3);
    const auto b = collect(3);
    const auto c = collect(4);
    REQUIRE(a.size() == b.size());
    for (usize i = 0; i < a.size(); ++i) {
        CHECK(a[i].model == b[i].model);
        CHECK(a[i].variant == b[i].variant);
        CHECK(a[i].position.x == b[i].position.x);
        CHECK(a[i].position.z == b[i].position.z);
    }
    CHECK((a.size() != c.size() || a.front().position.x != c.front().position.x));

    // Under the grid, only where nothing of the world stands.
    world.reset(3, 0.0);
    const f32 half  = 0.5f * kFlight.lanes.lane_spacing;
    usize     under = 0;
    world::for_each_decor_tower(world, 0.0, 1500.0, decor, [&](const world::DecorTower& tower) {
        CHECK(tower.variant < (tower.model == world::models::kDecor ? 6u : 3u));
        if (std::abs(tower.position.x) > static_cast<f64>(3.0f * half)) {
            return; // beside the grid
        }
        ++under;
        CHECK(tower.model == world::models::kDecor);
        const auto lane = static_cast<i32>(
            std::lround(1.0 - (tower.position.x / static_cast<f64>(kFlight.lanes.lane_spacing))));
        const f64 block = std::floor(tower.position.z / decor.block_length) * decor.block_length;
        CHECK((world::standing_lanes(world, block, block + decor.block_length) &
               (1u << static_cast<u32>(lane))) == 0);
    });
    CHECK(under > 0);

    const usize before = testing::allocation_count();
    usize       count  = 0;
    world::for_each_decor_tower(world, 0.0, 1500.0, decor,
                                [&](const world::DecorTower&) { ++count; });
    CHECK(testing::allocation_count() == before);
    CHECK(count > 200);
}

TEST_CASE("runway: before the start, alone in its clearing (C13 T3)") {
    const world::SegmentLibrary library = testing::game_library();
    world::World                world(library, testing::game_shapes().table, kFlight);
    world::DecorSettings        decor;
    decor.decor_variants   = 6;
    decor.skyline_variants = 3;
    for (const f64 start : {0.0, 100'000.0}) {
        CAPTURE(start);
        world.reset(3, start);
        const world::Runway          runway = world.runway();
        const world::RunwaySettings& set    = world.settings().runway;
        // As the model's measures say (CIMES.runway): under the middle lane,
        // its base at the cut, the plane waiting 40 m after its start, the
        // take-off ending at the world's start.
        CHECK(runway.model == world::kCimesRunway);
        CHECK(runway.position.x == 0.0);
        CHECK(runway.position.y == doctest::Approx(-260.0));
        CHECK(runway.top == doctest::Approx(-100.0));
        CHECK(runway.end - runway.start == doctest::Approx(180.0));
        CHECK(runway.position.z == doctest::Approx(0.5 * (runway.start + runway.end)));
        CHECK(runway.wait - runway.start == doctest::Approx(40.0));
        CHECK(start - runway.wait == doctest::Approx(static_cast<f64>(set.run)));
        CHECK(runway.end < start); // the climb ends past the runway

        // No decor tower in the clearing, under the lanes or beside them;
        // some just outside it.
        usize near = 0;
        world::for_each_decor_tower(
            world, runway.start - 600.0, runway.end + 600.0, decor,
            [&](const world::DecorTower& tower) {
                const bool along = tower.position.z > runway.start - set.clearing &&
                                   tower.position.z < runway.end + set.clearing;
                CHECK_FALSE((along && std::abs(tower.position.x) < set.clearing_across));
                near += along ? 0 : 1;
            });
        CHECK(near > 0);

        // Nothing of the world in the way: the first obstacle comes after
        // the calm start, far past the climb's end.
        world.for_each_block([&](const world::Block& block) {
            for (const world::Piece& piece : block.placed()) {
                CHECK(piece.position.z > start + 300.0);
            }
        });
    }
}

TEST_CASE("runway: the shop's hangar beside it, no decor tower near its deck (C15)") {
    const world::SegmentLibrary library = testing::game_library();
    world::World                world(library, testing::game_shapes().table, kFlight);
    world::DecorSettings        decor;
    decor.decor_variants   = 6;
    decor.skyline_variants = 3;
    for (const u64 seed : {3u, 4u, 5u}) {
        CAPTURE(seed);
        world.reset(seed, 0.0);
        const world::Runway          runway = world.runway();
        const world::Hangar&         hangar = runway.hangar;
        const world::HangarSettings& set    = world.settings().runway.hangar;
        // The gallery's place: 220 m left of the axis, 180 m behind the
        // waiting plane, its door towards the runway, its deck at the runway's.
        CHECK(hangar.model == world::kCimesHangar);
        CHECK(hangar.position.x == doctest::Approx(runway.position.x + 220.0));
        CHECK(hangar.position.z == doctest::Approx(runway.wait - 180.0));
        CHECK(hangar.position.y == doctest::Approx(runway.position.y));
        CHECK(hangar.floor == doctest::Approx(runway.top));
        CHECK(hangar.door == doctest::Approx(hangar.position.x + 11.0));
        CHECK(hangar.yaw == doctest::Approx(-0.5 * 3.14159265));

        usize near = 0;
        world::for_each_decor_tower(world, hangar.position.z - 600.0, hangar.position.z + 200.0,
                                    decor, [&](const world::DecorTower& tower) {
                                        const f64 across =
                                            std::abs(tower.position.x - hangar.position.x);
                                        const f64 along =
                                            std::abs(tower.position.z - hangar.position.z);
                                        CHECK_FALSE((across < set.half_across + set.clearing &&
                                                     along < set.half_along + set.clearing));
                                        near += across < 400.0 ? 1 : 0;
                                    });
        CHECK(near > 0); // the summits around it stand
    }
}

TEST_CASE("world: a forced segment, again and again (C19, --segment=)") {
    const world::SegmentLibrary library = motifs();
    const auto&                 shapes  = testing::game_shapes().table;
    const world::SegmentIndex   climb   = index_of(library, "climb");
    world::WorldSettings        settings;
    settings.forced_segment = climb;
    world::World world(library, shapes, kFlight, settings);

    for (const u64 seed : {1u, 2u}) {
        world.reset(seed, 0.0);
        const auto lines = trace(world, 20'000.0);
        world.reset(seed, 0.0);
        CHECK(trace(world, 20'000.0) == lines); // the same seed, the same world

        // Past the calm start, nothing but the forced segment.
        world.reset(seed, 0.0);
        usize blocks = 0;
        for (int step = 0; step < 400; ++step) {
            world.advance(step * 50.0);
            world.for_each_block([&](const world::Block& block) {
                if (block.rank > 0) {
                    CHECK(block.segment == static_cast<i32>(climb));
                    ++blocks;
                }
            });
        }
        CHECK(blocks > 10);
    }

    // A script still plays its own segments.
    const std::array script{index_of(library, "gate")};
    world.reset_script(script, 0.0);
    CHECK(segment_block(world).segment == static_cast<i32>(script[0]));
}

TEST_CASE("world: seed controls the route across ring recycling, regardless of presentations") {
    const auto           library = testing::game_library();
    world::WorldSettings settings;
    settings.biomes.resize(3);
    settings.first_biome           = 2;
    settings.biome_every           = 10;
    settings.presentations.enabled = true;
    world::World world(library, testing::game_shapes().table, {}, settings);
    const auto   route = [&](u64 seed) {
        world.reset(seed, 0);
        std::vector<usize> result;
        usize              previous = 2;
        for (f64 z = 0; z < 30000; z += 50) {
            world.advance(z);
            const auto* block = world.block_at(z);
            REQUIRE(block);
            if (!block->transition()) {
                CHECK(block->biome == previous);
                continue;
            }
            CHECK(block->obstacle_count == 0);
            CHECK(block->last_row_time - block->time == doctest::Approx(3.0));
            if (previous != block->next_biome) {
                CHECK(previous == block->biome);
                previous = block->next_biome;
                result.push_back(previous);
            }
        }
        REQUIRE(result.size() >= 8);
        result.resize(8);
        return result;
    };
    const auto first = route(42);
    world.set_known_types(0xFF);
    CHECK(route(42) == first);
    CHECK(route(43) != first);
}

TEST_CASE("world: the runway belongs to the starting biome, regardless of the route ahead") {
    const auto           library = motifs();
    world::WorldSettings settings;
    settings.biomes.resize(2);
    settings.biomes.back().runway = asset_id("runway.other");
    settings.first_biome          = 1;
    settings.biome_every          = 5;
    world::World world(library, testing::game_shapes().table, kFlight, settings);
    world.reset(24, 0);
    CHECK(world.runway().model == asset_id("runway.other"));
    for (f64 z = 0; z < 6000; z += 100) {
        world.advance(z);
        CHECK(world.runway().model == asset_id("runway.other"));
    }
}

TEST_CASE("world: a slide and a drift are announced and settle before collision") {
    const auto           library = testing::game_library();
    const auto           opening = index_of(library, "sliding-helicopters");
    world::WorldSettings route;
    route.biomes.front().opening = opening;
    world::World world(library, testing::game_shapes().table, kFlight, route);
    world.reset(41, 0.0);
    const auto& block = segment_block(world);
    REQUIRE(block.segment == opening);
    REQUIRE(block.obstacle_count == 2);
    for (usize i = 0; i < 2; ++i) {
        const auto& piece  = block.pieces.at(block.obstacle_pieces.at(i));
        const auto& motion = piece.approach;
        const f32   origin = sim::lane_x(i == 0 ? 0 : 2);
        CHECK(motion.duration == (i == 0 ? 2.0f : 3.2f));
        CHECK(motion.front == doctest::Approx(block.fronts.at(i)));
        for (const f32 fraction : {0.0f, 0.5f, 1.0f, 1.25f}) {
            const f64 z =
                motion.front - motion.speed * (0.5f + (1.0f - fraction) * motion.duration);
            world.advance(z);
            std::array<sim::Obstacle, sim::kMaxNearObstacles> near{};
            REQUIRE(world.gather(motion.front - 1, motion.front + 1, 0.0, near) == 1);
            CHECK(near[0].id.value == piece.obstacle.value);
            CHECK(near[0].position.x == doctest::Approx(piece.position.x + motion.shift(z)));
            CHECK(near[0].position.x == doctest::Approx(origin * std::max(0.0f, 1.0f - fraction)));
            if (fraction == 0.0f) {
                CHECK(near[0].lanes != block.obstacles.at(i).lanes);
            } else if (fraction >= 1.0f) {
                CHECK(near[0].lanes == block.obstacles.at(i).lanes);
            }
        }
    }
}
