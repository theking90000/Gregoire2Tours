/**
 * power-up — the five power-ups the plane picks up (C25, decisions 4 and 5),
 * one `kind` each, in a chunky, glossy "toy" style (asked by the user on
 * 2026-12-13, after mobile game icons: the style, never their objects):
 * round, puffed-up, stocky volumes with generous bevels, saturated colours
 * in two tones at least (light on top, deeper and warmer on the sides and
 * underneath), painted white highlights on the shiny parts, simple details
 * (metal bands, stripes), big heads and thick bases. One colour per
 * power-up, which says which it is before its shape does, at 200 to 275 m/s:
 *
 * - afterburner: a little upright toy jet engine, chrome bands, a dark
 *   round intake on top, a big layered flame out of its nozzle (light
 *   yellow core, orange, red orange); orange.
 * - magnet: a horseshoe of round section, silver poles; red.
 * - double: a puffed-up round violet badge, a thick cream "×2" in relief on
 *   each face, each reading right from its own side.
 * - jump: a fat rounded arrow on a thick lime spring, on a metal base; green.
 * - shield: a domed blue heater shield in a thick light border, a light
 *   star in relief; blue.
 *
 * Each fills the common luminous ring (power-up-halo.mjs, 14 m across, its
 * own model; place both by their centres). The game spins it about y and
 * bobs it, like the coin.
 *
 * Colours: every part names a material (`afterburner`, `chrome`, `flame`,
 * `blaze`, `magnet`, `double`, `glyph`, `superjump`, `spring`, `shield`,
 * `rim`), and shade() gives each face the material's tone for where it
 * points: `.light` up, the base tone towards ±z (the camera, the badge
 * faces), `.dark` sideways and down; `gloss` on shiny materials where a
 * light up, left and in front would glint. Retune them in palette.mjs.
 *
 * Drawn in metres at a height of about 10 m, then scaled by size / 10.
 * 300 to 500 triangles (LIMITS.pickup). Metres, base centred at the origin
 * (resting on y = 0 like every model).
 */
import { lathe, loft, merge, Mesh, prism, tube } from "../modeling/index.mjs";

const REFERENCE = 10; // metres: the size the shapes below are drawn at

export const DEFAULTS = {
  kind: "shield", // afterburner, magnet, double, jump or shield
  size: 10, // metres: the whole power-up is scaled by size / 10 (about 10 m high; the coin: 8 m)
  gloss: true, // painted white highlights on the shiny parts
};

const KINDS = ["afterburner", "magnet", "double", "jump", "shield"];
// Materials that glint (gloss); the flame and the spring do not.
// Materials that glow rather than shade: the same tone facing any side
// (the afterburner's flame blades, crossed: one of them faces ±x).
const GLOWING = new Set(["flame", "blaze", "ember"]);
const SHINY = new Set(["afterburner", "chrome", "magnet", "double", "glyph", "superjump", "shield", "rim"]);

const normalOf = ([a, b, c]) => {
  const u = [b[0] - a[0], b[1] - a[1], b[2] - a[2]], v = [c[0] - a[0], c[1] - a[1], c[2] - a[2]];
  const n = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]];
  const l = Math.hypot(...n);
  return n.map((x) => x / l);
};
// The glint: a light up, to the left seen from the camera (+x) and in
// front, on either face (the power-up spins).
const GLINT = (() => {
  const g = [0.45, 0.75, 0.48], l = Math.hypot(...g);
  return g.map((x) => x / l);
})();

/**
 * Every triangle painted with a material (its role, without tone) gets the
 * tone for where it faces: up → `.light`, towards ±z → the base tone,
 * sideways or down → `.dark`; shiny materials glint near GLINT.
 */
function shade(mesh, gloss) {
  return new Mesh(mesh.triangles.map(({ p, color }) => {
    const n = normalOf(p);
    const glint = GLINT[0] * n[0] + GLINT[1] * n[1] + GLINT[2] * Math.abs(n[2]);
    let tone;
    if (gloss && SHINY.has(color) && glint > 0.94) tone = "gloss";
    else if (n[1] > 0.5) tone = `${color}.light`;
    else if (n[1] < -0.35) tone = `${color}.dark`;
    else if (Math.abs(n[2]) > 0.55 || GLOWING.has(color)) tone = color;
    else tone = `${color}.dark`;
    return { p, color: tone };
  }));
}

/** Points of an arc about [cx, cy], from angle a0 to a1 (degrees), `steps` segments, both ends included. */
function arc([cx, cy], radius, a0, a1, steps) {
  return Array.from({ length: steps + 1 }, (_, i) => {
    const a = ((a0 + ((a1 - a0) * i) / steps) * Math.PI) / 180;
    return [cx + radius * Math.cos(a), cy + radius * Math.sin(a)];
  });
}

