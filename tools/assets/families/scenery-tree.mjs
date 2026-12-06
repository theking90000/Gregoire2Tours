/**
 * scenery.tree — an invented low-poly tree: a broadleaf (trunk, a few
 * faceted crown lumps) or a conifer (trunk, stacked cones).
 *
 * Metres, base centred at the origin.
 */
import { cylinder, lathe, merge } from "../modeling/index.mjs";

export const DEFAULTS = {
  kind: "broadleaf", // or "conifer"
  height: 9,
  foliage: "foliage",
};

/** A rounded lump of foliage of `radius`, its bottom at `at`. */
const lump = (radius, at, color, rotation) =>
  lathe([[0, 0], [0.75, 0.2], [1, 0.75], [0.8, 1.35], [0.3, 1.7], [0, 1.75]].map(([r, y]) => [r * radius, y * radius]), {
    sides: 7, at, rotation, color,
  });

function broadleaf(p) {
  const h = p.height, R = h * 0.3;
  return merge(
    cylinder({ radius: h * 0.04, radiusTop: h * 0.03, height: h * 0.45, sides: 6, color: "trunk" }),
    lump(R, [0, h * 0.33, 0], p.foliage, 0.2),
    lump(R * 0.68, [R * 0.55, h * 0.3, R * 0.25], p.foliage, 0.9),
    lump(R * 0.6, [-R * 0.45, h * 0.45, -R * 0.3], p.foliage, 1.7),
  );
}

function conifer(p) {
  const h = p.height, R = h * 0.22;
  const cone = (radius, y, height) => cylinder({ radius, radiusTop: 0, height, sides: 8, at: [0, y, 0], color: p.foliage, top: false, bottom: p.foliage });
  return merge(
    cylinder({ radius: h * 0.035, height: h * 0.25, sides: 6, color: "trunk" }),
    cone(R, h * 0.18, h * 0.42),
    cone(R * 0.78, h * 0.4, h * 0.36),
    cone(R * 0.55, h * 0.62, h * 0.38),
  );
}

/** The tree for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  if (p.kind === "broadleaf") return broadleaf(p);
  if (p.kind === "conifer") return conifer(p);
  throw new Error(`kind must be "broadleaf" or "conifer", got "${p.kind}"`);
}
