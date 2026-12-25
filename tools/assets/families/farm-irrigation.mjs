/** An irrigation boom with the crane's exact mast, arm and counterweight
 * anchors. Like G, its thin arm leaves room for both jump and duck. */
import { beam, box, cylinder, merge, repeat } from "../modeling/index.mjs";
import { CIMES } from "../cimes.mjs";
import { collision } from "./cimes-crane.mjs";

export const DEFAULTS = { jib: 60 }; // length from the pivot to the tip
export { collision };

function parts(params, coarse) {
  const [mast, arm, tank] = collision({ ...DEFAULTS, ...params });
  function volume({ min, max }, color) {
    return box({ size: max.map((u, i) => u - min[i]), at: [(min[0] + max[0]) / 2, min[1], (min[2] + max[2]) / 2],
      color, bottom: "farm.wire" });
  }
  const x = (mast.min[0] + mast.max[0]) / 2, y = arm.min[1];
  const span = arm.max[0] - arm.min[0];
  return merge(
    volume(mast, "farm.window"), volume(tank, "farm.signal"), volume(arm, "obstacle.amber"),
    box({ size: [1, 1, 4], at: [arm.max[0] - 0.3, y + 3.5, -0.91], color: "beacon" }),
    // The asymmetric mast position in z matches the source crane's service platform.
    box({ size: [7, CIMES.cut + 6, 8], at: [x, 0, 0], color: "metal" }),
    !coarse && [
      cylinder({ radius: 3.3, height: 6, at: [x, y + 3, 0], color: "farm.signal" }),
      beam([x, mast.max[1], 0], [arm.min[0] + 0.7 * span, arm.max[1], 0], { width: 0.45, color: "farm.wire" }),
      repeat(Math.round(span / 8), (i) => box({ size: [2, 3.5, 4.5],
        at: [arm.min[0] + 4 + i * 8, y, -0.91], color: "farm.signal", bottom: "farm.signal" })),
    ],
  );
}

export const build = (params) => parts(params, false);
export const silhouette = (params) => parts(params, true);
