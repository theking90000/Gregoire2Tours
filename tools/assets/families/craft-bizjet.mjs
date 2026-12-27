/** C48 business jet. A low swept wing, two aft jets and a high T-tail. */
import { beam, loft, merge } from "../modeling/index.mjs";
import { cockpit, fin, fuselage, mirror, pair, turbofan, tyre, windows } from "./craft-airframe.mjs";
import { decoratedWing } from "./craft-paint.mjs";
import { round, tip } from "./craft-shapes.mjs";

export const DEFAULTS = {
  piece: "body",
  body: "#F6F6F4", // cabin
  main: "#1E2A44", // wing and nacelles
  accent: "#B08D57", // belt and engine rings
  pattern: "chevron",
};

const JET = [5.8, 6.15, -16.3];

function cabin(p) {
  return merge(
    fuselage(p, [
      [-22.9, 0.6, 0.6, 7.3, 0.52], [-21, 1.65, 1.45, 7.15, 0.53],
      [-16.5, 3.28, 3, 6.68, 0.5], [-12, 4.82, 4.5, 6.04, 0.37],
      [-9, 5.65, 5.3, 5.67, 0.18], [-5.9, 6, 5.8, 5.5], [11.5, 6, 5.8, 5.5],
      [14, 5.85, 5.6, 5.43, -0.02], [16.4, 5.24, 4.88, 5.21, -0.06],
      [18.5, 4.18, 3.52, 4.9, -0.12], [20.7, 2.92, 2.38, 4.66, -0.12],
      [22.25, 1.7, 1.48, 4.56], [23.06, 0.95, 0.8, 4.53], [23.46, 0, 0, 4.52],
    ]),
    windows({ x: 2.99, y: 6.02, from: -4.5, count: 7, pitch: 2.35, width: 1.13, height: 1.42 }),
    cockpit(p, [
      [11, 3, 3.2, 6.2], [12.6, 5, 4.5, 6.28], [15.15, 5.62, 4.58, 6.21],
      [15.42, 5.6, 4.54, 6.19], [17.6, 5.05, 3.58, 5.82], [19.25, 3.81, 2.45, 5.3],
      [20.3, 1.3, 1.12, 4.82],
    ]),
  );
}

function tail(p) {
  return merge(
    fin(p, [
      [6.9, 0, -22.52, -10.6, 1.18], [9, 0, -22.2, -13.6, 1.02],
      [14.85, 0, -22.85, -18.58, 0.7],
    ]),
    decoratedWing({ ...p, pattern: "stripes", body: p.main }, [
      [0, 14.76, -22.15, -16.9, 0.83], [7, 14.95, -23.8, -20.6, 0.55],
      [8.52, 15, -23.91, -21.46, 0.36], [8.88, 15, -23.75, -22.08, 0.2],
    ]),
    loft([tip(-23.51, 14.72, 12), round(-21.8, 1.21, 1.22, 14.72, 12),
      round(-19.1, 1.06, 1.15, 14.72, 12), tip(-16, 14.72, 12)], { color: p.accent }),
  );
}

export function build(params) {
  const p = { ...DEFAULTS, ...params };
  if (p.piece !== "body") throw new Error(`craft-bizjet: unknown piece "${p.piece}"`);
  return merge(
    cabin(p), tail(p),
    decoratedWing(p, [
      [0, 3.66, -4.2, 7.4, 1.62], [5.7, 3.51, -5.2, 3.64, 1.28],
      [19.9, 5.07, -11.85, -8.13, 0.58], [21, 5.42, -12.16, -9.1, 0.52],
      [21.7, 6.18, -12.44, -10.03, 0.5], [22.65, 9.18, -13.8, -12.46, 0.35],
    ]),
    mirror(merge(
      turbofan(p, ...JET, 9.26, 1.98),
      beam([1.54, 6.1, -9], [4.52, 6.15, -11.2], { width: 3.85, depth: 0.8, color: p.body }),
      tyre(4, -1.42, 1.22, 1.07),
      beam([3.96, 1.22, -1.42], [3.45, 3.65, -1.01], { width: 0.39 }),
    )),
    tyre(0, 15.2, 0.98, 0.87),
    beam([0, 0.97, 15.2], [0, 3.2, 15.65], { width: 0.35 }),
  );
}

export function rig() {
  return { trails: pair(21, 5.42, -11.9), explosion: [0, 5.5, 1], nozzles: pair(...JET), parts: {} };
}
