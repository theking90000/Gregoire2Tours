/** Bundles of straw tied into ricks. The top remains a real foothold. */
import { box, merge, repeat } from "../modeling/index.mjs";
import { CIMES } from "../cimes.mjs";
import { marker } from "./farm-line.mjs";

export const DEFAULTS = { ground: true, width: 20, depth: 20, height: 20 };

export function bales(width, height, depth, courses) {
  const h = height / courses;
  return repeat(courses, (i) => {
    const color = i % 2 ? "farm.wheat" : "farm.straw";
    return merge(
      box({ size: [width, h, depth], at: [0, h * i, 0], color, topScale: 0.97 }),
      [-1, 1].map((s) => box({ size: [1.1, h, depth + 0.2],
        at: [s * width * 0.34, h * i, 0], color: "farm.wood" })),
    );
  });
}

function parts(params, coarse) {
  const { ground, width, depth, height } = { ...DEFAULTS, ...params };
  const y = ground ? CIMES.cut : 0;
  return merge(
    ground && box({ size: [width, y, depth], color: "farm.earth", top: false }),
    coarse ? box({ size: [width, height, depth], at: [0, y, 0], color: "farm.straw" })
      : bales(width, height, depth, 3).translate([0, y, 0]),
    marker(0, y + (height - 14) / 2, width - 1, 14, depth + 0.7, true, coarse),
  );
}
export const build = (params) => parts(params, false);
export const silhouette = (params) => parts(params, true);
export function collision(params) {
  const { ground, width, depth, height } = { ...DEFAULTS, ...params };
  const y = ground ? CIMES.cut : 0;
  return { min: [-width / 2, y, -depth / 2], max: [width / 2, y + height, depth / 2] };
}
