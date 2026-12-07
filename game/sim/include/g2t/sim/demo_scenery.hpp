#pragma once

#include <g2t/core/asset_id.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>
#include <g2t/sim/collision.hpp>
#include <g2t/sim/ground.hpp>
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

// The catalog's model of each kind.
[[nodiscard]] AssetId demo_model(DemoKind kind) noexcept;

struct DemoObject {
    DemoKind kind    = DemoKind::Tree;
    u8       variant = 0; // the view wraps it to the model's variant count
    Vec3d    position;    // base of the object, on the ground (or in the air)
    f32      yaw = 0.0f;  // around y, radians (quarter turns for an obstacle)
    // Something to dodge (C06): collides, identified by its row. The
    // streets' scenery beside the grid never does.
    ObstacleId obstacle;
};

// The demo's scenery is cut into blocks along z, each laid out by a simple,
// repeating, deterministic pattern (no generation: that is C07): buildings
// and trees on both sides of the grid, an obstacle every
// lanes.obstacle_spacing metres (C06, decision 8): a block filling a lane
// (change lanes), a low building (jump), a balloon to duck under, a balloon
// at the riding height (jump or change lanes), a crane beside the grid with
// its jib over a lane (high: only the test upper floor reaches it).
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

// The base of a balloon to duck under: above the plane's box ducked
// (its top ~11.4 m up on the street), below it riding (~17.4 m), from the
// catalog's plane box (C06). To tune with the box (T5).
inline constexpr f32 kDemoDuckBalloonBase = 14.5f;

// The demo's obstacles for the collisions (C06): the `obstacle` objects of
// the blocks, with their shapes from `shapes` (an object whose model is not
// in the table is left out). Both must outlive it.
class DemoObstacles final : public Obstacles {
public:
    explicit DemoObstacles(const ShapeTable& shapes, const Lanes& lanes = kLanes) noexcept
        : shapes_(&shapes), lanes_(lanes) {}

    [[nodiscard]] usize gather(f64 from, f64 to, Seconds time,
                               std::span<Obstacle> out) const noexcept override;

private:
    const ShapeTable* shapes_;
    Lanes             lanes_;
};

// ---------------------------------------------------------------- test ramp

// Provisional (C05, decision 29): one test ramp every kDemoRampPeriod
// metres, in a lane that changes from one to the next: a slope up from the
// street to a flat roof, then a drop. Until the world's real ramps and
// roofs (C07, C08). The plane rides on it (DemoGround), the view draws it.
struct DemoRamp {
    i32 lane       = 1;
    f64 start      = 0.0; // the foot of the slope, along z
    f64 roof_start = 0.0; // the top of the slope
    f64 end        = 0.0; // the end of the roof: a drop to the street
    f32 height     = 0.0f;

    // Height of its surface at `z` (0 off the ramp).
    [[nodiscard]] f32 surface(f64 z) const noexcept;
};

inline constexpr f64 kDemoRampPeriod = 1600.0;
inline constexpr f64 kDemoRampOffset = 700.0; // from the period's start to the foot
inline constexpr f64 kDemoRampLength = 240.0; // the slope
inline constexpr f64 kDemoRoofLength = 400.0;
// The roof's height: riding on it is the test upper floor, the mid-rise
// roofs of C22 (44 to 55 m) give or take.
inline constexpr f32 kDemoRoofHeight = kLanes.upper_height - kLanes.ground_height;

// The ramp of period `index` (z from index × kDemoRampPeriod on).
[[nodiscard]] DemoRamp demo_ramp(i64 index) noexcept;

// Calls `visit(const DemoRamp&)` for every ramp that overlaps `from` to `to`.
template <typename Visit>
void for_each_demo_ramp(f64 from, f64 to, const Visit& visit) {
    const auto first = static_cast<i64>(std::floor(from / kDemoRampPeriod)) - 1;
    const auto last  = static_cast<i64>(std::floor(to / kDemoRampPeriod));
    for (i64 index = first; index <= last; ++index) {
        const DemoRamp ramp = demo_ramp(index);
        if (ramp.end >= from && ramp.start <= to) {
            visit(ramp);
        }
    }
}

// The demo's ground: the street, and the test ramps.
class DemoGround final : public Ground {
public:
    [[nodiscard]] f32 surface(i32 lane, f64 z) const noexcept override;
};

} // namespace g2t::sim
