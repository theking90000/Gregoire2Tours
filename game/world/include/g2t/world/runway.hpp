#pragma once

#include <g2t/core/asset_id.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>

namespace g2t::world {

// The runway each game takes off from (C13, decisions 2, 4 and 14): a deck
// on a tower of its own under the middle lane, far under the flight floor,
// just before the world's start. A decor piece: the simulation never sees
// it (no collision), and no decor tower stands near it (its clearing), so
// that it stands alone and the take-off's climb shows.
//
// Along z: the plane waits at `wait`, `run` metres before the world's start
// (World::start_distance()), and reaches the start, at its riding height,
// as the take-off ends: the flight (and the calm start, A5) begins there.
//
//     const world::Runway& runway = world.runway();
//     draw(runway.model, runway.position);

// The peaks' runway model (C13 T3, the asset workshop's runway.cimes). One
// biome for now: a constant; with a second, a `runway` key in
// assets/world/biomes/<biome>.json.
inline constexpr AssetId kCimesRunway = asset_id("runway.cimes");

// Its measures: tools/assets/cimes.mjs, CIMES.runway (the gallery's).
struct RunwaySettings {
    AssetId model = kCimesRunway;
    f32     top   = -100.0f; // the deck, y: 100 m under the flight floor (decision 14)
    // The model's base is at the towers' cut in the height fog (Heights::cut,
    // 260 m under the floor): its deck is 160 m up.
    f32 length = 180.0f; // along z
    f32 width  = 60.0f;  // across
    // Where the plane waits (its centre over the middle of the width), from
    // the runway's start (its -z end).
    f32 wait = 40.0f;
    // From where the plane waits to the world's start: what the take-off
    // covers (C13 decision 15, view::TakeoffLook: in 1.2 s, from 135 m/s
    // up to 330 then braking to 150, as far as 1.7325 s at 150 m/s). The view stretches its
    // animation to it.
    f32 run = 259.875f;
    // No decor tower this near the runway along z (in the lanes or beside
    // them), nor this far across from its axis (the gallery's 2.5 times
    // the clearing: the title's camera sees it alone).
    f32 clearing        = 160.0f;
    f32 clearing_across = 400.0f;
};

// The runway of a game starting at `start_distance`, its tower's base at
// `base_y` (minus the towers' cut).
struct Runway {
    AssetId model{};
    Vec3d   position{};   // the model's base: the middle lane, base_y, the runway's middle along z
    f64     start = 0.0;  // z of its -z end
    f64     end   = 0.0;  // z of its far end (the take-off's end)
    f64     wait  = 0.0;  // z where the plane waits, wheels on the deck
    f32     top   = 0.0f; // y of the deck

    // Whether a decor tower at `at` would stand in its clearing.
    [[nodiscard]] bool in_clearing(Vec3d at, const RunwaySettings& settings) const noexcept;
};

[[nodiscard]] Runway runway_at(f64 start_distance, f32 base_y,
                               const RunwaySettings& settings = {}) noexcept;

} // namespace g2t::world
