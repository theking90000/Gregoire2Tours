/** Suspended container carried over a single lane. The skids, cable
 * positions and collision volumes keep the helicopter's two clearances. */
import { beam, box, merge } from "../modeling/index.mjs";
import { build as helicopter, collision as helicopterCollision } from "./helicopter.mjs";
import { container } from "./port-yard.mjs";
import { signal } from "./port-span.mjs";

export const DEFAULTS = {
  color: "navy",
  low: false, // h: the low panel to jump, H: duck under the larger container
};

function parts(params, coarse) {
  const { low, color } = { ...DEFAULTS, ...params };
  const [w, h, d] = low ? [30, 8, 4] : [24, 12, 9];
  const skids = h + 4.7;
  const airframe = coarse
    ? merge(
      box({ size: [13, 12, 17], color: "port.gantry", bottom: "port.navy" }),
      box({ size: [31.2, 0.6, 1], at: [0, 13.7, -1], color: "port.steel" }),
      box({ size: [1, 0.6, 34.9], at: [0, 13.7, -2.85], color: "port.steel" }),
    )
    : helicopter({ load: "none", body: "port.gantry", stripe: "port.edge" });
  const arrow = low ? 8 : 9.3;
  return merge(
    airframe.translate([0, skids, 0]),
    coarse ? box({ size: [w, h, d], color: "port.roof", bottom: "port.steel" }) : container([w, h, d], color),
    signal(0, low ? 0.9 : (h - arrow) / 2, d + 0.6, arrow, low, coarse),
    box({ size: [w + 1, 1.2, d + 0.6], at: [0, h, 0], color: "obstacle.amber", bottom: "port.steel" }),
    [-1, 1].map((s) => beam([s * (w / 2 - 2), h + 1, 0], [0, skids + 1, 0], { width: 0.8, color: "port.steel" })),
  );
}

export const build = (params) => parts(params, false);
export const silhouette = (params) => parts(params, true);
export const collision = ({ low } = DEFAULTS) => helicopterCollision({ load: low ? "panel" : "module" });
