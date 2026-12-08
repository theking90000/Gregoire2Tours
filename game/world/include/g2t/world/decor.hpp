#pragma once

#include <g2t/core/asset_id.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>
#include <g2t/sim/collision.hpp>
#include <g2t/world/world.hpp>

#include <array>
#include <cmath>
#include <span>

namespace g2t::world {

// The decor of the world of peaks (C07, decision 9, B6): the city of lower
// towers under the grid and the forest of towers beside it, with a few
// skyscrapers taller than the flight. Never given to the simulation (no
// collisions), never stored: every tower follows from the world's seed and
// its block (a stretch of `block_length` metres along z), like the
// gallery's (tools/gallery/peaks.js). Under a lane, a decor tower stands
// only where the world has nothing standing (no tower, mast, long
// building), and not everywhere: some void under the plane.
//
//     world::DecorSettings decor{.decor_variants = 6, .skyline_variants = 3};
//     world::for_each_decor_tower(world, from, to, decor, [&](const world::DecorTower& t) {
//         draw(t.model, t.variant, t.position, t.turn);
//     });

namespace models {
inline constexpr AssetId kDecor   = asset_id("tower.decor");   // tops under the floor
inline constexpr AssetId kSkyline = asset_id("tower.skyline"); // taller than the flight
} // namespace models

struct DecorTower {
    AssetId          model;
    u32              variant = 0;
    Vec3d            position; // the model's base, at the cut in the height fog
    sim::QuarterTurn turn = sim::QuarterTurn::None;
};

// Everything that shapes the decor, in data (C16 will tune it per biome).
struct DecorSettings {
    f64 block_length = 60.0;
    // Under the grid: the share of free lanes left empty (the void under
    // the plane), and how far a tower strays from its lane's axis.
    f32 void_under   = 0.3f;
    f32 under_jitter = 6.0f;
    // Beside the grid, on each side: columns of towers from `first_column`
    // metres past the grid's edge, `column_spacing` apart, some missing
    // (`gap`: a gap in the city); in the two nearest columns `tall_near` of
    // them are skyline towers, `tall_far` further out.
    u32 columns        = 7; // at most kMaxDecorColumns
    f32 first_column   = 32.0f;
    f32 column_spacing = 58.0f;
    f32 side_jitter    = 12.0f;
    f32 depth_jitter   = 16.0f;
    f32 gap            = 0.15f;
    f32 tall_near      = 0.07f;
    f32 tall_far       = 0.25f;
    // The models' variants (from the catalog).
    u32 decor_variants   = 1;
    u32 skyline_variants = 1;
};

// The most towers of one block: under the three lanes and the columns on
// both sides.
inline constexpr usize kMaxDecorColumns = 8;
inline constexpr usize kMaxDecorPerBlock =
    static_cast<usize>(sim::kLaneCount) + (2 * kMaxDecorColumns);

// The lanes (a bit each) where the world has something standing between
// `from` and `to` (z): a tower, a mast on the floor (it rises from its own
// low tower), a long building (its roof, ramp or steps).
[[nodiscard]] u8 standing_lanes(const World& world, f64 from, f64 to) noexcept;

// The decor towers of block `block` (z from block × block_length), into
// `out`; returns how many.
usize decor_block(const World& world, i64 block, const DecorSettings& settings,
                  std::span<DecorTower, kMaxDecorPerBlock> out) noexcept;

// Every decor tower of the blocks between `from` and `to` (z). Never
// allocates.
template <typename Visit>
void for_each_decor_tower(const World& world, f64 from, f64 to, const DecorSettings& settings,
                          const Visit& visit) {
    std::array<DecorTower, kMaxDecorPerBlock> towers{};
    const auto first = static_cast<i64>(std::floor(from / settings.block_length));
    const auto last  = static_cast<i64>(std::floor(to / settings.block_length));
    for (i64 block = first; block <= last; ++block) {
        const usize count = decor_block(world, block, settings, towers);
        for (usize i = 0; i < count; ++i) {
            visit(towers.at(i));
        }
    }
}

} // namespace g2t::world
