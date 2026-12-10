/**
 * cimes-scaffold — an invented building site's scaffold of the world of
 * peaks (C08 T3, `s` and `S`): from a tower under construction beside the
 * grid, a scaffold reaches over one, two or three lanes (three: from a tower
 * on each side), like the skybridge from its core. Yellow tubes, wooden
 * decks, orange safety nets on both faces (no gap that reads as a way
 * through: the whole scaffold is one collision box), striped toe boards.
 *
 * Two kinds, one role each (decision 3), from heights already played
 * (decision 4, CIMES):
 *   - low (`s`): a scaffold walkway from CIMES.loadBottom (the helicopter's
 *     load) up to CIMES.duckBottom: it catches the plane riding and ducked,
 *     a jump clears it. Propped from below by struts down into the tower
 *     (nothing over it: the plane jumps there). An arrow up per lane.
 *   - high (`S`): a scaffold bridge, its deck's underside at
 *     CIMES.duckBottom (like `H`, `G` and `P`), its lifts up to the roof's
 *     height (CIMES.roof, like `P`): too tall to be jumped, the plane ducks
 *     under it. Held by stays from the tower's top (nothing under it). An
 *     arrow down per lane.
 *
 * The arrows (dodgeArrow, C08 decision 11) stand in relief on the
 * scaffold's own net, both faces, never coplanar with another face.
 *
 * Metres. Like every tower of the peaks, y = 0 is the cut. Built with the
 * grid's edge on the tower's side at x = 0 and the lanes towards -x; the
 * model is then recentred on its bounds (C02): collision(params) gives its
 * one box in the model's coordinates, the scaffold over the lanes, whose +x
 * face is the grid's edge (the world places it there, like a skybridge).
 */
import { beam, box, dodgeArrow, merge, recentredBoxes, repeat } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { LANES } from "../lanes.mjs";

export const DEFAULTS = {
  lanes: 1, // lanes covered from the tower's side: 1, 2 or 3 (3: a tower on each side)
  high: false, // false: the low walkway (`s`, jump it); true: the high bridge (`S`, duck under it)
};

const S = LANES.laneSpacing;
const TIP_GAP = 1; // the free end stops short of the next lane
const TUBE = 0.5; // standards and ledgers
const TOE = 1.6; // the striped toe board along the bottom
const STRIPE = 6;
// Layers along z from the middle out, on each face: no two faces of
// different parts in one plane (the user saw the crane's arrows flicker).
const DECK = 2.0; // the decks, behind the nets
const NET_Z = 2.2; // the nets' middle; 0.2 thick
const NET = 0.2;
// The arrows: sunk 0.1 into the nets' faces, 0.4 proud of them (dodgeArrow's).
const TOE_Z = 3.15; // the toe boards' faces, through the standards
const STANDARD_Z = 3.0; // the standards' middle (faces at ±0.25)
const LEDGER_Z = 3.6; // the ledgers and the guardrail, outside the standards
const REACH = LEDGER_Z + TUBE / 2; // the box's half depth
const TOWER = { gap: 4, width: 16, depth: 24, over: 30, storey: 4.5, open: 3 }; // beside the grid

/** The scaffold's heights over the surface: [bottom, top]. */
const band = (high) => (high ? [CIMES.duckBottom, CIMES.roof] : [CIMES.loadBottom, CIMES.duckBottom]);

/**
 * The tower under construction beside the grid, its inner face `TOWER.gap`
 * past the edge at x = 0: concrete floors, the top ones still open (bare
 * columns, an orange net), a beacon.
 */
