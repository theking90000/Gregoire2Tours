/** A striped beacon or a racing yacht blocks a lane at every altitude.
 * The submerged plinth preserves the four shared collision footprints. */
import { box, cylinder, merge, prism, repeat } from "../modeling/index.mjs";
import { CIMES } from "../cimes.mjs";
import { sandstone } from "./canyon-pillar.mjs";

export const DEFAULTS = { width: 36.88, depth: 36.88, height: 141, sail: false, stripe: "coast.red" };

export function lighthouse(stripe, coarse) {
  const ring = (y, height, radius, radiusTop, color) =>
    cylinder({ radius, radiusTop, height, at: [0, y, 0], color, sides: coarse ? 4 : 12, bottom: color });
  return merge(
    sandstone(36, 32, [[0, 1, 0, "coast.slate"], [9, 0.88, 0, "coast.chalk"], [14, 0.79, 0]], "coast.grass"),
    repeat(5, (i) => ring(14 + i * 19, 19, 14 - i, 13 - i, i % 2 ? stripe : "trim")),
    !coarse && repeat(4, (i) => box({ size: [3, 6, 27 - 2 * i], at: [0, 20 + i * 19, 0], color: "port.navy" })),
    ring(109, 5, 10, 14, "port.navy"), ring(114, 13, 9, 9, "flame.light"),
    !coarse && repeat(8, (i) => box({ size: [1.4, 13, 1.4], at: [0, 114, 9], color: "port.navy" })
      .rotateY(i * Math.PI / 4)),
    ring(127, 10, 13, 1, stripe), ring(137, 4, 1, 1, "port.navy"),
  );
}

export function yacht(stripe) {
  return merge(
    box({ size: [30, 12, 27], topScale: 1.13, color: stripe, top: "trim" }),
    box({ size: [33.8, 2, 30], at: [0, 8, 0], color: "port.navy" }),
    box({ size: [2, 129, 2], at: [0, 12, 0], color: "port.navy" }),
    prism([[-17, 16], [-2, 16], [-2, 132]], { length: 3, color: "trim" }),
    prism([[2, 16], [17, 16], [2, 108]], { length: 3, color: stripe }),
    prism([[1, 135], [14, 138], [1, 141]], { length: 1, color: stripe }),
  );
}

function tower(params, coarse) {
  const { width, depth, height, sail, stripe } = { ...DEFAULTS, ...params };
  return merge(
    box({ size: [width, CIMES.cut, depth], color: "coast.slate", top: false }),
    (sail ? yacht(stripe) : lighthouse(stripe, coarse)).scale([1, height / 141, 1]).translate([0, CIMES.cut, 0]),
  );
}

export const build = (params) => tower(params, false);
export const silhouette = (params) => tower(params, true);
