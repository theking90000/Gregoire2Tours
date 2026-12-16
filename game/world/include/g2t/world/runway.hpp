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

// The shop's hangar (C15, decisions 7 and 11; validated with the
// gallery's mock-up, T2b): hangar.cimes (variant a, the vault) on a summit
// of its own beside the runway, its deck at the runway's height, its door
// turned towards it; out of the title camera's sight (the camera looks
// back past the plane: the hangar hides beside it). The shop's camera glides
// there. Its measures: tools/assets/families/cimes-hangar.mjs (doorway,
// the model's bounds), the gallery's HANGAR (tools/gallery/interface.js).
inline constexpr AssetId kCimesHangar = asset_id("hangar.cimes");

struct HangarSettings {
    AssetId model = kCimesHangar;
    // Its variant: a, the vault (T2b; b, the saw-tooth roof, stays in the
    // catalog for the gallery: never asked for, never downloaded).
    usize variant = 0;
    // Its centre: `side` metres left of the runway's axis (+x, seen from
    // behind the plane), `back` metres behind where the plane waits (-z).
    f32 side = 220.0f;
    f32 back = 180.0f;
    // Turned a quarter (yaw -90°): the model's front (+z) faces the runway
    // (-x). Its door's plane, `door` metres from its centre towards +x
    // (the model's z -11, doorway()); the inside beyond it, +x.
    f32 door = 11.0f;
    // Its deck, turned: half its length across (x) and along (z), metres.
    f32 half_across = 65.1f;
    f32 half_along  = 39.1f;
    // No decor tower nearer its deck than this.
    f32 clearing = 60.0f;
};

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
    // The shop's hangar near it (C15).
    HangarSettings hangar{};
};

// The shop's hangar of a game (C15): where the view draws it, and where the
// plane parks in it.
struct Hangar {
    AssetId model{};
    usize   variant = 0;  // HangarSettings::variant
    Vec3d   position{};   // the model's base, at its centre (base_y as the runway's)
    f32     yaw   = 0.0f; // radians about +y: -π/2, its door towards -x
    f64     door  = 0.0;  // x of its door's plane; inside: +x
    f32     floor = 0.0f; // y of its deck (the runway's)

    // Whether a decor tower at `at` would stand near its deck.
    [[nodiscard]] bool in_clearing(Vec3d at, const HangarSettings& settings) const noexcept;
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
    Hangar  hangar{};     // the shop's, beside it (C15)

    // Whether a decor tower at `at` would stand in its clearing, or in the
    // hangar's.
    [[nodiscard]] bool in_clearing(Vec3d at, const RunwaySettings& settings) const noexcept;
};

[[nodiscard]] Runway runway_at(f64 start_distance, f32 base_y,
                               const RunwaySettings& settings = {}) noexcept;

} // namespace g2t::world
