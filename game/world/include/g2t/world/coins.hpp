#pragma once

#include <g2t/core/math/box.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>

namespace g2t::world {

// The coins (C11, decision 2): written `o` in a segment's cell, laid out
// with the cell's block, recycled with it. Their shape follows from what the
// cell holds, so that the author writes one character and a coin is always
// on a way the plane really flies:
//
//   - a line along the lane over a free surface (the floor, a roof, a
//     ramp, a step), at the plane's riding height;
//   - an arc over something to jump (A, W, h, s), along the plane's real
//     jump (sim::FlightSettings::jump_lift), the middle of the jump over
//     the obstacle (its top a little before);
//   - a low line under something to duck under (H, G, P, S), at the ducked
//     plane's height.
//
// A coin's position is where the plane's centre passes to take it: the
// rules pick it up there (rules::CoinRules), the view draws the model
// around it.

// Where a coin's route goes.
enum class CoinPath : u8 {
    Line,  // riding the surface
    Arc,   // over something to jump
    Under, // under something to duck under
};

struct Coin {
    Vec3d    centre;
    CoinPath path = CoinPath::Line;
    u8       lane = 0;
};

// What one cell's coins ask of the plane, as the world laid them out: the
// validator flies it (world::check_coins), the report shows it. `from` is
// where the plane must act: its take-off for an arc, where it must already
// be down for a low line.
struct CoinRoute {
    CoinPath path = CoinPath::Line;
    u8       lane = 0;
    u16      row  = 0;   // the block's row of the cell
    f64      from = 0.0; // z
    f64      to   = 0.0;
    // The planned time at `from`, since the world's reset (the speed there).
    Seconds time = 0.0;
};

// How the world lays coins out.
struct CoinSettings {
    // One coin every `spacing` metres along z: 8 m coins, every 40 m
    // (decision 6: 20 m first, halved in number by the user in T5).
    f32 spacing = 40.0f;
    // At least this many coins on an arc or a low line, closer together
    // when the spacing would leave fewer: two coins do not read as a jump
    // or a duck (chosen by the user in T5). Lines keep the spacing.
    u32 min_shape_coins = 3;
    // A line ends this long before what is to be dodged next in its lane,
    // unless coins go on over it (the normal reaction class): a coin never
    // leads into something (C11's risks).
    f32 clearance = 0.7f; // seconds
    // A low line reaches this far before and after what it passes under:
    // the plane's centre is under it for half its length (its box is 43 m
    // long), and the duck has begun before its nose gets there.
    f32 under_reach = 25.0f; // metres
};

// A coin of a placed block: the block's rank (World::Block::rank), the
// coin's index in it.
struct CoinRef {
    u64 block = 0;
    u16 index = 0;

    friend constexpr bool operator==(const CoinRef&, const CoinRef&) noexcept = default;
};

// Whether a capture volume (`capture`, around the plane's centre: the
// rules' rules::CoinPickup) passes over the coin at `coin` while the plane
// moves from `from` by `motion` in a step: swept, so that no coin slips
// between two steps, even at the top speed. The one test of the rules'
// pickup and of the validator (check_coins).
[[nodiscard]] bool captures(const Box& capture, Vec3d from, Vec3 motion, Vec3d coin) noexcept;

} // namespace g2t::world
