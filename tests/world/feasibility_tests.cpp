#include <g2t/world/feasibility.hpp>

#include <doctest/doctest.h>
#include <support/world_data.hpp>

#include <algorithm>
#include <format>
#include <string>
#include <tuple>

using namespace g2t;

namespace {

[[nodiscard]] world::CheckSettings settings() {
    world::CheckSettings with;
    with.collision.plane_box = testing::game_shapes().plane_box;
    return with;
}

[[nodiscard]] world::SegmentCheck check_one(const world::SegmentLibrary& library,
                                            std::string_view id, f32 speed,
                                            const world::CheckSettings& with = settings()) {
    const auto index = library.find(id);
    REQUIRE(index.has_value());
    const std::array script{index.value_or(0)};
    return world::check_segments(library, testing::game_shapes().table, script, speed, with);
}

// Why the search stopped ("ok" when it did not), and in which row.
[[nodiscard]] std::string reason_of(const world::Feasibility& result) {
    return result.blocked ? result.blocked->reason : std::string("ok");
}
[[nodiscard]] i32 row_of(const world::Feasibility& result) {
    return result.blocked ? result.blocked->row : -1;
}

} // namespace

TEST_CASE("feasibility: each motif has a way through, replayed in the simulation") {
    const world::SegmentLibrary library = testing::test_library({
        {"gate", "+0.9  ## .. ##"},
        {"slalom", "+1.4  ## ## ..\n+0.9  .. ## ##", "steady", "tight", 2},
        {"zigzag", "+1.3  .. ## ##\n+1.3  ## .. ##\n+0.9  ## ## ..", "steady", "tight", 2},
        {"barrier", "+1.0  .A .A .A"},
        {"helicopters", "+1.0  .H .H ##"},
        {"wave", "+1.5  .H .H .H\n+1.0  .A .A .A", "intense", "tight", 3},
        {"high-low", "+1.0  .A .H ##"},
        {"carrier", "+0.9  .. .h .."},
        {"climb", "+1.4  == == ==\n+1.0  .. // .."},
        {"stairs", "+0.5  .. == ..\n+0.5  .. 3. ..\n+0.5  .. 2. ..\n+1.0  .. 1. .."},
        {"roofs", "+1.0  == =A ==\n+1.0  =H == =W\n+1.0  == == =="},
        {"dive", "+1.3  .A ## ##\n+0.5  .. .. ..\n+1.0  == == =="},
        {"high-step", "+1.0  == .A ##\n+0.6  == .. ..\n+1.0  .A .. .."},
        {"fork", "+1.5  =A ## .H\n+1.4  == .. .A\n+1.0  // ## ..", "steady", "wide", 2},
        {"crane", "+1.2  .G .G .."},
        {"crane-roof", "+1.0  == =G =G\n+1.0  == == =="},
        {"skybridge", "+1.2  .P .P .."}, // C08
        {"skybridge-wide", "+1.2  .P .P .P", "calm", "normal", 2},
        {"low-scaffold", "+1.3  .s .s .s", "calm", "normal", 2}, // C08 T3
        {"high-scaffold", "+1.3  .S .S .S", "calm", "normal", 2},
        {"high-jib", "+1.2  .J .J .."}, // C08 T4
        {"high-jib-masts", "+0.35 .J .J ..\n+0.35 .A .A ..\n+1.2  .J .J ..", "calm", "normal", 2},
    });
    // A narrow search: a way it finds is a way (replayed below), and it is
    // much quicker in the debug build.
    world::CheckSettings narrow = settings();
    narrow.max_states           = 100;
    for (const f32 speed : {150.0f, 275.0f}) {
        for (const world::Segment& segment : library.segments()) {
            const world::SegmentCheck check = check_one(library, segment.id, speed, narrow);
            const world::Feasibility& r     = check.result;
            const std::string         line =
                std::format("{} at {:.0f} m/s: {} ({} decisions, {} states at most{})", segment.id,
                            speed, reason_of(r), r.path.size(), r.most_states,
                            check.replay_problem ? ", " + *check.replay_problem : "");
            CAPTURE(line);
            CHECK(r.feasible);
            CHECK_FALSE(check.replay_problem.has_value());
            MESSAGE(line);
        }
    }
}

