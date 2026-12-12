/**
 * coin — the coin the plane picks up along the run (C11, decision 6): a
 * low-poly gold disc with flat faces, like a game coin: a notched edge
 * (teeth and grooves, really cut), a raised rim around each face, and a
 * small invented airliner seen from above in relief inside it (nose up),
 * so that a line of coins reads at a glance as "the plane's money".
 *
 * Stands upright, its faces towards ±z (the plane sees one face coming);
 * the game spins it about y (decision 7). Hundreds of them are on screen
 * at once on a phone: about 480 triangles at the defaults (rims 236,
 * edge 144, two emblems 52 each). Lighter: `notchDepth: 0` (a plain edge,
 * notches painted: -96), `rimHeight: 0` (a flat face: -96), fewer `sides`.
 *
 * Metres, base centred at the origin (resting on y = 0 like every model:
 * the centre of the disc is at y = diameter / 2).
 */
import { Mesh, loft, merge, regularPolygon } from "../modeling/index.mjs";

export const DEFAULTS = {
  // Metres, facet to facet (flat top to flat bottom, side to side), teeth
  // included; decision 6: reads at 200-275 m/s (the airliner spans 46 m).
  diameter: 6,
  thickness: 1, // metres, rim to rim without the emblems; chunky, like a game coin
  sides: 24, // facets around; even: one in two carries a tooth of the edge
  notchDepth: 0.15, // metres, how far a tooth stands out of the grooves (0: plain edge, notches painted)
  bevel: 0.3, // metres along the axis, from the edge up to the top of the rim
  rim: 0.45, // metres, radial width of the rim's slope, from the edge in to the face
  rimHeight: 0.12, // metres, how far the face is sunk under the rim (0: a flat face, no rim)
  relief: 0.12, // metres, height of the emblem over the face (level with the rim at the defaults)
  emblem: 0.62, // emblem's wingspan as a share of the diameter
  face: "coin", // sunk faces, teeth
  rimColor: "coin.rim", // the rims, lighter: they frame the emblem
  edge: "coin.edge", // grooves and the teeth's sides
  mark: "coin.emblem", // the airliner in relief
};

/**
 * The emblem's outline, [x, y] for a wingspan of 1: an invented airliner
 * seen from above, nose up (+y): a slim body, swept wings, a small
 * tailplane. Right half from the nose down to the tail, mirrored.
 */
const RIGHT_HALF = [
  [0.07, 0.48], // the nose tapers into the body
  [0.085, 0.13], // wing root, leading edge
  [0.5, -0.12], // wing tip
  [0.5, -0.21],
  [0.08, -0.07], // wing root, trailing edge
  [0.06, -0.38], // tailplane root
  [0.23, -0.5], // tailplane tip
  [0.23, -0.56],
];
const OUTLINE = [
  [0, 0.6], // nose
  ...RIGHT_HALF,
  [0, -0.52], // tail
  ...RIGHT_HALF.map(([x, y]) => [-x, y]).reverse(),
];

/** The emblem on the +z face, its base sunk a little in the face (no gap at the bevel). */
function emblem(p) {
  const span = p.emblem * p.diameter;
  const points = OUTLINE.map(([x, y]) => [x * span, y * span]);
  const z = p.thickness / 2 - p.rimHeight; // on the sunk face
  return loft([{ z: z - 0.01, points }, { z: z + p.relief, points }], { color: p.mark, front: p.mark });
}

const sub = (a, b) => a.map((v, i) => v - b[i]);
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];

/** A flat convex polygon (in order around), fanned into triangles facing `out`. */
function facet(mesh, points, out, color) {
  const n = cross(sub(points[1], points[0]), sub(points[2], points[0]));
  const ps = dot(n, out) < 0 ? [...points].reverse() : points;
  for (let i = 1; i + 1 < ps.length; i++) mesh.triangle(ps[0], ps[i], ps[i + 1], color);
}

/** The coin for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  const n = p.sides;
  if (!(n >= 6 && n % 2 === 0)) throw new Error(`coin: sides must be an even number from 6, got ${n}`);
  const h = p.thickness / 2, e = h - p.bevel; // half thickness, half width of the edge band
  const r = p.diameter / 2, groove = r - p.notchDepth, inner = groove - p.rim;
  if (!(e > 0 && p.rimHeight < h && inner > p.diameter / 4 && p.notchDepth >= 0))
    throw new Error(`coin: bevel, rim, rimHeight or notchDepth too big for a ${p.diameter} × ${p.thickness} m coin`);
  // Corners on either side of the top: a flat facet up, down and on both
  // sides; `ring(a)` has its facets `a` from the centre.
  const ring = (apothem, z) =>
    regularPolygon(n, apothem / Math.cos(Math.PI / n), Math.PI / n).map(([x, y]) => [x, y, z]);
  const radial = (a, b) => [(a[0] + b[0]) / 2, (a[1] + b[1]) / 2, 0]; // a facet's outward direction
  const toothed = (k) => p.notchDepth > 0 && k % 2 === 0;

  // One face (+z): the rim's slope from the edge up and in, its inner wall
  // down to the sunk face; the back is its mirror.
  const half = new Mesh();
  const edgeRing = ring(groove, e), top = ring(inner, h), sunk = ring(inner, h - p.rimHeight);
  for (let k = 0; k < n; k++) {
    const l = (k + 1) % n, out = radial(edgeRing[k], edgeRing[l]);
    facet(half, [edgeRing[k], edgeRing[l], top[l], top[k]], [out[0], out[1], 1], p.rimColor);
    if (p.rimHeight > 0) facet(half, [top[k], top[l], sunk[l], sunk[k]], [-out[0], -out[1], 0], p.rimColor);
  }
  facet(half, sunk, [0, 0, 1], p.face);

  // The edge: grooves between the teeth, each tooth a block standing out
  // of its facet by notchDepth.
  const edge = new Mesh();
  const back = ring(groove, -e), front = edgeRing, k2 = r / groove;
  const outward = (v) => [v[0] * k2, v[1] * k2, v[2]];
  for (let k = 0; k < n; k++) {
    const l = (k + 1) % n, out = radial(front[k], front[l]);
    if (!toothed(k)) {
      facet(edge, [back[k], back[l], front[l], front[k]], out, p.notchDepth > 0 || k % 2 ? p.edge : p.face);
      continue;
    }
    const [bk, bl, fk, fl] = [back[k], back[l], front[k], front[l]].map(outward);
    facet(edge, [bk, bl, fl, fk], out, p.face); // the tooth's top
    facet(edge, [front[k], front[l], fl, fk], [0, 0, 1], p.face);
    facet(edge, [back[k], back[l], bl, bk], [0, 0, -1], p.face);
    const side = sub(front[l], front[k]); // along the facet, towards l
    facet(edge, [back[k], front[k], fk, bk], side.map((v) => -v), p.edge);
    facet(edge, [back[l], front[l], fl, bl], side, p.edge);
  }

  const front2 = merge(half, emblem(p));
  return merge(front2, front2.scale([1, 1, -1]), edge).translate([0, r, 0]);
}
