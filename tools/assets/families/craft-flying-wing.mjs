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
 * wing patterns, nacelles, winglet edges). The accent is a light: it
 * should be bright, and never the dodge arrows' cyan (palette `dodge`).
 *
 * Metres, wheels on y = 0, nose towards +z.
 */
import { beam, extrude, loft, merge } from "../modeling/index.mjs";
import { drumZ, round, tip, upper, wheel } from "./craft-shapes.mjs";
import { decoratedWing } from "./craft-paint.mjs";
import { turbofan } from "./craft-airframe.mjs";

export const DEFAULTS = {
  pattern: "chevron",
  piece: "body", // "body" only
  body: "#EEF1F5", // the skin
  main: "#3D5AFE", // stripes, winglets, fairings
  accent: "#FF4FA3", // the lights
};

const WING_Y = 4.6; // the wing's mid-plane
const THICK = 1.0; // the outer wing's thickness
const HALF = 21.8; // half-span to the winglets
const BODY_Y = 5.0; // the central body's axis height

function wings(p) {
  return decoratedWing({ ...p, main: p.body, body: p.main }, [
    [0, WING_Y, -11.5, 23, 3.6], [6, WING_Y, -14.1, 13, 2.95],
    [8, WING_Y, -15, 10.6, 2.45], [14.5, WING_Y, -9.5, 2.8, 1.45],
    [HALF, WING_Y, -11, -6, THICK],
  ]);
}

function centre(p) {
  const S = 32;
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
  const S = 24;
  return loft([tip(3, BODY_Y + 2.6, S), round(6, 3.0, 2.2, BODY_Y + 2.6, S), round(10.5, 2.6, 1.6, BODY_Y + 2.3, S), tip(14.5, BODY_Y + 1.8, S)], {
    color: (k, j) => j === 0 ? "chrome.dark" : k <= 2 || k >= S - 4 ? "chaser.canopy" : "port.navy",
  });
}

function engines(p) {
  return [-1, 1].map((s) => turbofan(p, s * 4.2, BODY_Y + 2, -13.2, 11.4, 1.58));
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
    drumZ({ y: BODY_Y - 0.3, z0: 23.2, z1: 23.9, radius: 0.5, radiusEnd: 0.2, sides: 6, color: p.accent }),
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
