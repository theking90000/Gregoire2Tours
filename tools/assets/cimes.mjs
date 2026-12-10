/**
 * The heights of the world of peaks (« les cimes », C07): the first world,
 * flown over the roofs of a city of skyscrapers. See
 * docs/chantiers/C07-monde.md, « Conception » (A1, B8).
 *
 * The plane flies over an invisible floor (y = 0 for the simulation); every
 * tower stops `cut` metres under it, in the height fog: a model's base (its
 * y = 0) is that cut, and the world places it at y = -cut. So a tower whose
 * top is `top` metres above the floor is `cut + top` metres tall.
 *
 * The world module (game/world, C07 T3) will take the same values; until
 * then this file is their reference for the models and the gallery.
 */
import { LANES } from "./lanes.mjs";

const WATER_TANK_TOP = 22;

export const CIMES = {
  // Where the towers stop, under the floor: the height fog is opaque there.
  cut: 260,
  // A roof the plane rides on: the upper floor of C05 (62 - 18 = 44 m),
  // over a jump from the floor, under a jump from a mast (C07 T7b).
  roof: LANES.upperHeight - LANES.groundHeight,
  // The steps of a stair to a roof: a quarter, a half and three quarters
  // of it (11 m each: the plane rides up 12 m at most, C05).
  steps: [11, 22, 33],
  // The ramp at the front of a long building, from the floor to the roof.
  rampLength: 180,
  // A long building's width: a lane (46 m) less a gap between neighbours.
  roofWidth: 40,
  // Window bands and fins are drawn from this far under the floor up (or
  // the top `detailDepth` metres of a tower that stops lower): the fog
  // hides the rest.
  detailFrom: -80,
  detailDepth: 60,
  // Objects that stand or hover above a surface (the floor or a roof):
  // tops and bottoms, in metres above it (A2).
  mastTop: 25, // A: to jump over
  waterTankTop: WATER_TANK_TOP, // W: to jump over
  duckBottom: 14.5, // H, G: to duck under (the plane ducked tops at 11.4 m);
  // H's helicopter, over its hanging module, tops a jump: about +43 m (C07 T6)
  loadBottom: 2, // h: a helicopter's load, to jump over
  // J (C08 T4): a high crane's jib, ridden under without a move, never
  // jumped. Its underside clears the riding plane's tail fin (its top about
  // 25.8 m up; the plane's box tops at 17.4 m) by some 4 m, and a jump's
  // box reaches it 0.09 s after take-off and leaves it 0.70 s after: a jump
  // before it or under it hits it. Its top is over a jump's top even from a
  // perch (a water tank, then a jump: the belly at 49 m), so it is never
  // jumped over: a deep lattice jib. Under 30 m, the fin would touch it;
  // over it, the validator finds a jump between two jibs 0.7 s apart.
  highJibBottom: 30,
  highJibTop: WATER_TANK_TOP + LANES.jumpHeight + 3,
};

/** A height above the floor, in a model's coordinates (its base is the cut). */
export const fromFloor = (y) => CIMES.cut + y;
