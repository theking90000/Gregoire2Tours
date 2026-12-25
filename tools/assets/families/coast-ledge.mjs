/** The limestone plateau carries the same amber edges as the ramps. */
import { box, merge } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { sandstone } from "./canyon-pillar.mjs";

export const DEFAULTS = { length: 60.8 };

export function build(params) {
  const { length } = { ...DEFAULTS, ...params };
  const width = CIMES.roofWidth, top = fromFloor(CIMES.roof);
  return merge(
    box({ size: [width, CIMES.cut, length], color: "coast.slate", top: false }),
    sandstone(width, length, [[0, 1, 0, "coast.slate"], [8, 0.95, 0, "coast.chalk"],
      [29, 0.88, 0.07, "trim"], [CIMES.roof - 2, 1, 0]], false).translate([0, CIMES.cut, 0]),
    box({ size: [width + 0.8, 2, length], at: [0, top - 2, 0], color: "coast.grass", bottom: "coast.slate" }),
    [-1, 1].map((s) => box({ size: [2, 0.18, length], at: [s * 19, top, 0], color: "obstacle.amber" })),
  );
}
