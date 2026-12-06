#include <g2t/core/math/scalar.hpp>
#include <g2t/sim/demo_flight.hpp>

namespace g2t::sim {

namespace {

bool step_towards(i32& cell, i32 delta, i32 count) noexcept {
    const i32 next = cell + delta;
    if (next < 0 || next >= count) {
        return false;
    }
    cell = next;
    return true;
}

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
constexpr f64 kStreetEdge = (1.5 * static_cast<f64>(kLanes.lane_spacing)) + 10.0;

} // namespace

bool DemoFlight::apply(Command command) noexcept {
    switch (command) {
    case Command::Left: return step_towards(lane, -1, kLaneCount);
    case Command::Right: return step_towards(lane, 1, kLaneCount);
    case Command::Up: return step_towards(altitude, 1, kAltitudeCount);
    case Command::Down: return step_towards(altitude, -1, kAltitudeCount);
    case Command::Pause: return false;
    }
    return false;
}

usize demo_block(i64 index, std::span<DemoObject, kMaxObjectsPerBlock> out) noexcept {
    usize      count = 0;
    const auto add   = [&](DemoKind kind, u32 variant, Vec3d position, f32 yaw) {
        if (count < out.size()) {
            out[count++] = {
                .kind     = kind,
                .variant  = static_cast<u8>(variant),
                .position = position,
                .yaw      = yaw,
            };
        }
    };
    const f64 z = static_cast<f64>(index) * kDemoBlockLength;

    for (const f64 side : {1.0, -1.0}) { // +x is the left side
        const u64 salt = side > 0.0 ? 0 : 100;
        // A street of low and mid-rise buildings, facing the grid...
        const DemoKind front =
            pick(index, salt + 1, 3) == 0 ? DemoKind::BuildingMid : DemoKind::BuildingLow;
        const f32 facing = side > 0.0 ? -kPi / 2.0f : kPi / 2.0f;
        add(front, pick(index, salt + 2, 2), {side * (kStreetEdge + 22.0), 0.0, z + 15.0}, facing);
        // ...taller ones behind them, one block in two...
        if (pick(index, salt + 3, 2) == 0) {
            const DemoKind back =
                pick(index, salt + 4, 3) == 0 ? DemoKind::BuildingTall : DemoKind::BuildingMid;
            add(back, pick(index, salt + 5, 2), {side * (kStreetEdge + 70.0), 0.0, z + 10.0},
                facing);
        }
        // ...trees along the pavement...
        for (u64 t = 0; t < 3; ++t) {
            const f64 along =
                4.0 + (10.0 * static_cast<f64>(t)) + (4.0 * unit(index, salt + 10 + t));
            add(DemoKind::Tree, pick(index, salt + 20 + t, 2),
                {side * (kStreetEdge + 2.0), 0.0, z + along}, kTau * unit(index, salt + 30 + t));
        }
        // ...and now and then a sign or a water tower.
        const u32 extra = pick(index, salt + 6, 8);
        if (extra == 0) {
            add(DemoKind::WaterTower, 0, {side * (kStreetEdge + 45.0), 0.0, z + 5.0}, 0.0f);
        } else if (extra == 1) {
            add(DemoKind::Sign, 0, {side * (kStreetEdge - 2.0), 0.0, z + 25.0}, facing);
        }
    }

    // An obstacle in one cell every obstacle_spacing metres.
    const auto spacing = static_cast<f64>(kLanes.obstacle_spacing);
    const f64  next    = std::ceil(z / spacing) * spacing;
    if (next < z + kDemoBlockLength && next > 0.0) {
        const auto row  = static_cast<i64>(next / spacing);
        const i32  lane = static_cast<i32>(pick(row, 200, kLaneCount));
        const f64  x    = lane_x(lane);
        switch (pick(row, 201, 4)) {
        case 0: // an office block: closes the whole lane
            add(DemoKind::BuildingMid, pick(row, 202, 2), {x, 0.0, next}, 0.0f);
            break;
        case 1: add(DemoKind::Crane, 0, {x, 0.0, next}, kPi / 2.0f); break;
        case 2: add(DemoKind::Antenna, 0, {x, 0.0, next}, 0.0f); break;
        default: {
            // A balloon at one of the altitudes, floating (its base under the cell's centre).
            const auto altitude = static_cast<i32>(pick(row, 203, kAltitudeCount));
            add(DemoKind::Balloon, pick(row, 204, 2), {x, altitude_y(altitude) - 8.0, next}, 0.0f);
            break;
        }
        }
    }
    return count;
}

} // namespace g2t::sim
