#include <g2t/core/math/scalar.hpp>
#include <g2t/sim/demo_scenery.hpp>

#include <array>
#include <optional>

namespace g2t::sim {

namespace {

// A well-mixed 64-bit hash (splitmix64): the "random" choices of the
// pattern, identical on every run and every platform.
[[nodiscard]] constexpr u64 mix(u64 x) noexcept {
    x += 0x9E37'79B9'7F4A'7C15ull;
    x = (x ^ (x >> 30u)) * 0xBF58'476D'1CE4'E5B9ull;
    x = (x ^ (x >> 27u)) * 0x94D0'49BB'1331'11EBull;
    return x ^ (x >> 31u);
}

// A number in [0, count) for a block and a purpose.
[[nodiscard]] constexpr u32 pick(i64 block, u64 salt, u32 count) noexcept {
    return static_cast<u32>(mix(static_cast<u64>(block) * 0x1'0000'0001ull + salt) % count);
}

// In [0, 1).
[[nodiscard]] constexpr f32 unit(i64 block, u64 salt) noexcept {
    return static_cast<f32>(pick(block, salt, 1024)) / 1024.0f;
}

// Edge of the grid: the outer lanes' outer side, plus a margin.
[[nodiscard]] constexpr f64 street_edge(const Lanes& lanes) noexcept {
    return (1.5 * static_cast<f64>(lanes.lane_spacing)) + 10.0;
}

} // namespace

f32 DemoRamp::surface(f64 z) const noexcept {
    if (z < start || z >= end) {
        return 0.0f;
    }
    if (z >= roof_start) {
        return height;
    }
    return height * static_cast<f32>((z - start) / (roof_start - start));
}

DemoRamp demo_ramp(i64 index) noexcept {
    const f64 start = (static_cast<f64>(index) * kDemoRampPeriod) + kDemoRampOffset;
    return {
        .lane       = static_cast<i32>(pick(index, 300, kLaneCount)),
        .start      = start,
        .roof_start = start + kDemoRampLength,
        .end        = start + kDemoRampLength + kDemoRoofLength,
        .height     = kDemoRoofHeight,
    };
}

f32 DemoGround::surface(i32 lane, f64 z) const noexcept {
    const DemoRamp ramp = demo_ramp(static_cast<i64>(std::floor(z / kDemoRampPeriod)));
    return ramp.lane == lane ? ramp.surface(z) : 0.0f;
}

namespace {

// On the test ramp of lane `lane`, or just before or after it.
[[nodiscard]] bool near_test_ramp(i32 lane, f64 z) noexcept {
    const DemoRamp ramp = demo_ramp(static_cast<i64>(std::floor(z / kDemoRampPeriod)));
    return ramp.lane == lane && z > ramp.start - 60.0 && z < ramp.end + 60.0;
}

} // namespace

namespace {

// The obstacle of row `row`, at `z` (C06, decision 8), given to
// `add(kind, variant, position, yaw, id)`.
template <typename Add>
void add_row_obstacle(i64 row, f64 z, const Lanes& lanes, const Add& add) {
    const i32 lane = static_cast<i32>(pick(row, 200, kLaneCount));
    if (near_test_ramp(lane, z)) {
        return; // the ramp is the obstacle there
    }
    const ObstacleId id{static_cast<u32>(row)};
    const f64        x = lane_x(lane, lanes);
    switch (pick(row, 201, 6)) {
    case 0: // an office block: closes the whole lane
        add(DemoKind::BuildingMid, pick(row, 202, 2), Vec3d{x, 0.0, z}, 0.0f, id);
        break;
    case 1: add(DemoKind::Antenna, 0, Vec3d{x, 0.0, z}, 0.0f, id); break;
    case 2: // a low building: to jump over
        add(DemoKind::BuildingLow, pick(row, 202, 2), Vec3d{x, 0.0, z}, 0.0f, id);
        break;
    case 3: // a balloon to duck under
        add(DemoKind::Balloon, pick(row, 204, 2), Vec3d{x, kDemoDuckBalloonBase, z}, 0.0f, id);
        break;
    case 4: // a balloon around the riding height: jump over it or go round
        add(DemoKind::Balloon, pick(row, 204, 2), Vec3d{x, lanes.ground_height - 8.0, z}, 0.0f, id);
        break;
    default: {
        // A crane beside the grid, its jib over the outer lane: as in the
        // gallery's lane view, the mast 6 m outside the grid (it stands
        // 13.6 m from the model's centre, on the side of its counter-jib).
        // Turned so that the jib points inwards.
        constexpr f64 kMastOffset = 13.637;
        const f64     side        = lane == 0 ? 1.0 : -1.0; // the nearer street
        const f64     grid_edge   = 1.5 * static_cast<f64>(lanes.lane_spacing);
        add(DemoKind::Crane, 0, Vec3d{side * (grid_edge + 6.0 - kMastOffset), 0.0, z},
            side > 0.0 ? kPi : 0.0f, id);
        break;
    }
    }
}

} // namespace

usize demo_block(i64 index, std::span<DemoObject, kMaxObjectsPerBlock> out,
                 const Lanes& lanes) noexcept {
    usize      count = 0;
    const auto add   = [&](DemoKind kind, u32 variant, Vec3d position, f32 yaw,
                           ObstacleId obstacle = {}) {
        if (count < out.size()) {
            out[count++] = {
                .kind     = kind,
                .variant  = static_cast<u8>(variant),
                .position = position,
                .yaw      = yaw,
                .obstacle = obstacle,
            };
        }
    };
    const f64 z    = static_cast<f64>(index) * kDemoBlockLength;
    const f64 edge = street_edge(lanes);

    for (const f64 side : {1.0, -1.0}) { // +x is the left side
        const u64 salt = side > 0.0 ? 0 : 100;
        // A street of low and mid-rise buildings, facing the grid...
        const DemoKind front =
            pick(index, salt + 1, 3) == 0 ? DemoKind::BuildingMid : DemoKind::BuildingLow;
        const f32 facing = side > 0.0 ? -kPi / 2.0f : kPi / 2.0f;
        add(front, pick(index, salt + 2, 2), {side * (edge + 22.0), 0.0, z + 15.0}, facing);
        // ...taller ones behind them, one block in two...
        if (pick(index, salt + 3, 2) == 0) {
            const DemoKind back =
                pick(index, salt + 4, 3) == 0 ? DemoKind::BuildingTall : DemoKind::BuildingMid;
            add(back, pick(index, salt + 5, 2), {side * (edge + 70.0), 0.0, z + 10.0}, facing);
        }
        // ...trees along the pavement...
        for (u64 t = 0; t < 3; ++t) {
            const f64 along =
                4.0 + (10.0 * static_cast<f64>(t)) + (4.0 * unit(index, salt + 10 + t));
            add(DemoKind::Tree, pick(index, salt + 20 + t, 2),
                {side * (edge + 2.0), 0.0, z + along}, kTau * unit(index, salt + 30 + t));
        }
        // ...and now and then a sign or a water tower.
        const u32 extra = pick(index, salt + 6, 8);
        if (extra == 0) {
            add(DemoKind::WaterTower, 0, {side * (edge + 45.0), 0.0, z + 5.0}, 0.0f);
        } else if (extra == 1) {
            add(DemoKind::Sign, 0, {side * (edge - 2.0), 0.0, z + 25.0}, facing);
        }
    }

    // An obstacle every obstacle_spacing metres (C06, decision 8).
    const auto spacing = static_cast<f64>(lanes.obstacle_spacing);
    const f64  next    = std::ceil(z / spacing) * spacing;
    if (next < z + kDemoBlockLength && next > 0.0) {
        add_row_obstacle(static_cast<i64>(next / spacing), next, lanes, add);
    }
    return count;
}

AssetId demo_model(DemoKind kind) noexcept {
    switch (kind) {
    case DemoKind::BuildingLow: return asset_id("building.low");
    case DemoKind::BuildingMid: return asset_id("building.mid");
    case DemoKind::BuildingTall: return asset_id("building.tall");
    case DemoKind::Crane: return asset_id("obstacle.crane");
    case DemoKind::Antenna: return asset_id("obstacle.antenna");
    case DemoKind::Balloon: return asset_id("obstacle.balloon");
    case DemoKind::Tree: return asset_id("scenery.tree");
    case DemoKind::WaterTower: return asset_id("scenery.water-tower");
    case DemoKind::Sign: return asset_id("scenery.sign");
    }
    return {};
}

usize DemoObstacles::gather(f64 from, f64 to, Seconds /*time*/,
                            std::span<Obstacle> out) const noexcept {
    // The widest obstacle reaches this far along z from its base.
    constexpr f64 kReach = 30.0;
    usize         count  = 0;
    for_each_demo_object(
        from - kReach, to + kReach,
        [&](const DemoObject& object) {
            if (!object.obstacle.is_valid() || count == out.size()) {
                return;
            }
            const std::optional<ShapeId> shape =
                shapes_->find(demo_model(object.kind), object.variant);
            if (!shape) {
                return;
            }
            const QuarterTurn turn = quarter_turn(object.yaw);
            const Box  bounds = quarter_turned(shapes_->bounds(*shape), static_cast<u32>(turn));
            const auto x      = static_cast<f32>(object.position.x);
            out[count++]      = {
                .id       = object.obstacle,
                .shape    = *shape,
                .position = object.position,
                .turn     = turn,
                .velocity = {},
                .epoch    = 0.0,
                .lanes    = lane_mask(x + bounds.min.x, x + bounds.max.x, lanes_),
            };
        },
        lanes_);
    return count;
}

} // namespace g2t::sim