TEST_CASE("feasibility: an impassable segment is refused, with where and why") {
    const world::SegmentLibrary library = testing::test_library({
        // A wave too tight at the start speed: the helicopters come while
        // the plane is still up over the masts.
        {"tight-wave", "+0.35  .H .H .H\n+1.0  .A .A .A", "intense", "tight", 5},
        // Between two towers: jump the load, then a helicopter to duck
        // under while still in the air.
        {"dead-end", "+0.35  ## .H ##\n+1.0  ## .h ##"},
    });
    const world::SegmentCheck   wave    = check_one(library, "tight-wave", 150.0f);
    REQUIRE_FALSE(wave.result.feasible);
    REQUIRE(wave.result.blocked.has_value());
    const std::string reason = reason_of(wave.result);
    MESSAGE(reason);
    CHECK(reason.contains("\"tight-wave\": row 2: no way through at 150 m/s"));
    CHECK(reason.contains("lane G: "));
    CHECK(row_of(wave.result) == 2);

    for (const f32 speed : {150.0f, 275.0f}) {
        const world::SegmentCheck dead_end = check_one(library, "dead-end", speed);
        REQUIRE_FALSE(dead_end.result.feasible);
        REQUIRE(dead_end.result.blocked.has_value());
        MESSAGE(reason_of(dead_end.result));
        // Stopped at the load or at the helicopter (too tall to jump since
        // T6: the search may see the end coming from the load on).
        CHECK(reason_of(dead_end.result).contains("\"dead-end\": row "));
        CHECK(dead_end.result.blocked.value_or(world::Blocked{}).row >= 1);
    }
}

TEST_CASE("feasibility: a skybridge over the three lanes is passed ducking, or not at all (C08)") {
    const world::SegmentLibrary library = testing::test_library({
        {"wide", "+1.2  .P .P .P", "calm", "normal", 2},
        // Still in the air over the masts when the skybridge comes.
        {"too-soon", "+0.35  .P .P .P\n+1.0  .A .A .A", "intense", "reflex", 5},
    });
    for (const f32 speed : {150.0f, 275.0f}) {
        CAPTURE(speed);
        const world::SegmentCheck wide = check_one(library, "wide", speed);
        REQUIRE(wide.result.feasible);
        CHECK_FALSE(wide.replay_problem.has_value());
        CHECK(std::ranges::any_of(wide.result.path, [](const world::Decision& d) {
            return d.move == world::Move::Duck || d.move == world::Move::DuckLeft ||
                   d.move == world::Move::DuckRight;
        }));
        CHECK(wide.result.ducks >= 1);
    }
    const world::SegmentCheck soon = check_one(library, "too-soon", 150.0f);
    REQUIRE_FALSE(soon.result.feasible);
    MESSAGE(reason_of(soon.result));
    CHECK(reason_of(soon.result).contains("lane C: skybridge"));
}

TEST_CASE("feasibility: a scaffold over the three lanes is jumped (low) or ducked under (high), "
          "or not at all (C08 T3)") {
    const world::SegmentLibrary library = testing::test_library({
        {"low", "+1.3  .s .s .s", "calm", "normal", 2},
        {"high", "+1.3  .S .S .S", "calm", "normal", 2},
    });
    for (const f32 speed : {150.0f, 275.0f}) {
        CAPTURE(speed);
        const world::SegmentCheck low = check_one(library, "low", speed);
        REQUIRE(low.result.feasible);
        CHECK_FALSE(low.replay_problem.has_value());
        CHECK(low.result.jumps >= 1);
        const world::SegmentCheck high = check_one(library, "high", speed);
        REQUIRE(high.result.feasible);
        CHECK_FALSE(high.replay_problem.has_value());
        CHECK(high.result.ducks >= 1);
    }
}

