/**
 * cimes-crane — an invented tall tower crane of the world of peaks (C07,
 * decision 17, `G`): its mast rises from the fog beside the grid, as if it
 * were building one more skyscraper; its jib reaches over one or two lanes
 * CIMES.duckBottom metres above the floor: the plane ducks under it.
 *
 * Square lattice mast (plain below the detail line, hidden by the fog), a
 * cab, a thick jib (a lattice over a solid walkway, readable from far), a
 * counter-jib with counterweights, an A-frame head with tie bars, the
 * trolley and its hook kept by the mast, outside the grid. Yellow, red
 * lights.
 *
 * The high crane (`high: true`, C08 T4, `J`): the same crane, its jib's
 * underside at CIMES.highJibBottom, over the riding plane's tail fin, and
 * the jib a deep lattice girder up to CIMES.highJibTop, over a jump's top:
 * the plane rides under it without a move, a jump under it hits it, none
 * clears it. Thicker chords and braces (read from far), a Warren lattice
 * (diagonals both ways), an end post at the tip; the tip stops 1 m short of
 * the next lane (the model list's `jib`). No arrow (C08, decision 12):
 * its height and shape say it. No two faces of different parts in one
 * plane facing the same way (no flicker).
 *
 * Metres. Like every tower of the peaks, y = 0 is the cut. The jib points
 * towards +x from the mast; the model is recentred on its bounds (C02), so
 * the mast is at x = mastX(params) in the model: collision(params) gives
 * the boxes in the model's coordinates.
 */
import { beam, box, merge, recentredBoxes, repeat } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";

export const DEFAULTS = {
  jib: 60, // from the mast's axis to the tip: 60 m covers one lane, 100 m two
  counterJib: 0.3, // share of the jib
  high: false, // true: the high crane (`J`), its deep jib over the riding plane, under a jump
  color: "obstacle.yellow",
};

const MAST = 4; // mast width
const SECTION = 4.5;
const CHORD = 0.7;
const BRACE = 0.4;
const JIB_RISE = 3.2; // top chord over the walkway
const JIB_HALF = 1.8; // bottom chords either side
// The high crane's jib (C08 T4): wider and thicker, to read from far.
const HIGH = { half: 2.6, chord: 1.2, brace: 0.8, section: 14 };

