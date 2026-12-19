/**
 * craft-flying-wing — the hangar's flying wing (C33): an invented,
 * futuristic tailless wing at the airliner's scale: a chevron planform
 * blended into a flat central body, a smoked canopy, two engines buried
 * in the back, winglets at the tips, and strips of light (the `accent`)
 * along its edges and in the exhausts. Nothing spins (decision 5 is not
 * needed): its life is in its lights. No real aircraft or marking.
 *
 * `piece`: "body" only (kept for the crafts' common interface).
 *
 * Livery colours (sRGB hex, crafts.mjs): `body` (the skin), `main`
 * (stripes on top, winglets, engine fairings), `accent` (the lights:
 * leading-edge strips, exhausts, winglet edges). The accent is a light: it
 * should be bright, and never the dodge arrows' cyan (palette `dodge`).
 *
 * Metres, wheels on y = 0, nose towards +z.
 */
import { beam, extrude, loft, merge } from "../modeling/index.mjs";
import { drumZ, round, tip, upper, wheel } from "./craft-shapes.mjs";

export const DEFAULTS = {
  piece: "body", // "body" only
  body: "#EEF1F5", // the skin
  main: "#3D5AFE", // stripes, winglets, fairings
  accent: "#FF4FA3", // the lights
};

const WING_Y = 4.6; // the wing's mid-plane
const THICK = 1.0; // the outer wing's thickness
const HALF = 21.8; // half-span to the winglets
const BODY_Y = 5.0; // the central body's axis height

/** Half the planform (x ≥ 0), nose to the tip and back to the centre's trailing notch: [x, z]. */
const PLAN = [[0, 23], [6, 13], [HALF, -6], [HALF, -11], [14.5, -9.5], [8, -15], [0, -11.5]];

/** The leading edge from the body to the tip (where the light strip runs). */
const EDGE = [[6, 13], [HALF, -6]];

function wings(p) {
  const right = extrude(PLAN, { height: THICK, at: [0, WING_Y - THICK / 2, 0], color: p.body, top: p.body, bottom: p.body });
  const left = right.scale([-1, 1, 1]);
  return merge(right, left);
}

/** A thin strip on the wing's top (at `y`), along a line from a to b ([x, z], x > 0) and `width` behind it; mirrored. */
function strip([a, b], width, y, color) {
  const d = [b[0] - a[0], b[1] - a[1]], l = Math.hypot(...d);
  const n = [(-d[1] / l) * width, (d[0] / l) * width];
  const contour = [a, b, [b[0] - n[0], b[1] - n[1]], [a[0] - n[0], a[1] - n[1]]]; // behind the line
  const right = extrude(contour, { height: 0.12, at: [0, y, 0], color, top: color });
  return merge(right, right.scale([-1, 1, 1]));
}

function centre(p) {
  const S = 12;
  const sections = [
    round(-13.6, 9, 3.8, BODY_Y + 0.2, S),
    round(-6, 12, 5.4, BODY_Y + 0.3, S),
    round(4, 11, 5.4, BODY_Y + 0.3, S),
    round(13, 7.4, 4.0, BODY_Y + 0.1, S),
    round(20, 3.6, 2.2, BODY_Y - 0.1, S),
    tip(23.6, BODY_Y - 0.3, S),
  ];
  const color = (k, j) => (j === 1 && upper(k, S) ? p.main : p.body);
  return loft(sections, { color, back: "chaser.dark" });
}

function canopy() {
  const S = 8;
  return loft([tip(3, BODY_Y + 2.6, S), round(6, 3.0, 2.2, BODY_Y + 2.6, S), round(10.5, 2.6, 1.6, BODY_Y + 2.3, S), tip(14.5, BODY_Y + 1.8, S)], {
    color: "#1C2333", // smoked glass
  });
}

function engines(p) {
  return [-1, 1].map((s) => [
    // A fairing on the back in the skin's colour, a stripe of `main` along it,
    // its intake dark, its exhaust a light.
    drumZ({ x: s * 4.2, y: BODY_Y + 2.0, z0: -12.4, z1: -2.4, radius: 1.5, radiusEnd: 1.25, sides: 8, color: p.body, ends: p.body }),
    drumZ({ x: s * 4.2, y: BODY_Y + 2.0, z0: -9.5, z1: -4.5, radius: 1.56, radiusEnd: 1.45, sides: 8, color: p.main, ends: false }),
    drumZ({ x: s * 4.2, y: BODY_Y + 2.0, z0: -2.4, z1: -1.8, radius: 1.25, radiusEnd: 1.0, sides: 8, color: "chaser.dark" }),
    drumZ({ x: s * 4.2, y: BODY_Y + 2.0, z0: -13.2, z1: -12.4, radius: 1.0, radiusEnd: 1.5, sides: 8, color: p.accent }),
  ]);
}

function winglets(p) {
  const fin = (color, contour, thick) => extrude(contour, { height: thick }).paint(color);
  // Profiles [height, z], stood up at the tip (x = HALF), leant outwards.
  const stand = (mesh, x) => mesh.map(([u, h, z]) => [x + (0.25 - h) + u * 0.15, u + WING_Y + THICK / 2 - 0.1, z]);
  const one = merge(
    stand(fin(p.main, [[0, -11], [0, -5.6], [4.2, -10.4], [4.2, -12.6]], 0.5), HALF - 0.25),
    stand(fin(p.accent, [[4.2, -12.6], [4.2, -10.4], [4.8, -11.0], [4.8, -12.9]], 0.5), HALF - 0.25),
  );
  return merge(one, one.scale([-1, 1, 1]));
}

function gear() {
  return merge(
    beam([0, BODY_Y - 1.6, 14.5], [0, 1.2, 14.5], { width: 0.45, color: "metal" }),
    wheel({ x: 0, z: 14.5, radius: 1.2, width: 0.9 }),
    [-1, 1].map((s) => [
      beam([s * 5.8, BODY_Y - 2.2, -2.6], [s * 6.2, 1.4, -2.6], { width: 0.55, color: "metal" }),
      wheel({ x: s * 6.2, z: -2.6, radius: 1.4, width: 1.1 }),
    ]),
  );
}

function body(p) {
  return merge(
    wings(p),
    centre(p),
    canopy(),
    engines(p),
    winglets(p),
    gear(),
    // The lights along the leading edges, and a stripe of `main` behind them.
    strip(EDGE, 0.7, WING_Y + THICK / 2, p.accent),
    strip([[HALF - 0.2, -11], [15, -9.6]], 0.5, WING_Y + THICK / 2, p.accent),
    drumZ({ y: BODY_Y - 0.3, z0: 23.2, z1: 23.9, radius: 0.5, radiusEnd: 0.2, sides: 6, color: p.accent }),
    strip([[9.8, 4], [HALF - 0.6, -9.2]], 1.4, WING_Y + THICK / 2, p.main),
  );
}

/** The flying wing for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  if (p.piece === "body") return body(p);
  throw new Error(`craft-flying-wing: unknown piece "${p.piece}" (body)`);
}

/** The points the game needs (see craft-biplane.mjs, rig): the winglets' feet for the trails; nothing spins. */
export function rig() {
  const tipAt = (s) => [s * HALF, WING_Y, -9];
  // The afterburner's flames: out of the buried engines' exhausts.
  const nozzle = (s) => [s * 4.2, BODY_Y + 2.0, -13.2];
  return { trails: [tipAt(1), tipAt(-1)], explosion: [0, BODY_Y, 2], nozzles: [nozzle(1), nozzle(-1)], parts: {} };
}