TEST_CASE("feasibility: no jump under a high crane's jib: masts between two jibs are passed beside "
          "them, or not at all (C08 T4)") {
    const world::SegmentLibrary library = testing::test_library({
        {"masts", "+1.2  .A .A ##", "calm", "normal", 2},
        {"framed", "+0.35 .J .J ..\n+0.35 .A .A ..\n+1.2  .J .J ..", "calm", "normal", 2},
        {"framed-closed", "+0.35 .J .J ..\n+0.35 .A .A ##\n+1.2  .J .J ..", "calm", "normal", 2},
        {"jib", "+1.2  .J .J ##", "calm", "normal", 1},
    });
    for (const f32 speed : {150.0f, 275.0f}) {
        CAPTURE(speed);
        // Without the jibs, the masts are jumped.
        const world::SegmentCheck masts = check_one(library, "masts", speed);
        REQUIRE(masts.result.feasible);
        CHECK(masts.result.jumps >= 1);
        // Between two jibs, no jump: the way is beside them.
        const world::SegmentCheck framed = check_one(library, "framed", speed);
        REQUIRE(framed.result.feasible);
        CHECK_FALSE(framed.replay_problem.has_value());
        CHECK(framed.result.jumps == 0);
        CHECK(framed.result.lane_changes >= 1);
        // And with no lane beside them, no way.
        const world::SegmentCheck closed = check_one(library, "framed-closed", speed);
        REQUIRE_FALSE(closed.result.feasible);
        MESSAGE(reason_of(closed.result));
        CHECK(reason_of(closed.result).contains("high crane's jib"));
        // A jib alone is ridden under, no move.
        const world::SegmentCheck jib = check_one(library, "jib", speed);
        REQUIRE(jib.result.feasible);
        CHECK_FALSE(jib.replay_problem.has_value());
        CHECK(jib.result.jumps + jib.result.ducks + jib.result.lane_changes == 0);
    }
}

TEST_CASE("feasibility: a tighter reaction class finds what a wider one cannot") {
    const world::SegmentLibrary library = testing::test_library({
        {
            "zigzag",
            "+0.8  ## .. ##\n+0.8  .. ## ##\n+0.8  ## .. ##\n+1.0  .. ## ##",
            "intense",
            "reflex",
            4,
        },
    });
    world::CheckSettings        wide    = settings();
    wide.reaction                       = world::Reaction::Wide;
    wide.max_states                     = 600; // enough here: every state is kept (not capped)
    world::CheckSettings tight          = settings();
    tight.reaction                      = world::Reaction::Reflex;
    tight.max_states                    = 200; // a way found is a way
    const world::SegmentCheck too_slow  = check_one(library, "zigzag", 150.0f, wide);
    CHECK_FALSE(too_slow.result.feasible);
    CHECK_FALSE(too_slow.result.capped);
    CHECK(check_one(library, "zigzag", 150.0f, tight).result.feasible);
}

TEST_CASE("feasibility: the simplest way has the fewest manoeuvres (C07 T7b)") {
    // The gate, then a load in C and two masts in G and C: one move to the
    // right is enough, not a duck to the right (two manoeuvres).
    const world::SegmentLibrary library = testing::test_library({
        {"gate-carrier", "+1.2  .A .A ..\n+1.2  .. .h ..\n+0.9  ## .. ##"},
    });
    for (const f32 speed : {150.0f, 275.0f}) {
        CAPTURE(speed);
        const world::Feasibility result = check_one(library, "gate-carrier", speed).result;
        REQUIRE(result.feasible);
        CHECK(result.lane_changes == 1);
        CHECK(result.jumps == 0);
        CHECK(result.ducks == 0);
    }
}

TEST_CASE("feasibility: with a real notice, rows close together need a tighter class (C07 T7b)") {
    // Rows 1 s apart: the player sees a row once the one before it is
    // passed, and needs its reaction time to answer it.
    const world::SegmentLibrary library = testing::test_library({
        {"slalom", "+1.0  ## .. ##\n+1.0  .. ## ##\n+1.0  ## .. ##"},
    });
    world::CheckSettings        early   = settings();
    early.reaction                      = world::Reaction::Wide;
    world::CheckSettings wide           = early;
    wide.notice                         = true;
    world::CheckSettings tight          = wide;
    tight.reaction                      = world::Reaction::Tight;
    CHECK(check_one(library, "slalom", 150.0f, early).result.feasible); // acting early
    CHECK_FALSE(check_one(library, "slalom", 150.0f, wide).result.feasible);
    CHECK(check_one(library, "slalom", 150.0f, tight).result.feasible);
}

