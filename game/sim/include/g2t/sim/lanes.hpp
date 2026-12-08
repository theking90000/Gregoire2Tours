#pragma once

#include <g2t/core/types.hpp>

namespace g2t::sim {

// The flight grid around the plane, in metres: 3 lanes across, and the
// heights the plane flies at (C05: it rides over the surface under it, a
// street, a ramp or a roof, jumps over it and ducks under its riding
// height). Validated by the user in C22 (2026-12-06) and C05 (2026-12-07);
// the reference is tools/assets/lanes.mjs (LANES), shown in the gallery's
// lane view. These values must stay identical to it:
// tools/assets/tests/lanes.test.mjs checks them (`just test`).
//
// The plane flies towards +z, y up: seen from behind, +x is on the left.
struct Lanes {
    // Airliner wingspan (46.4 m) give or take: wings brush the next lane's
    // edge, the three lanes stay on a phone's screen. Chosen in C05.
    f32 lane_spacing = 46.0f;
    // The plane's centre above the surface it rides on (C22's 18 m step):
    // wheels about 10 m up.
    f32 ground_height = 18.0f;
    // The upper floor: the riding height on a roof (C07: a roof is
    // upper_height - ground_height, 36 m, above the floor).
    f32 upper_height = 54.0f;
    // A jump's top, above the surface it left: over the low buildings,
    // onto the test roof from the side (raised from 24 m in C06 T5).
    f32 jump_height = 27.0f;
    // A duck's bottom, under the riding height: wheels about 4 m up.
    f32 duck_depth = 6.0f;
    // Between two obstacles of a run section, along z (C06 T5: the demo's
    // pace, chosen at the playtest; the world's own comes with C07, C09).
    f32 obstacle_spacing = 110.0f;
};

inline constexpr Lanes kLanes{};

inline constexpr i32 kLaneCount = 3;

// Centre x of lane `lane`: 0 left, 1 middle, 2 right, seen from behind.
[[nodiscard]] constexpr f32 lane_x(i32 lane, const Lanes& lanes = kLanes) noexcept {
    return static_cast<f32>(1 - lane) * lanes.lane_spacing;
}

} // namespace g2t::sim
