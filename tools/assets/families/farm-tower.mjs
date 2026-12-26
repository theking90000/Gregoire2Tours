/** The four tower footprints. The turbine's swept disc is above even
 * the high route. Its mast and its concrete base block one lane. */
import { box, cylinder, merge, repeat } from "../modeling/index.mjs";
import { CIMES } from "../cimes.mjs";
import { lattice } from "./farm-line.mjs";
import { mast } from "./farm-turbine.mjs";

export const DEFAULTS = { kind: "silo", width: 36.88, depth: 36.88, height: 164.3 };
const baseHeight = 6;

function grainSilo(width, height, paint) {
  const radius = width / 2;
  return merge(
    cylinder({ radius, height: height - 12, sides: 12, color: paint }),
    cylinder({ radius, height: 12, radiusTop: 1.5, sides: 12, at: [0, height - 12, 0], color: "trim" }),
    repeat(7, (i) => cylinder({ radius: radius + 0.4, height: i < 2 ? 5 : 2, sides: 12,
      at: [0, (i + 1) * (height - 15) / 8, 0], color: i < 2 ? "trim" : "metal" })),
    [-1, 1].map((s) => box({ size: [1, height - 12 - baseHeight, 2],
      at: [s * 2.8, baseHeight, -radius + 1], color: "farm.wire" })),
    repeat(16, (i) => box({ size: [6, 0.8, 1.5], at: [0, baseHeight + 1 + i * 4, -radius + 0.81], color: "farm.wire" })),
  );
}

function parts(params, coarse) {
  const { kind, width, depth, height } = { ...DEFAULTS, ...params };
  const concrete = box({ size: [width, CIMES.cut + baseHeight, depth], color: "metal" });
  const footing = merge(
    box({ size: [width - 1, 21, depth - 1], color: "farm.signal" }),
    box({ size: [width, 5, depth], at: [0, 12, 0], color: "trim" }),
  );
  const turbine = kind === "turbine";
  const pylon = kind === "pylon";
  const paint = kind === "red" ? "farm.barn" : "farm.window";
  const body = turbine ? mast(height - 5.5, 12)
    : coarse ? box({ size: [width - 1, height, depth - 1], topScale: pylon ? 0.47 : 1, color: paint })
    : pylon ? merge(
      lattice(width - 6, depth - 6, height - 6, 10, paint),
      repeat(3, (i) => box({ size: [width, 5, 12], at: [0, height - 5 - i * 22, 0], color: "farm.signal" })),
    ) : grainSilo(width, height, paint);
  return merge(concrete, merge(body, (turbine || pylon) && footing).translate([0, CIMES.cut, 0]));
}

export const build = (params) => parts(params, false);
export const silhouette = (params) => parts(params, true);
