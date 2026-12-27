/** C48 heavy freighter. Four underwing engines and a wide H-tail over the ramp. */
import { beam, loft, merge, prism } from "../modeling/index.mjs";
import { cockpit, fin, fuselage, mirror, pair, turbofan, tyre, windows } from "./craft-airframe.mjs";
import { decoratedWing } from "./craft-paint.mjs";
import { round, tip } from "./craft-shapes.mjs";

export const DEFAULTS = {
  piece: "body",
  body: "#F4F1E8", // hold and fairings
  main: "#234160", // wing and nacelles
  accent: "#F1A72C", // stripes and engine rings
  pattern: "stripes",
};

const INNER = [8.44, 5.84, -2.96];
const OUTER = [15.51, 5.48, -5.23];

function hold(p) {
  return merge(
    fuselage(p, [
      [-22.25, 0.94, 1.21, 8.29, -0.07], [-21.22, 2.67, 2.12, 8.21, -0.14],
      [-18.52, 4.77, 3.64, 8.14, -0.26], [-15.15, 7.59, 5.29, 7.89, -0.4],
      [-11.87, 9.16, 7.18, 7.21, -0.23], [-9.52, 9.97, 8.83, 6.61, -0.11],
      [-6.6, 10.36, 9.47, 6.41], [11.84, 10.36, 9.47, 6.41],
      [15.35, 10, 9.19, 6.41, 0.04], [18.38, 9, 8.34, 6.21, 0.16],
      [20.39, 7.34, 6.57, 6.13, 0.2], [21.72, 5.4, 4.94, 5.99, 0.14],
      [22.56, 3.46, 3.28, 5.98], [22.95, 1.78, 1.76, 5.97], [23.06, 0, 0, 5.96],
    ]),
    cockpit(p, [
      [8.3, 5.5, 5.08, 7.82], [11.64, 7.3, 7.14, 8.44], [15.27, 8.18, 7.28, 8.59],
      [15.65, 8.23, 7.29, 8.59], [17.71, 8.31, 6.89, 8.35], [19.42, 7.59, 5.7, 7.75],
      [20.6, 5.45, 4.19, 7.01],
    ]),
    windows({ x: 5.16, y: 7.05, from: 6.67, count: 3, pitch: 1.86, width: 0.94, height: 1.2 }),
    // The aft cargo door follows the upsweep of the hold.
    mirror(merge(
      beam([2.35, 6.58, -16.81], [3.38, 3.24, -9.93], { width: 0.42, depth: 0.51, color: p.main }),
      beam([2.24, 6.06, -15.85], [2.41, 5.16, -14.14], { width: 0.37, depth: 0.68, color: p.accent }),
    )),
  );
}

function tail(p) {
  return merge(
    decoratedWing({ ...p, pattern: "stripes", body: p.main }, [
      [0, 8.67, -22.11, -14.32, 1.32], [11.86, 8.67, -22.6, -16.07, 0.97],
      [13.1, 8.67, -22.41, -16.74, 0.66],
    ]),
    mirror(fin(p, [
      [6.19, -11.78, -21.91, -17.11, 0.5], [6.79, -11.81, -22.38, -16.24, 0.69],
      [8.68, -11.91, -22.62, -14.44, 1.13], [14.68, -12.77, -23.22, -18.46, 0.62],
      [15.32, -12.86, -23.16, -19.23, 0.43],
    ])),
  );
}

function gear(p) {
  const fairing = loft([
    tip(-10.22, 3.76, 14), round(-7.3, 2.79, 2.68, 3.45, 14),
    round(-4.38, 3.22, 2.97, 3.39, 14), round(1.81, 3.22, 2.97, 3.39, 14),
    round(5.09, 2.69, 2.58, 3.45, 14), tip(7.11, 3.73, 14),
  ], { color: (k) => Math.min(k + 1, 13 - k) > 3 ? p.main : p.body });
  return merge(
    mirror(merge(
      fairing.translate([4.32, 0, 0]),
      [-4.3, -1.51].map((z) => [
        tyre(4.76, z, 1.29, 1.42),
        beam([4.26, 1.22, z], [4.26, 3.01, z], { width: 0.62 }),
      ]),
    )),
    tyre(0, 15.58, 1.05, 1.49),
    beam([0, 1.06, 15.58], [0, 2.97, 15.78], { width: 0.52 }),
  );
}

function engine(p, at, length, radius, wingY) {
  const [x, y, z] = at;
  const base = y + radius * 0.69;
  const pylon = prism([[2.45, base], [7.73, base], [5.67, wingY], [1.32, wingY]], {
    length: 0.94, color: p.main,
  }).map(([u, h, v]) => [x - v, h, z + u]);
  return merge(pylon, turbofan(p, ...at, length, radius, 16));
}

export function build(params) {
  const p = { ...DEFAULTS, ...params };
  if (p.piece !== "body") throw new Error(`craft-cargo: unknown piece "${p.piece}"`);
  return merge(
    hold(p), tail(p), gear(p),
    decoratedWing(p, [
      [0, 10.26, -6.34, 9.65, 2.25], [5.26, 10.07, -5.85, 7.51, 1.86],
      [17.71, 8.69, -8.13, 0.42, 1.36], [22.31, 8.18, -8.76, -2.88, 0.98],
      [22.97, 8.12, -8.57, -3.74, 0.67],
    ]),
    mirror(merge(engine(p, INNER, 10.63, 2.39, 9.69), engine(p, OUTER, 9.21, 2.03, 8.91))),
  );
}

export function rig() {
  return { trails: pair(22.31, 8.18, -8.54), explosion: [0, 6.41, 1], nozzles: pair(...INNER), parts: {} };
}