/**
 * A puffed-up slab: a convex outline (x, y) pushed over `depth` along z,
 * centred on z = 0, with round bevels front and back (the outline shrunk
 * about `centre` towards the faces).
 */
function puffy(outline, { depth, centre, color, bevel = 0.8 }) {
  const h = depth / 2;
  const at = (z, k) => ({
    z, points: outline.map(([x, y]) => [centre[0] + k * (x - centre[0]), centre[1] + k * (y - centre[1])]),
  });
  const k = (f) => 1 - (1 - bevel) * f; // f = 1 at the faces
  return loft([at(-h, k(1)), at(-h * 0.8, k(0.45)), at(-h * 0.45, k(0.1)), at(h * 0.45, k(0.1)), at(h * 0.8, k(0.45)), at(h, k(1))],
    { color, back: color, front: color });
}

/**
 * A little toy jet engine, upright, its nozzle down: a stocky round orange
 * body between chrome bands, a round intake on top (a dark disc), and a big
 * layered flame out of the nozzle, as big as the body: red orange outside,
 * orange, a light yellow core, each layer standing out of the one around
 * it. The flame is two flat blades crossed at right angles, so that it
 * reads from every side while the power-up spins.
 */
function afterburner() {
  // Radius and height, from the nozzle's inner lip up to the intake's dark disc.
  const body = [[1.7, 5.3], [2.35, 5.3], [2.55, 5.7], [3.0, 6.35], [3.05, 6.95],
    [2.9, 7.05], [2.95, 8.65], [3.25, 8.75], [3.25, 9.45], [2.75, 9.75], [2.2, 9.55], [0, 9.55]];
  const bands = ["chrome", "chrome", "afterburner", "chrome", "chrome", "afterburner", "chrome", "chrome", "chrome", "intake", "intake"];
  const engine = lathe(body, { sides: 10, rotation: 0, color: (_, band) => bands[band] });
  // The flame, pointing down from the nozzle: three tongues, a round belly.
  const outline = [[0, 0], [0.9, 1.7], [2.0, 1.0], [2.5, 2.3], [3.1, 3.4], [3.0, 4.7], [2.2, 5.7],
    [-2.2, 5.7], [-3.0, 4.7], [-3.1, 3.4], [-2.5, 2.3], [-2.0, 1.0], [-0.9, 1.7]];
  // Bigger than the body (1.15 times the outline), each layer from the nozzle down.
  const layer = (k, depth, color) => prism(
    outline.map(([x, y]) => [1.15 * k * x, 5.7 + 1.15 * k * (y - 5.7)]), { length: depth, color });
  const blade = merge(layer(1, 0.9, "ember"), layer(0.8, 1.4, "blaze"), layer(0.58, 1.9, "flame"));
  return merge(engine, blade, blade.rotateY(Math.PI / 2));
}

/** A horseshoe magnet of round section, opening up, silver poles with a collar. */
function magnet() {
  const half = 3.05, r = 1.75, bottom = half + r, poles = 7.4, top = 9.9;
  const u = [[-half, poles], [-half, bottom], ...arc([0, bottom], half, 180, 360, 10).slice(1, -1), [half, bottom], [half, poles]]
    .map(([x, y]) => [x, y, 0]);
  const pole = (x) => tube([[x, poles, 0], [x, poles + 0.35, 0], [x, top - 0.3, 0], [x, top, 0]], {
    radius: r + 0.12, sides: 12, color: "chrome", up: [0, 0, 1],
  });
  return merge(tube(u, { radius: r, sides: 12, color: "magnet", ends: false }), pole(-half), pole(half));
}

/** The "×2" glyph seen from its reader, centred on x = 0: a × left, a 2 right. */
function timesTwo() {
  // The 2: a hook, a diagonal, a thick bar; drawn 6 high, at [1.5, 0].
  const hook = [1.5, 3.9], outer = 2.1, inner = 0.75;
  const two = [
    [-0.6, 0], [3.6, 0], [3.6, 1.35], [1.15, 1.35],
    ...arc(hook, outer, -38, 165, 8),
    ...arc(hook, inner, 165, -38, 6),
    [-0.6, 1.35],
  ].map(([x, y]) => [x, y + 0.05]);
  // The ×: two arms 1.15 wide, 3 across, about [-2.25, 2.5].
  const a = 1.5, w = 0.58, c = [-2.25, 2.5], k = Math.SQRT1_2;
  const plus = [[w, w], [a, w], [a, -w], [w, -w], [w, -a], [-w, -a], [-w, -w], [-a, -w], [-a, w], [-w, w], [-w, a], [w, a]];
  const times = plus.map(([x, y]) => [c[0] + k * (x - y), c[1] + k * (x + y)]);
  return [two, times];
}

