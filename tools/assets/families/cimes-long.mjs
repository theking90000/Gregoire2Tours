/**
 * cimes-long — a piece of an invented long building of the world of peaks
 * (C07, decision 17): the roofs the plane rides on, like the trains of a
 * runner. A long building is a front (a ramp, a stair, or a plain wall)
 * then sections put end to end; the world chooses them and stretches the
 * last one to the length a segment asks for (docs/chantiers/C07-monde.md,
 * B1).
 *
 * - "section": a block whose flat top is at the roof (CIMES.roof above the
 *   floor), amber edges and a dashed centre line of chevrons: « ride here ».
 * - "ramp": the front of a long building, a slope from the floor up to the
 *   roof over CIMES.rampLength, its front at the floor's height; a low
 *   parapet along each side says it is climbed from its front only (its
 *   sides are walls for the game, C07 T7b).
 * - "step": a block whose top is a step of a stair (`level`, metres above
 *   the floor: CIMES.steps).
 *
 * Like every tower of the peaks it has no base: its y = 0 is the cut, in
 * the fog. Metres, base centred at the origin, the run along +z.
 */
import { Mesh, box, merge, repeat } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";

export const DEFAULTS = {
  piece: "section", // section | ramp | step
  length: 90, // z; a ramp is CIMES.rampLength long whatever this says
  level: 12, // a step's top above the floor (CIMES.steps)
  bandEvery: 7,
  bandShare: 0.45,
  bays: 30, // metres between pilasters along the sides
  facade: "cimes.concrete",
  glazing: "cimes.glass",
  trim: "cimes.trim",
};

const WIDTH = CIMES.roofWidth;
const EDGE = 1.2; // amber edge strips on the roof, each side

/** The sides of a block w × length from the cut to `top`: wall, bands from the detail line, pilasters. */
function body(p, length, top, z0 = -length / 2) {
  const at = (y) => [0, y, z0 + length / 2];
  const detailFrom = Math.max(0, Math.min(fromFloor(CIMES.detailFrom), top - CIMES.detailDepth));
  const parts = [box({ size: [WIDTH, top, length], at: at(0), color: p.facade, top: false })];
  const n = Math.floor((top - detailFrom) / p.bandEvery);
  const band = p.bandEvery * p.bandShare;
  parts.push(repeat(n, (i) => box({
    size: [WIDTH + 0.12, band, length + 0.12], at: at(top - (i + 1) * p.bandEvery + (p.bandEvery - band) / 2 - 2), color: p.glazing, top: false,
  })));
  const bays = Math.max(1, Math.round(length / p.bays));
  for (let k = 0; k <= bays; k++) {
    const z = z0 + (k * length) / bays;
    for (const s of [-1, 1])
      parts.push(box({ size: [0.8, top - detailFrom, 0.8], at: [(s * WIDTH) / 2, detailFrom, z], color: p.trim, top: false }));
  }
  return merge(parts);
}

/** A flat ridden top at y over [z0, z0 + length]: the surface, amber edges, chevrons down the middle. */
function rideTop(length, y, z0, { chevrons = true } = {}) {
  const zc = z0 + length / 2;
  const parts = [
    box({ size: [WIDTH + 0.6, 0.5, length], at: [0, y - 0.5, zc], color: "cimes.trim", top: "cimes.ride", bottom: false }),
    ...[-1, 1].map((s) => box({ size: [EDGE, 0.15, length], at: [s * (WIDTH / 2 - EDGE / 2), y, zc], color: "cimes.marking" })),
  ];
  if (chevrons) {
    const n = Math.max(1, Math.floor(length / 30));
    parts.push(repeat(n, (i) => box({
      size: [2.4, 0.12, 9], at: [0, y, z0 + (i + 0.5) * (length / n)], color: "cimes.marking",
    })));
  }
  return merge(parts);
}

function section(p) {
  const top = fromFloor(CIMES.roof);
  return merge(body(p, p.length, top - 0.5), rideTop(p.length, top, -p.length / 2));
}

