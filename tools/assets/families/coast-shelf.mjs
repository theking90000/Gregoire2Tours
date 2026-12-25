/** A thin rock shelf follows the crane's beam. Duck or jump across. */
import { box, merge, repeat } from "../modeling/index.mjs";
import { collision } from "./cimes-crane.mjs";

export const DEFAULTS = { jib: 60 };

function shelf(params, coarse) {
  const [mast, arm, base] = collision({ ...DEFAULTS, ...params });
  function stone({ min, max }, color) {
    return box({ size: max.map((u, i) => u - min[i]), color, bottom: "coast.slate",
      at: [(min[0] + max[0]) / 2, min[1], (min[2] + max[2]) / 2] });
  }
  const x = (mast.min[0] + mast.max[0]) / 2;
  const tip = -base.min[0], y = arm.min[1];
  return merge(
    stone(mast, "trim"), stone(arm, "coast.chalk"), stone(base, "coast.slate"),
    box({ size: [10, y + 7, 13], at: [x, 0, 0], topScale: 0.82, color: "coast.chalk", top: "coast.grass" }),
    box({ size: [tip - x, 0.8, 5], at: [(tip + x) / 2, y + 3.2, 0], color: "coast.grass" }),
    !coarse && repeat(Math.floor((tip - x) / 7), (i) => box({ size: [4, 3.6, 6],
      at: [tip - 3 - 7 * i, y, 0], color: i % 2 ? "trim" : "obstacle.amber", bottom: "coast.slate" })),
  );
}

export const build = (params) => shelf(params, false);
export const silhouette = (params) => shelf(params, true);
