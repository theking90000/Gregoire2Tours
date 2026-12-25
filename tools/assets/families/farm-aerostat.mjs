/** The existing moving obstacle's basket and cabin elevations, with a
 * fabric envelope instead of a fuselage. Local +z faces the player. */
import { beam, box, merge } from "../modeling/index.mjs";
import { marker } from "./farm-line.mjs";
import { envelope } from "./farm-balloon.mjs";
import { collision as volumes } from "./helicopter.mjs";

export const DEFAULTS = { low: false, stripe: "farm.barn" };

function parts(params, coarse) {
  const { low, stripe } = { ...DEFAULTS, ...params };
  const [width, height, depth] = low ? [30, 9.2, 4] : [24, 13.2, 9];
  const base = height + 3.5;
  return merge(
    marker(0, 0, width, height, depth, low, coarse),
    envelope(stripe, coarse).scale([0.58, 0.39, 17 / 30]).translate([0, base, 0.5]),
    box({ size: [5, 1, 4], at: [0, base, 0], color: "farm.wire", bottom: "farm.wire" }),
    [-1, 1].map((s) => beam([s * (width / 2 - 2), height, 0], [s * 2, base, 0],
      { width: 0.75, color: "farm.wire" })),
    // Tail pennant. It keeps the longitudinal anchor shared with the
    // other flying loads, whose centre is offset 2.85 m from the basket.
    box({ size: [1.4, 0.6, 8.7], at: [0, base + 6, -10.35], color: stripe, bottom: stripe }),
  );
}

export const build = (params) => parts(params, false);
export const silhouette = (params) => parts(params, true);
export const collision = ({ low } = DEFAULTS) => volumes({ load: low ? "panel" : "module" });
