/** A distant bank of stepped hills, a working waterfront and a hill town. */
import { box, cylinder, merge, repeat } from "../modeling/index.mjs";

export const DEFAULTS = {
  heights: [30, 42, 57, 55, 38, 63, 24, 42],
  spire: false, // church spire or pair of factory stacks
};

export function build(params) {
  const { heights, spire } = { ...DEFAULTS, ...params };
  const n = heights.length;
  return merge(
    // Constant height at the tile boundaries, overhang below the quay.
    box({ size: [180, 9, 240], color: "port.roof", top: "port.distant" }),
    box({ size: [170, 29, 240], at: [-5, 9, 0], topScale: 0.75, color: "port.distant" }),
    box({ size: [109, 25, 179], at: [-29, 34, 0], topScale: 0.62, color: "port.distant" }),
    repeat(n, (i) => {
      const z = (i - (n - 1) / 2) * 210 / n;
      return merge(
        box({ size: [32, heights[i], 20], at: [-25, 38, z], color: i % 2 ? "port.distant" : "glazing", top: "port.roof" }),
        box({ size: [27, heights[(i + 2) % n] * 0.72, 19], at: [51, 10, z + 6], color: "port.roof", top: "port.distant" }),
      );
    }),
    spire ? merge(
      box({ size: [17, 54, 17], at: [-20, 56, 20], color: "port.roof" }),
      box({ size: [21, 28, 21], at: [-20, 110, 20], color: "port.navy", topScale: 0.07 }),
    ) : [-1, 1].map((s) => cylinder({ radius: 5, radiusTop: 4, height: 97, at: [20, 34, s * 12], color: "port.roof" })),
  );
}
