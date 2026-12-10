/**
 * cimes-skybridge — an invented skybridge of the world of peaks (C08 T2,
 * `P`): from a concrete core beside the grid, it reaches over one, two or
 * three lanes (three: from a core on each side). Its underside is
 * CIMES.duckBottom metres above the floor, like the crane's jib and the
 * helicopter's module: the plane ducks under it. Its top is the roof's
 * height (CIMES.roof): too tall to be jumped, like a roof (decision 3: one
 * role).
 *
 * Three kinds, one role and one collision box (decision 8):
 *   - "bridge": a glazed corridor of several floors, coral frame;
 *   - "sign": a big billboard hung under a girder (one lane);
 *   - "gondola": a window cleaners' cradle and its netted scaffold, hung
 *     under a davit (one lane).
 * Each shows a big arrow down in relief per lane on both faces (decision
 * 11) and
 * hazard stripes along its underside.
 *
 * Metres. Like every tower of the peaks, y = 0 is the cut. Built with the
 * grid's edge on the core's side at x = 0 and the lanes towards -x; the
 * model is then recentred on its bounds (C02): collision(params) gives its
 * one box in the model's coordinates, the span over the lanes, whose +x
 * face is the grid's edge (the world places it there).
 */
import { beam, box, dodgeArrow, merge, recentredBoxes, repeat } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { LANES } from "../lanes.mjs";

export const DEFAULTS = {
  lanes: 1, // lanes covered from the core's side: 1, 2 or 3 (3: a core on each side)
  kind: "bridge", // "bridge", "sign" or "gondola" (one lane)
  frame: "obstacle", // the bridge's frame, the sign's border, the scaffold's nets
};

const S = LANES.laneSpacing;
const DEPTH = 8; // along z: the span the plane ducks under, whatever its kind
const TIP_GAP = 1; // the free end stops short of the next lane
const CORE = { gap: 4, width: 14, depth: 22, over: 36 }; // beside the grid; its top over the roof
const GIRDER = 3; // the sign's and the gondola's girder, under the top
const STRIPE = 6; // hazard stripes along the underside

/** The concrete core beside the grid, its inner face `CORE.gap` past the edge at x = 0. */
function core(side) {
  const top = fromFloor(CIMES.roof + CORE.over);
  const detail = fromFloor(CIMES.detailFrom);
  const x = side * (CORE.gap + CORE.width / 2);
  return merge(
    box({ size: [CORE.width, top, CORE.depth], at: [x, 0, 0], color: "cimes.concrete", top: "cimes.trim" }),
    repeat(Math.floor((top - detail) / 6), (i) =>
      box({ size: [CORE.width + 0.3, 1.8, CORE.depth + 0.3], at: [x, detail + i * 6, 0], color: "cimes.glass", top: false })),
    box({ size: [CORE.width + 0.8, 1.4, CORE.depth + 0.8], at: [x, top - 1.4, 0], color: "obstacle", top: "obstacle" }),
    box({ size: [1, 1, 1], at: [x, top, 0], color: "beacon" }),
  );
}

/** Yellow and graphite stripes along the underside, from x0 to x1, `depth` deep. */
function stripes(x0, x1, y, depth) {
  const n = Math.max(1, Math.round((x1 - x0) / STRIPE)), w = (x1 - x0) / n;
  return repeat(n, (i) => {
    const color = i % 2 ? "cimes.graphite" : "obstacle.yellow";
    return box({ size: [w + 0.02, 1.6, depth + 0.4], at: [x0 + (i + 0.5) * w, y, 0], color, top: false, bottom: color });
  });
}

/**
 * An arrow down in relief on both faces of each covered lane: on the
 * surfaces at z = ±face, standing out by `relief` (past the frames).
 */
function arrows(p, y, face, height, relief, sink = 0.1) {
  return repeat(p.lanes, (i) =>
    dodgeArrow({ direction: "down", height, side: "both", depth: 2 * face, relief, sink, at: [-(i + 0.5) * S, y, 0] }));
}

