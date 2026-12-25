/** Dry river bed. Its palest gravel follows the lane centres. The two
 * darker runs of silt are part of the ground, never decals on top of it. */
import { box, extrude, merge } from "../modeling/index.mjs";
import { LANES } from "../lanes.mjs";

export const DEFAULTS = {
  drift: 0, // gravel bars and loose stones along the bank
  apron: false, // bare sand under the runway and the hangar
};

const floor = 8;
// A shallow gravel berm crests over the joint with the cliff at x = 96,
// then meets the sand from above. Quantisation can move the vertices
// of the two meshes by a few centimetres in opposite directions.
const halfWidth = 97;
const toe = floor - 0.3;

function wash(drift) {
  const mesh = box({ size: [2 * halfWidth, toe, 240], color: "canyon.clay", top: false });
  const h = LANES.laneSpacing / 2;
  const cuts = [-95, -3 * h, -h - 3, -h + 3, h - 3, h + 3, 3 * h, 95];
  const colors = ["canyon.bank", "canyon.sand", "canyon.silt", "canyon.dust",
    "canyon.silt", "canyon.sand", "canyon.bank"];
  const rows = [-120, -57, 14, 76, 120].map((z, j) => cuts.map((x, i) => {
    const seam = i === 0 || i === cuts.length - 1 || Math.abs(z) === 120;
    const skew = seam ? 0 : (i * 13 + j * 7 + drift * 5) % 29 - 14;
    const ripple = seam ? 0 : (i + 2 * j + drift) % 5 - 2;
    return [x + ripple, Math.abs(x) === 95 ? floor + 0.6 : floor, z + skew];
  }));
  for (let j = 0; j + 1 < rows.length; ++j) {
    const a = rows[j], b = rows[j + 1];
    for (const side of [-1, 1]) {
      const i = side < 0 ? 0 : cuts.length - 1;
      const edge = [a[i], b[i], [side * halfWidth, toe, b[i][2]], [side * halfWidth, toe, a[i][2]]];
      if (side < 0) edge.reverse();
      mesh.quad(...edge, "canyon.bank");
    }
    for (const [i, color] of colors.entries()) {
      // The occasional sand facet breaks up the long centre strip.
      const tone = (j + i + drift) % 4 === 0 && (i === 1 || i === 5) ? "canyon.dust" : color;
      mesh.quad(a[i], b[i], b[i + 1], a[i + 1], tone);
    }
  }
  for (const row of [rows[0], rows.at(-1)]) {
    const z = row[0][2];
    const end = [[-halfWidth, toe, z], ...row, [halfWidth, toe, z]];
    for (let i = 1; i < end.length; ++i) {
      const a = end[i - 1], b = end[i];
      const face = [[a[0], toe, z], a, b, [b[0], toe, z]];
      if (z > 0) face.reverse();
      mesh.quad(...face, "canyon.bank");
    }
  }
  return mesh;
}

function cobble(x, z, size) {
  const contour = [[-1, 0], [-0.62, -0.75], [0.51, -0.87], [1, 0.13], [0.44, 0.78], [-0.75, 0.66]];
  return extrude(contour, { height: 0.79, topScale: 0.64, top: "canyon.ochre", color: "canyon.rust" })
    .map(([u, v, w]) => [u + v * 0.2, v * (1 + w * 0.27), w])
    .scale([size, size, size * 0.88]).translate([x, floor, z]);
}

function bed(params, coarse) {
  const { drift, apron } = { ...DEFAULTS, ...params };
  if (apron) return box({ size: [480, floor, 240], top: "canyon.sand", color: "canyon.clay" });
  return merge(
    wash(drift),
    [-1, 1].map((side) => {
      const z = side * (drift * 54 - 65);
      return [
        cobble(side * 85, z, 9),
        !coarse && [
          cobble(side * 77, z + 6, 3.2),
          cobble(side * 91, z - 10, 4.1),
          cobble(side * 84, z + (z > 0 ? -1 : 1) * (75 + drift * 14), 5 + drift),
          cobble(side * 89, side * 96, 3.4),
        ],
      ];
    }),
  );
}

export const build = (params) => bed(params, false);
export const silhouette = (params) => bed(params, true);
