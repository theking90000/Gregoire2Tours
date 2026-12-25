/** An exhaust casing in a refit dock. Its broad stack and black outlet
 * stand above even the high route. No arrow: leave this lane. */
import { box, cylinder, merge, repeat } from "../modeling/index.mjs";
import { fromFloor } from "../cimes.mjs";

export const DEFAULTS = {
  width: 36.88,
  depth: 36.88,
  height: 164.3, // above the quay
  paint: "port.ship",
};

export function build(params) {
  const { width, depth, height, paint } = { ...DEFAULTS, ...params };
  const base = fromFloor(0), cap = fromFloor(height) - 6;
  const radius = Math.min(width, depth) / 4;
  return merge(
    box({ size: [width, base + 14, depth], color: "port.navy" }),
    box({ size: [width - 1, height - 31, depth - 1], at: [0, base + 14, 0], color: paint }),
    box({ size: [width, 12, depth], at: [0, cap - 11, 0], color: "port.steel" }),
    // White band and grille, mirrored along the exhaust tower.
    [22, 56].map((y) => box({ size: [width, 8, depth], at: [0, base + y, 0], color: "trim" })),
    repeat(4, (i) => box({ size: [width * 0.64, 2, depth], at: [0, base + 36 + i * 4, 0], color: "port.steel" })),
    [-1, 1].map((s) => cylinder({ radius, height: 5, at: [s * width * 0.24, cap + 1, 0], color: "port.roof", top: "port.steel" })),
    [-1, 1].map((s) => box({ size: [2, 2, 2], at: [s * (width / 2 - 1.5), cap + 1, depth / 2 - 2], color: "beacon" })),
  );
}