/** Stay cables from the core's top to the free end, on both faces. */
function stays(tip, y) {
  const from = fromFloor(CIMES.roof + CORE.over) - 4;
  return [-1, 1].map((sz) => [
    beam([CORE.gap, from, sz * (DEPTH / 2 - 1)], [tip + 2, y, sz * (DEPTH / 2 - 1)], { width: 0.6, color: "metal" }),
    beam([CORE.gap, from - 6, sz * (DEPTH / 2 - 1)], [(tip + CORE.gap) / 2, y, sz * (DEPTH / 2 - 1)], { width: 0.5, color: "metal" }),
  ]);
}

/** The glazed corridor, from the tip to inside the core. */
function bridge(p, tip, end) {
  const y0 = fromFloor(CIMES.duckBottom), y1 = fromFloor(CIMES.roof);
  const len = end - tip, mid = (tip + end) / 2;
  const floors = 5, storey = (y1 - y0 - 4) / floors;
  return merge(
    box({ size: [len, 2.4, DEPTH], at: [mid, y0, 0], color: "cimes.graphite", bottom: "cimes.graphite", top: false }),
    stripes(tip, 0, y0, DEPTH),
    box({ size: [len, y1 - y0 - 4.4, DEPTH - 0.6], at: [mid, y0 + 2.4, 0], color: "glazing.dark", top: false }),
    repeat(floors, (i) => box({ size: [len, 0.9, DEPTH + 0.3], at: [mid, y0 + 2 + i * storey, 0], color: p.frame, top: "cimes.trim", bottom: p.frame })),
    box({ size: [len, 2, DEPTH + 0.6], at: [mid, y1 - 2, 0], color: p.frame, top: "cimes.trim", bottom: p.frame }),
    // Posts along the faces, every half lane.
    repeat(Math.floor(len / (S / 2)) + 1, (i) => box({ size: [1.2, y1 - y0 - 2.4, DEPTH + 0.2], at: [Math.min(tip + 0.6 + i * (S / 2), end - 0.6), y0 + 2.4, 0], color: p.frame, top: false })),
    // On the glass, out past the slabs and the posts.
    arrows(p, y0 + 3.2, (DEPTH - 0.6) / 2, 15, 0.7),
  );
}

/** The girder the sign and the gondola hang from, from the tip into the core. */
function girder(tip, end) {
  const y1 = fromFloor(CIMES.roof);
  return merge(
    box({ size: [end - tip, GIRDER, 4], at: [(tip + end) / 2, y1 - GIRDER, 0], color: "obstacle.yellow", bottom: "obstacle.yellow", top: "cimes.trim" }),
    repeat(Math.floor((end - tip) / 8), (i) => box({ size: [0.6, GIRDER + 0.1, 4.2], at: [tip + 4 + i * 8, y1 - GIRDER, 0], color: "cimes.graphite", top: false })),
    box({ size: [0.9, 0.9, 0.9], at: [tip + 0.5, y1, 0], color: "beacon" }),
  );
}

/** A billboard box hung under the girder: border, a blank face each side, the arrows. */
function sign(p, tip) {
  const y0 = fromFloor(CIMES.duckBottom), y1 = fromFloor(CIMES.roof);
  const top = y1 - GIRDER - 3, x = tip / 2, w = -tip - 4;
  return merge(
    box({ size: [w, top - y0, DEPTH], at: [x, y0, 0], color: p.frame, top: p.frame, bottom: p.frame }),
    [-1, 1].map((sz) => box({ size: [w - 3, top - y0 - 4.4, 0.2], at: [x, y0 + 2.6, sz * DEPTH / 2], color: "glazing.dark", top: false })),
    stripes(x - w / 2, x + w / 2, y0, DEPTH),
    [-1, 1].map((sx) => [-1, 1].map((sz) => beam([x + sx * (w / 2 - 3), top, sz * (DEPTH / 2 - 1)], [x + sx * (w / 2 - 3), y1 - GIRDER, sz * 1.5], { width: 0.4, color: "metal" }))),
    // On the sign's face (0.1 m out of the box).
    arrows(p, y0 + 3.4, DEPTH / 2 + 0.1, 16, 0.4, 0.15),
  );
}

