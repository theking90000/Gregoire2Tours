/** Seabirds fly in formation above the common moving dodge marker.
 * Keep the same longitudinal centre as the airborne loads. */
import { beam, box, merge } from "../modeling/index.mjs";
import { marker } from "./farm-line.mjs";
export { collision } from "./farm-aerostat.mjs";

export const DEFAULTS = { low: false, bank: 1 };

function gull(bank, coarse) {
  return merge(
    box({ size: [2.4, 2.4, 8], color: "trim", bottom: coarse ? false : "trim" }),
    !coarse && box({ size: [1.5, 1, 2], at: [0, 1, 5], color: "obstacle.amber" }),
    [-1, 1].map((s) => {
      const elbow = [6 * s, 5 + bank * s, 0];
      return [
        beam([0, 1, 0], elbow, { width: 2, depth: 3, color: "trim" }),
        beam(elbow, [11 * s, 3 + bank * s, -1], { width: 1.6, depth: 2, color: "trim" }),
      ];
    }),
  );
}

function flock(params, coarse) {
  const { low, bank } = { ...DEFAULTS, ...params };
  const [width, height, depth] = low ? [30, 9.2, 4] : [24, 13.2, 9];
  return merge(
    marker(0, 0, width, height, depth, low, coarse),
    gull(bank, coarse).translate([0, height + 8.5, coarse ? 5 : 3]),
    [-1, 1].map((s) => gull(0, coarse).scale(0.63).translate([s * 11, height + 4, -6])),
    gull(0, coarse).scale(0.55).translate([0, height + 12, -12.5]),
  );
}

export const build = (params) => flock(params, false);
export const silhouette = (params) => flock(params, true);
