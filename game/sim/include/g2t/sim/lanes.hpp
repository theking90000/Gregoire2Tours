#pragma once

#include <g2t/core/types.hpp>

namespace g2t::sim {

// The flight grid around the plane: 3 lanes × 3 altitudes, in metres.
// Validated by the user in C22 (2026-12-06); the reference is
// tools/assets/lanes.mjs (LANES), tuned in the gallery's lane view. These
// values must stay identical to it: tools/assets/tests/lanes.test.mjs
// checks them (`just test`).
//
// The plane flies towards +z, y up: seen from behind, +x is on the left.
struct Lanes {
    // Airliner wingspan plus about 10 m: wings never reach the next lane.
    f32 lane_spacing = 56.0f;
    // Airliner height plus a small margin, under the mid-rise roofs.
    f32 altitude_spacing = 18.0f;
    // The plane's centre above the ground at the low altitude.
    f32 low_altitude = 14.0f;
    // Between two obstacles of a run section, along z.
    f32 obstacle_spacing = 150.0f;
};

inline constexpr Lanes kLanes{};

inline constexpr i32 kLaneCount     = 3;
inline constexpr i32 kAltitudeCount = 3;

// Centre x of lane `lane`: 0 left, 1 middle, 2 right, seen from behind.
[[nodiscard]] constexpr f32 lane_x(i32 lane, const Lanes& lanes = kLanes) noexcept {
    return static_cast<f32>(1 - lane) * lanes.lane_spacing;
}

// Height of altitude `altitude`: 0 low, 1 cruise, 2 high.
[[nodiscard]] constexpr f32 altitude_y(i32 altitude, const Lanes& lanes = kLanes) noexcept {
    return lanes.low_altitude + (static_cast<f32>(altitude) * lanes.altitude_spacing);
}

} // namespace g2t::sim
