/** Broken cap rock. The flat top is a real foothold. */
import { Mesh, box, dodgeArrow, prism, merge } from "../modeling/index.mjs";
import { CIMES } from "../cimes.mjs";
import { sandstone, shard } from "./canyon-pillar.mjs";

export const DEFAULTS = { ground: true, width: 20, depth: 20, height: 20 };

// A split face of dark stone, with the dodge carved in relief. Only
// the two outer faces of the arrow are needed during streaming.
export function waymark(x, y, height, depth, up, coarse) {
  const outline = [[-0.45, -0.08], [0.38, -0.05], [0.66, 0.39],
    [0.38, 1.08], [-0.34, 1.06], [-0.65, 0.51]];
  const stone = prism(outline.map(([u, v]) => [u * height, v * height]),
    { length: depth, at: [x, y, 0], color: "canyon.flint", ends: "canyon.basalt" });
  const arrow = dodgeArrow({ direction: up ? "up" : "down", at: [x, y, 0], height, side: "both", depth });
  const sign = coarse ? new Mesh(arrow.triangles.filter(({ p }) => p.every((v) => Math.abs(v[2]) > depth / 2))) : arrow;
  return merge(stone, sign);
}

function fall(params, coarse) {
  const { ground, width, depth, height } = { ...DEFAULTS, ...params };
  const base = ground ? CIMES.cut : 0;
  const h = Math.min(12.5, width * 0.54);
  const blocks = [
    [0, 1, 0, "canyon.copper"], [0.28 * height, 0.84, 0.11, "canyon.vermilion"],
    [0.84 * height, 0.55, -0.21, "canyon.sun"], [height, 0.41, -0.15],
  ];
  return merge(
    ground && box({ size: [width, base, depth], color: "canyon.clay", top: false }),
    sandstone(width, depth, blocks, "canyon.ochre").translate([0, base, 0]),
    [-1, 1].map((s) => shard(width * 0.36, depth * 0.81, height * (s < 0 ? 0.57 : 0.79),
      s * 0.52, "canyon.rust").translate([s * width * 0.32, base, -depth * 0.09])),
    !coarse && [-1, 1].map((s) => [
      shard(width * 0.25, depth * 0.31, height * 0.32, -s * 0.45, "canyon.copper")
        .translate([s * width * 0.37, base, -depth * 0.345]),
      shard(width * 0.24, depth * 0.25, height * 0.17, s * 0.36, "canyon.vermilion")
        .translate([s * width * 0.22, base, -depth * 0.37]),
    ]),
    waymark(0, base + (height - h) / 2, h, depth + 0.6, true, coarse),
  );
}

export const build = (params) => fall(params, false);
export const silhouette = (params) => fall(params, true);