/** The parts of the crane, the mast on the y axis (before recentring). */
function parts(params) {
  const p = { ...DEFAULTS, ...params };
  if (!(p.jib >= 20)) throw new Error(`jib must be at least 20 m, got ${p.jib}`);
  if (p.high) return highParts(p);
  const y = fromFloor(CIMES.duckBottom); // the walkway's underside: what the plane ducks under
  const head = y + JIB_RISE + 11;
  const cj = p.jib * p.counterJib;
  const m = MAST / 2;
  const corners = [[-m, -m], [m, -m], [m, m], [-m, m]];
  const mast = mastLattice(y, p.color);
  const sections = Math.round((p.jib - m) / SECTION), js = (p.jib - m) / sections;
  const jx = (i) => m + i * js;
  const jib = merge(
    box({ size: [p.jib - m, 1.1, 2 * JIB_HALF + 0.6], at: [(p.jib + m) / 2, y, 0], color: p.color, bottom: p.color }),
    [-1, 1].map((sz) => beam([m, y + 1.1, sz * JIB_HALF], [p.jib, y + 1.1, sz * JIB_HALF], { width: CHORD, color: p.color })),
    beam([m, y + JIB_RISE, 0], [p.jib - js, y + JIB_RISE, 0], { width: CHORD, color: p.color }),
    beam([p.jib - js, y + JIB_RISE, 0], [p.jib, y + 1.1, 0], { width: CHORD, color: p.color }),
    repeat(sections - 1, (i) => [-1, 1].map((sz) =>
      beam([jx(i), y + 1.1, sz * JIB_HALF], [jx(i + 1), y + JIB_RISE, 0], { width: BRACE, color: p.color }))),
    // Red and white bands at the tip: where the jib ends.
    box({ size: [4, 1.3, 2 * JIB_HALF + 0.7], at: [p.jib - 2, y, 0], color: "obstacle", bottom: "obstacle" }),
    box({ size: [0.9, 0.9, 0.9], at: [p.jib, y + 1.3, 0], color: "beacon" }),
  );
  const top = merge(
    // Slewing platform and cab, on the mast, outside the grid.
    box({ size: [MAST + 1.6, 1.2, MAST + 1.6], at: [0, y - 1.2, 0], color: "metal", bottom: "metal" }),
    box({ size: [2.6, 2.6, 2.4], at: [-m - 1.3, y - 1.2, m + 1.4], color: "obstacle.white", bottom: "obstacle.white" }),
    box({ size: [2.66, 1, 2.46], at: [-m - 1.3, y + 0.2, m + 1.4], color: "glazing", top: false }),
    // A-frame head, tie bars.
    corners.map(([x, z]) => beam([x, y + 0.5, z], [0, head, 0], { width: CHORD, color: p.color })),
    beam([0, head, 0], [p.jib * 0.6, y + JIB_RISE, 0], { width: 0.15, color: "metal" }),
    beam([0, head, 0], [-cj + 1, y + 1, 0], { width: 0.15, color: "metal" }),
    box({ size: [0.6, 0.6, 0.6], at: [0, head, 0], color: "beacon" }),
    // Counter-jib and its weights.
    box({ size: [cj, 0.6, 2.6], at: [-cj / 2 - m, y + 0.4, 0], color: p.color, bottom: p.color }),
    repeat(3, (i) => box({ size: [1.6, 3.4, 2.8], at: [-cj - m + 1 + i * 1.8, y - 3, 0], color: "cimes.concrete", bottom: "cimes.concrete" })),
    // Trolley and hook, kept near the mast.
    box({ size: [1.6, 0.6, 2], at: [m + 3, y - 0.6, 0], color: "metal", bottom: "metal" }),
    beam([m + 3, y - 0.6, 0], [m + 3, y - 3.6, 0], { width: 0.1, color: "metal" }),
    box({ size: [1, 1.3, 0.7], at: [m + 3, y - 4.9, 0], color: "obstacle", bottom: "obstacle" }),
  );
  return {
    mesh: merge(mast, jib, top),
    boxes: [
      { min: [-m - 0.3, 0, -m - 0.3], max: [m + 0.3, head, m + 0.3] }, // mast and head
      { min: [m, y, -JIB_HALF - 0.3], max: [p.jib + 0.25, y + JIB_RISE + 0.3, JIB_HALF + 0.3] }, // jib
      { min: [-cj - m, y - 3, -1.4], max: [-m, y + 1, 1.4] }, // counter-jib and weights
    ],
  };
}

/** The mast's lattice from the detail line up to `y`, centred on the y axis. */
function mastLattice(y, color) {
  const lattice = fromFloor(CIMES.detailFrom);
  const m = MAST / 2;
  const corners = [[-m, -m], [m, -m], [m, m], [-m, m]];
  const n = Math.round((y - lattice) / SECTION), s = (y - lattice) / n;
  return merge(
    box({ size: [MAST, lattice, MAST], color, top: false }),
    corners.map(([x, z]) => beam([x, lattice, z], [x, y, z], { width: CHORD, color })),
    repeat(n, (i) => corners.map(([x, z], k) => {
      const [x2, z2] = corners[(k + 1) % 4];
      const [a, b] = i % 2 ? [[x, z], [x2, z2]] : [[x2, z2], [x, z]];
      return beam([a[0], lattice + i * s, a[1]], [b[0], lattice + (i + 1) * s, b[1]], { width: BRACE, color });
    })),
  );
}

/**
 * The high crane (`J`, C08 T4): the same mast, cab, head and counter-jib
 * as the crane's, a deep jib from CIMES.highJibBottom to CIMES.highJibTop.
 * Its own shapes (the crane's stay as the user validated them), every face
 * a little off the others: the tip band hangs 0.1 m under the walkway and
 * past its end, the cab 0.1 m under the slewing platform.
 */
