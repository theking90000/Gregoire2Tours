/**
 * obstacle.antenna — an invented radio mast: a square lattice painted in
 * red and white bands (aviation marking), guy wires to four ground anchors
 * at several levels, dishes, a platform and warning lights. Four anchors
 * keep the mast at the centre of the model's bounds (the origin).
 *
 * Metres, base centred at the origin.
 */
import { beam, box, cylinder, lathe, merge, repeat } from "../modeling/index.mjs";

export const DEFAULTS = {
  height: 72,
  bands: 9, // painted bands, alternating, starting with `colors[0]` at the bottom (odd: red at both ends)
  colors: ["obstacle", "obstacle.white"],
  side: 2.2, // width of a lattice face
  guyLevels: 3, // levels where guy wires start (0: none)
  guySpread: 0.32, // anchor distance from the mast, as a share of the height
  dishes: 2,
};

const SECTION = 3;
const POST = 0.26;
const BRACE = 0.14;

/** The mast for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  const m = p.side / 2, r = m * Math.SQRT2; // r: corner distance from the axis
  const corners = [[-m, -m], [m, -m], [m, m], [-m, m]];
  const bandHeight = p.height / p.bands;
  const colorAt = (y) => p.colors[Math.min(p.bands - 1, Math.floor(y / bandHeight)) % p.colors.length];
  const n = Math.round(p.height / SECTION), s = p.height / n;

  const parts = [
    box({ size: [p.side * 1.6, 0.6, p.side * 1.6], color: "rooftop", top: "ground" }),
    // Posts, one piece per band so that each carries its colour.
    repeat(p.bands, (b) => corners.map(([x, z]) =>
      beam([x, b * bandHeight, z], [x, (b + 1) * bandHeight, z], { width: POST, color: p.colors[b % p.colors.length] }))),
    // Zigzag braces on the four faces.
    repeat(n, (i) => corners.map((c, k) => {
      const d = corners[(k + 1) % 4];
      const [a, b] = i % 2 ? [c, d] : [d, c];
      return beam([a[0], i * s, a[1]], [b[0], (i + 1) * s, b[1]], { width: BRACE, color: colorAt((i + 0.5) * s) });
    })),
    // Top platform and warning lights.
    cylinder({ radius: r + 0.7, height: 0.4, sides: 8, at: [0, p.height, 0], color: "metal", bottom: "metal" }),
    cylinder({ radius: 0.2, radiusTop: 0.08, height: 5, sides: 4, at: [0, p.height + 0.4, 0], color: "metal" }),
    box({ size: [0.6, 0.6, 0.6], at: [0, p.height + 5.4, 0], color: "beacon" }),
    [1 / 3, 2 / 3].map((t) => corners.map(([x, z]) =>
      box({ size: [0.4, 0.4, 0.4], at: [x * 1.5, p.height * t, z * 1.5], color: "beacon", bottom: "beacon" }))),
  ];

  // Guy wires: from each level, one to each of four anchors on the ground, off the corners.
  const spread = (p.height * p.guySpread) / Math.SQRT2;
  for (let k = 0; k < 4 && p.guyLevels > 0; k++) {
    const anchor = [Math.sign(corners[k][0]) * spread, 0, Math.sign(corners[k][1]) * spread];
    parts.push(box({ size: [1.2, 0.5, 1.2], at: anchor, color: "rooftop", top: "ground" }));
    for (let l = 1; l <= p.guyLevels; l++) {
      const y = (p.height * l) / (p.guyLevels + 0.4);
      parts.push(beam([anchor[0], 0.5, anchor[2]], [corners[k][0], y, corners[k][1]], { width: 0.06, color: "metal" }));
    }
  }

  // Dishes on the upper part, facing outwards.
  for (let i = 0; i < p.dishes; i++) {
    const y = p.height * (0.8 - 0.12 * i);
    const a = (2 * Math.PI * i) / Math.max(1, p.dishes); // faces, not corners
    const dish = lathe([[0, 0], [1.1, 0.35], [1.25, 0.55], [0, 0.2]], { sides: 8, color: "obstacle.white" })
      .map(([x, yy, z]) => [x, z, yy]) // turn the dish to face +z (mirror swaps the winding back below)
      .scale([-1, 1, 1]);
    parts.push(dish.rotateY(a).translate([(m + 0.3) * Math.sin(a), y, (m + 0.3) * Math.cos(a)]));
  }
  return merge(parts);
}
