// A glazed station concourse or a suspended platform sign. The inside of
// the left pier is outside the grid. The world anchors the span at x = 0.
import { beam, box, merge, recentredBoxes, repeat } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { LANES } from "../lanes.mjs";
import { block, cream, glass, iron, slate } from "../belgium/masonry.mjs";
import { signal } from "./port-span.mjs";

export const DEFAULTS = { lanes: 1, sign: false };

function parts(params, coarse) {
  const { lanes, sign } = { ...DEFAULTS, ...params };
  const both = lanes === 3;
  const pitch = LANES.laneSpacing;
  const span = lanes * pitch - (both ? 0 : 1);
  const x = both ? -span / 2 : (10 - span) / 2;
  const width = span + (both ? 20 : 10);
  const low = fromFloor(CIMES.duckBottom), high = fromFloor(CIMES.roof);
  const depth = 8;
  const frame = sign ? "obstacle.amber" : "chrome.light";
  const mesh = merge(
    (both ? [10, -span - 10] : [10]).map((u) => [
      block(u, 0, 0, 11, high, 16, slate),
      !coarse && block(u, CIMES.cut, 0, 5, CIMES.roof, 16.4, frame),
      block(u, high, 0, 12, 1.6, 17, iron),
      block(u, high + 1.6, 0, 2, 1.5, 2, "beacon"),
    ]),
    box({ size: [width, high - low, depth], at: [x, low, 0], color: sign ? iron : glass, bottom: iron }),
    repeat(lanes, (i) => signal(-(i + 0.5) * pitch, low + 6, 10.4, 16, false, coarse)),
    block(x, low + 0.1, 0, width - 0.2, 1.9, 9.6, "obstacle.amber"),
    block(x, high - 3, 0, width + 0.2, 3.1, 9.6, frame),
    !coarse && block(x, high - 4.5, 0, width - 0.2, 1, 9.2, cream),
    !sign && repeat(lanes * 4, (i) => {
      // The end brace sets the exact tip of the cantilever. Keep it even
      // before streaming so fitting the bounds won't move the arrows.
      if (coarse && i !== lanes * 4 - 1) return null;
      const u = -i * span / (lanes * 4);
      const v = u - span / (lanes * 4);
      return beam([u, i % 2 ? low + 2 : high - 3, 0], [v, i % 2 ? high - 3 : low + 2, 0],
        { width: 9, depth: 1.65, color: frame });
    }),
  );
  return { mesh, bounds: { min: [-span, low, -depth / 2], max: [0, high, depth / 2] } };
}

export const build = (params) => parts(params, false).mesh;
export const silhouette = (params) => parts(params, true).mesh;
export function collision(params) {
  const { mesh, bounds } = parts(params, false);
  return recentredBoxes(mesh, [bounds]);
}