/** A puffed-up round violet badge, a thick "×2" in relief on each face. */
function double() {
  const radius = 5.3, centre = [0, radius], depth = 2.6;
  const badge = puffy(arc(centre, radius, 0, 360, 20).slice(0, -1), { depth, centre, color: "double", bevel: 0.8 });
  // The glyph, 6 m high, centred on the badge; on the front face (-z, the
  // camera's side) mirrored in x to read right from there; on the back as drawn.
  const glyphs = timesTwo().map((shape) => shape.map(([x, y]) => [x * 0.95, y * 0.95 + centre[1] - 3.0]));
  const raised = 0.75, face = depth / 2 - 0.05;
  const front = glyphs.map((g) => prism(g.map(([x, y]) => [-x, y]), { length: raised, at: [0, 0, -face - raised / 2 + 0.25], color: "glyph" }));
  const back = glyphs.map((g) => prism(g, { length: raised, at: [0, 0, face + raised / 2 - 0.25], color: "glyph" }));
  return merge(badge, front, back);
}

/** A fat rounded arrow up on a thick spring, on a metal base. */
function jump() {
  // The base: a short round puck.
  const base = lathe([[0, 0], [2.4, 0], [2.8, 0.35], [2.8, 0.75], [2.4, 1.0], [0, 1.0]], { sides: 12, color: "chrome" });
  // The spring: 2.5 turns from the base up to the arrow.
  const turns = 2.5, steps = 20, coil = 2.25, wire = 0.62, y0 = 1.2, y1 = 4.6;
  const helix = Array.from({ length: steps + 1 }, (_, i) => {
    const a = (2 * Math.PI * turns * i) / steps;
    return [coil * Math.cos(a), y0 + ((y1 - y0) * i) / steps, coil * Math.sin(a)];
  });
  const spring = tube(helix, { radius: wire, sides: 6, color: "spring", up: [0, 1, 0] });
  // The arrow: a short thick shaft and a big rounded head, puffed up.
  const shaft = puffy([[-1.4, 4.4], [1.4, 4.4], [1.4, 6.6], [-1.4, 6.6]], { depth: 2.4, centre: [0, 5.5], color: "superjump", bevel: 0.75 });
  const head = puffy([[-3.9, 6.1], [3.9, 6.1], [4.45, 6.55], [0.7, 10.05], [0, 10.35], [-0.7, 10.05], [-4.45, 6.55]],
    { depth: 2.8, centre: [0, 7.6], color: "superjump", bevel: 0.72 });
  return merge(base, spring, shaft, head);
}

/** A domed blue heater shield in a thick light border, a light star in relief. */
function shield() {
  const right = [[4.3, 10.2], [4.75, 9.8], [4.85, 7.4], [4.55, 5.2], [3.9, 3.3], [2.8, 1.7], [1.45, 0.6], [0, 0]];
  // Counter-clockwise from the point: up the right side, along the top, down the left.
  const ring = [[0, 0], ...[...right].reverse().slice(1), ...right.slice(0, -1).map(([x, y]) => [-x, y])];
  const centre = [0, 6];
  const border = puffy(ring, { depth: 3.0, centre, color: "rim", bevel: 0.85 });
  const field = puffy(ring.map(([x, y]) => [centre[0] + 0.78 * (x - centre[0]), centre[1] + 0.78 * (y - centre[1])]),
    { depth: 4.0, centre, color: "shield", bevel: 0.7 });
  // A five-pointed star in relief on each face, in the border's light colour.
  const star = Array.from({ length: 10 }, (_, k) => {
    const a = Math.PI / 2 + (k * Math.PI) / 5, r = k % 2 ? 0.85 : 2.0;
    return [r * Math.cos(a), 6.3 + r * Math.sin(a)];
  });
  const face = 2.0 - 0.1, raised = 0.5;
  const stars = [-1, 1].map((side) => prism(star, { length: raised, at: [0, 0, side * (face + raised / 2 - 0.15)], color: "rim" }));
  return merge(border, field, stars);
}

const BUILD = { afterburner, magnet, double, jump, shield };

/** The power-up for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  if (!KINDS.includes(p.kind)) throw new Error(`power-up: kind must be one of ${KINDS.join(", ")}, got "${p.kind}"`);
  const mesh = shade(BUILD[p.kind](p), p.gloss);
  return mesh.translate([0, -mesh.bounds().min[1], 0]).scale(p.size / REFERENCE); // resting on y = 0
}
