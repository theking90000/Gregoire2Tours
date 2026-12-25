/**
 * The seaward face of the retaining wall, from the height fog to a
 * coping stone one metre above the waterline. The deck stays clear.
 * Four bays of this model close the whole waterfront at either crossing.
 */
import { box, merge, repeat } from "../modeling/index.mjs";

export const DEFAULTS = {
  width: 494, // repeat distance, metres
  piers: 10, // tapered buttresses
};

export function build(params) {
  const { width, piers } = { ...DEFAULTS, ...params };
  const pitch = width / piers;
  return merge(
    // Set the stem back behind the projecting ribs. A thin recessed
    // return at either end closes the quantisation seam between copies.
    box({ size: [width, 213, 18], at: [0, 0, 7], color: "port.roof", top: false }),
    [-1, 1].map((s) => box({
      size: [2, 216, 12], at: [s * (width / 2 - 0.8), 0, 6], color: "port.rib", top: false,
    })),
    box({ size: [width, 5, 23], at: [0, 212, 4], color: "port.joint", top: false }),
    box({ size: [width, 2, 24], at: [0, 217, 3], color: "port.concrete", top: "port.edge" }),
    repeat(piers, (i) => {
      const x = (i - (piers - 1) / 2) * pitch;
      return merge(
        box({ size: [23, 205, 24], at: [x, 0, -4], topScale: 0.55, color: "port.distant", top: false }),
        box({ size: [15, 11, 16], at: [x, 204, -5], color: "port.slab", top: "port.concrete" }),
        // Steel drain gates inset in the concrete band, with deep frames.
        box({ size: [16, 25, 4], at: [x + pitch * 0.31, 168, -3], color: "port.navy" }),
        box({ size: [20, 4, 8], at: [x + pitch * 0.31, 193, -4], color: "port.distant" }),
        repeat(3, (n) => box({ size: [14, 1.5, 2], at: [x + pitch * 0.31, 172 + n * 7, -5], color: "port.rib" })),
      );
    }),
  );
}
