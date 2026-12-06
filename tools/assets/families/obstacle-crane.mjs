/**
 * obstacle.crane — an invented construction crane: concrete base, square lattice
 * mast, slewing platform and cab, A-frame head with tie bars, a triangular
 * lattice jib with its trolley and hook, a counter-jib with counterweights,
 * warning lights.
 *
 * Metres, base centred at the origin; the jib points along `slew`
 * (radians from +x, counter-clockwise seen from above).
 */
import { beam, box, merge, repeat } from "../modeling/index.mjs";
import { railing } from "./parts.mjs";

export const DEFAULTS = {
  // Top of the mast: 48 m puts the jib (49 to 50.7 m) in the middle of the
  // grid's high altitude (41 to 59 m, lanes.mjs), and its head under 59 m.
  height: 48,
  jib: 40, // length of the jib
  counterJib: 13,
  hookDrop: 4, // hook cable under the trolley: the hook stays in the high altitude
  trolley: 0.6, // trolley position along the jib, 0 … 1
  slew: 0,
  color: "obstacle.yellow",
};

const SECTION = 2.6; // lattice section length
const MAST = 2; // mast width
const CHORD = 0.28;
const BRACE = 0.16;

/** Square lattice mast: corner posts and a zigzag on each face. */
function mastLattice(p, y0) {
  const h = p.height - y0;
  const n = Math.round(h / SECTION);
  const s = h / n, m = MAST / 2;
  const corners = [[-m, -m], [m, -m], [m, m], [-m, m]];
  return merge(
    corners.map(([x, z]) => beam([x, y0, z], [x, p.height, z], { width: CHORD, color: p.color })),
    repeat(n, (i) => corners.map(([x, z], k) => {
      const [x2, z2] = corners[(k + 1) % 4];
      const [a, b] = i % 2 ? [[x, z], [x2, z2]] : [[x2, z2], [x, z]];
      return beam([a[0], y0 + i * s, a[1]], [b[0], y0 + (i + 1) * s, b[1]], { width: BRACE, color: p.color });
    })),
  );
}

/** Triangular lattice jib from x = 0 to x = length at height y (two bottom chords, one top chord). */
function jibLattice(p, y, length) {
  const n = Math.round(length / SECTION);
  const s = length / n, half = 0.8, rise = 1.7;
  const bottom = (x, side) => [x, y, side * half];
  const top = (x) => [x, y + rise, 0];
  return merge(
    beam(bottom(0, -1), bottom(length, -1), { width: CHORD, color: p.color }),
    beam(bottom(0, 1), bottom(length, 1), { width: CHORD, color: p.color }),
    beam(top(0), top(length - s), { width: CHORD, color: p.color }),
    beam(top(length - s), bottom(length, 0), { width: CHORD, color: p.color }),
    repeat(n, (i) => {
      const x0 = i * s, x1 = Math.min((i + 1) * s, length);
      const upper = i + 1 < n ? top(x1) : top(x0);
      return [-1, 1].map((side) => beam(bottom(x0, side), upper, { width: BRACE, color: p.color }));
    }),
    repeat(n, (i) => beam(bottom(i * s, -1), bottom(i * s, 1), { width: BRACE, color: p.color })),
  );
}

/** The crane for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  const base = 1.5;
  const y = p.height; // platform level
  const head = y + 1 + 7;
  const trolleyX = p.jib * p.trolley;
  const upper = merge(
    // Slewing platform and cab (front of the jib, facing +z).
    box({ size: [3.4, 1, 3.4], at: [0, y, 0], color: "metal", bottom: "metal" }),
    box({ size: [2.2, 2.2, 2], at: [1.2, y - 2.4, 2.1], color: "obstacle.white", bottom: "obstacle.white" }),
    box({ size: [2.26, 0.9, 2.06], at: [1.2, y - 1.2, 2.1], color: "glazing", top: false }),
    // A-frame head.
    [[-1.2, -1.2], [1.2, -1.2], [1.2, 1.2], [-1.2, 1.2]].map(([x, z]) => beam([x, y + 1, z], [0, head, 0], { width: CHORD, color: p.color })),
    // Jib and counter-jib.
    jibLattice(p, y + 1, p.jib),
    box({ size: [p.counterJib, 0.5, 2], at: [-p.counterJib / 2, y + 1, 0], color: p.color, bottom: p.color }),
    railing([-p.counterJib, y + 1.5, 1], [-1.7, y + 1.5, 1], { color: p.color, spacing: 2.2 }),
    railing([-p.counterJib, y + 1.5, -1], [-1.7, y + 1.5, -1], { color: p.color, spacing: 2.2 }),
    repeat(3, (i) => box({ size: [1.1, 2.6, 2.2], at: [-p.counterJib + 0.7 + i * 1.2, y - 0.8, 0], color: "rooftop", bottom: "rooftop" })),
    // Tie bars from the head.
    beam([0, head, 0], [p.jib * 0.62, y + 2.7, 0], { width: 0.12, color: "metal" }),
    beam([0, head, 0], [-p.counterJib + 0.5, y + 1.5, 0], { width: 0.12, color: "metal" }),
    // Trolley, cable and hook block.
    box({ size: [1.4, 0.6, 1.8], at: [trolleyX, y + 0.4, 0], color: "metal", bottom: "metal" }),
    beam([trolleyX, y + 0.4, 0], [trolleyX, y + 0.4 - p.hookDrop, 0], { width: 0.08, color: "metal" }),
    box({ size: [0.9, 1.2, 0.6], at: [trolleyX, y - 0.8 - p.hookDrop, 0], color: "obstacle", bottom: "obstacle" }),
    // Warning lights: head and jib tip.
    box({ size: [0.5, 0.5, 0.5], at: [0, head, 0], color: "beacon" }),
    box({ size: [0.45, 0.45, 0.45], at: [p.jib, y + 1, 0], color: "beacon", bottom: "beacon" }),
  ).rotateY(p.slew);
  return merge(
    box({ size: [6, base, 6], color: "rooftop", top: "ground" }),
    mastLattice(p, base),
    upper,
  );
}
