#pragma once

#include <g2t/view/collision_shapes.hpp>
#include <g2t/world/biome.hpp>
#include <g2t/world/segment.hpp>
#include <g2t/world/world.hpp>

#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Test helpers for the world (C07): the game's real collision boxes, and
// segments written in the notation of the design (A3), as in
// tools/world/segments/.
namespace g2t::testing {

// The text of a file of the repository (`path` from its root).
[[nodiscard]] std::string read_source_file(std::string_view path);

// The collision boxes of the game's catalog (assets/catalog.json), read once.
[[nodiscard]] const view::CollisionShapes& game_shapes();

// A segment for a test: `grid` in the notation, the plane coming from the
// bottom, one row per line: "+1.4  ## ## ..".
struct TestSegment {
    TestSegment(std::string name, std::string rows, std::string how_intense = "calm",
                std::string tightest = "normal", int level = 1, std::string motif_name = "test",
                std::string family_name = {})
        : id(std::move(name)), grid(std::move(rows)), intensity(std::move(how_intense)),
          reaction(std::move(tightest)), difficulty(level), motif(std::move(motif_name)),
          family(std::move(family_name)) {}

    std::string id;
    std::string grid;
    std::string intensity;
    std::string reaction;
    int         difficulty;
    std::string motif;
    std::string family;      // its id when empty
    f32         lead = 0.0f; // written when not 0 (C09 T7)
};

// segments.json with these segments and the world's heights.
[[nodiscard]] std::string segments_json(std::initializer_list<TestSegment> segments);

// The library of these segments; fails the test if it does not parse.
[[nodiscard]] world::SegmentLibrary test_library(std::initializer_list<TestSegment> segments);

// The game's segments (assets/world/segments.json).
[[nodiscard]] world::SegmentLibrary game_library();

// The normal route, in manifest order, with the game's catalog and openings.
[[nodiscard]] std::vector<world::BiomeLayout> playable_biomes(const world::SegmentLibrary& library);

// Keep crossing fixtures independent of later additions to the manifest.
[[nodiscard]] world::WorldSettings harbor_start(const world::SegmentLibrary& library,
                                                sim::FlightSettings&         flight);

} // namespace g2t::testing
