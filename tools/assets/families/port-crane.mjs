/** A ship-to-shore crane on a finger pier. Its boom faces +x out to sea. */
import { beam, box, merge, repeat } from "../modeling/index.mjs";

export const DEFAULTS = {
  color: "port.gantry",
  lift: 38, // height of the spreader above sea level
};

export function build(params) {
  const { color, lift } = { ...DEFAULTS, ...params };
  return merge(
    box({ size: [116, 10, 78], color: "port.joint", top: "port.concrete" }),
    // Twin frames straddle the loading apron. Brace the rear legs.
    [-1, 1].map((s) => {
      const z = s * 18;
      return [
        [-1, 1].map((side) => box({ size: [16, 8, 14], at: [side * 42, 10, z], color: "port.navy" })),
        beam([-42, 17, z], [-25, 82, z], { width: 7, color }),
        beam([42, 17, z], [32, 132, z], { width: 7, color, ends: color }),
        beam([-25, 82, z], [32, 132, z], { width: 5, color }),
        beam([-34, 48, z], [36, 48, z], { width: 4, color }),
        // Boom and backreach in one uninterrupted beam.
        box({ size: [214, 9, 6], at: [31, 78, z], color, bottom: "port.girder" }),
        [[-72, 85], [78, 85], [134, 85]].map(([x, y]) =>
          beam([32, 132, z], [x, y, z], { width: 1.4, color: "port.steel" })),
        // Cable pair to the yellow spreader.
        [-1, 1].map((k) => beam([96 + k * 5, 76, z * 0.6], [96 + k * 9, lift, z * 0.6], { width: 0.85, color: "port.navy" })),
      ];
    }),
    box({ size: [34, 18, 45], at: [-55, 74, 0], color: "port.girder", bottom: "port.navy" }),
    box({ size: [18, 6, 43], at: [96, 74, 0], color: "port.girder", bottom: "port.navy" }),
    box({ size: [24, 4, 25], at: [96, lift, 0], color: "obstacle.amber", bottom: "port.navy" }),
    box({ size: [8, 6, 41], at: [32, 129, 0], color }),
    box({ size: [16, 14, 14], at: [46, 70, -18], color: "port.edge", bottom: "port.roof" }),
    box({ size: [17, 5, 15], at: [46, 76, -18], color: "port.navy" }),
    repeat(5, (i) => box({ size: [13, 9, 22], at: [i * 13.5 - 27, 10, 0], color: i % 2 ? "port.faded" : "port.salt" })),
  );
}
