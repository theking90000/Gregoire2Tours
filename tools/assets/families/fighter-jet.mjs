/**
 * fighter-jet — the invented fighter jet that chases the plane after a bump
 * (C10, decision 4): low-poly with flat faces, a sober livery, a silhouette far from the player's airliner so that it reads at a
 * glance: a flat chined body, a bubble canopy, swept wings, two fins canted
 * outwards, two nozzles. No real aircraft, air force or marking.
 *
 * Drawn at a reference length of about 21 m (a real fighter is 15 to 19 m),
 * then scaled to `length`. Colours are settings (the liveries to choose
 * from are variants in models.mjs): a skin, a belly (two-tone), a touch
 * where the game's camera, behind and above, sees it (fin tips, wing tips),
 * an optional stripe along the spine, the canopy.
 *
 * Metres, base centred at the origin, nose towards +z.
 */
import { cylinder, extrude, loft, merge } from "../modeling/index.mjs";

export const DEFAULTS = {
  length: 26, // nose to nozzles, metres (span ≈ 0.6 × length); bigger than a real fighter to read beside the 48 m airliner
  finCant: 22, // the fins lean outwards by this many degrees
  body: "chaser", // skin: top and sides
  belly: "chaser", // underside of the body and wings (another role: two-tone)
  dark: "chaser.dark", // intake mouths, nozzles
  accent: "chaser.amber", // fin tips and wing tips
  stripe: "chaser", // the spine between canopy and fins (the body's role: no stripe)
  canopy: "chaser.canopy",
};

/**
 * A chined cross-section of the body at `z`: sharp edges on the sides (the
 * chines, at height y), a flat top `top` above them, a narrower belly
 * `bottom` below; seen from the front, counter-clockwise.
 */
function section(z, w, top, bottom, y = 0) {
  return {
    z,
    points: [
      [w / 2, y], [w * 0.38, y + top * 0.7], [w * 0.18, y + top], [-w * 0.18, y + top],
      [-w * 0.38, y + top * 0.7], [-w / 2, y], [-w * 0.25, y - bottom], [w * 0.25, y - bottom],
    ],
  };
}
const point = (z, y, n) => ({ z, points: Array.from({ length: n }, () => [0, y]) });

/**
 * The body, back to nose. Sides of a section: 2 the flat top (the spine
 * stripe), 5 to 7 the belly.
 */
function body(p) {
  const sections = [
    section(-9.6, 3.0, 0.75, 0.7),
    section(-7.5, 3.6, 0.9, 0.8),
    section(-4, 4.0, 1.0, 0.85),
    section(0.5, 3.8, 1.05, 0.85),
    section(3.5, 3.0, 0.95, 0.75),
    section(6, 1.9, 0.75, 0.6, 0.02),
    section(8.2, 1.1, 0.45, 0.4, 0.05),
    point(10, 0.1, 8),
  ];
  const paint = (k, j) => {
    if (k === 2 && j >= 1 && j <= 3) return p.stripe;
    return k >= 5 ? p.belly : p.body;
  };
  return loft(sections, { color: paint, back: p.dark });
}

/** The bubble canopy and the fairing behind it, sunk in the body's top. */
function canopy(p) {
  const s = (z, w, y, h) => ({ z, points: [[w / 2, y], [w * 0.35, y + h], [-w * 0.35, y + h], [-w / 2, y]] });
  return loft([point(-3, 0.95, 4), s(1.8, 1.3, 0.8, 0.65), s(3.6, 1.5, 0.7, 0.85), s(5.5, 1.35, 0.5, 0.72), point(7.2, 0.5, 4)], {
    color: (k, j) => (j === 0 ? p.body : p.canopy),
  });
}

/**
 * Air intakes under the chines: a duct that grows out of the body's side
 * towards the front, its mouth dark.
 */
function intakes(p) {
  const duct = (z, x, w, h) => ({ z, points: [[x + w / 2, -0.05], [x - w / 2, -0.05], [x - w / 2, -0.05 - h], [x + w / 2, -0.05 - h]] });
  return [-1, 1].map((s) => loft([duct(-3, s * 1.3, 0.4, 0.45), duct(0, s * 1.45, 0.9, 0.75), duct(3.9, s * 1.45, 0.9, 0.75)], {
    color: (k) => (k === 2 ? p.belly : p.body), // side 2: the bottom
    front: p.dark,
  }));
}

/** A flat panel of planform `contour` ([x, z] points) and `thickness`, at height y. */
const panel = (contour, thickness, y, color, top, bottom) =>
  extrude(contour, { height: thickness, at: [0, y - thickness / 2, 0], color, top, bottom });

/**
 * One side's swept wing and tailplane (x > 0); the wing tip painted on top.
 * Edges: the wing's leading edge runs from (1.6, 2.5) to (6.4, -4.6).
 */
function rightWings(p) {
  return merge(
    panel([[1.2, 2.8], [5.6, -3.42], [5.6, -5.98], [1.2, -6.45]], 0.3, -0.1, p.body, p.body, p.belly),
    panel([[5.6, -3.42], [6.4, -4.6], [6.4, -5.9], [5.6, -5.98]], 0.24, -0.1, p.body, p.accent, p.belly),
    panel([[1.2, -6.9], [4.6, -9.6], [4.6, -10.5], [1.2, -10.1]], 0.2, -0.05, p.body, p.body, p.belly),
  );
}

/**
 * The right fin, canted outwards: its profile ([height, z] points) drawn
 * flat, stood up in the y-z plane, leant by `finCant`. The top band in the
 * accent colour.
 */
function rightFin(p) {
  const t = 0.25;
  const stand = (mesh) => mesh.map(([u, s, z]) => [-s + t / 2, u, z]); // (x, y) → (-y, x): a quarter turn about z
  const lower = extrude([[0, -4.8], [0, -9.7], [3, -10.13], [3, -7.37]], { height: t, color: p.body, bottom: p.body });
  const upper = extrude([[3, -7.37], [3, -10.13], [4.2, -10.3], [4.2, -8.4]], { height: t, color: p.accent, bottom: p.accent });
  const a = (p.finCant * Math.PI) / 180, c = Math.cos(a), si = Math.sin(a);
  return stand(merge(lower, upper)).map(([x, y, z]) => [x * c + y * si + 1.2, -x * si + y * c + 0.75, z]);
}

/** Two nozzles at the back, pointing -z. */
function nozzles(p) {
  return [-1, 1].map((s) => cylinder({ radius: 0.62, radiusTop: 0.54, height: 1.3, sides: 8, color: p.dark })
    .map(([x, y, z]) => [x + s * 0.75, z, -y - 9.4])); // the axis turned from +y to -z
}

/** The jet for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  const right = merge(rightWings(p), rightFin(p));
  const jet = merge(body(p), canopy(p), intakes(p), nozzles(p), right, right.scale([-1, 1, 1]));
  const { min, max } = jet.bounds();
  const k = p.length / (max[2] - min[2]);
  return jet.translate([0, -min[1], 0]).scale(k); // resting on y = 0, like every model
}
