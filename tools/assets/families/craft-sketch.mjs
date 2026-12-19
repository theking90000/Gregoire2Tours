/**
 * craft-sketch — rough sketches of the hangar's other candidate crafts
 * (C33 T1, decision 1: not chosen, kept on the board to keep the door
 * open), in simple shapes and one livery each, at the airliner's scale:
 *   - "seaplane": a high wing with two engines, two big floats;
 *   - "bizjet": a slim business jet, swept wings, two engines at the back,
 *     a T-tail;
 *   - "glider": very long thin wings, a slim body, a T-tail, one wheel;
 *   - "blimp": a small airship, its gondola under it, four fins, two
 *     propellers on the gondola.
 * Built only in the gallery (crafts.mjs, SKETCHES), never in the game.
 *
 * Colours (sRGB hex): `body`, `main`, `accent`, as for the real crafts.
 * Metres, base on y = 0, nose towards +z.
 */
import { beam, box, extrude, lathe, loft, merge } from "../modeling/index.mjs";
import { alongZ, drumZ, round, tip, wheel } from "./craft-shapes.mjs";

export const DEFAULTS = {
  kind: "seaplane", // "seaplane", "bizjet", "glider" or "blimp"
  body: "#F4F1E8",
  main: "#2D6A4F",
  accent: "#E8590C",
};

/** A flat wing panel: planform [x, z] for x ≥ 0, mirrored, `thick` metres from y. */
function panel(plan, y, thick, color) {
  const right = extrude(plan, { height: thick, at: [0, y, 0], color, top: color, bottom: color });
  return merge(right, right.scale([-1, 1, 1]));
}

/** A fin: profile [height, z] stood up at x = 0 from y, `thick` metres. */
const fin = (profile, y, thick, color) =>
  extrude(profile, { height: thick }).paint(color).map(([u, h, z]) => [thick / 2 - h, u + y, z]);

/** A plain fuselage from z0 (tail) to z1 (nose): `w` × `h` at its widest, axis at `y`. */
function fuselage({ z0, z1, w, h, y, color, nose = color }) {
  const L = z1 - z0;
  return loft([
    tip(z0, y + h * 0.3),
    round(z0 + L * 0.1, w * 0.35, h * 0.4, y + h * 0.2),
    round(z0 + L * 0.55, w, h, y),
    round(z0 + L * 0.85, w * 0.95, h * 0.9, y - h * 0.03),
    round(z1 - L * 0.03, w * 0.45, h * 0.4, y - h * 0.1),
    tip(z1, y - h * 0.12),
  ], { color: (k, j) => (j === 4 ? nose : color) });
}

function seaplane(p) {
  const y = 6.9;
  return merge(
    fuselage({ z0: -22, z1: 20, w: 7, h: 6.4, y, color: p.body, nose: p.main }),
    panel([[0, 6], [22, 6], [22.6, 1], [0, 0]], y + 3, 0.9, p.main),
    panel([[0, -21.4], [8, -21.4], [8, -18], [0, -16.6]], y + 1, 0.5, p.main),
    fin([[0, -22], [0, -15.6], [6, -19.6], [6, -22.6]], y + 1, 0.5, p.accent),
    [-1, 1].map((s) => [
      drumZ({ x: s * 8, y: y + 2.6, z0: -2, z1: 7.5, radius: 1.6, sides: 8, color: p.body }),
      box({ size: [0.3, 6.4, 0.9], at: [s * 8, y - 0.6, 8.8], color: "#8B5A2B" }), // a still propeller
      // The floats and their struts.
      loft([tip(-15, 2.2, 8), round(-10, 4.8, 3.8, 2.1, 8), round(10, 5.4, 4.2, 2.1, 8), tip(17, 2.8, 8)], { color: p.accent }).translate([s * 6.5, 0, 0]),
      beam([s * 2.5, y - 2, 6], [s * 6.5, 2.6, 6], { width: 0.4, color: "metal" }),
      beam([s * 2.5, y - 2, -4], [s * 6.5, 2.6, -4], { width: 0.4, color: "metal" }),
    ]),
  );
}

