/** A striped envelope, with a skirt and a wicker basket on four ropes. */
import { beam, box, lathe, merge } from "../modeling/index.mjs";

export const DEFAULTS = { stripe: "farm.barn" };

export function envelope(stripe, coarse = false) {
  const profile = coarse
    ? [[4, 0], [15, 17], [12, 31], [0, 36]]
    : [[4, 0], [5.2, 4], [11.8, 12], [14.7, 18], [15, 23], [13.4, 29], [9, 34], [4, 36], [0, 36]];
  return lathe(profile, { sides: coarse ? 8 : 16, rotation: 0,
    color: (i, j) => !coarse && j === 0 ? "farm.wood" : i % 2 ? stripe : "farm.straw" });
}

function balloon(params, coarse) {
  const { stripe } = { ...DEFAULTS, ...params };
  return merge(
    envelope(stripe, coarse).translate([0, 11, 0]),
    box({ size: [7, 5, 7], topScale: 1.15, color: "farm.wood", bottom: "farm.door" }),
    [-1, 1].map((s) => [-1, 1].map((t) =>
      beam([s * 3.6, 4.8, t * 3.6], [s * 2.4, 11.6, t * 2.4], { width: 0.45, color: "farm.wood" }))),
  ).scale(1.62);
}

export const build = (params) => balloon(params, false);
export const silhouette = (params) => balloon(params, true);
