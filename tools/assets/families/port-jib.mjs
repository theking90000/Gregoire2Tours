/** Light cargo jib. Reuse the lattice and the mast-to-tip geometry of G. */
import { box, merge } from "../modeling/index.mjs";
import { DEFAULTS as crane, build as lattice, collision } from "./cimes-crane.mjs";

export const DEFAULTS = { ...crane, color: "port.gantry" };
export function build(params) {
  return lattice({ ...DEFAULTS, ...params });
}

export { collision };

// Only the mast, jib and counterweight are needed to judge a duck.
export function silhouette(params) {
  return merge(collision(params).map(({ min, max }, i) => box({
    size: max.map((v, a) => v - min[a]),
    at: [(max[0] + min[0]) / 2, min[1], (max[2] + min[2]) / 2],
    color: i === 1 ? "port.gantry" : "port.steel",
    bottom: "port.girder",
  })));
}
