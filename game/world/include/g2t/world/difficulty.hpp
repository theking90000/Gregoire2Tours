#pragma once

#include <g2t/core/types.hpp>
#include <g2t/sim/flight.hpp>
#include <g2t/world/segment.hpp>

#include <array>
#include <expected>
#include <span>
#include <string_view>

namespace g2t::world {

// The difficulty of a game (C09): how it tightens with the time of flight.
// Its settings are data, in assets/world/difficulty.json, read by the game
// and by world-check (decision 8): the speed curve (sim::FlightSettings),
// the tiers and the breathing (world::WorldSettings).
//
//     sim::FlightSettings flight;
//     world::WorldSettings settings;
//     if (auto read = world::read_difficulty(json, "difficulty.json", flight, settings); !read)
//         log::error("{}", read.error().message);
//     const world::Progress now = world::progress_at(settings.tiers, 90.0);

// A moment of the game's progression (decision 4): what the world may choose
// from then on. Between two tiers every value moves in a straight line; two
// tiers at the same moment make a step.
struct Tier {
    Seconds at = 0.0; // seconds of flight
    // The difficulties of the segments, 1 to 5. A fraction is a chance: a
    // hardest of 3.4 lets a difficulty 4 into 40 % of the choices, an easiest
    // of 1.5 keeps the difficulty 1 out of half of them.
    f32 easiest = 1.0f;
    f32 hardest = 5.0f;
    // The chance that an intense segment may be chosen (1: whenever the
    // rhythm allows it, 0: never).
    f32 intense = 1.0f;
    // A calm segment comes back at least this often, in seconds (decision 6).
    f32 calm_every = 25.0f;
    // The tempo (decision 3): every gap of a segment's rows, and the
    // spacing between two segments (the junction's start, the breath), is
    // multiplied by it: 1.15 airier, 0.9 tighter. A row's gap never goes
    // under its segment's reaction time this way (a shorter gap stays as
    // written). world-check checks every segment at the curve's tightest
    // and loosest tempos.
    f32 tempo = 1.0f;
    // The breaths between two segments (decision 6) are also multiplied by
    // this: the blank of each junction (C09 T7: segments no longer end on an
    // empty row), wide early on, almost none late.
    f32 breath_scale = 1.0f;
    // How close the segments come (the user's requests at C09's pause 1
    // and after T6): the junction's start (the first row after a segment)
    // and the next segment's first gap are also multiplied by this; that
    // gap never under the segment's reaction time nor its `lead`, and not
    // between two rows that each ask for a jump or a duck (C09 T7).
    // world-check checks every pair of segments at the tightest pace.
    f32 spacing = 1.0f;
    // The obstacle types allowed from this tier on (decision 5): a segment
    // that holds a type not unlocked yet is never chosen. The types no tier
    // unlocks are there from the start.
    ObstacleTypes unlocks = 0;
};

// The tiers' values at a moment.
struct Progress {
    usize         tier         = 0; // the last tier reached
    f32           easiest      = 1.0f;
    f32           hardest      = 5.0f;
    f32           intense      = 1.0f;
    f32           calm_every   = 25.0f;
    f32           tempo        = 1.0f;
    f32           breath_scale = 1.0f;
    f32           spacing      = 1.0f;
    ObstacleTypes unlocked     = kAllObstacleTypes; // by the tiers reached
};

// Each new type is shown alone first (decision 5): the first time a type
// unlocked by the tiers comes in a game, it comes in a presentation, a
// simple segment where it is the only type the player has not met yet,
// drawn among all those that qualify. A type no segment can present is met
// without one (the progression report says which).
struct Presentations {
    bool enabled = false;
    // The types a player knows without a presentation (the basics).
    ObstacleTypes known = kAllObstacleTypes;
    // What qualifies a segment as a presentation: not intense, and at most
    // this difficult.
    u8 most_difficult = 2;
};

// The values at `time` (seconds of flight): the last tier reached, moving
// in a straight line towards the next one; the types unlocked by every tier
// reached (and those no tier unlocks). No tiers: the defaults (everything
// allowed).
[[nodiscard]] Progress progress_at(std::span<const Tier> tiers, Seconds time) noexcept;

// C07's curve, in seconds of flight on the default speed curve: up to
// difficulty 2, 3 from 1 km on (6.44 s), 5 from 3 km on (18.2 s). The default
// of WorldSettings (the tests'); the game's comes from difficulty.json.
inline constexpr std::array<Tier, 5> kC07Tiers = std::to_array<Tier>({
    {.at = 0.0, .easiest = 1.0f, .hardest = 2.0f, .intense = 1.0f, .calm_every = 25.0f},
    {.at = 6.44001153, .easiest = 1.0f, .hardest = 2.0f, .intense = 1.0f, .calm_every = 25.0f},
    {.at = 6.44001153, .easiest = 1.0f, .hardest = 3.0f, .intense = 1.0f, .calm_every = 25.0f},
    {.at = 18.2002144, .easiest = 1.0f, .hardest = 3.0f, .intense = 1.0f, .calm_every = 25.0f},
    {.at = 18.2002144, .easiest = 1.0f, .hardest = 5.0f, .intense = 1.0f, .calm_every = 25.0f},
});

struct WorldSettings;

// Reads difficulty.json over `flight` and `world`: the values it holds
// replace theirs (the others stay). Everything is checked (ranges, tiers
// in order, unknown keys); on an error nothing is changed and the message
// says where: `difficulty.json: tiers[2]: difficulty: 6 is out of range
// [1, 5]`.
[[nodiscard]] std::expected<void, Error> read_difficulty(std::string_view     json,
                                                         std::string_view     source,
                                                         sim::FlightSettings& flight,
                                                         WorldSettings&       world);

} // namespace g2t::world
