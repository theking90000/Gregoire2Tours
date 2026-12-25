/** Rideable timber barns. Keep the common slope and its amber chevrons. */
import { box, merge, repeat } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { barnDoors } from "./farm-estate.mjs";
import { bales } from "./farm-hay.mjs";
import { ramp } from "./port-deck.mjs";

export const DEFAULTS = { kind: "barn", level: CIMES.roof, length: 60.8, paint: "farm.barn" };

function parts(params, coarse) {
  const p = { ...DEFAULTS, ...params };
  const slope = p.kind === "ramp";
  const width = CIMES.roofWidth;
  const length = slope ? CIMES.rampLength : p.length;
  const base = box({ size: [width, CIMES.cut, length], color: "farm.earth", top: false });
  if (slope) return merge(
    base, ramp(p.paint, coarse, "farm.wood"),
    !coarse && repeat(5, (i) => bales(width + 0.6, (i + 1) * 7.1, 27, i + 1)
      .translate([0, CIMES.cut, -45 + i * 30])),
  );
  const top = fromFloor(p.level);
  const wall = box({ size: [width, p.level - 1, length], at: [0, CIMES.cut, 0], color: p.paint });
  const step = p.kind === "step";
  const barn = merge(
    base,
    step && !coarse ? bales(width, p.level - 1, length, Math.round(p.level / CIMES.steps[0])).translate([0, CIMES.cut, 0]) : wall,
    !step && !coarse && [
      barnDoors(26, 22, length).translate([0, CIMES.cut, 0]),
      box({ size: [8, 9, length + 0.5], at: [0, top - 16, 0], color: "farm.window" }),
      repeat(4, (i) => box({ size: [width + 0.36, 7, 7],
        at: [0, top - 14, length * (i - 1.5) / 4], color: "farm.window" })),
      [-1, 1].map((s) => box({ size: [1.4, p.level - 1, length + 0.3],
        at: [s * 19, CIMES.cut, 0], color: "trim" })),
    ],
    box({ size: [width + 0.8, 1, length], at: [0, top - 1, 0], color: "trim", top: "cimes.ride" }),
    [-1, 1].map((s) => box({ size: [2, 0.18, length], at: [s * 19, top, 0], color: "obstacle.amber" })),
  );
  // Trim the ties and cross-braces to the pitch used when stretching the roof.
  return barn.scale([1, 1, length / (2 * barn.bounds().max[2])]);
}

export const build = (params) => parts(params, false);
export const silhouette = (params) => parts(params, true);