function highParts(p) {
  const c = p.color;
  const y = fromFloor(CIMES.highJibBottom); // the walkway's underside: what the plane rides under
  const top = fromFloor(CIMES.highJibTop); // the jib's top: over a jump's top
  const { half, chord, brace } = HIGH;
  const rise = top - y - chord / 2; // the top chord's axis
  const low = y + 1.1; // the bottom chords' axis, on the walkway
  const head = top + 11;
  const cj = p.jib * p.counterJib;
  const m = MAST / 2;
  const corners = [[-m, -m], [m, -m], [m, m], [-m, m]];
  const sections = Math.max(2, Math.round((p.jib - m) / HIGH.section)), js = (p.jib - m) / sections;
  const jx = (i) => m + i * js;
  const upper = y + rise;
  const jib = merge(
    box({ size: [p.jib - m, 1.1, 2 * half + 0.6], at: [(p.jib + m) / 2, y, 0], color: c, bottom: c }),
    [-1, 1].map((sz) => beam([m, low, sz * half], [p.jib, low, sz * half], { width: chord, color: c })),
    beam([m, upper, 0], [p.jib, upper, 0], { width: chord, color: c }),
    // Warren lattice: from each bottom chord up to the top chord's node
    // halfway along the section, and down again.
    repeat(sections, (i) => [-1, 1].map((sz) => [
      beam([jx(i), low, sz * half], [jx(i) + js / 2, upper, 0], { width: brace, color: c }),
      beam([jx(i) + js / 2, upper, 0], [jx(i + 1), low, sz * half], { width: brace, color: c }),
    ])),
    // The end post at the tip, red and white bands under it, a light on top.
    [-1, 1].map((sz) => beam([p.jib - 0.6, low, sz * half], [p.jib - 0.6, upper, 0], { width: chord, color: "obstacle" })),
    box({ size: [4.2, 1.5, 2 * half + 0.8], at: [p.jib - 2, y - 0.1, 0], color: "obstacle", bottom: "obstacle" }),
    box({ size: [1.2, 1.2, 1.2], at: [p.jib - 0.6, upper + chord / 2, 0], color: "beacon" }),
  );
  const crown = merge(
    // Slewing platform and cab, on the mast, outside the grid.
    box({ size: [MAST + 1.6, 1.2, MAST + 1.6], at: [0, y - 1.2, 0], color: "metal", bottom: "metal" }),
    box({ size: [2.6, 2.7, 2.4], at: [-m - 1.3, y - 1.3, m + 1.4], color: "obstacle.white", bottom: "obstacle.white" }),
    box({ size: [2.66, 1, 2.46], at: [-m - 1.3, y + 0.2, m + 1.4], color: "glazing", top: false }),
    // A-frame head over the deep jib, tie bars.
    corners.map(([x, z]) => beam([x, y + 0.5, z], [0, head, 0], { width: CHORD, color: c })),
    beam([0, head, 0], [p.jib * 0.6, upper, 0], { width: 0.2, color: "metal" }),
    beam([0, head, 0], [-cj + 1, y + 1, 0], { width: 0.2, color: "metal" }),
    box({ size: [0.6, 0.6, 0.6], at: [0, head, 0], color: "beacon" }),
    // Counter-jib and its weights.
    box({ size: [cj, 0.6, 2.6], at: [-cj / 2 - m, y + 0.4, 0], color: c, bottom: c }),
    repeat(3, (i) => box({ size: [1.6, 3.4, 2.8], at: [-cj - m + 1 + i * 1.8, y - 3, 0], color: "cimes.concrete", bottom: "cimes.concrete" })),
    // Trolley and hook, kept near the mast.
    box({ size: [1.6, 0.6, 2], at: [m + 3, y - 0.65, 0], color: "metal", bottom: "metal" }),
    beam([m + 3, y - 0.65, 0], [m + 3, y - 3.6, 0], { width: 0.1, color: "metal" }),
    box({ size: [1, 1.3, 0.7], at: [m + 3, y - 4.9, 0], color: "obstacle", bottom: "obstacle" }),
  );
  return {
    mesh: merge(mastLattice(y, c), jib, crown),
    boxes: [
      { min: [-m - 0.3, 0, -m - 0.3], max: [m + 0.3, head, m + 0.3] }, // mast and head
      { min: [m, y, -half - 0.6], max: [p.jib + 0.25, top, half + 0.6] }, // the deep jib
      { min: [-cj - m, y - 3, -1.4], max: [-m, y + 1, 1.4] }, // counter-jib and weights
    ],
  };
}

/** The crane for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  return parts(params).mesh;
}

/** Where recentring (C02) moves the mast's axis, along x in the model. */
export function mastX(params) {
  const { min, max } = parts(params).mesh.bounds();
  return -(min[0] + max[0]) / 2;
}

/** Collision boxes in the model's coordinates (recentred): mast, jib, counter-jib. */
export function collision(params) {
  const { mesh, boxes } = parts(params);
  return recentredBoxes(mesh, boxes);
}
