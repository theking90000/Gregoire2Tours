/**
 * cimes-runway — the runway every game of the peaks takes off from (C13,
 * decisions 4 and 14): an invented high-altitude airstrip, a deck laid on
 * the summit of a tower of its own, alone under the middle lane.
 *
 * - The deck: a dark tarmac strip CIMES.runway.width × length, its surface
 *   CIMES.runway.top metres under the flight floor; white edge lines,
 *   threshold bars at both ends, a dashed centre line, two aiming marks;
 *   amber edge lights, red lights across its far end.
 * - Under it, a flared crown of dark glass held by light ribs, then a
 *   tapering shaft with the window bands and fins of the peaks' towers,
 *   down into the height fog.
 *
 * Like every tower of the peaks it has no base: its y = 0 is the cut, in
 * the fog (CIMES.cut under the floor). Metres, base centred at the origin;
 * the run goes towards +z: the plane waits CIMES.runway.start metres after
 * the -z end and takes off towards +z.
 *
 * Its tower (shaft, crown) and their pieces are exported: the shop's
 * hangar (cimes-hangar.mjs, C15) stands on the same kind of tower.
 */
import { Mesh, box, merge, repeat } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";

export const DEFAULTS = {
  shaft: [34, 112], // the shaft's width (x) and length (z) under the crown
  taper: 0.12, // how much wider the shaft is at the cut than under the crown (share)
  chamfer: 5, // the shaft's cut corners (metres, at the crown)
  crown: 26, // the flared crown's height, from the shaft up to the deck
  deck: 3, // the deck's thickness
  bandEvery: 7, // metres between the shaft's window bands
  bandShare: 0.5, // share of a band step that is glass
  lightEvery: 20, // metres between the edge lights
  facade: "cimes.concrete",
  glazing: "cimes.glass",
  crownGlass: "cimes.darkglass",
  trim: "cimes.trim",
  tarmac: "cimes.graphite",
  paint: "obstacle.white",
};

const LIFT = 0.08; // paint over the tarmac
const OUT = 0.08; // window bands over the wall

/** A rectangle w × l with its corners cut by c, seen from above ([x, z], counter-clockwise from +x). */
export const chamfered = (w, l, c) => {
  const x = w / 2, z = l / 2;
  return [[x, -z + c], [x, z - c], [x - c, z], [-x + c, z], [-x, z - c], [-x, -z + c], [-x + c, -z], [x - c, -z]];
};

/**
 * The sides between two contours of as many points (lower at y0, upper at
 * y1), and the upper cap if `top` is a colour: a frustum of any section.
 */
export function frustum(lower, upper, y0, y1, color, top = false) {
  // Turn so that the faces point outward (positive area in extrude's order, see shapes.mjs).
  const area = lower.reduce((s, a, i) => s + a[1] * lower[(i + 1) % lower.length][0] - a[0] * lower[(i + 1) % lower.length][1], 0);
  const [lo, up] = area > 0 ? [lower, upper] : [[...lower].reverse(), [...upper].reverse()];
  const mesh = new Mesh();
  for (let i = 0; i < lo.length; i++) {
    const j = (i + 1) % lo.length;
    mesh.quad([lo[i][0], y0, lo[i][1]], [lo[j][0], y0, lo[j][1]], [up[j][0], y1, up[j][1]], [up[i][0], y1, up[i][1]], color);
  }
  if (top) for (let i = 1; i + 1 < up.length; i++) // convex: a fan
    mesh.triangle([up[0][0], y1, up[0][1]], [up[i][0], y1, up[i][1]], [up[i + 1][0], y1, up[i + 1][1]], top);
  return mesh;
}

/** The shaft from the cut to `y1`, wider downwards, with bands and fins where they are seen. */
export function shaft(p, y1) {
  const [w, l] = p.shaft;
  const k = (y) => 1 + p.taper * (1 - y / y1); // scale of the section at y
  const section = (y, grow = 0) => chamfered(w * k(y) + 2 * grow, l * k(y) + 2 * grow, p.chamfer * k(y));
  const parts = [frustum(section(0), section(y1), 0, y1, p.facade)];
  // Detail on the top 60 m only, like the towers: the fog hides the rest.
  const from = Math.max(0, y1 - CIMES.detailDepth);
  const n = Math.floor((y1 - from) / p.bandEvery);
  const band = p.bandEvery * p.bandShare;
  for (let i = 0; i < n; i++) {
    const b1 = y1 - i * p.bandEvery - (p.bandEvery - band) / 2, b0 = b1 - band;
    parts.push(frustum(section(b0, OUT), section(b1, OUT), b0, b1, p.glazing));
  }
  // Light fins up the four chamfers, from the detail line to the crown.
  const low = section(from, 0.3), high = section(y1, 0.3);
  for (const i of [1, 3, 5, 7]) { // the chamfers: from corner i to corner i + 1
    const mid = (s) => [(s[i][0] + s[(i + 1) % 8][0]) / 2, (s[i][1] + s[(i + 1) % 8][1]) / 2];
    const a = mid(low), b = mid(high);
    parts.push(beamY([a[0], from, a[1]], [b[0], y1, b[1]], 1.4, p.trim));
  }
  return merge(parts);
}

