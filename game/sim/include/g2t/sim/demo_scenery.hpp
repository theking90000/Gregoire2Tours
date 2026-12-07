#pragma once

#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>
#include <g2t/sim/lanes.hpp>

#include <array>
#include <cmath>
#include <span>

namespace g2t::sim {

// Provisional (C01, decision 9): the repeating scenery of the demo scene,
// until the world is generated (C07).

// What the demo scene places; the view picks the model of each.
enum class DemoKind : u8 {
    BuildingLow,
    BuildingMid,
    BuildingTall,
    Crane,
    Antenna,
    Balloon,
    Tree,
    WaterTower,
    Sign,
};

struct DemoObject {
    DemoKind kind    = DemoKind::Tree;
    u8       variant = 0; // the view wraps it to the model's variant count
    Vec3d    position;    // base of the object, on the ground (or in the air)
    f32      yaw = 0.0f;  // around y, radians
};

// The demo's scenery is cut into blocks along z, each laid out by a simple,
// repeating, deterministic pattern (no generation: that is C07): buildings
// and trees on both sides of the grid, an obstacle in a cell every
// lanes.obstacle_spacing metres.
inline constexpr f64   kDemoBlockLength    = 30.0;
inline constexpr usize kMaxObjectsPerBlock = 16;

// Fills `out` with block `index`'s objects (z from index × length to the
// next block) and returns how many. `lanes` places the obstacles in the
// cells and the streets beside the grid.
usize demo_block(i64 index, std::span<DemoObject, kMaxObjectsPerBlock> out,
                 const Lanes& lanes = kLanes) noexcept;

// Calls `visit(const DemoObject&)` for every object of the blocks between
// `from` and `to` (z, metres). Never allocates.
template <typename Visit>
void for_each_demo_object(f64 from, f64 to, const Visit& visit, const Lanes& lanes = kLanes) {
    std::array<DemoObject, kMaxObjectsPerBlock> block{};
    const auto first = static_cast<i64>(std::floor(from / kDemoBlockLength));
    const auto last  = static_cast<i64>(std::floor(to / kDemoBlockLength));
    for (i64 index = first; index <= last; ++index) {
        const usize count = demo_block(index, block, lanes);
        for (usize i = 0; i < count; ++i) {
            visit(block[i]);
        }
    }
}

} // namespace g2t::sim
