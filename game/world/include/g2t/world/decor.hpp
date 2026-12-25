#pragma once

#include <g2t/core/asset_id.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>
#include <g2t/sim/collision.hpp>
#include <g2t/world/world.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <optional>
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

struct DecorPiece {
    AssetId          model;
    u32              variant = 0;
    Vec3d            position; // the model's base
    sim::QuarterTurn turn = sim::QuarterTurn::None;
};

using DecorTower = DecorPiece;

// Forest settings for biomes without explicit layers.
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

// A layer's index is absolute from the take-off, independent of the visible
// interval, frame rate or block recycling. Draw only the intersecting rows.
template <typename Visit>
void for_each_layer(const World& world, std::span<const DecorLayer> layers, f64 from, f64 to,
                    bool departure, const Visit& visit) {
    const f64 origin = world.start_distance();
    const f64 low    = departure ? origin - to : from - origin;
    const f64 high   = departure ? origin - from : to - origin;
    const f64 base   = departure ? static_cast<f64>(world.runway().top) : 0.0;
    for (usize i = 0; i < layers.size(); ++i) {
        const auto& layer = layers[i];
        const f64   step  = layer.spacing;
        const f64   phase = layer.phase;
        const auto  first = static_cast<i64>(std::max(0.0, std::ceil((low - phase) / step)));
        const auto  stop  = static_cast<i64>(std::ceil((high - phase) / step));
        const u64   salt  = mix64(world.seed() ^ 0xC38, i);
        for (i64 n = first; n < stop; ++n) {
            Random draw(mix64(salt, static_cast<u64>(n)));
            if (draw.unit() >= layer.chance) {
                continue;
            }
            const f64 offset = phase + step * static_cast<f64>(n);
            visit(DecorPiece{
                .model    = layer.model,
                .variant  = layer.variant.value_or(draw.below(layer.variants)),
                .position = {layer.x, base + layer.y, origin + (departure ? -offset : offset)},
                .turn     = layer.turn});
        }
    }
}

// A tiled ground needs its edge only when the other side is open.
template <typename Visit>
void for_each_edge(const BiomeScene& before, const BiomeScene& after, f64 z, const Visit& visit) {
    if (before.layers.empty() == after.layers.empty()) {
        return;
    }
    const bool  entering = before.layers.empty();
    const auto& edge     = entering ? after.edge : before.edge;
    if (!edge) {
        return;
    }
    const auto turn = entering ? sim::QuarterTurn::None : sim::QuarterTurn::Half;
    for (u32 i = 0; i < edge->count; ++i) {
        const f64 x = edge->x + static_cast<f64>(i) * edge->spacing;
        visit(DecorPiece{.model = edge->model, .position = {x, edge->y, z}, .turn = turn});
    }
}

// One or both sides have tiles, aligned to take-off on nested grids.
// Every joint of the larger tile is also a joint of the smaller one.
[[nodiscard]] inline f64 ground_joint(f64 start, const Block& block,
                                      std::span<const DecorLayer> before,
                                      std::span<const DecorLayer> after) noexcept {
    const auto& ground =
        before.empty() || (!after.empty() && after.front().spacing > before.front().spacing)
            ? after.front()
            : before.front();
    const f64 step   = ground.spacing;
    const f64 origin = start + ground.phase - 0.5 * step;
    const f64 middle = std::midpoint(block.start, block.end);
    const f64 joint  = origin + step * std::round((middle - origin) / step);
    return std::clamp(joint, block.start, block.end);
}

// Follow the actual tile joint, independently of the lighting blend.
[[nodiscard]] inline std::optional<f32> water_level_at(const World& world, f64 z) noexcept {
    const auto* block = world.block_at(z);
    if (block == nullptr || z < world.start_distance()) {
        return std::nullopt;
    }
    const auto& biomes = world.settings().biomes;
    const auto& before = biomes.at(block->biome).scene;
    if (block->transition()) {
        const auto& after = biomes.at(block->next_biome).scene;
        if ((before.water_level || after.water_level) &&
            z >= ground_joint(world.start_distance(), *block, before.layers, after.layers)) {
            return after.water_level;
        }
    }
    return before.water_level;
}

// Scenery changes in space, midway through each clear crossing. It is
// already in sight ahead of the plane while the old biome is still lit.
template <typename Visit>
void for_each_scene_decor(const World& world, f64 from, f64 to, const DecorSettings& settings,
                          const Visit& visit) {
    const auto& biomes = world.settings().biomes;
    const auto  draw   = [&](usize biome, f64 begin, f64 end) {
        if (begin >= end) {
            return;
        }
        const auto& scene = biomes.at(biome).scene;
        const auto  emit  = [&](const DecorPiece& piece) { visit(piece, scene); };
        if (scene.layers.empty()) {
            for_each_decor_tower(world, begin, end, settings, emit);
            return;
        }
        if (begin < world.start_distance()) {
            for_each_layer(world, scene.departure, begin, end, true, emit);
        }
        for_each_layer(world, scene.layers, begin, end, false, emit);
    };
    usize current = 0;
    bool  first   = true;
    world.for_each_block([&](const Block& block) {
        if (first) {
            current = block.biome;
            first   = false;
        }
        if (!block.transition()) {
            return;
        }
        const auto& before = biomes.at(current).scene.layers;
        const auto& after  = biomes.at(block.next_biome).scene.layers;
        if (before.empty() && after.empty()) {
            // Keep a single continuous forest, with no repeated block.
            current = block.next_biome;
            return;
        }
        const f64 boundary = ground_joint(world.start_distance(), block, before, after);
        if (boundary >= from && boundary < to) {
            const auto& tiled = biomes.at(before.empty() ? block.next_biome : current).scene;
            for_each_edge(biomes.at(current).scene, biomes.at(block.next_biome).scene, boundary,
                          [&](const DecorPiece& piece) { visit(piece, tiled); });
        }
        // Keep the nearest tower block clear of the new surface.
        const f64 margin = settings.block_length;
        draw(current, from, std::min(before.empty() ? boundary - margin : boundary, to));
        from    = std::max(from, after.empty() ? boundary + margin : boundary);
        current = block.next_biome;
    });
    draw(current, from, to);
}

template <typename Visit>
void for_each_decor(const World& world, f64 from, f64 to, const DecorSettings& settings,
                    const Visit& visit) {
    for_each_scene_decor(world, from, to, settings,
                         [&](const DecorPiece& piece, const BiomeScene&) { visit(piece); });
}

} // namespace g2t::world
