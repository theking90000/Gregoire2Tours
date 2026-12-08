#include <g2t/world/feasibility.hpp>

#include <doctest/doctest.h>
#include <support/world_data.hpp>

#include <format>
#include <string>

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
        {"porte", "+0.9  ## .. ##"},
        {"slalom", "+1.4  ## ## ..\n+0.9  .. ## ##", "soutenu", "serré", 2},
        {"zigzag", "+1.3  .. ## ##\n+1.3  ## .. ##\n+0.9  ## ## ..", "soutenu", "serré", 2},
        {"barriere", "+1.0  .A .A .A"},
        {"helicos", "+1.0  .H .H ##"},
        {"vague", "+1.5  .H .H .H\n+1.0  .A .A .A", "intense", "serré", 3},
        {"haut-bas", "+1.0  .A .H ##"},
        {"porteur", "+0.9  .. .h .."},
        {"montee", "+1.4  == == ==\n+1.0  .. // .."},
        {"escalier", "+0.5  .. == ..\n+0.5  .. 2. ..\n+1.0  .. 1. .."},
        {"toits", "+1.0  == =A ==\n+1.0  =H == =W\n+1.0  == == =="},
        {"plongeon", "+1.3  .A ## ##\n+0.5  .. .. ..\n+1.0  == == =="},
        {"marche-haute", "+1.0  == .A ##\n+1.0  == .. .."},
        {"fourche", "+1.5  =A ## .H\n+1.4  == .. .A\n+1.0  // ## ..", "soutenu", "large", 2},
        {"grue", "+1.2  .G .G .."},
        {"grue-toit", "+1.0  == =G =G\n+1.0  == == =="},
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
        {"vague-serree", "+0.35  .H .H .H\n+1.0  .A .A .A", "intense", "serré", 5},
        // Between two towers: jump the load, then a helicopter to duck
        // under while still in the air.
        {"impasse", "+0.35  ## .H ##\n+1.0  ## .h ##"},
    });
    const world::SegmentCheck   wave    = check_one(library, "vague-serree", 150.0f);
    REQUIRE_FALSE(wave.result.feasible);
    REQUIRE(wave.result.blocked.has_value());
    const std::string reason = reason_of(wave.result);
    MESSAGE(reason);
    CHECK(reason.contains("\"vague-serree\": row 2: no way through at 150 m/s"));
    CHECK(reason.contains("lane G: "));
    CHECK(row_of(wave.result) == 2);

    for (const f32 speed : {150.0f, 275.0f}) {
        const world::SegmentCheck dead_end = check_one(library, "impasse", speed);
        REQUIRE_FALSE(dead_end.result.feasible);
        REQUIRE(dead_end.result.blocked.has_value());
        MESSAGE(reason_of(dead_end.result));
        // Stopped at the load or at the helicopter (too tall to jump since
        // T6: the search may see the end coming from the load on).
        CHECK(reason_of(dead_end.result).contains("\"impasse\": row "));
        CHECK(dead_end.result.blocked.value_or(world::Blocked{}).row >= 1);
    }
}

TEST_CASE("feasibility: a tighter reaction class finds what a wider one cannot") {
    const world::SegmentLibrary library = testing::test_library({
        {
            "zigzag",
            "+0.8  ## .. ##\n+0.8  .. ## ##\n+0.8  ## .. ##\n+1.0  .. ## ##",
            "intense",
            "réflexe",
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

TEST_CASE("feasibility: seeds along the speed curve have a way through, replayed") {
    // A few seeds here (the debug build is slow); `just world-check` runs
    // thousands of them, three minutes of play each.
    const world::SegmentLibrary library = testing::test_library({
        {"porte", "+0.9  ## .. ##"},
        {"slalom", "+1.4  ## ## ..\n+0.9  .. ## ##", "soutenu", "serré", 2},
        {"vague", "+1.5  .H .H .H\n+1.0  .A .A .A", "intense", "serré", 3},
        {"haut-bas", "+1.0  .A .H ##"},
        {"montee", "+1.4  == == ==\n+1.0  .. // .."},
        {"toits", "+1.0  == =A ==\n+1.0  =H == =W\n+1.0  == == =="},
        {"plongeon", "+1.3  .A ## ##\n+0.5  .. .. ..\n+1.0  == == =="},
        {"grue", "+1.2  .G .G .."},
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
