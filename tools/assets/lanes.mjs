/**
 * The flight grid around the plane, in metres: 3 lanes across, and the
 * heights the plane flies at. Proposed in C22 T4b (then 3 lanes × 3
 * altitudes), revised in C05 when the plane became a runner (it rides over
 * the street, ramps and roofs, jumps and ducks) and VALIDATED by the user
 * on 2026-12-07. Shown in the gallery's lane view (`just gallery`,
 * /lanes.html); the reference of C08 (obstacles).
 *
 * - Lanes are centred on x = +laneSpacing, 0, -laneSpacing (left, middle,
 *   right seen from behind; the middle one on the world's axis); a lane
 *   spans laneSpacing.
 * - Heights are of the plane's centre: groundHeight above the surface it
 *   rides on (the street, a ramp, a roof), jumpHeight more at a jump's top,
 *   duckDepth less when it ducks; upperHeight is the test upper floor (above
 *   the street), as high as a mid-rise roof.
 * - Obstacles of a run section come every obstacleSpacing metres along z.
 *
 * The game has a copy in game/sim/include/g2t/sim/lanes.hpp (C01), which the
 * flight's settings take their heights from: change both together,
 * tests/lanes.test.mjs fails when they differ.
 */
export const LANES = {
  // Airliner wingspan 46.4 m give or take: the wings brush the next lane's
  // edge, the three lanes stay on a phone held upright. Chosen in C05.
  laneSpacing: 46,
  // C22's 18 m step: wheels about 10 m up, low buildings (17 to 22 m) in the
  // way.
  groundHeight: 18,
  // Two steps up: the mid-rise roofs (44 to 55 m).
  upperHeight: 54,
  // A jump's top (45 m over the street): over the low buildings, onto the
  // test roof from the side. Raised from 24 m with the faster pace (C06 T5).
  jumpHeight: 27,
  // Ducked (12 m over the street): wheels about 4 m up.
  duckDepth: 6,
  // Between two obstacles of the demo: a little under a second at the
  // start speed (150 m/s), chosen at C06's playtest (tempo 1).
  obstacleSpacing: 110,
};

/** Ranges of the lane view's sliders: [min, max, step]. */
export const LANE_RANGES = {
  laneSpacing: [30, 100, 1],
  groundHeight: [8, 40, 1],
  upperHeight: [30, 90, 1],
  jumpHeight: [8, 50, 1],
  duckDepth: [0, 15, 1],
  obstacleSpacing: [60, 400, 10],
};

/**
 * Centre x of lane i (0 left, 1 middle, 2 right, seen from behind the plane,
 * which flies towards +z: y up and z ahead put +x on the left).
 */
export const laneX = (lanes, i) => (1 - i) * lanes.laneSpacing;

/**
 * The plane's heights over the street (its centre), from low to high:
 * ducked, riding, at a jump's top, on the upper floor.
 */
export const poses = (lanes) => [
  { name: "duck", y: lanes.groundHeight - lanes.duckDepth },
  { name: "ground", y: lanes.groundHeight },
  { name: "jump", y: lanes.groundHeight + lanes.jumpHeight },
  { name: "upper", y: lanes.upperHeight },
];
