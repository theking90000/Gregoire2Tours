/**
 * The flight grid around the plane: 3 lanes × 3 altitudes (low, cruise,
 * high), in metres. Proposed in C22 T4b, tuned by eye in the gallery's lane
 * view (`just gallery`, /lanes.html) and VALIDATED by the user on
 * 2026-12-06: the reference of C05 (flying) and C08 (obstacles), which will
 * carry them over to the game.
 *
 * - Lanes are centred on x = +laneSpacing, 0, -laneSpacing (left, middle,
 *   right seen from behind; the middle one on the world's axis); a lane
 *   spans laneSpacing.
 * - Altitudes are heights of the plane's centre above the ground: low,
 *   low + altitudeSpacing, low + 2 × altitudeSpacing; an altitude spans
 *   altitudeSpacing.
 * - Obstacles of a run section come every obstacleSpacing metres along z.
 *
 * The game has a copy in game/sim/include/g2t/sim/lanes.hpp (C01): change
 * both together, tests/lanes.test.mjs fails when they differ.
 */
export const LANES = {
  // Airliner wingspan 46.4 m plus about 10 m: wings never reach the next
  // lane's cells, and every building (≤ 33 m wide) fits in one lane.
  laneSpacing: 56,
  // Airliner height 15.5 m (tail fin) plus a small margin; kept tight so that
  // the three altitudes stay under the mid-rise roofs (44 to 55 m): an office
  // block then blocks its whole lane, as C08 wants.
  altitudeSpacing: 18,
  // Plane centre 14 m above the ground at the low altitude: wheels about
  // 6 m up, low buildings (17 to 22 m) still in the way.
  lowAltitude: 14,
  // About two seconds at airliner approach speed (~70 m/s) between two
  // obstacles: time to read and swipe on a phone.
  obstacleSpacing: 150,
};

/** Ranges of the lane view's sliders: [min, max, step]. */
export const LANE_RANGES = {
  laneSpacing: [30, 100, 1],
  altitudeSpacing: [8, 40, 1],
  lowAltitude: [4, 60, 1],
  obstacleSpacing: [60, 400, 10],
};

/**
 * Centre x of lane i (0 left, 1 middle, 2 right, seen from behind the plane,
 * which flies towards +z: y up and z ahead put +x on the left).
 */
export const laneX = (lanes, i) => (1 - i) * lanes.laneSpacing;

/** Height of altitude j (0 low, 1 cruise, 2 high). */
export const altitudeY = (lanes, j) => lanes.lowAltitude + j * lanes.altitudeSpacing;
