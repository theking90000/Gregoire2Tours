// A market kiosk on a square or a rooftop terrace. The projecting counter
// and the striped awning stay inside the same box as the stacks at the port.
import { box, merge, repeat } from "../modeling/index.mjs";
import { CIMES } from "../cimes.mjs";
import { block, cream, glass, iron, slate } from "../belgium/masonry.mjs";
import { signal } from "./port-span.mjs";
export { collision } from "./port-stack.mjs";

export const DEFAULTS = { ground: true, width: 20, depth: 20, height: 20, paint: "coast.red" };

function parts(params, coarse) {
  const { ground, width, depth, height, paint } = { ...DEFAULTS, ...params };
  const y = ground ? CIMES.cut : 0;
  const centre = height / 2;
  const stripes = 9;
  return merge(
    ground && box({ size: [width, y, depth], color: iron, top: false }),
    block(0, y, 0, width - 1, height - 2, depth - 1, paint),
    box({ size: [width, 2, depth], at: [0, y + height - 2, 0], color: "obstacle.amber", top: "cimes.ride" }),
    signal(0, y + centre - 5, depth + 0.4, 10, true, coarse),
    !coarse && [
      block(0, y + 1, 0, width - 0.3, 1.1, depth - 0.35, slate),
      block(0, y + 4, 0, width - 0.55, height - 10, depth - 0.55, glass),
      block(0, y + 3.6, 0, width, 0.75, depth, cream),
      [-1, 1].map((s) => [
        block(s * (width / 2 - 0.8), y + 4, 0, 1.4, height - 10, 0.7, iron),
        repeat(stripes, (i) => {
          const x = width * ((i + 0.5) / stripes - 0.5);
          return block(x, y + height - 6, s * (depth / 2 - 0.6), width / stripes, 3.8, 1.2, i % 2 ? paint : cream);
        }),
      ]),
    ],
  );
}

export const build = (params) => parts(params, false);
export const silhouette = (params) => parts(params, true);
