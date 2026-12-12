/**
 * coin — the coin the plane picks up along the run (C11, decision 6), in a
 * generic cartoon "gold coin" style: a thick bright rim with a bevel, a
 * deep orange bowl sloping down to a raised golden disc, a domed,
 * faceted five-pointed star on it (sharp ridges, a light and a golden pan
 * per point), an orange-gold edge with light notches. Flat faces only.
 * Chosen by the user on 2026-12-12 (star, 8 m).
 *
 * The shading reads in the game's light, whatever the ambiance: the game
 * lights with the sun and a sky/ground hemisphere (shaders/lit.glsl), and
 * the face the camera sees (-z) is often away from the sun, so most of the
 * contrast is in the colours (a warm yellow / orange contrast), helped by
 * the facets: the bowl's upper facets, under the rim, are painted a deeper
 * orange; one pan of each star branch is a deeper gold. The coin spins
 * about y: its top stays its top, so this painted shade holds.
 *
 * Stands upright, its faces towards ±z; the back is the mirror of the
 * front. Drawn at a reference diameter of 6 m (the settings in metres are
 * at that size), then scaled to `diameter`. Hundreds on screen at once on a
 * phone: 416 triangles (body 396, two stars 10 each).
 *
 * Metres, base centred at the origin (resting on y = 0 like every model:
 * the centre of the disc is at y = diameter / 2).
 */
import { Mesh, merge, regularPolygon } from "../modeling/index.mjs";

const REFERENCE = 6; // metres: the diameter the settings below are given at

export const DEFAULTS = {
  // Metres, facet to facet (flat top to flat bottom, side to side); the
  // whole coin is scaled to it.
  diameter: 8, // chosen by the user on 2026-12-12 (a coin every 40 m since C11 T5)
  sides: 20, // facets around; a multiple of 4 (flat facets up, down and on the sides)
  // The settings below are in metres at a 6 m diameter.
  // Rim to rim, the star inside: flat like a game coin (1.07 m at 8 m,
  // chosen by the user on 2026-12-12).
  thickness: 0.8,
  bevel: 0.2, // the rim's bevel, from the edge in and up
  rim: 0.7, // the rim's width, from the edge in to the bowl (bevel included)
  bowl: 0.25, // how deep the bowl sinks under the rim, at the disc
  disc: 0.55, // the central disc's radius, as a share of the coin's radius
  discHeight: 0.1, // how far the disc stands out of the bowl
  relief: 0.14, // the star's apex over the disc: domed, under the rim
  emblemSize: 0.9, // the star's points, as a share of the disc's radius
  starWaist: 0.5, // the star's valleys, as a share of its points' radius (smaller: thinner points)
  notchDepth: 0, // the edge's notches, cut this deep (0: painted, one facet in two; cut ones cost ~80 triangles)
  // Colours (palette roles).
  rimColor: "coin.rim",
  bowlColor: "coin.bowl",
  bowlShade: "coin.bowlshade", // the bowl's upper facets, under the rim
  discColor: "coin",
  mark: "coin.emblem",
  markShade: "coin.emblemshade", // one pan of each star point
  edge: "coin.edge",
  notch: "coin.notch",
};

const sub = (a, b) => a.map((v, i) => v - b[i]);
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];

/** A flat convex polygon (in order around), fanned into triangles facing `out`. */
function facet(mesh, points, out, color) {
  const n = cross(sub(points[1], points[0]), sub(points[2], points[0]));
  const ps = dot(n, out) < 0 ? [...points].reverse() : points;
  for (let i = 1; i + 1 < ps.length; i++) mesh.triangle(ps[0], ps[i], ps[i + 1], color);
}

/**
 * A five-pointed star with sharp ridges on the disc (top at z): each
 * branch two pans from the apex, one light, one shaded. Base sunk 1 cm.
 */
function star(p, radius, z) {
  const mesh = new Mesh();
  const apex = [0, 0, z + p.relief];
  const at = (k, r) => {
    const a = Math.PI / 2 + (k * Math.PI) / 5; // k even: a point, odd: a valley
    return [r * Math.cos(a), r * Math.sin(a), z - 0.01];
  };
  for (let k = 0; k < 10; k += 2) {
    const tip = at(k, radius), before = at(k - 1, radius * p.starWaist), after = at(k + 1, radius * p.starWaist);
    facet(mesh, [apex, after, tip], [0, 0, 1], p.mark); // the pan on the tip's left (counter-clockwise side)
    facet(mesh, [apex, tip, before], [0, 0, 1], p.markShade);
  }
  return mesh;
}

