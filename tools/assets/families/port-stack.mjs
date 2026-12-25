/** Low freight to jump or use as a foothold. Floor and rooftop versions
 * of the same cargo, with the working surface at the box's true top. */
import { box, merge } from "../modeling/index.mjs";
import { CIMES } from "../cimes.mjs";
import { container } from "./port-yard.mjs";
import { signal } from "./port-span.mjs";

export const DEFAULTS = {
  ground: true, // anchored to the cut when replacing a ground mast
  width: 20,
  depth: 20,
  height: 20,
  colors: ["oxide", "navy"],
};

function parts(params, coarse) {
  const { ground, width, depth, height, colors } = { ...DEFAULTS, ...params };
  const base = ground ? CIMES.cut : 0;
  const h = height / colors.length;
  return merge(
    ground && box({ size: [width, base, depth], color: "port.navy", top: false }),
    coarse ? box({ size: [width, height, depth], at: [0, base, 0], color: "port.ship", top: "cimes.ride" })
      : colors.map((color, i) => container([width, h, depth], color).translate([0, base + i * h, 0])),
    signal(0, base + (height - 12) / 2, depth + 0.6, 12, true, coarse),
  );
}

export const build = (params) => parts(params, false);
export const silhouette = (params) => parts(params, true);
export function collision(params) {
  const { ground, width, depth, height } = { ...DEFAULTS, ...params };
  const base = ground ? CIMES.cut : 0;
  return { min: [-width / 2, base, -depth / 2], max: [width / 2, base + height, depth / 2] };
}
