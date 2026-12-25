/** Rideable shelves and stair treads. The light surface, amber edges and
 * the slope's chevrons are shared with the other biomes. */
import { box, merge } from "../modeling/index.mjs";
import { CIMES } from "../cimes.mjs";
import { ramp } from "./port-deck.mjs";
import { sandstone } from "./canyon-pillar.mjs";

export const DEFAULTS = {
  slope: false,
  level: CIMES.roof,
  length: 60.8,
  stone: "canyon.sienna",
};

function ledge(params, coarse) {
  const { slope, level, length, stone } = { ...DEFAULTS, ...params };
  const width = CIMES.roofWidth;
  const depth = slope ? CIMES.rampLength : length;
  const base = box({ size: [width, CIMES.cut, depth], color: "canyon.clay", top: false });
  if (slope) return merge(base, ramp(stone, coarse, "canyon.rust"));

  const courses = [
    [0, 1, 0, "canyon.copper"],
    [level * 0.27, 0.94, -0.04, "canyon.ochre"],
    [level * 0.32, 0.88, 0.01, stone],
    [level * 0.77, 0.83, 0.06, "canyon.clay"],
    [level * 0.87, 0.94, 0.02, "canyon.red"],
    [level - 0.8, 1, 0],
  ];
  return merge(
    base,
    sandstone(width, depth, coarse ? [courses[0], courses[2], courses[5]] : courses, false)
      .translate([0, CIMES.cut, 0]),
    box({ size: [width + 0.8, 0.8, depth], at: [0, CIMES.cut + level - 0.8, 0],
      color: "canyon.sun", top: "cimes.ride", bottom: "canyon.flint" }),
    [-1, 1].map((s) => box({ size: [2, 0.18, depth], at: [s * 19, CIMES.cut + level, 0],
      color: "obstacle.amber" })),
  );
}

export const build = (params) => ledge(params, false);
export const silhouette = (params) => ledge(params, true);