function bizjet(p) {
  const y = 5.4;
  return merge(
    fuselage({ z0: -22, z1: 23.5, w: 6.4, h: 6, y, color: p.body, nose: p.body }),
    box({ size: [6.5, 0.8, 34], at: [0, y + 0.2, 0], color: p.main, top: false }), // a cheatline
    panel([[0, 6], [20, -6], [21.5, -8], [21.5, -9.6], [0, -2]], y - 2.2, 0.8, p.body),
    fin([[0, -22], [0, -13], [6.4, -18.6], [6.4, -22.8]], y + 2.4, 0.6, p.main),
    panel([[0, -23.4], [8, -24], [8, -22.6], [0, -19.6]], y + 8.6, 0.6, p.main),
    [-1, 1].map((s) => drumZ({ x: s * 5.2, y: y + 0.8, z0: -15, z1: -6, radius: 1.6, radiusEnd: 1.3, sides: 8, color: p.accent })),
    [-1, 1].map((s) => wheel({ x: s * 3.2, z: -2, radius: 0.9, width: 0.7 })),
    wheel({ x: 0, z: 17, radius: 0.8, width: 0.6 }),
  );
}

function glider(p) {
  const y = 4.6;
  return merge(
    fuselage({ z0: -23, z1: 19, w: 5, h: 5.6, y, color: p.body, nose: p.body }),
    loft([round(4, 2.8, 2.4, y + 2.4, 8), round(12, 2.6, 2.2, y + 2.0, 8), tip(15, y + 1.2, 8)], { color: "chaser.canopy" }),
    panel([[0, 7], [23, 4], [23, 2.6], [0, -1]], y + 2.2, 0.7, p.body),
    panel([[18.5, 4.32], [23, 4], [23, 2.6], [18.5, 2.98]], y + 2.92, 0.06, p.accent),
    fin([[0, -23], [0, -17], [7.5, -20.6], [7.5, -23.6]], y + 1.6, 0.5, p.main),
    panel([[0, -24.2], [7.5, -24], [7.5, -22.6], [0, -21.6]], y + 9, 0.5, p.main),
    // Fat cartoon side pods under the wings, to fill the box seen from behind.
    [-1, 1].map((s) => drumZ({ x: s * 7, y: y + 0.6, z0: -8, z1: 10, radius: 2.2, radiusEnd: 1.4, sides: 8, color: p.main })),
    wheel({ x: 0, z: 2, radius: 1.3, width: 0.8 }),
  );
}

function blimp(p) {
  const y = 8.6, r = 6.8;
  // The envelope: a profile turned about y, laid along z.
  const envelope = alongZ(lathe([[0, 0], [3.2, 1.2], [5.6, 5], [r, 13], [r, 26], [5.2, 38], [2.4, 44.2], [0, 46]], { sides: 12, color: p.body }), [0, y, -23]);
  return merge(
    envelope,
    // A band of the main colour round its waist.
    alongZ(lathe([[r + 0.06, 0], [r + 0.06, 4]], { sides: 12, color: p.main }), [0, y, 2]),
    [0, 1, 2, 3].map((i) => fin([[0, -22.4], [0, -12], [5.6, -17.2], [5.8, -22.6]], 0, 0.5, p.accent)
      .translate([0, 3, 0])
      .map(([x, yy, z]) => {
        const a = Math.PI / 4 + (i * Math.PI) / 2, c = Math.cos(a), s = Math.sin(a);
        return [c * x - s * yy, s * x + c * yy + y, z];
      })),
    // The gondola under it, its two propellers on outriggers.
    box({ size: [4.6, 3.2, 12], at: [0, y - r - 1.6, 2], color: p.main, top: p.main, bottom: p.main }),
    box({ size: [4.7, 1.2, 8], at: [0, y - r - 1.0, 3], color: "chaser.canopy" }),
    [-1, 1].map((s) => [
      beam([s * 2.3, y - r - 1, -2], [s * 7.5, y - r - 1, -2], { width: 0.4, color: "metal" }),
      drumZ({ x: s * 7.8, y: y - r - 1, z0: -4, z1: 0, radius: 0.9, sides: 8, color: p.body }),
      box({ size: [5.2, 0.6, 0.3], at: [s * 7.8, y - r - 1.3, -4.4], color: "#8B5A2B" }),
    ]),
    // A landing wheel under the gondola.
    wheel({ x: 0, z: 2, radius: 0.7, width: 0.6, y: 0.7 }),
  );
}

const KINDS = { seaplane, bizjet, glider, blimp };

/** The sketch for `params` (DEFAULTS overridden). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  if (!(p.kind in KINDS)) throw new Error(`craft-sketch: unknown kind "${p.kind}" (${Object.keys(KINDS).join(", ")})`);
  return KINDS[p.kind](p);
}
