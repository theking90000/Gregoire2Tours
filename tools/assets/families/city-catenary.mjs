// The suspension arm replaces the crane. The post is anchored ten metres
// clear of the lanes. Both versions use the same visible contact beam.
import { beam, box, merge, recentredBoxes, repeat } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { block, iron, slate } from "../belgium/masonry.mjs";

export const DEFAULTS = { jib: 60 };

function parts({ jib = DEFAULTS.jib } = {}, coarse) {
  const y = fromFloor(CIMES.duckBottom);
  const mesh = merge(
    block(0, 0, 0, 5, y + 16, 5, slate),
    box({ size: [jib - 2, 4, 4.2], at: [1 + jib / 2, y, 0], color: "obstacle.amber", bottom: iron }),
    block(jib - 2.5, y, 0, 5, 4.4, 4.6, "obstacle"),
    beam([0, y + 15, 0], [jib - 5, y + 3.6, 0], { width: 0.95, color: iron }),
    block(0, CIMES.cut, 0, 7, 7, 7, iron),
    block(0, y + 16, 0, 2.5, 1.6, 2.5, "beacon"),
    !coarse && repeat(jib / 20, (i) => {
      const x = 9 + i * 18;
      return [
        block(x, y + 4, 0, 0.55, 11.5 * (1 - x / (jib - 5)), 0.55, iron),
        block(x, y + 4, 0, 2.4, 1.5, 2.4, "belgium.copper"),
      ];
    }),
  );
  return { mesh, boxes: [
    { min: [-2.5, 0, -2.5], max: [2.5, y + 16, 2.5] },
    { min: [2, y, -2.1], max: [jib, y + 4, 2.1] },
  ] };
}

export const build = (params) => parts(params, false).mesh;
export const silhouette = (params) => parts(params, true).mesh;
export function collision(params) {
  const { mesh, boxes } = parts(params, false);
  return recentredBoxes(mesh, boxes);
}
