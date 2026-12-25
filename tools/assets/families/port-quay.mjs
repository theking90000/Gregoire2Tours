/**
 * Pier with the lane axes at world x = +46, 0, -46. The centre of its
 * footprint lies 88 m inland (–x). The renderer places its base at y = -12.
 * The concrete is split at the lane boundaries, never overlaid with paint:
 * no coplanar faces or shimmering markings at a shallow viewing angle.
 */
import { Mesh, box, cylinder, merge, repeat } from "../modeling/index.mjs";
import { LANES } from "../lanes.mjs";

export const DEFAULTS = {
  length: 120, // metres along the flight
  bollards: 3, // cast iron moorings per tile
};

const X = 88;
const H = 12;
const W = 360;
const edge = W / 2;

function slab(length) {
  const mesh = box({ size: [W, H, length], color: "port.joint", top: false });
  const s = LANES.laneSpacing;
  const joints = [-1.5, -0.5, 0.5, 1.5].map((k) => X + k * s);
  const cuts = [-edge, ...joints.flatMap((x) => [x - 0.6, x + 0.6]), edge];
  const rows = 6;
  for (let i = 0; i < rows; ++i) {
    const z0 = length * (i - rows / 2) / rows, z1 = z0 + length / rows;
    for (let j = 0; j + 1 < cuts.length; ++j) {
      const a = cuts[j], b = cuts[j + 1];
      const tone = (i + j / 2) % 3 === 0 ? "port.slab" : "port.concrete";
      mesh.quad([a, H, z0], [a, H, z1], [b, H, z1], [b, H, z0], j % 2 ? "port.joint" : tone);
    }
  }
  return mesh;
}

function bollard(z) {
  const x = edge - 2.4;
  return merge(
    box({ size: [3.8, 0.45, 4], at: [x, H + 1.7, z], color: "obstacle.amber" }),
    cylinder({ radius: 1.35, height: 2.5, at: [x, H + 2.15, z], color: "obstacle.amber" }),
    cylinder({ radius: 2.2, height: 1.3, at: [x, H + 4.65, z], color: "obstacle.amber", top: "obstacle.yellow", bottom: "port.girder" }),
  );
}

export function build(params) {
  const { length, bollards } = { ...DEFAULTS, ...params };
  const stones = 4 * bollards;
  return merge(
    slab(length),
    // A recessed lip closes the hairline gap left by quantisation on a
    // 360 m wide section. There is no overlap at pavement level.
    [-1, 1].map((s) => box({ size: [W - 0.2, 0.6, 0.6], at: [0, H - 0.8, s * length / 2], color: "port.joint" })),
    // A continuous darker course behind separate coping stones.
    box({ size: [4.5, 1.45, length], at: [edge - 2.4, H, 0], color: "metal" }),
    repeat(stones, (i) => box({
      size: [4.8, 1.7, length / stones - 0.28], at: [edge - 2.4, H, length * ((i + 0.5) / stones - 0.5)],
      color: "port.edge", top: "trim",
    })),
    repeat(bollards, (i) => bollard(length * ((i + 0.5) / bollards - 0.5))),
    // Short work-bay marks on the landward side.
    repeat(4, (i) => box({ size: [13, 0.09, 0.7], at: [X - 93, H, length * ((i + 0.5) / 4 - 0.5)], color: "port.edge" })),
  );
}