/** A window cleaners' cradle and the netted scaffold over it, hung under the davit. */
function gondola(p, tip) {
  const y0 = fromFloor(CIMES.duckBottom), y1 = fromFloor(CIMES.roof);
  const top = y1 - GIRDER, x = tip / 2, w = -tip - 6, d = DEPTH;
  const levels = 4, level = (top - 1 - (y0 + 3.5)) / levels;
  return merge(
    // The cradle: a yellow platform with its rail, stripes under it.
    box({ size: [w, 3.5, d], at: [x, y0, 0], color: "obstacle.yellow", top: "metal", bottom: "obstacle.yellow" }),
    stripes(x - w / 2, x + w / 2, y0, d),
    // The scaffold: posts, decks, nets on both faces (a level each).
    repeat(5, (i) => [-1, 1].map((sz) => beam([x - w / 2 + 0.5 + i * ((w - 1) / 4), y0 + 3.5, sz * (d / 2 - 0.3)], [x - w / 2 + 0.5 + i * ((w - 1) / 4), top - 1, sz * (d / 2 - 0.3)], { width: 0.6, color: "metal" }))),
    repeat(levels, (i) => [
      box({ size: [w, 0.6, d], at: [x, y0 + 3.5 + (i + 1) * level - 0.6, 0], color: "obstacle.yellow", bottom: "obstacle.yellow" }),
      // The nets, a little behind the posts (never coplanar with them).
      [-1, 1].map((sz) => box({ size: [w - 1.2, level - 1.6, 0.2], at: [x, y0 + 3.5 + i * level + 0.5, sz * (d / 2 - 0.35)], color: p.frame, top: false })),
    ]),
    // Hoist ropes up to the davit.
    [-1, 1].map((sx) => beam([x + sx * (w / 2 - 1), top - 1, 0], [x + sx * (w / 2 - 1), top, 0], { width: 0.4, color: "metal" })),
    // On the nets, out past the posts and the decks.
    arrows(p, y0 + 4.2, d / 2 - 0.25, 15, 0.6),
  );
}

/** The parts of the skybridge, the grid's edge at x = 0 (before recentring). */
function parts(params) {
  const p = { ...DEFAULTS, ...params };
  if (![1, 2, 3].includes(p.lanes)) throw new Error(`skybridge: lanes must be 1, 2 or 3, got ${p.lanes}`);
  if (!["bridge", "sign", "gondola"].includes(p.kind)) throw new Error(`skybridge: unknown kind "${p.kind}"`);
  if (p.kind !== "bridge" && p.lanes !== 1) throw new Error(`skybridge: a ${p.kind} covers one lane`);
  const both = p.lanes === 3;
  const tip = both ? -3 * S : -p.lanes * S + TIP_GAP; // the far end
  const end = CORE.gap + 1; // inside the core
  const y0 = fromFloor(CIMES.duckBottom), y1 = fromFloor(CIMES.roof);
  const body = p.kind === "bridge"
    ? bridge(p, both ? tip - end : tip, end)
    : merge(girder(tip, end), p.kind === "sign" ? sign(p, tip) : gondola(p, tip));
  return {
    mesh: merge(body, core(1), both ? core(-1).translate([tip, 0, 0]) : stays(tip, y1)),
    // The span over the lanes only: the cores stand beside the grid, out of
    // the plane's reach, and its front is the span's (the world puts it on
    // the row).
    boxes: [{ min: [tip, y0, -DEPTH / 2], max: [0, y1, DEPTH / 2] }],
  };
}

/** The skybridge for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  return parts(params).mesh;
}

/** Its collision box in the model's coordinates (recentred): the span over the lanes. */
export function collision(params) {
  const { mesh, boxes } = parts(params);
  return recentredBoxes(mesh, boxes);
}
