/** The central tile, in 240 m sections. The grass stripes run right through
 * the bends. The verges have their own plots, roads and copses. */
import { Mesh, box, cylinder, lathe, merge, repeat } from "../modeling/index.mjs";
import { LANES } from "../lanes.mjs";

export const DEFAULTS = { season: 0 }; // rotate the crops on either side

export function tree(x, y, z, height, color = "farm.leaves") {
  return merge(
    cylinder({ radius: 0.17, height: 0.012, radiusTop: 0.11, sides: 6, color: "farm.hedge" }),
    box({ size: [0.09, 0.39, 0.09], top: false, color: "farm.wood" }),
    lathe([[0, 0.26], [0.25, 0.45], [0.27, 0.64], [0.15, 0.9], [0, 1]],
      { sides: 5, color }),
  ).scale(height).translate([x, y, z]);
}

function verge(side, season) {
  const tones = ["farm.wheat", "farm.lime", "farm.straw", "farm.pasture", "farm.clover"];
  const road = 29 * season - 27;
  const cut = side * (season * 14 - 18);
  const patches = new Mesh();
  const lines = [[-120, -120], [road - 6, road + cut - 6], [road, road + cut], [120, 120]];
  for (let i = 0; i < 3; ++i) {
    const [a, b] = lines[i], [c, d] = lines[i + 1];
    const tone = i === 1 ? "farm.track" : tones[(season + i + side + 1) % tones.length];
    patches.quad([87, 8, a], [87, 8, c], [240, 8, d], [240, 8, b], tone);
  }
  return patches.scale([side, 1, 1]);
}

function turf(season) {
  const mesh = box({ size: [480, 8, 240], color: "farm.earth", top: false });
  // Each lane receives one sunlit swath with a darker half-swath on either side.
  const half = LANES.laneSpacing / 2;
  const cuts = [-87, -3 * half, -half * 2.5, -half * 1.5, -half * 0.5,
    half * 0.5, half * 1.5, half * 2.5, 3 * half, 87];
  for (let i = 0; i < cuts.length - 1; ++i) {
    const a = cuts[i], b = cuts[i + 1];
    const color = i === 0 || i === 8 ? "farm.pasture" : i % 2 ? "farm.grass" : "farm.mown";
    mesh.quad([a, 8, -120], [a, 8, 120], [b, 8, 120], [b, 8, -120], color);
  }
  return merge(mesh, [-1, 1].map((s) => verge(s, season)));
}

export function build(params) {
  const { season } = { ...DEFAULTS, ...params };
  return merge(
    turf(season),
    [-1, 1].map((side) => {
      const x = side * 81;
      const z = side * (season === 2 ? -72 : 72);
      return [
        repeat(15, (i) => box({ size: [1.35, 4.7, 1.35], at: [x, 8, -112 + i * 16], color: "farm.wood" })),
        [9.5, 11.35].map((y) => box({ size: [0.8, 0.95, 240], at: [x - side, y, 0],
          color: "farm.rail", bottom: "farm.wood" })),
        tree(side * 108, 8, z, 22 + 4 * season),
        tree(side * 117, 8, z + 12, 14, "farm.hedge"),
        tree(side * 218, 8, -z, 30, "farm.hedge"),
        box({ size: [13, 8, 44], at: [side * 227, 8, -z], color: "farm.hedge", topScale: 0.76 }),
      ];
    }),
  );
}

// Preserve the grass elevation even while only the silhouette is present.
export function silhouette(params) {
  const { season } = { ...DEFAULTS, ...params };
  return merge(turf(season), tree(108, 8, 72, 30));
}
