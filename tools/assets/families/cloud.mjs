/**
 * cloud — a low-poly cumulus (C16 T3, decision 7): a cluster of rounded
 * puffs on a flat base, in the style of the rest (flat faces, vertex
 * colours, no texture, opaque). Shelved (models.mjs, SHELVED): the user
 * chose no clouds in C16; kept to be brought back.
 *
 * Metres, base centred at the origin.
 */
import { lathe, merge } from "../modeling/index.mjs";

export const DEFAULTS = {
  width: 50, // x, metres: the cluster's spread
  depth: 30, // z
  height: 30, // the tallest puff
  puffs: 6, // how many
  seed: 1, // another seed, another cluster
  sides: 7, // faces around each puff
  color: "cloud",
  shade: "cloud.shade", // the flat base and the puffs' lower band
};

// A tiny deterministic generator (the same seed, the same cloud).
function generator(seed) {
  let s = (seed * 2654435761) >>> 0;
  return () => {
    s = (s + 0x6d2b79f5) >>> 0;
    let t = s;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

/** One puff: a dome of radius `r` and height `h` on a flat base, at [x, 0, z]. */
function puff(x, z, r, h, p, turn) {
  const profile = [[0, 0], [r * 0.9, 0], [r, h * 0.25], [r * 0.88, h * 0.6], [r * 0.55, h * 0.88], [0, h]];
  return lathe(profile, {
    sides: p.sides,
    at: [x, 0, z],
    rotation: turn,
    color: (_, band) => (band <= 1 ? p.shade : p.color),
  });
}

/** The cloud for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  const random = generator(p.seed);
  const puffs = [];
  // The biggest in the middle, smaller ones spread along x, a few behind.
  for (let i = 0; i < p.puffs; i++) {
    const t = p.puffs === 1 ? 0 : (i / (p.puffs - 1)) * 2 - 1; // -1 … 1 along x
    const size = 1 - 0.55 * Math.abs(t) + 0.15 * (random() - 0.5);
    const r = Math.min(p.width, p.depth) * 0.42 * size;
    const x = t * (p.width / 2 - r * 0.8);
    const z = (random() - 0.5) * (p.depth - 2 * r) * 0.9;
    puffs.push(puff(x, z, r, p.height * size * (0.85 + 0.3 * random()), p, random() * Math.PI));
  }
  return merge(...puffs);
}