function tower(side) {
  const top = fromFloor(CIMES.roof + TOWER.over), detail = fromFloor(CIMES.detailFrom);
  const x = side * (TOWER.gap + TOWER.width / 2), w = TOWER.width, d = TOWER.depth;
  const shell = top - TOWER.open * TOWER.storey; // where the walls stop
  const floors = Math.floor((top - detail) / TOWER.storey);
  return merge(
    box({ size: [w, shell, d], at: [x, 0, 0], color: "cimes.concrete", top: "cimes.concrete" }),
    // Slab edges up the finished part, open floors over it.
    repeat(floors, (i) => {
      const y = detail + i * TOWER.storey;
      return y < shell
        ? box({ size: [w + 0.4, 0.8, d + 0.4], at: [x, y, 0], color: "cimes.trim", top: false })
        : box({ size: [w + 0.6, 0.6, d + 0.6], at: [x, y, 0], color: "cimes.concrete", top: "cimes.concrete", bottom: "cimes.slate" });
    }),
    [-1, 1].flatMap((sx) => [-1, 1].map((sz) =>
      box({ size: [1.2, top - shell, 1.2], at: [x + sx * (w / 2 - 0.8), shell, sz * (d / 2 - 0.8)], color: "cimes.slate", top: "cimes.slate" }))),
    // The safety net around the floor being built.
    [-1, 1].map((sz) => box({ size: [w + 1.2, TOWER.storey - 1, 0.2], at: [x, top - 2 * TOWER.storey + 0.6, sz * (d / 2 + 0.5)], color: "scaffold.net", top: false })),
    [-1, 1].map((sx) => box({ size: [0.2, TOWER.storey - 1, d + 1.2], at: [x + sx * (w / 2 + 0.5), top - 2 * TOWER.storey + 0.6, 0], color: "scaffold.net", top: false })),
    box({ size: [1, 1, 1], at: [x, top, 0], color: "beacon" }),
  );
}

/** A scaffold from x0 to x1 (x0 < x1), from y0 to y1 (model coordinates), its lifts' heights. */
function scaffold(x0, x1, y0, y1, lifts, lanes, up) {
  const mid = (x0 + x1) / 2, len = x1 - x0;
  // Standards every quarter of a lane, but at the lanes' middles (the arrows').
  const standards = [x0 + 0.3, x1 - 0.3];
  for (let k = 1; k * (S / 4) < len - 1; k++) if (k % 4 !== 2) standards.push(x1 - k * (S / 4));
  const stripes = Math.max(1, Math.round(len / STRIPE)), w = len / stripes;
  // As big as the net allows, between the standards a quarter lane away.
  const arrowHeight = Math.min(y1 - y0 - TOE - 1.5, 18), arrowWidth = Math.min(arrowHeight * 0.9, S / 2 - 3);
  return merge(
    standards.map((x) => [-1, 1].map((sz) => beam([x, y0, sz * STANDARD_Z], [x, y1, sz * STANDARD_Z], { width: TUBE, color: "obstacle.yellow", ends: "obstacle.yellow" }))),
    // A ledger along each face at every lift, and a deck of planks on it.
    lifts.map((y) => [
      [-1, 1].map((sz) => beam([x0, y, sz * LEDGER_Z], [x1, y, sz * LEDGER_Z], { width: TUBE, color: "obstacle.yellow", ends: "obstacle.yellow" })),
      box({ size: [len, 0.4, 2 * DECK], at: [mid, y - 0.5, 0], color: "scaffold.plank", top: "scaffold.plank", bottom: "scaffold.plank" }),
    ]),
    // The guardrail on top and the striped toe board along the bottom.
    [-1, 1].map((sz) => beam([x0, y1 - TUBE / 2, sz * LEDGER_Z], [x1, y1 - TUBE / 2, sz * LEDGER_Z], { width: TUBE, color: "obstacle.yellow" })),
    repeat(stripes, (i) => {
      const color = i % 2 ? "cimes.graphite" : "obstacle.yellow";
      return box({ size: [w + 0.02, TOE, 2 * TOE_Z], at: [x0 + (i + 0.5) * w, y0, 0], color, top: false, bottom: color });
    }),
    // Nets on both faces, from the toe board to the guardrail.
    [-1, 1].map((sz) => box({ size: [len - 0.2, y1 - y0 - TOE - 0.8, NET], at: [mid, y0 + TOE, sz * NET_Z], color: "scaffold.net", top: false })),
    // An arrow per lane on each net, in relief.
    lanes.map((c) => dodgeArrow({
      direction: up ? "up" : "down",
      height: arrowHeight,
      width: arrowWidth,
      at: [c, y0 + TOE + 0.6, 0],
      side: "both",
      depth: 2 * NET_Z + NET,
    })),
  );
}

