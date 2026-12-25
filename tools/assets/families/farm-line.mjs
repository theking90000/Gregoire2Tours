/** A distribution line. The grid edge lies at x = 0. A short reach is
 * cantilevered from that side only, a full span has a second tower.
 * The sign on each lane is visible from both directions. */
import { Mesh, beam, box, dodgeArrow, merge, recentredBoxes, repeat } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { LANES } from "../lanes.mjs";

export const DEFAULTS = {
  lanes: 1,
  low: false, // jump instead of duck
  cable: true, // hanging cable or rigid crossbar
  board: 17, // height of the raised marker
};

const floor = fromFloor(0);
const pitch = LANES.laneSpacing;

export function marker(x, y, width, height, depth, up, coarse) {
  const size = height * 0.81;
  const arrow = dodgeArrow({ direction: up ? "up" : "down", at: [x, y + (height - size) / 2, 0],
    height: size, side: "both", depth });
  const panel = box({ size: [width, height, depth], at: [x, y, 0], color: "farm.signal", bottom: "farm.door" });
  if (coarse) {
    return merge(panel, new Mesh(arrow.triangles.filter(({ p }) => p.every((v) => Math.abs(v[2]) > depth / 2))));
  }
  const inset = width * 0.34;
  return merge(
    panel, arrow,
    [-1, 1].map((s) => box({ size: [width * 0.11, height * 0.95, depth + 0.34],
      at: [x + s * inset, y + height * 0.025, 0], color: "obstacle.amber" })
      .map(([u, v, w]) => [u + (v - y - height / 2) * 0.19, v, w])),
  );
}

export function lattice(width, depth, height, count, color) {
  const corner = (sx, sz, k) => {
    const fraction = k / count;
    const inset = 0.45 * (1 - 0.63 * fraction);
    return [sx * width * inset, height * fraction, sz * depth * inset];
  };
  return merge(
    [-1, 1].map((s) => [-1, 1].map((t) => [
      beam(corner(s, t, 0), corner(s, t, count), { width: width / 10, color, ends: color }),
      repeat(count, (i) => beam(corner(s, t, i), corner(-s, t, i + 1), { width: width / 15, color })),
    ])),
    repeat(count, (i) => [-1, 1].map((s) =>
      beam(corner(s, 1, i), corner(s, -1, i + 1), { width: width / 15, color }))),
  );
}

function pylon(height, coarse) {
  const base = box({ size: [20, floor + 5, 15], color: "metal" });
  if (coarse) return merge(base, box({ size: [14, height, 12], at: [0, floor, 0],
    topScale: 0.47, color: "farm.window" }));
  return merge(
    base,
    lattice(16, 11, height - 6, 4, "farm.window").translate([0, floor + 4, 0]),
    box({ size: [9, 3, 8], at: [0, floor + height - 3, 0], color: "metal", bottom: "farm.window" }),
  );
}

function parts(params, coarse) {
  const { lanes, low, cable, board } = { ...DEFAULTS, ...params };
  const full = lanes === 3;
  const span = lanes * pitch - (full ? 0 : 1);
  const bottom = fromFloor(low ? CIMES.loadBottom : CIMES.duckBottom);
  const top = fromFloor(low ? CIMES.duckBottom : CIMES.roof);
  const depth = cable ? 8 : 7.7;
  const height = low ? 12.5 : board;
  const tower = pylon(low ? 21 : 47, coarse);
  const start = 13, end = -span - (full ? 13 : 0);
  const y = low ? bottom + 6 : top - 1.6;
  const drop = full && cable ? 5 : 0;
  const mesh = merge(
    tower.translate([13, 0, 0]), full && tower.translate([-span - 13, 0, 0]),
    repeat(4, (i) => {
      const point = (k) => [start + (end - start) * k / 4, y - drop * Math.sin(Math.PI * k / 4), 0];
      return beam(point(i), point(i + 1), { width: cable ? 1.65 : 3.2, color: "farm.wire" });
    }),
    repeat(lanes, (i) => {
      const x = -(i + 0.5) * pitch;
      const attachment = y - drop * Math.sin(Math.PI * (x - start) / (end - start));
      return merge(
        marker(x, bottom, 27, height, depth, low, coarse),
        !low && box({ size: [3.7, attachment - bottom - height + 0.6, 4],
          at: [x, bottom + height, 0], color: "farm.wire" }),
        !coarse && !low && box({ size: [6, 2.4, 5], at: [x, bottom + height + 1.6, 0], color: "metal" }),
      );
    }),
    !coarse && !full && beam([start, floor + (low ? 13 : 30), 0], [end + 4, y, 0],
      { width: 1.25, color: "farm.window" }),
  );
  return { mesh, bounds: { min: [-span, bottom, -depth / 2], max: [0, top, depth / 2] } };
}

export const build = (params) => parts(params, false).mesh;
export const silhouette = (params) => parts(params, true).mesh;
export function collision(params) {
  const { mesh, bounds } = parts(params, false);
  return recentredBoxes(mesh, [bounds]);
}