function step(p) {
  if (!CIMES.steps.includes(p.level)) throw new Error(`level must be one of ${CIMES.steps.join(", ")} (CIMES.steps), got ${p.level}`);
  const top = fromFloor(p.level);
  return merge(body(p, p.length, top - 0.5), rideTop(p.length, top, -p.length / 2, { chevrons: false }));
}

/** The ramp: a block up to the floor, a wedge on it rising to the roof towards +z. */
function ramp(p) {
  const L = CIMES.rampLength, foot = fromFloor(0), top = fromFloor(CIMES.roof);
  const z0 = -L / 2, z1 = L / 2, hw = WIDTH / 2;
  const slopeY = (z) => foot + ((z - z0) / L) * (top - foot);
  // The wedge on the block: two triangular sides, a back wall (hidden by the
  // next section, closed anyway), the slope in the ridden colour.
  const wedge = new Mesh()
    .triangle([hw, foot, z0], [hw, top, z1], [hw, foot, z1], p.facade)
    .triangle([-hw, foot, z0], [-hw, foot, z1], [-hw, top, z1], p.facade)
    .quad([-hw, foot, z1], [hw, foot, z1], [hw, top, z1], [-hw, top, z1], p.facade)
    .quad([-hw, foot, z0], [-hw, top, z1], [hw, top, z1], [hw, foot, z0], "cimes.ride");
  // Parapets along both sides, from the foot to the top: striped amber and
  // trim, outer face, inner face, top.
  const wall = 2.5, thick = 1.2, lift = 0.15, pieces = 12;
  for (let i = 0; i < pieces; i++) {
    const za = z0 + (i * L) / pieces, zb = z0 + ((i + 1) * L) / pieces;
    const ya = slopeY(za), yb = slopeY(zb);
    const color = i % 2 === 0 ? "cimes.marking" : "cimes.trim";
    for (const s of [-1, 1]) {
      const out = s * (hw + 0.3), inn = s * (hw + 0.3 - thick);
      const face = (x, flip) => flip
        ? wedge.quad([x, ya, za], [x, ya + wall, za], [x, yb + wall, zb], [x, yb, zb], color)
        : wedge.quad([x, ya, za], [x, yb, zb], [x, yb + wall, zb], [x, ya + wall, za], color);
      face(out, s > 0);
      face(inn, s < 0);
      const [l, r] = s < 0 ? [out, inn] : [inn, out];
      wedge.quad([l, ya + wall, za], [l, yb + wall, zb], [r, yb + wall, zb], [r, ya + wall, za], color);
    }
  }
  // Amber edges along the slope, chevrons up its middle.
  for (let i = 0; i < pieces; i++) {
    const za = z0 + (i * L) / pieces, zb = z0 + ((i + 1) * L) / pieces;
    const ya = slopeY(za) + lift, yb = slopeY(zb) + lift;
    for (const s of [-1, 1]) {
      const lo = Math.min(s * (hw - EDGE), s * hw), hi = Math.max(s * (hw - EDGE), s * hw);
      wedge.quad([lo, ya, za], [lo, yb, zb], [hi, yb, zb], [hi, ya, za], "cimes.marking");
    }
    if (i % 2 === 0) {
      const zm = (za + zb) / 2, ym = slopeY(zm) + lift;
      wedge.triangle([-1.2, ym, zm - 4], [0, ym + 0.5, zm + 4], [1.2, ym, zm - 4], "cimes.marking");
    }
  }
  return merge(
    body(p, L, foot),
    wedge,
    // A lip at the foot, so the ramp's start reads from far away.
    box({ size: [WIDTH + 0.6, 0.6, 1.5], at: [0, foot - 0.6, z0 + 0.75], color: "cimes.marking" }),
  );
}

/** The piece for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  if (!(p.length >= 20)) throw new Error(`length must be at least 20 m, got ${p.length}`);
  switch (p.piece) {
    case "section": return section(p);
    case "ramp": return ramp(p);
    case "step": return step(p);
    default: throw new Error(`piece must be section, ramp or step, got "${p.piece}"`);
  }
}
