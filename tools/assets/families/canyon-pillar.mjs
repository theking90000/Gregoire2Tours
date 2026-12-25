/** A hoodoo or an outcropping closes one lane. Its saturated, flared
 * foot is as wide as its collision footprint. The two shapes have
 * different silhouettes but both block even the highest boosted jump. */
import { box, merge } from "../modeling/index.mjs";
import { CIMES } from "../cimes.mjs";
import { frustum } from "./cimes-runway.mjs";

export const DEFAULTS = {
  width: 36.88,
  depth: 36.88,
  height: 136, // above the wash
  lean: 1, // which way the neck bends
  buttress: false, // thicker, stepped spur of the canyon wall
};

// An angular section with a broad face towards the pilot. Each course
// gives the elevation, half-size multiplier, lateral offset and colour.
export function sandstone(width, depth, courses, top) {
  const shape = [[-1, -0.5], [-0.56, -1], [0.61, -1], [1, -0.33],
    [0.93, 0.6], [0.51, 1], [-0.58, 1], [-1, 0.26]];
  const section = ([, radius, shift]) => shape.map(([u, v]) =>
    [(u * radius + shift) * width / 2, v * radius * depth / 2]);
  return merge(courses.slice(1).map((b, i) => {
    const a = courses[i];
    return frustum(section(a), section(b), a[0], b[0], a[3], i + 2 === courses.length && top);
  }));
}

// Detached angular blocks have a cut face and a sloping top. Keep them
// inside the footprint of their parent, including the tilt.
export function shard(width, depth, height, tilt, color) {
  return sandstone(width, depth, [
    [0, 1, 0, color], [height * 0.72, 0.85, 0.12, "canyon.red"],
    [height, 0.52, -0.12],
  ], "canyon.ochre").map(([x, y, z]) => [x, y * (1 + tilt * x / width), z]);
}

function pillar(params, coarse) {
  const { width, depth, height, lean, buttress } = { ...DEFAULTS, ...params };
  const courses = buttress ? [
    [0, 1, 0, "canyon.flint"], [0.18, 0.97, -0.03, "canyon.red"],
    [0.22, 0.94, 0.04, "canyon.copper"], [0.39, 0.93, 0.06, "canyon.sun"],
    [0.42, 0.77, -0.18, "canyon.vermilion"], [0.67, 0.89, -0.09, "canyon.red"],
    [0.73, 0.8, 0.15, "canyon.copper"], [0.94, 0.77, 0.22, "canyon.ochre"],
    [0.97, 0.55, 0.29, "canyon.vermilion"], [1, 0.51, 0.32],
  ] : [
    [0, 1, 0, "canyon.copper"], [0.12, 0.95, 0.04, "canyon.sun"],
    [0.145, 0.87, 0.08, "canyon.vermilion"], [0.32, 0.83, -0.14, "canyon.red"],
    [0.39, 0.92, -0.07, "canyon.copper"], [0.61, 0.81, 0.15, "canyon.ochre"],
    [0.66, 0.7, 0.04, "canyon.vermilion"], [0.76, 0.77, -0.16, "canyon.copper"],
    [0.88, 0.62, -0.08, "canyon.flint"], [0.92, 0.99, 0, "canyon.vermilion"],
    [0.984, 1, 0, "canyon.sun"], [1, 0.87, -0.08],
  ];
  const rings = coarse ? courses.filter((_, i) => ![1, 5, 7].includes(i)) : courses;
  return merge(
    box({ size: [width, CIMES.cut, depth], color: "canyon.clay", top: false }),
    sandstone(width, depth, rings.map(([y, r, dx, color]) => [height * y, r, dx * lean, color]),
      "canyon.sun").translate([0, CIMES.cut, 0]),
    !coarse && [-1, 1].map((s) => {
      const h = buttress ? (s < 0 ? 0.78 : 0.48) : (s < 0 ? 0.26 : 0.13);
      return shard(width * 0.43, depth * 0.42, height * h, 0.45 * s, "canyon.rust")
        .translate([s * lean * width * 0.285, CIMES.cut, -depth * 0.29]);
    }),
  );
}

export const build = (params) => pillar(params, false);
export const silhouette = (params) => pillar(params, true);
