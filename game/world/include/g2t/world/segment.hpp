#pragma once

#include <g2t/core/types.hpp>
#include <g2t/sim/flight.hpp>
#include <g2t/sim/lanes.hpp>

#include <array>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace g2t::world {

// The world's segments (C07): short sequences of obstacles written by hand
// in the notation of docs/chantiers/C07-monde.md (A3), in
// tools/world/segments/, and turned into assets/world/segments.json by
// `just segments`. The world assembles them, seeded, into an endless run.

// What a cell's surface is: the notation's first character.
enum class Surface : u8 {
    Floor,    // `.`  the flight floor (the void and the low towers under it)
    Roof,     // `=`  a long building's roof, the upper floor (+44 m)
    Ramp,     // `/`  a long building's front: a slope from the floor to its roof
    LowStep,  // `1`  the first step of a stair (+11 m)
    HighStep, // `2`  its second step (+22 m)
    TopStep,  // `3`  its third step (+33 m)
    Tower,    // `#`  a tower that blocks the lane at every height (`##`)
};

// What stands on it: the notation's second character.
enum class Thing : u8 {
    None,             // `.`
    Mast,             // `A`  a telecom mast: jump it (or land on it)
    WaterTank,        // `W`  on a roof only: jump it
    Helicopter,       // `H`  hovering: duck under it
    LoadedHelicopter, // `h`  its load hangs at the flight height: jump it
    CraneJib,         // `G`  a tower crane's jib, from beside the grid: duck under it
    Skybridge,        // `P`  from beside the grid over 1 to 3 lanes, too tall to jump:
                      //      duck under it (C08)
    LowScaffold,      // `s`  a scaffold walkway from beside the grid over 1 to 3 lanes, at
                      //      the load's height: jump it (C08)
    HighScaffold,     // `S`  a scaffold bridge from beside the grid over 1 to 3 lanes, too
                      //      tall to jump: duck under it (C08)
    Tower,            // `#`  the second half of `##`
};

// The optional third character: coins (`o`, C11: laid out by the world,
// world/coins.hpp), a power-up's place (`*`, C25: lit or not by the world,
// world/power_ups.hpp).
enum class Extra : u8 { None, Coins, PowerUp };

// Direction as seen by the pilot. The written lane is the destination.
enum class Slide : u8 { Still, Left, Right, DriftLeft, DriftRight };
[[nodiscard]] constexpr i32 lane_change(Slide slide) noexcept {
    switch (slide) {
    case Slide::Left:
    case Slide::DriftLeft: return -1;
    case Slide::Right:
    case Slide::DriftRight: return 1;
    case Slide::Still: return 0;
    }
    return 0;
}
struct Cell {
    Slide   slide   = Slide::Still;
    Surface surface = Surface::Floor;
    Thing   thing   = Thing::None;
    Extra   extra   = Extra::None;

    friend constexpr bool operator==(const Cell&, const Cell&) noexcept = default;
};

using Cells = std::array<Cell, sim::kLaneCount>;

// A row of the grid: its gap after the row before (after the segment's
// start for the first one), in seconds (decision 7), then the three lanes,
// left to right seen from behind.
struct Row {
    f32   gap = 0.0f;
    Cells cells{};
};

// How much a segment asks of the player (A5, rule 6).
enum class Intensity : u8 { Calm, Steady, Intense }; // "calm", "steady", "intense"

// The reaction time classes (A3): the free time the player has between two
// manoeuvres, from the widest to the tightest.
enum class Reaction : u8 { Wide, Normal, Tight, Reflex }; // "wide", "normal", "tight", "reflex"

inline constexpr usize kReactionCount = 4;

// What a player learns to get through (C09, decision 5): each kind of
// obstacle, and the raised surfaces (roofs and their ramps, stairs). A
// segment's types are read from its grid, never written by hand.
enum class ObstacleType : u8 {
    Tower,            // ##
    Mast,             // A
    WaterTank,        // W
    Helicopter,       // H
    LoadedHelicopter, // h
    Crane,            // G
    Skybridge,        // P
    LowScaffold,      // s
    HighScaffold,     // S
    Roof,             // = and / : riding a long building
    Stairs,           // 1 2 3
};

inline constexpr usize kObstacleTypeCount = 11;

// A set of obstacle types: a bit per type.
using ObstacleTypes = u16;

inline constexpr ObstacleTypes kAllObstacleTypes = (1u << kObstacleTypeCount) - 1;

[[nodiscard]] constexpr ObstacleTypes type_bit(ObstacleType type) noexcept {
    return static_cast<ObstacleTypes>(1u << static_cast<u32>(type));
}

// One end of a segment (decision 16), worked out from its first or last
// row: which lanes are on a roof, which are open (no tower).
struct Portal {
    std::array<bool, sim::kLaneCount> roof{};
    u8                                open = 0b111; // a bit per lane
    // A lane with nothing to jump or duck in it (C09 T7): the row asks at
    // most for a lane change.
    bool free = true;
};

using SegmentIndex = u16;