/** The coin for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  const n = p.sides;
  if (!(n >= 8 && n % 4 === 0)) throw new Error(`coin: sides must be a multiple of 4 from 8, got ${n}`);
  if (!(p.starWaist > 0.2 && p.starWaist < 1)) throw new Error(`coin: starWaist must be between 0.2 and 1, got ${p.starWaist}`);
  const r = REFERENCE / 2, h = p.thickness / 2, e = h - p.bevel; // radius, half thickness, half edge band
  const groove = r - p.notchDepth, discR = p.disc * r, inner = groove - p.rim;
  const bottom = h - p.bowl, discTop = bottom + p.discHeight;
  if (!(e > 0 && p.bevel < p.rim && inner > discR && bottom > 0 && discTop < h && p.notchDepth >= 0))
    throw new Error("coin: thickness, bevel, rim, bowl, disc or notchDepth do not fit together");
  // Corners on either side of the top: a flat facet up, down and on both sides.
  const ring = (apothem, z) =>
    regularPolygon(n, apothem / Math.cos(Math.PI / n), Math.PI / n).map(([x, y]) => [x, y, z]);
  const radial = (a, b) => [(a[0] + b[0]) / 2, (a[1] + b[1]) / 2, 0]; // a facet's outward direction

  // One face (+z), from the edge in: bevel, rim, bowl down to the disc, the
  // disc's wall up, its top. The back is its mirror.
  const face = new Mesh();
  const edgeTop = ring(groove, e), rimOut = ring(groove - p.bevel, h), rimIn = ring(inner, h);
  const bowlIn = ring(discR, bottom), discRing = ring(discR, discTop);
  for (let k = 0; k < n; k++) {
    const l = (k + 1) % n, out = radial(edgeTop[k], edgeTop[l]);
    const inward = [-out[0], -out[1], 0];
    facet(face, [edgeTop[k], edgeTop[l], rimOut[l], rimOut[k]], [out[0], out[1], 1], p.rimColor);
    facet(face, [rimOut[k], rimOut[l], rimIn[l], rimIn[k]], [0, 0, 1], p.rimColor);
    // The bowl slopes down towards the centre: it faces up and inwards.
    facet(face, [rimIn[k], rimIn[l], bowlIn[l], bowlIn[k]], [inward[0], inward[1], 1], out[1] > 1e-6 ? p.bowlShade : p.bowlColor);
    facet(face, [bowlIn[k], bowlIn[l], discRing[l], discRing[k]], out, p.discColor);
  }
  facet(face, discRing, [0, 0, 1], p.discColor);
  const half = merge(face, star(p, p.emblemSize * discR, discTop));

  // The edge: notches painted one facet in two, or cut (teeth standing
  // out of the grooves by notchDepth).
  const edge = new Mesh();
  const back = ring(groove, -e), front = edgeTop, k2 = r / groove;
  const outward = (q) => [q[0] * k2, q[1] * k2, q[2]];
  for (let k = 0; k < n; k++) {
    const l = (k + 1) % n, out = radial(front[k], front[l]);
    if (!(p.notchDepth > 0 && k % 2 === 0)) {
      facet(edge, [back[k], back[l], front[l], front[k]], out, k % 2 ? p.notch : p.edge);
      continue;
    }
    const [bk, bl, fk, fl] = [back[k], back[l], front[k], front[l]].map(outward);
    facet(edge, [bk, bl, fl, fk], out, p.edge); // the tooth's top
    facet(edge, [front[k], front[l], fl, fk], [0, 0, 1], p.edge);
    facet(edge, [back[k], back[l], bl, bk], [0, 0, -1], p.edge);
    const along = sub(front[l], front[k]);
    facet(edge, [back[k], front[k], fk, bk], along.map((q) => -q), p.notch);
    facet(edge, [back[l], front[l], fl, bl], along, p.notch);
  }

  return merge(half, half.scale([1, 1, -1]), edge).translate([0, r, 0]).scale(p.diameter / REFERENCE);
}