TEST_CASE("feasibility: seeds along the speed curve have a way through, replayed") {
    // A few seeds here (the debug build is slow); `just world-check` runs
    // thousands of them, three minutes of play each.
    const world::SegmentLibrary library = testing::test_library({
        {"gate", "+0.9  ## .. ##"},
        {"slalom", "+1.4  ## ## ..\n+0.9  .. ## ##", "steady", "tight", 2},
        {"wave", "+1.5  .H .H .H\n+1.0  .A .A .A", "intense", "tight", 3},
        {"high-low", "+1.0  .A .H ##"},
        {"climb", "+1.4  == == ==\n+1.0  .. // .."},
        {"roofs", "+1.0  == =A ==\n+1.0  =H == =W\n+1.0  == == =="},
        {"dive", "+1.3  .A ## ##\n+0.5  .. .. ..\n+1.0  == == =="},
        {"crane", "+1.2  .G .G .."},
    });
    world::CheckSettings        with    = settings();
    with.max_states                     = 100;
    for (const u64 seed : {1u, 2u}) {
        world::World world(library, testing::game_shapes().table, sim::FlightSettings{});
        world.reset(seed, 0.0);
        const f64                until  = world.planned_distance(30.0);
        const world::Feasibility result = world::check(world, until, with);
        CAPTURE(seed);
        REQUIRE_MESSAGE(result.feasible, reason_of(result));
        const auto problem = world::replay(world, result.path, until, with.collision);
        CHECK_MESSAGE(!problem.has_value(), problem.value_or(""));
    }
}

TEST_CASE("feasibility: the game's segments are read, and the first of each family passes") {
    // assets/world/segments.json (`just segments`). Every segment and
    // variant, at both speeds, and hundreds of seeds are checked by
    // `just world-check` (release build), which `just test` runs too: here
    // only what the slow debug build can afford.
    const world::SegmentLibrary library = testing::game_library();
    CHECK(library.size() >= 25);
    world::CheckSettings narrow = settings();
    narrow.max_states           = 100;
    for (const world::Segment& segment : library.segments()) {
        if (segment.variant != "base") {
            continue;
        }
        const world::SegmentCheck check = check_one(library, segment.id, 275.0f, narrow);
        CAPTURE(segment.id);
        CHECK_MESSAGE(check.result.feasible, reason_of(check.result));
        CHECK_MESSAGE(!check.replay_problem.has_value(), check.replay_problem.value_or(""));
    }
}

TEST_CASE("feasibility: a forced lane change's window counts the plane's box (C07 T7)") {
    // Masts in a zigzag: through the gate in C, then to G or D, then back
    // to C. At 0.9 s a row, the plane's length and the masts' depth leave
    // half a second to change lanes at 150 m/s; 1.15 s leave a normal one.
    const world::SegmentLibrary library = testing::test_library({
        {"weave-tight", "+0.9  .A .. .A\n+0.9  .. .A ..\n+0.9  .A .. .A\n+1.0  ## .. ##"},
        {"weave", "+1.15  .A .. .A\n+1.15  .. .A ..\n+0.9  .A .. .A\n+1.0  ## .. ##"},
    });
    const auto&                 shapes  = testing::game_shapes();
    const auto                  windows = [&](std::string_view id, f32 speed) {
        return world::lane_windows(library, shapes.table, library.find(id).value_or(0), speed,
                                   settings().collision);
    };
    for (const auto& [id, least, most] :
         {std::tuple{"weave-tight", 0.45f, 0.55f}, std::tuple{"weave", 0.7f, 0.8f}}) {
        const auto found = windows(id, 150.0f);
        CAPTURE(id);
        REQUIRE(found.size() == 4); // C to G or D, then back to C
        for (const world::LaneWindow& window : found) {
            CAPTURE(window.row);
            CHECK(window.time >= least);
            CHECK(window.time <= most);
            CHECK(window.follows == (window.row == 3)); // the way back follows the way out
            CHECK(world::least_window(window) ==
                  (window.follows ? world::Reaction::Normal : world::Reaction::Tight));
        }
    }
    // Faster, the same gap in seconds is longer than the boxes: more time.
    CHECK(windows("weave-tight", 275.0f).front().time > 0.65f);
}

TEST_CASE("feasibility: the game's forced lane changes leave their reaction time") {
    const world::SegmentLibrary library = testing::game_library();
    const world::WorldSettings  world_settings;
    for (usize i = 0; i < library.size(); ++i) {
        const world::Segment& segment = library.segments()[i];
        if (segment.variant != "base") {
            continue;
        }
        for (const world::LaneWindow& window : world::lane_windows(
                 library, testing::game_shapes().table, static_cast<world::SegmentIndex>(i), 150.0f,
                 settings().collision)) {
            CAPTURE(segment.id);
            CAPTURE(window.row);
            CHECK(window.time + 0.005f >=
                  world_settings.reaction_time(world::least_window(window)));
        }
    }
}
