/**
 * coin — the coin the plane picks up along the run (C11, decision 6), in a
 * generic cartoon "gold coin" style: a thick bright rim with a bevel, a
 * deep orange bowl sloping down to a raised golden disc, a faceted emblem
 * in relief on it (a five-pointed star, or an invented airliner seen from
 * above), an orange-gold edge with light notches. Flat faces only.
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
 * phone: 416 triangles with the star, 426 with the airliner (body 396).
 *
 * Metres, base centred at the origin (resting on y = 0 like every model:
 * the centre of the disc is at y = diameter / 2).
 */
import { Mesh, merge, regularPolygon } from "../modeling/index.mjs";

const REFERENCE = 6; // metres: the diameter the settings below are given at

export const DEFAULTS = {
  // Metres, facet to facet (flat top to flat bottom, side to side); the
  // whole coin is scaled to it.
  diameter: 6,
  emblem: "star", // "star" (five points) or "plane" (an invented airliner seen from above)
  sides: 20, // facets around; a multiple of 4 (flat facets up, down and on the sides)
  // The settings below are in metres at a 6 m diameter.
  thickness: 1.2, // rim to rim, without the emblem: chunky, cartoon
  bevel: 0.3, // the rim's bevel, from the edge in and up
  rim: 0.7, // the rim's width, from the edge in to the bowl (bevel included)
  bowl: 0.35, // how deep the bowl sinks under the rim, at the disc
  disc: 0.55, // the central disc's radius, as a share of the coin's radius
  discHeight: 0.15, // how far the disc stands out of the bowl
  relief: 0.25, // the emblem's height over the disc, at its ridge or apex
  emblemSize: 0.85, // the emblem's size as a share of the disc's radius
  notchDepth: 0, // the edge's notches, cut this deep (0: painted, one facet in two; cut ones cost ~80 triangles)
  // Colours (palette roles).
  rimColor: "coin.rim",
  bowlColor: "coin.bowl",
  bowlShade: "coin.bowlshade", // the bowl's upper facets, under the rim
  discColor: "coin",
  mark: "coin.emblem",
  markShade: "coin.emblemshade", // one pan of each star branch, the airliner's right half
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
    const tip = at(k, radius), before = at(k - 1, radius * 0.42), after = at(k + 1, radius * 0.42);
    facet(mesh, [apex, after, tip], [0, 0, 1], p.mark); // the pan on the tip's left (counter-clockwise side)
    facet(mesh, [apex, tip, before], [0, 0, 1], p.markShade);
  }
  return mesh;
}

/**
 * An invented airliner seen from above, nose up, in faceted relief: a
 * ridged body (two pans), wings and tailplanes sloping down from it into
 * the disc; the left half light, the right half shaded. Span `span`.
 */
function plane(p, span, z) {
  const mesh = new Mesh();
  const s = span, H = p.relief, w = 0.075 * s;
  const v = (x, y, h) => [x * s, y * s, z - 0.01 + h];
  const up = [0, 0, 1];
  for (const side of [-1, 1]) {
    const c = side < 0 ? p.mark : p.markShade, x = (u) => side * u;
    // The body: a ridge from just behind the nose to the tail.
    facet(mesh, [v(0, 0.36, H), v(x(w / s), 0.36, 0), v(x(w / s * 0.5), -0.52, 0), v(0, -0.52, H * 0.6)], up, c);
    facet(mesh, [v(0, 0.62, 0), v(x(w / s), 0.36, 0), v(0, 0.36, H)], up, c); // the nose
    // The wing and the tailplane, their roots hidden in the body.
    facet(mesh, [v(x(0.02), 0.14, H * 0.7), v(x(0.5), -0.12, 0), v(x(0.5), -0.21, 0), v(x(0.02), -0.08, H * 0.7)], up, c);
    facet(mesh, [v(x(0.02), -0.36, H * 0.6), v(x(0.23), -0.48, 0), v(x(0.23), -0.54, 0), v(x(0.02), -0.48, H * 0.6)], up, c);
  }
  facet(mesh, [v(-w / s * 0.5, -0.52, 0), v(w / s * 0.5, -0.52, 0), v(0, -0.52, H * 0.6)], [0, -1, 0], p.markShade);
  return mesh;
}

/** The coin for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  const n = p.sides;
  if (!(n >= 8 && n % 4 === 0)) throw new Error(`coin: sides must be a multiple of 4 from 8, got ${n}`);
  if (p.emblem !== "star" && p.emblem !== "plane") throw new Error(`coin: emblem must be star or plane, got "${p.emblem}"`);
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
  const mark = p.emblem === "star" ? star(p, p.emblemSize * discR, discTop) : plane(p, 1.75 * p.emblemSize * discR, discTop);
  const half = merge(face, mark);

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
