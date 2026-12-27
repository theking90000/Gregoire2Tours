/** C48 twin floatplane. The high wing leaves room for two propellers above the floats. */
import { beam, loft, merge } from "../modeling/index.mjs";
import { cockpit, fin, fuselage, mirror, pair, propeller, windows } from "./craft-airframe.mjs";
import { decoratedWing } from "./craft-paint.mjs";
import { round, tip } from "./craft-shapes.mjs";

export const DEFAULTS = {
  piece: "body", // or left, right
  body: "#F4F1E8", // cabin and float decks
  main: "#2D6A4F", // wing and hulls
  accent: "#E8590C", // waterline and cowling
  pattern: "wave",
};

const X = 9.25, Y = 9.48, HUB = 12.8;

function cabin(p) {
  return merge(
    fuselage(p, [
      [-22.4, 0.61, 0.76, 8.67, -0.3], [-21, 1.57, 1.58, 8.5, -0.36],
      [-16.1, 3.46, 3.02, 8.25, -0.22], [-10, 5.41, 5.13, 7.72, 0.07],
      [-6.4, 6.62, 6.42, 7.38, 0.03], [-4.7, 6.95, 6.9, 7.31],
      [10.5, 6.95, 6.9, 7.31], [13.2, 6.81, 6.42, 7.19, -0.08],
      [15.4, 6.04, 5.25, 6.94, -0.04], [16.9, 5.34, 4.65, 6.88, 0.04],
      [18.5, 4.31, 3.7, 6.85, 0.15], [19.9, 2.45, 2.33, 6.89, 0.22],
      [20.46, 1.18, 1.22, 6.94, 0.24], [20.65, 0, 0, 6.96],
    ]),
    windows({ x: 3.47, y: 7.97, from: -3.2, count: 5, pitch: 2.87, width: 2, height: 1.77 }),
    cockpit(p, [
      [8.8, 4.8, 4.32, 7.68], [10.1, 6.81, 5.65, 7.95], [13.1, 6.97, 5.47, 7.96],
      [13.39, 6.93, 5.46, 7.92], [15.9, 6.23, 4.55, 7.55], [17.41, 5.12, 3.54, 7.2],
      [18.34, 3.58, 2.4, 6.99],
    ]),
  );
}

/** Long fine stern, a step at the keel and an upswept bow on each float. */
function pontoon(p) {
  const shape = [
    [-16.6, 1.01, 1.22, 2.35], [-14.45, 2.38, 1.86, 2.22],
    [-10, 3.29, 2.57, 2.01], [-4.4, 4.2, 3.11, 1.87],
    [-1.34, 4.36, 3.13, 1.87], [-1.28, 4.36, 3.51, 1.68],
    [6, 4.36, 3.52, 1.69], [12.4, 4.21, 3.31, 1.89],
    [15.92, 3.57, 2.72, 2.18], [18.6, 2.08, 1.78, 2.66], [20.4, 0, 0, 3.39],
  ];
  const hull = loft(shape.map((s) => round(...s, 16)), {
    color: (k) => {
      const side = Math.min(k + 1, 15 - k);
      return side < 3 ? p.body : side <= 4 ? p.accent : p.main;
    },
    back: p.main,
  });
  return merge(
    hull.translate([6.7, 0, 0]),
    [-3.61, 9.5].map((z) => [
      beam([6.7, 3.04, z], [1.71, 5.11, z], { width: 0.52, depth: 0.68, color: p.main }),
      beam([6.7, 3.04, z], [4.25, 1.94, z], { width: 0.29, color: "chrome.dark" }),
    ]),
    beam([5.45, 3.01, -3.61], [2.28, 5.12, 9.5], { width: 0.18, color: "chrome.dark" }),
    // The wing brace ends behind the propeller disc.
    beam([2.59, 5.45, 2.65], [14.5, 10.83, 4.37], { width: 0.43, depth: 0.74, color: p.main }),
  );
}

function engine(p) {
  const rings = [
    [-3, 0.95], [-1.7, 1.78], [0, 2.41], [3.7, 3.25], [7, 3.62],
    [9.18, 3.73], [9.65, 3.91], [11.77, 3.91], [12.15, 3.72], [12.34, 3.23],
  ];
  return loft(rings.map(([z, d]) => round(z, d, d, Y, 20)), {
    color: (k, j) => ["chaser", "chrome.dark", p.main, p.body, p.body,
      "chrome", p.accent, p.accent, "chrome.light"][j],
    back: "intake.dark", front: "intake.dark",
  }).translate([X, 0, 0]);
}

export function build(params) {
  const p = { ...DEFAULTS, ...params };
  if (p.piece === "left" || p.piece === "right") return propeller();
  if (p.piece !== "body") throw new Error(`craft-seaplane: unknown piece "${p.piece}"`);
  return merge(
    cabin(p), mirror(merge(pontoon(p), engine(p))),
    [-3.61, 9.5].map((z) => beam([-5.4, 1.94, z], [5.4, 1.94, z], { width: 0.29 })),
    decoratedWing(p, [
      [0, 10.42, -1.32, 9.31, 1.47], [11.5, 10.63, -0.78, 8.91, 1.2],
      [20.42, 11.02, 0.35, 7.93, 0.87], [22.38, 11.11, 1.21, 7.48, 0.67],
      [22.96, 11.16, 2.76, 6.32, 0.35],
    ]),
    fin(p, [
      [8.24, 0, -22.45, -12.98, 1.14], [10.8, 0, -22.65, -15.75, 0.96],
      [14.24, 0, -22.31, -17.67, 0.73], [15.03, 0, -21.76, -18.44, 0.5],
      [15.3, 0, -21.21, -19.28, 0.3],
    ]),
    decoratedWing({ ...p, pattern: "stripes", body: p.main }, [
      [0, 8.33, -22.39, -15.26, 0.95], [7.03, 8.33, -22.32, -16.12, 0.67],
      [8.7, 8.41, -21.65, -16.99, 0.5], [9.35, 8.46, -20.34, -18.52, 0.24],
    ]),
  );
}

export function rig() {
  const hub = (s) => ({ at: [s * X, Y, HUB], axis: [0, 0, 1], speed: s * 16 });
  return {
    trails: pair(22.38, 11.11, 1.67), explosion: [0, 7.31, 2], nozzles: pair(X, Y, -3),
    parts: { left: hub(1), right: hub(-1) },
  };
}
