/** The common grid edge is x = 0. Only full spans have two piers.
 * A short span ends in a broken lip, leaving the next lane's wings free.
 * The road marks and the collision span stay in the same frame throughout. */
import { beam, box, loft, merge, recentredBoxes, repeat } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { LANES } from "../lanes.mjs";
import { sandstone, shard } from "./canyon-pillar.mjs";
import { waymark } from "./canyon-rockfall.mjs";

export const DEFAULTS = {
  lanes: 1,
  kind: "arch", // arch, shelf (broken arch), scree or rope
};

function pier(top, coarse) {
  const height = top - CIMES.cut;
  const foot = { size: [22, top, 22], color: "canyon.copper" };
  if (coarse) return box(foot);
  return merge(
    box({ size: [22, CIMES.cut, 22], top: false, color: "canyon.clay" }),
    sandstone(22, 22, [
      [0, 1, 0, "canyon.copper"], [height * 0.28, 0.93, 0.06, "canyon.sun"],
      [height * 0.34, 0.76, 0.03, "canyon.vermilion"], [height * 0.61, 0.79, -0.13, "canyon.flint"],
      [height * 0.66, 0.89, -0.07, "canyon.copper"], [height * 0.85, 0.69, -0.06, "canyon.sun"],
      [height, 0.57, -0.14],
    ], "canyon.ochre").translate([0, CIMES.cut, 0]),
    [-1, 1].map((s) => shard(9, 8, height * (s < 0 ? 0.18 : 0.31), -s * 0.4, "canyon.rust")
      .translate([s * 6.5, CIMES.cut, -7])),
  );
}

// Fracture lines fan out as they rise. The middle of the soffit stays
// at the collision height across the whole span. The worn front and
// back edges recede upwards towards the keystone.
function vault(start, end, bottom, top, depth, kind, coarse) {
  const low = kind === "scree";
  const shelf = kind === "shelf";
  const length = end - start, height = top - bottom;
  // Position, height of the crest, thickness, height of the exposed lip.
  const sections = [
    [0, 0.39, 0.71, 0.07], [0.09, 0.62, 1, 0.08],
    [0.19, 0.76, 0.74, 0.14], [0.27, shelf ? 1 : 0.81, 0.88, 0.18],
    [0.4, 0.98, 1, 0.31], [0.51, 1, 0.67, 0.27],
    [0.64, shelf ? 0.87 : 0.91, 0.95, 0.23], [0.73, 0.93, 0.69, 0.14],
    [0.86, 0.74, 1, 0.11], [1, 0.59, 0.78, 0.05],
  ];
  const samples = coarse ? [sections[0], sections[2], sections[5], sections[8], sections[9]] : sections;
  const rings = samples.map(([t, peak, thickness, lip]) => {
    const z = start + t * length;
    const d = depth * thickness / 2;
    const b = bottom + height * peak;
    const a = bottom + height * (low ? 0.08 : lip);
    const mid = a + (b - a) * thickness * 0.61;
    const cut = (b - a) * (1.14 - thickness) * 0.68;
    const points = coarse ? [[-d, bottom], [d, bottom], [d, b], [-d, b]]
      : [[-0.42 * d, bottom], [0.42 * d, bottom], [0.88 * d, a],
        [d, mid], [0.83 * d, b - cut], [0.51 * d, b],
        [-0.51 * d, b], [-0.83 * d, b - cut], [-d, mid], [-0.88 * d, a]];
    return { z, points };
  });
  const blocks = ["canyon.copper", "canyon.vermilion", "canyon.rust", "canyon.red"];
  const paint = (side, band) => {
    if (side === 0 || side === 1 || side === 9) return "canyon.flint";
    if (coarse) return "canyon.copper";
    if (side === 5 || side === 4 || side === 6) return "canyon.sun";
    return blocks[(side + band + Number(shelf)) % blocks.length];
  };
  return loft(rings, { color: paint, back: "canyon.copper", front: "canyon.copper" })
    .map(([u, v, w]) => {
      const t = (w - start) / length;
      const split = Math.sin(2 * Math.PI * t) * (low ? 1.4 : 4.2);
      return [w + (v - bottom) / height * split, v, -u];
    });
}

function bridge(start, end, bottom, top, depth, coarse) {
  const width = end - start, x = (start + end) / 2;
  const n = coarse ? 2 : Math.ceil(width / 9);
  const height = (t) => top - 1 - 8 * Math.sin(Math.PI * t);
  const boards = Math.ceil(width / 4.5);
  return merge(
    box({ size: [width, 4, depth - 1], at: [x, bottom, 0], color: "canyon.timber", bottom: "canyon.bark" }),
    !coarse && repeat(boards, (i) => box({
      size: [width / boards - 0.22, 1.4, depth], at: [start + (i + 0.5) * width / boards, bottom + 3.8, 0],
      color: i % 2 === 0 ? "canyon.rope" : "canyon.timber", bottom: "canyon.bark",
    })),
    // Thick lashings keep the broken end bound to the deck.
    [start + 1.5, end - 1.5].map((u) => box({
      size: [3, top - bottom, depth], at: [u, bottom, 0], color: "canyon.bark",
    })),
    [-1, 1].map((side) => {
      const ropeAt = (t) => [start + 1.5 + (width - 3) * t, height(t), side * 2.85];
      return repeat(n, (i) => {
        const a = ropeAt(i / n), b = ropeAt((i + 1) / n);
        return merge(
          beam(a, b, { width: 1.7, color: "canyon.rope", ends: "canyon.timber" }),
          !coarse && i > 0 && beam([a[0], bottom + 4, a[2]], a, { width: 0.83, color: "canyon.bark" }),
        );
      });
    }),
  );
}

function parts(params, coarse) {
  const { lanes, kind } = { ...DEFAULTS, ...params };
  const full = lanes === 3, low = kind === "scree", rope = kind === "rope";
  const span = lanes * LANES.laneSpacing - (full ? 0 : 1);
  const depth = low || rope ? 7.7 : 8;
  const bottom = fromFloor(low ? CIMES.loadBottom : CIMES.duckBottom);
  const top = fromFloor(low ? CIMES.duckBottom : CIMES.roof);
  const start = -span - (full ? 16 : 0), end = 16;
  const foot = pier(low ? top : top - 7, coarse).translate([13, 0, 0]);
  const size = low ? 9 : 15;
  const mesh = merge(
    foot, full && foot.scale([-1, 1, 1]).translate([-span, 0, 0]),
    rope ? bridge(start, end, bottom, top, depth, coarse)
      : vault(start, end, bottom, top, depth, kind, coarse),
    repeat(lanes, (i) => waymark(-(i + 0.5) * LANES.laneSpacing,
      bottom + (low ? 1.4 : 5), size, depth + 0.7, low, coarse)),
  );
  return { mesh, bounds: { min: [-span, bottom, -depth / 2], max: [0, top, depth / 2] } };
}

export const build = (params) => parts(params, false).mesh;
export const silhouette = (params) => parts(params, true).mesh;
export function collision(params) {
  const { mesh, bounds } = parts(params, false);
  return recentredBoxes(mesh, [bounds]);
}
