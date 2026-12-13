#include <g2t/core/random.hpp>
#include <g2t/sim/lanes.hpp>
#include <g2t/world/decor.hpp>

#include <algorithm>

namespace g2t::world {

namespace {

// The decor's own stream of numbers, apart from the segments' choices.
constexpr u64 kDecorSalt = 0x6465'636f'7200'0000; // "decor"

// How far along z a tower or a mast of the world stands from its row (its
// box is 31 to 38 m deep), with a margin.
constexpr f64 kStandingDepth = 45.0;

} // namespace

u8 standing_lanes(const World& world, f64 from, f64 to) noexcept {
    u8 lanes = 0;
    world.for_each_block([&](const Block& block) {
        if (block.end < from || block.start > to) {
            return;
        }
        for (usize row = 0; row < block.row_count; ++row) {
            const f64 z    = block.z(row);
            const f64 next = row + 1 < block.row_count ? block.z(row + 1) : block.end;
            for (i32 lane = 0; lane < sim::kLaneCount; ++lane) {
                const Cell& cell = block.rows.at(row).at(static_cast<usize>(lane));
                f64         end  = z;
                switch (cell.surface) {
                case Surface::Roof:
                case Surface::Ramp:
                case Surface::LowStep:
                case Surface::HighStep:
                case Surface::TopStep: end = next; break; // until the next row
                case Surface::Tower: end = z + kStandingDepth; break;
                case Surface::Floor:
                    if (cell.thing != Thing::Mast) {
                        continue;
                    }
                    end = z + kStandingDepth;
                    break;
                }
                if (end >= from && z <= to) {
                    lanes = static_cast<u8>(lanes | (1u << static_cast<u32>(lane)));
                }
            }
        }
    });
    return lanes;
}

usize decor_block(const World& world, i64 block, const DecorSettings& settings,
                  std::span<DecorTower, kMaxDecorPerBlock> out) noexcept {
    const sim::Lanes& lanes = world.flight().lanes;
    const f64         base  = -static_cast<f64>(world.heights().cut);
    const f64         start = static_cast<f64>(block) * settings.block_length;
    const f64         z     = start + (0.5 * settings.block_length);
    Random            random(mix64(world.seed() ^ kDecorSalt, static_cast<u64>(block)));
    const Runway      runway = world.runway();
    usize             count  = 0;
    // Draws first, then leaves out a tower in the runway's clearing (C13
    // T3): the other towers stay where they were.
    const auto put = [&](AssetId model, u32 variants, f64 x, f64 at, u32 turn) {
        const u32 variant = random.below(std::max(1u, variants));
        if (runway.in_clearing({x, base, at}, world.settings().runway)) {
            return;
        }
        out[count++] = {
            .model    = model,
            .variant  = variant,
            .position = {x, base, at},
            .turn     = static_cast<sim::QuarterTurn>(turn % 4),
        };
    };

    // Under the lanes where nothing of the world stands, with some void.
    const u8 standing = standing_lanes(world, start, start + settings.block_length);
    for (i32 lane = 0; lane < sim::kLaneCount; ++lane) {
        const f32 empty  = random.unit();
        const f32 jitter = random.unit() - 0.5f;
        const u32 turn   = random.below(4);
        if ((standing & (1u << static_cast<u32>(lane))) != 0 || empty < settings.void_under) {
            continue;
        }
        const f64 x = static_cast<f64>(sim::lane_x(lane, lanes) + (jitter * settings.under_jitter));
        put(models::kDecor, settings.decor_variants, x, z, turn);
    }

    // Beside the grid: the forest of towers, a few taller than the flight.
    const f32 edge    = 1.5f * lanes.lane_spacing;
    const u32 columns = std::min<u32>(settings.columns, kMaxDecorColumns);
    for (const f32 side : {-1.0f, 1.0f}) {
        for (u32 column = 0; column < columns; ++column) {
            const f32 r      = random.unit();
            const f32 across = random.unit() - 0.5f;
            const f32 along  = random.unit() - 0.5f;
            if (r < settings.gap) {
                continue; // a gap in the city
            }
            const f32  tall    = column < 2 ? settings.tall_near : settings.tall_far;
            const f32  x       = side * (edge + settings.first_column +
                                         (static_cast<f32>(column) * settings.column_spacing) +
                                         (across * settings.side_jitter));
            const bool skyline = r > 1.0f - tall;
            put(skyline ? models::kSkyline : models::kDecor,
                skyline ? settings.skyline_variants : settings.decor_variants, static_cast<f64>(x),
                z + static_cast<f64>(along * settings.depth_jitter), static_cast<u32>(r * 4.0f));
        }
    }
    return count;
}

} // namespace g2t::world