/** The parts of the scaffold, the grid's edge at x = 0 (before recentring). */
function parts(params) {
  const p = { ...DEFAULTS, ...params };
  if (![1, 2, 3].includes(p.lanes)) throw new Error(`scaffold: lanes must be 1, 2 or 3, got ${p.lanes}`);
  const both = p.lanes === 3;
  const tip = both ? -3 * S : -p.lanes * S + TIP_GAP; // the far end
  const [bottom, top] = band(p.high);
  const y0 = fromFloor(bottom), y1 = fromFloor(top);
  const lanes = Array.from({ length: p.lanes }, (_, i) => -(i + 0.5) * S);
  // Lifts: a deck at the bottom (the high one's underside) and every 6 m or so.
  // (the top one under the guardrail, a man's height down).
  const count = Math.max(2, Math.round((top - bottom) / 6));
  const lifts = Array.from({ length: count }, (_, i) => y0 + 0.6 + (i * (y1 - y0 - 2.6)) / (count - 1));
  const body = scaffold(tip, 0, y0, y1, lifts, lanes, !p.high);
  // Into the tower: the scaffold's ledgers run on to its face.
  const tie = [-1, 1].flatMap((sz) => lifts.map((y) => beam([0, y, sz * LEDGER_Z], [TOWER.gap, y, sz * LEDGER_Z], { width: TUBE, color: "obstacle.yellow" })));
  const holds = p.high ? stays(tip, y1) : struts(tip, y0, both);
  return {
    mesh: merge(body, tie, tower(1), both && tower(-1).translate([tip, 0, 0]),
      both && [-1, 1].flatMap((sz) => lifts.map((y) => beam([tip - TOWER.gap, y, sz * LEDGER_Z], [tip, y, sz * LEDGER_Z], { width: TUBE, color: "obstacle.yellow" }))),
      holds),
    // The scaffold over the lanes only: the towers stand beside the grid,
    // out of the plane's reach, as do the struts (under the floor) and the
    // stays (over the roof's height).
    boxes: [{ min: [tip, y0, -REACH], max: [0, y1, REACH] }],
  };
}

/**
 * The low walkway's props: a fan of struts from one foot on the tower's
 * face, under the floor (out of the plane's reach), to under the walkway;
 * over the three lanes, a fan from each tower.
 */
function struts(tip, y0, both) {
  const foot = fromFloor(-50);
  const fans = both
    ? [[TOWER.gap, [tip / 6, tip / 3, tip / 2 + 2]], [tip - TOWER.gap, [tip / 2 - 2, (2 * tip) / 3, (5 * tip) / 6]]]
    : [[TOWER.gap, [tip / 3, (2 * tip) / 3, tip + 1]]];
  return [-1, 1].map((sz) => fans.map(([footX, ends]) => ends.map((x) =>
    beam([footX, foot, sz * (STANDARD_Z - 0.4)], [x, y0, sz * (STANDARD_Z - 0.4)], { width: 0.8, color: "obstacle.yellow" }))));
}

/** The high bridge's stays, from the tower's top to the free end, on both faces. */
function stays(tip, y1) {
  const from = fromFloor(CIMES.roof + TOWER.over) - 2;
  return [-1, 1].map((sz) => [
    beam([TOWER.gap, from, sz * (STANDARD_Z - 0.4)], [tip + 1, y1, sz * (STANDARD_Z - 0.4)], { width: 0.5, color: "metal" }),
    beam([TOWER.gap, from - 6, sz * (STANDARD_Z - 0.4)], [tip / 2, y1, sz * (STANDARD_Z - 0.4)], { width: 0.5, color: "metal" }),
  ]);
}

/** The scaffold for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  return parts(params).mesh;
}

/** Its collision box in the model's coordinates (recentred): the scaffold over the lanes. */
export function collision(params) {
  const { mesh, boxes } = parts(params);
  return recentredBoxes(mesh, boxes);
}
