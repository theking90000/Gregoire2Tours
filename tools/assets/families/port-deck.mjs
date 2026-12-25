/**
 * A ramp to a line of freight stacks and warehouse roofs. Common amber
 * markings show the riding surface. The box under the quay is invisible:
 * the shared surface builder places all pieces on the same cut.
 */
import { Mesh, beam, box, merge, repeat } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { container } from "./port-yard.mjs";

export const DEFAULTS = {
  kind: "stack", // stack or warehouse, step or ramp
  length: 60, // upright sections only, z
  level: CIMES.roof,
  paint: "port.roof",
};

const width = CIMES.roofWidth;
const floor = fromFloor(0);

export function ramp(paint, coarse, support = "port.navy") {
  const half = width / 2, end = CIMES.rampLength / 2, top = fromFloor(CIMES.roof);
  const surface = new Mesh()
    .triangle([half, floor, -end], [half, top, end], [half, floor, end], paint)
    .triangle([-half, floor, -end], [-half, floor, end], [-half, top, end], paint)
    .quad([-half, floor, end], [half, floor, end], [half, top, end], [-half, top, end], "port.steel")
    .quad([-half, floor, -end], [-half, top, end], [half, top, end], [half, floor, -end], "cimes.ride");
  // The toe and the last rib remain inside the ramp's length after stretching.
  const incline = (mesh) => mesh.map(([x, y, z]) => [x, y + floor + (z + end) * CIMES.roof / CIMES.rampLength, z]);
  return merge(
    surface,
    [-1, 1].map((s) => incline(box({ size: [2, 1.8, CIMES.rampLength], at: [s * (half - 0.9), 0, 0], color: "obstacle.amber" }))),
    !coarse && repeat(7, (i) => {
      const z = -end + 15 + i * 24;
      return [-1, 1].map((s) => [
        incline(beam([s * 6, 0.18, z], [0, 0.18, z + 6], { width: 1.8, depth: 0.22, color: "cimes.marking", ends: "cimes.marking" })),
        box({ size: [1, (z + end) * CIMES.roof / CIMES.rampLength, 2.5], at: [s * half, floor, z], color: support }),
      ]);
    }),
  );
}

function warehouse(length, height, paint) {
  const bays = Math.max(1, Math.floor(length / 27));
  return merge(
    box({ size: [width - 1, height, length], color: paint, top: false }),
    box({ size: [width, 5, length - 2], at: [0, height - 11, 0], color: "port.navy" }),
    repeat(bays, (i) => {
      const z = length * ((i + 0.5) / bays - 0.5);
      return merge(
        box({ size: [width - 0.6, 23, 18], at: [0, 0, z], color: "port.edge" }),
        box({ size: [width - 0.2, 21, 15], at: [0, 0, z], color: "port.navy" }),
      );
    }),
  );
}

function parts(params, coarse) {
  const p = { ...DEFAULTS, ...params };
  const slope = p.kind === "ramp";
  const length = slope ? CIMES.rampLength : p.length;
  const plinth = box({ size: [width, floor, length], color: "port.navy", top: false });
  if (slope) return merge(plinth, ramp(p.paint, coarse));
  const top = fromFloor(p.level);
  const levels = p.kind === "step" ? Math.round(p.level / CIMES.steps[0]) : 3;
  const h = (p.level - 0.7) / levels;
  const side = coarse ? box({ size: [width, p.level - 0.7, length], color: p.paint, top: false })
    : p.kind === "warehouse" ? warehouse(length, p.level - 0.7, p.paint)
    : repeat(levels, (i) => container([width, h, length], ["oxide", "navy", "sand"][i]).translate([0, i * h, 0]));
  return merge(
    plinth, side.translate([0, floor, 0]),
    box({ size: [width + 0.8, 0.7, length], at: [0, top - 0.7, 0], color: "port.navy", top: "cimes.ride" }),
    [-1, 1].map((s) => box({ size: [2, 0.18, length], at: [s * (width / 2 - 0.75), top, 0], color: "obstacle.amber" })),
    !coarse && repeat(3, (i) => box({ size: [2, 0.15, length / 6], at: [0, top, (i - 1) * length / 3], color: "cimes.marking" })),
  );
}

export const build = (params) => parts(params, false);
export const silhouette = (params) => parts(params, true);
