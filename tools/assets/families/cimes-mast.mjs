/**
 * cimes-mast — the mast to jump over in the world of peaks (C07, `A`): the
 * lattice radio mast of obstacle-antenna, red and white, its top
 * CIMES.mastTop metres above the surface it stands on.
 *
 * - On the floor (`host: true`): it stands on the roof of a lower tower
 *   whose top is `hostTop` metres under the floor; the tower rises from the
 *   cut like every tower of the peaks (cimes-tower), so the model's y = 0
 *   is the cut.
 * - On a roof (`host: false`): the mast alone, its base on the roof.
 *
 * Metres, base centred at the origin.
 */
import { merge } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { build as antenna } from "./obstacle-antenna.mjs";
import { build as tower } from "./cimes-tower.mjs";

export const DEFAULTS = {
  host: true,
  hostTop: -12, // the host tower's roof, under the floor
  hostWidth: 26,
  side: 3.4, // width of a lattice face
  bands: 5,
  guyLevels: 2,
  dishes: 2,
  facade: "cimes.slate",
};

// obstacle-antenna's mast ends with a platform, a spike and a light this
// much over its lattice.
const SPIKE = 6;

/** The mast for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  const base = p.host
    ? tower({ top: p.hostTop, width: p.hostWidth, depth: p.hostWidth, setbacks: [], crown: "flat", facade: p.facade, fins: 1 })
    : null;
  const foot = base ? base.bounds().max[1] : 0;
  const top = p.host ? fromFloor(CIMES.mastTop) : CIMES.mastTop;
  const height = top - foot - SPIKE;
  if (!(height > 8)) throw new Error(`the mast would be ${height.toFixed(1)} m tall: raise it or lower hostTop`);
  const mast = antenna({
    height, bands: p.bands, side: p.side, guyLevels: p.guyLevels, dishes: p.dishes,
    // Anchors on the host's roof (or on the ridden roof, within its width).
    guySpread: Math.min(0.45, ((p.host ? p.hostWidth : CIMES.roofWidth) * 0.4 * Math.SQRT2) / height),
  });
  return merge(base, mast.translate([0, foot, 0]));
}
