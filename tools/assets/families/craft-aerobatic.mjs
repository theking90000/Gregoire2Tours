/** C48 competition monoplane. Bubble canopy, spatted wheels, deep low wing. */
import { beam, loft, merge } from "../modeling/index.mjs";
import { fin, fuselage, mirror, pair, propeller, tyre } from "./craft-airframe.mjs";
import { decoratedWing } from "./craft-paint.mjs";
import { drumZ, round, tip } from "./craft-shapes.mjs";

export const DEFAULTS = {
  piece: "body", // or propeller
  body: "#EA344A", // skin and wheel spats
  main: "#252C4A", // wing and canopy arches
  accent: "#F7F1DE", // cowling and speed stripes
  pattern: "sunburst",
};

const Y = 6.28, HUB = 18.92;
const EXHAUST = { x: 3.58, y: 5.88, z0: 10.1 };

function canopy(p) {
  const shape = [
    [-7.53, 1.8, 1.73, 6.56], [-5.64, 3.28, 4.12, 8.13],
    [-3.29, 4.02, 5.84, 8.48], [-1.77, 4.41, 6.14, 8.73],
    [-1.45, 4.49, 6.18, 8.73], [0.21, 4.75, 6.29, 8.81],
    [2.26, 4.77, 6.16, 8.78], [3.17, 4.72, 5.99, 8.73],
    [3.48, 4.65, 5.92, 8.69], [5.67, 4.25, 4.78, 8.49],
    [7.6, 3.01, 3.15, 8.22], [8.52, 1.43, 1.83, 8.18],
  ];
  return loft(shape.map((s) => round(...s, 24)), {
    color: (k, j) => {
      const side = Math.min(k + 1, 23 - k);
      if (j === 0 || j === 3 || j === 7 || side > 5) return p.main;
      if (side === 2) return "chaser.canopy";
      return side <= 1 ? "glazing.dark" : "port.navy";
    },
  });
}

function engine(p) {
  const shape = [
    [11.46, 6.08, 5.88], [12.31, 6.9, 6.62], [12.56, 7.18, 6.85],
    [14.3, 7.29, 6.97], [16.4, 6.99, 6.79], [17.27, 6.28, 6],
    [17.66, 5.78, 5.46], [18, 4.74, 4.48], [18.12, 4.19, 3.94],
  ];
  const cowl = loft(shape.map(([z, w, h]) => round(z, w, h, Y, 28)), {
    color: (k, j) => ["intake.dark", "chrome.dark", p.main, p.body, p.body,
      p.accent, p.accent, "chrome"][j], front: "intake.dark",
  });
  return merge(cowl,
    drumZ({ y: Y, z0: 17.94, z1: HUB, radius: 0.54, sides: 16, color: "chrome.dark" }),
    mirror(merge(
      [-0.5, 0.42].map((dy) => drumZ({ x: 1.56, y: Y + dy, z0: 18.06, z1: 18.26,
        radius: 0.32, sides: 10, color: "chrome.dark", ends: "chaser" })),
      drumZ({ ...EXHAUST, z1: 13.42, radius: 0.39, sides: 12, color: "chrome.dark", ends: "intake.dark" }),
    )),
  );
}

function gear(p) {
  const spat = loft([
    tip(5.36, 1.61, 16), round(7.86, 1.36, 1.64, 1.8, 16),
    round(9.92, 2.11, 2.36, 2.18, 16), round(11.25, 1.92, 1.98, 2.14, 16),
    round(12.32, 1.08, 1.25, 1.97, 16), tip(12.72, 1.84, 16),
  ], {
    color: (k) => {
      const side = Math.min(k + 1, 15 - k);
      return side < 3 ? p.body : side === 3 ? p.accent : p.main;
    },
  });
  return merge(
    mirror(merge(
      beam([2, 4.81, 8.76], [5.52, 2.14, 9.91], { width: 0.54, depth: 1.32, color: p.main }),
      tyre(5.52, 9.91, 1.53, 1.19), spat.translate([5.52, 0, 0]),
    )),
    fin({ ...p, pattern: "stripes", body: p.main }, [
      [2.41, 0, -19.2, -17.92, 0.51], [4.57, 0, -19.74, -12.06, 0.93],
    ]),
    beam([0, 2.67, -18.54], [0, 0.88, -19.55], { width: 0.43, depth: 0.57, color: "chaser" }),
    tyre(0, -19.55, 0.87, 0.7),
  );
}

export function build(params) {
  const p = { ...DEFAULTS, ...params };
  if (p.piece === "propeller") return propeller();
  if (p.piece !== "body") throw new Error(`craft-aerobatic: unknown piece "${p.piece}"`);
  return merge(
    fuselage(p, [
      [-20.64, 0.33, 0.58, 4.75, 0.53], [-19.22, 1.44, 1.76, 4.76, 0.5],
      [-15.81, 2.08, 2.27, 4.89, 0.44], [-10.65, 3.45, 3.53, 5.23, 0.15],
      [-6.19, 4.51, 4.88, 5.71, -0.12], [0, 5.83, 5.96, 6.14, -0.45],
      [4.1, 6.43, 6.48, Y, -0.42], [8.41, 6.68, 6.55, Y, -0.14],
      [11.46, 6.4, 6.29, Y, 0.31], [12.63, 6.16, 5.9, Y, 0.46],
    ]),
    canopy(p), engine(p), gear(p),
    decoratedWing(p, [
      [0, 4.45, -1.02, 11.6, 1.92], [10, 4.21, 0.06, 11.41, 1.53],
      [18.77, 4.16, 1.42, 10.35, 1.19], [20.68, 4.23, 2.31, 9.78, 1.04],
      [21.91, 4.35, 3.75, 8.83, 0.87], [22.42, 4.43, 5.57, 7.23, 0.43],
    ]),
    fin(p, [
      [4.75, 0, -21.21, -11.64, 1.25], [8.14, 0, -22.45, -14.04, 1.11],
      [10.33, 0, -22.52, -15.36, 1.04], [11.88, 0, -21.82, -16.3, 0.92],
      [12.9, 0, -20.41, -17.38, 0.68], [13.24, 0, -19.32, -18.18, 0.32],
    ]),
    decoratedWing({ ...p, pattern: "stripes" }, [
      [0, 4.82, -21.82, -13.46, 0.86], [4.2, 4.82, -21.48, -13.82, 0.72],
      [7.6, 4.82, -20.47, -15, 0.67], [8.81, 4.82, -19.54, -16.2, 0.52],
      [9.31, 4.82, -18.46, -17.61, 0.35],
    ]),
  );
}

export function rig() {
  return {
    trails: pair(21.91, 4.35, 4.04), explosion: [0, Y, 2], nozzles: pair(EXHAUST.x, EXHAUST.y, EXHAUST.z0),
    parts: { propeller: { at: [0, Y, HUB], axis: [0, 0, 1], speed: 20 } },
  };
}