/** A square post `s` wide from a to b, nearly upright (fins, ribs): its four sides. */
export function beamY(a, b, s, color) {
  const h = s / 2;
  const ring = [[h, -h], [h, h], [-h, h], [-h, -h]];
  const mesh = new Mesh();
  for (let i = 0; i < 4; i++) {
    const j = (i + 1) % 4;
    mesh.quad(
      [a[0] + ring[i][0], a[1], a[2] + ring[i][1]], [a[0] + ring[j][0], a[1], a[2] + ring[j][1]],
      [b[0] + ring[j][0], b[1], b[2] + ring[j][1]], [b[0] + ring[i][0], b[1], b[2] + ring[i][1]], color);
  }
  return mesh;
}

/** The flared crown from the shaft's top section (y0) to the deck's underside (y1): dark glass, light ribs. */
export function crown(p, y0, y1, W, L) {
  const [w, l] = p.shaft;
  const lower = chamfered(w, l, p.chamfer), upper = chamfered(W - 6, L - 10, p.chamfer * 2.2);
  const parts = [frustum(lower, upper, y0, y1, p.crownGlass)];
  // Ribs on the long sides, at even steps, and two on each end.
  const along = [-2, -1, 0, 1, 2].map((t) => t / 2.5);
  for (const s of [-1, 1]) {
    for (const t of along)
      parts.push(beamY([s * (w / 2 + 0.4), y0, (t * (l - 2 * p.chamfer)) / 2], [s * ((W - 6) / 2 + 0.4), y1, (t * (L - 10 - 4.4 * p.chamfer)) / 2], 1.2, p.trim));
    for (const t of [-0.35, 0.35])
      parts.push(beamY([t * (w - 2 * p.chamfer), y0, s * (l / 2 + 0.4)], [t * (W - 6 - 4.4 * p.chamfer), y1, s * ((L - 10) / 2 + 0.4)], 1.2, p.trim));
  }
  // A light ledge where the crown meets the shaft.
  parts.push(frustum(chamfered(w + 1.6, l + 1.6, p.chamfer), chamfered(w + 1.6, l + 1.6, p.chamfer), y0 - 1.2, y0, p.trim, p.trim));
  return merge(parts);
}

/** The deck: the slab, its paint and its lights; `top` is the runway's surface. */
export function deck(p, top, W, L) {
  const z0 = -L / 2, z1 = L / 2, paint = (w, l, x, z) => box({ size: [w, LIFT, l], at: [x, top, z], color: p.paint });
  const parts = [
    box({ size: [W, p.deck, L], at: [0, top - p.deck, 0], color: p.trim, top: p.tarmac, bottom: "cimes.slate" }),
    // An amber line along the deck's lip, as on the roofs the plane rides on.
    box({ size: [W + 0.2, 0.5, L + 0.2], at: [0, top - p.deck * 0.55, 0], color: "cimes.marking", top: false }),
    // Edge lines.
    ...[-1, 1].map((s) => paint(1, L - 4, s * (W / 2 - 3), 0)),
  ];
  // Both ends: a bar across, then threshold stripes either side of the centre.
  const stripes = 6, pitch = 3.8, first = 3.2;
  for (const [s, z] of [[1, z0], [-1, z1]]) {
    parts.push(paint(W - 6, 1.5, 0, z + s * 3.5));
    parts.push(repeat(2 * stripes, (i) => {
      const side = i < stripes ? -1 : 1, k = i % stripes;
      return paint(1.8, 20, side * (first + k * pitch), z + s * 16);
    }));
  }
  // A dashed centre line between the thresholds, and the two aiming marks halfway.
  const dashes = 6, from = z0 + 33, to = z1 - 33, step = (to - from) / dashes;
  parts.push(repeat(dashes, (i) => paint(1, step * 0.6, 0, from + (i + 0.5) * step)));
  parts.push(...[-1, 1].map((s) => paint(4, 22, s * 10, 0)));
  // Lights: amber along both edges, red across the far end (where the plane leaves).
  const n = Math.floor(L / p.lightEvery);
  for (const s of [-1, 1])
    parts.push(repeat(n + 1, (i) => box({ size: [0.8, 0.5, 0.8], at: [s * (W / 2 - 1), top, z0 + 2 + (i * (L - 4)) / n], color: "cimes.marking" })));
  parts.push(repeat(7, (i) => box({ size: [1.2, 0.5, 0.8], at: [(i - 3) * 7, top, z1 - 1], color: "beacon" })));
  return merge(parts);
}

/** The runway for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  const { width: W, length: L } = CIMES.runway;
  const top = fromFloor(CIMES.runway.top);
  if (!(p.shaft[0] < W - 8 && p.shaft[1] < L - 12)) throw new Error(`shaft must be narrower than the deck (${W} × ${L} m), got ${p.shaft}`);
  const crownFrom = top - p.deck - p.crown;
  return merge(shaft(p, crownFrom - 1.2), crown(p, crownFrom, top - p.deck, W, L), deck(p, top, W, L));
}

/** The collision box: the deck alone, the surface the plane rolls on (it is no obstacle, see models.mjs). */
export function collision(params = {}) {
  const p = { ...DEFAULTS, ...params };
  const { width: W, length: L } = CIMES.runway;
  const top = fromFloor(CIMES.runway.top);
  return { min: [-W / 2, top - p.deck, -L / 2], max: [W / 2, top, L / 2] };
}