inline constexpr usize kMaxSegmentRows = 16;
// A segment lasts at most this long: the world's ring of placed segments
// covers the view with a few of them.
inline constexpr f32 kMaxSegmentDuration = 14.0f; // seconds

struct Segment {
    std::string              id;      // unique: "gate-carrier", "gate-carrier.mirror"
    std::string              family;  // the segment it is a variant of (its own id otherwise)
    std::string              variant; // "base", "mirror", "shift-left"...
    std::string              idea;    // one sentence
    std::vector<std::string> motifs;
    std::vector<std::string> biomes;         // "cimes", or "*" for any
    u8                       difficulty = 1; // 1 (easy) to 5 (expert), for C09
    Intensity                intensity  = Intensity::Calm;
    Reaction                 reaction   = Reaction::Normal; // the tightest the author meant
    // The shortest its first gap may be brought to by the tiers' spacing
    // (C09 T7), when its reaction time is not enough there: the time to
    // answer its first row coming from a junction (0: its reaction time).
    f32              lead = 0.0f;
    std::vector<Row> rows; // from the plane on
    Portal           entry;
    Portal           exit;
    ObstacleTypes    types = 0; // what its grid holds (C09)

    // From the segment's start to its last row.
    [[nodiscard]] f32  duration() const noexcept;
    [[nodiscard]] bool in_biome(std::string_view tag) const noexcept;
};

// The heights of the world's surfaces and objects, above the flight floor
// (tools/assets/cimes.mjs, written into segments.json by `just segments`).
// The roof and the steps are checked against sim::Lanes: one truth.
struct Heights {
    f32 cut         = 260.0f; // the towers' base, under the floor (in the height fog)
    f32 roof        = 44.0f;  // Lanes::upper_height - Lanes::ground_height
    f32 low_step    = 11.0f;  // a quarter of the roof
    f32 high_step   = 22.0f;  // a half
    f32 top_step    = 33.0f;  // three quarters
    f32 ramp_length = 180.0f; // a ramp's slope, along z
    f32 duck_bottom = 14.5f;  // a helicopter's skids
    f32 load_bottom = 2.0f;   // a loaded helicopter's load

    // The height of `surface` (a ramp's foot, a tower's floor: 0).
    [[nodiscard]] f32 height(Surface surface) const noexcept;
};

// A readable error: the file, the segment, the row and the lane.
struct Error {
    std::string message;
};

// Every segment, parsed once at startup from assets/world/segments.json.
// Each is checked on the way in (A5, B1): known letters, a way through each
// row, ramps and stairs that lead to a roof, gaps in the reaction range. The
// roof's height comes from the flight grid (`flight.lanes`), the time a
// ramp needs from its length and the start speed.
//
//     auto library = world::SegmentLibrary::parse(json, "segments.json");
//     if (!library) log::error("{}", library.error().message);
class SegmentLibrary {
public:
    [[nodiscard]] static std::expected<SegmentLibrary, Error>
    parse(std::string_view json, std::string_view source = "segments.json",
          const sim::FlightSettings& flight = {});

    [[nodiscard]] std::span<const Segment> segments() const noexcept { return segments_; }
    [[nodiscard]] const Segment&           operator[](SegmentIndex index) const noexcept;
    [[nodiscard]] usize                    size() const noexcept { return segments_.size(); }
    [[nodiscard]] const Heights&           heights() const noexcept { return heights_; }

    // The index of the segment `id`, if there is one.
    [[nodiscard]] std::expected<SegmentIndex, Error> find(std::string_view id) const;

private:
    SegmentLibrary() = default;

    Heights              heights_;
    std::vector<Segment> segments_;
};

// The obstacle types of a cell, of rows (C09).
[[nodiscard]] ObstacleTypes types_of(const Cell& cell) noexcept;
[[nodiscard]] ObstacleTypes types_of(std::span<const Row> rows) noexcept;

// Checks a segment's rows (A5, B1) and works out its entry, exit and types. Used by
// the parser; exposed for the tests. `where` names it in errors.
// `ramp_time`: the least gap after a ramp's row (its slope at the start
// speed: 1.2 s).
[[nodiscard]] std::expected<void, Error> check_rows(Segment& segment, std::string_view where,
                                                    f32 ramp_time);

// Reads one cell of the notation ("..", "#", "=A", "==o"). Exposed for the
// tests and the tools.
[[nodiscard]] std::expected<Cell, std::string> parse_cell(std::string_view text);

// The notation of a cell (two or three characters), for messages and reports.
[[nodiscard]] std::string notation(const Cell& cell);

// French names, as written in the segments' files.
[[nodiscard]] std::string_view name(Intensity intensity) noexcept;
[[nodiscard]] std::string_view name(Reaction reaction) noexcept;
// "tower", "mast", "water-tank", "helicopter", "loaded-helicopter", "crane",
// "skybridge", "low-scaffold", "high-scaffold", "roof", "stairs".
[[nodiscard]] std::string_view name(ObstacleType type) noexcept;
// The lane's letter in messages: G, C, D (gauche, centre, droite).
[[nodiscard]] char lane_letter(i32 lane) noexcept;

} // namespace g2t::world
