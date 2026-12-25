/** Layered fields and distant blue ridges. Both templates share fixed
 * heights along each seam, including the two ends facing other tiles. */
import { Mesh, box, cylinder, merge, repeat } from "../modeling/index.mjs";
import { cottage } from "./farm-estate.mjs";
import { tree } from "./farm-meadow.mjs";

export const DEFAULTS = {
  ridge: false, // outer hills, beyond the villages
  crest: 54, // metres above the plain
  village: false, // steeple and cottages on the first terrace
};

function slope({ ridge, crest }) {
  const xs = [-240, -170, -54, 46, 155, 240];
  const colors = ridge ? ["farm.fir", "farm.fir", "farm.blue", "farm.blue", "farm.haze"]
    : ["farm.clover", "farm.pasture", "farm.lime", "farm.hedge", "farm.fir"];
  const seam = ridge ? [80, 107, 124, 156, 142, 106] : [0, 27, 27, 47, 76, 80];
  const mid = ridge ? [80, 134, crest, crest - 15, 159, 110] : [0, 27, 27, crest, crest + 16, 80];
  const points = [-120, -53, 32, 120].map((z, j) => xs.map((x, i) => {
    const edge = j === 0 || j === 3;
    const h = edge ? seam[i] : j === 1 ? mid[i] : (mid[i] + seam[i]) / 2;
    const offset = edge || i === 0 || i === 5 ? 0 : (i % 2 ? 11 : -14);
    return [x, h + 8, z + offset];
  }));
  const mesh = box({ size: [480, 8, 240], color: "farm.earth", top: false });
  for (let i = 0; i < xs.length - 1; ++i) {
    for (let j = 0; j < points.length - 1; ++j) {
      const a = points[j], b = points[j + 1];
      const color = !ridge && i === 2 && j === 1 ? "farm.wheat" : colors[i];
      mesh.quad(a[i], b[i], b[i + 1], a[i + 1], color);
    }
    const a = points[0], b = points.at(-1);
    mesh.quad([xs[i], 8, -120], a[i], a[i + 1], [xs[i + 1], 8, -120], "farm.fir");
    mesh.quad([xs[i + 1], 8, 120], b[i + 1], b[i], [xs[i], 8, 120], "farm.fir");
  }
  return mesh;
}

function steeple() {
  return merge(
    box({ size: [17, 39, 17], color: "trim" }),
    box({ size: [18, 8, 4], at: [0, 27, 0], color: "farm.window" }),
    cylinder({ radius: 14, height: 29, radiusTop: 0.6, sides: 4, color: "farm.window", at: [0, 39, 0] }),
  );
}

export function build(params) {
  const p = { ...DEFAULTS, ...params };
  const land = slope(p);
  if (p.ridge) return land;
  const orchard = p.village ? [-89, -65, -44, -18, 30, 55, 74, 91]
    : p.crest < 60 ? [-95, -82, -65, -21, 12, 26, 39, 81, 93] : [-75, -55, 41, 66, 92];
  return merge(
    land,
    p.village && [
      steeple().translate([-92, 35, 4]),
      repeat(6, (i) => cottage(i === 3 ? "farm.window" : "farm.tile")
        .rotateY(i % 2 ? -1.2 : 0.2).translate([i % 2 ? -112 : -145, 35, -90 + i * 32])),
    ],
    orchard.map((z, i) => tree((p.village ? -68 : -80) - (i % 3) * (p.village ? 6 : 35), 35, z,
      17 + (i * 13) % 17, i % 2 ? "farm.fir" : "farm.hedge")),
  );
}

export function silhouette(params) {
  const p = { ...DEFAULTS, ...params };
  return merge(slope(p), p.village && steeple().translate([-92, 35, 4]));
}
