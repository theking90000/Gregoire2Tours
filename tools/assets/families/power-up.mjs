/**
 * power-up — the five power-ups the plane picks up (C25, decisions 4 and 5),
 * one `kind` each, in the coins' cartoon style: bold flat-faced shapes, one
 * colour per power-up that says which it is before its shape does, at 200 to
 * 275 m/s:
 *
 * - afterburner: a nozzle and its flame down to a point, a yellow core;
 *   orange.
 * - magnet: a horseshoe magnet, opening up, white poles; red.
 * - double: a "2" with a small "×" beside it, reading right from behind
 *   (-z, where the game's camera is); violet.
 * - jump: an arrow up with fins, two blades crossed so that it reads from
 *   every side while it spins; green.
 * - shield: a heater shield, a faceted light dome inside a dark rim; blue.
 *
 * Like the coin, each spins about y in the game and bobs a little, inside a
 * common luminous ring (power-up-halo.mjs, its own model). Flat slabs have
 * their faces towards ±z, the back the mirror of the front (the "2" reads
 * mirrored from the front, +z: seen once a turn, like any spinning glyph).
 *
 * Each colour is a palette role of the group `pickups` named after the kind
 * (`afterburner…`, `magnet…`, `double…`, `superjump…`, `shield…`),
 * fixed by the kind (retune them in palette.mjs). Drawn in metres at a
 * height of 10 m, then scaled to `size`. 50 to 140 triangles.
 *
 * Metres, base centred at the origin (resting on y = 0 like every model).
 */
import { merge, Mesh, prism } from "../modeling/index.mjs";

const REFERENCE = 10; // metres: the height the shapes below are drawn at

export const DEFAULTS = {
  kind: "shield", // afterburner, magnet, double, jump or shield
  size: 10, // metres, the height; the whole power-up is scaled to it (the coin: 8 m)
  // The settings below are in metres at a 10 m height.
  thickness: 2, // front to back (the magnet 1.3 times it, the arrow's blades 0.8, the afterburner's nozzle a little more)
  times: true, // the "×" beside the "2"
};

const KINDS = ["afterburner", "magnet", "double", "jump", "shield"];

/** Points of an arc about [cx, cy], from angle a0 to a1 (degrees), `steps` segments, both ends included. */
function arc([cx, cy], radius, a0, a1, steps) {
  return Array.from({ length: steps + 1 }, (_, i) => {
    const a = ((a0 + ((a1 - a0) * i) / steps) * Math.PI) / 180;
    return [cx + radius * Math.cos(a), cy + radius * Math.sin(a)];
  });
}

/** A flat slab: the profile (x, y) pushed over `thickness` along z, centred on z = 0. */
const slab = (profile, thickness, face, side) => prism(profile, { length: thickness, color: side, ends: face });

/**
 * A nozzle on top, its flame down to a point: flat like the others, in
 * layers standing out of each other on both faces (the flame, its yellow
 * core, the nozzle, its flange).
 */
function afterburner(p) {
  const t = p.thickness;
  // Three tongues down, the middle one longest: fire, not a drop (nor the shield's outline).
  const flame = [[0, 0], [0.9, 2.3], [2.1, 1.2], [2.5, 3.0], [2.9, 4.8], [2.6, 6.5], [1.8, 7.5],
    [-1.8, 7.5], [-2.6, 6.5], [-2.9, 4.8], [-2.5, 3.0], [-2.1, 1.2], [-0.9, 2.3]];
  const centre = [0, 5.6], k = 0.55; // the core: the flame shrunk about this point
  const core = flame.map(([x, y]) => [centre[0] + k * (x - centre[0]), centre[1] + k * (y - centre[1])]);
  const nozzle = [[-1.9, 7.3], [1.9, 7.3], [2.6, 9.3], [-2.6, 9.3]];
  const flange = [[-2.9, 9.2], [2.9, 9.2], [2.9, 10], [-2.9, 10]];
  return merge(
    slab(flame, t, "afterburner.flame", "afterburner"),
    slab(core, t + 0.5, "afterburner.core", "afterburner.flame"),
    slab(nozzle, t + 0.6, "afterburner", "afterburner.dark"),
    slab(flange, t + 0.9, "afterburner.dark", "afterburner.dark"),
  );
}

/** A horseshoe magnet opening up: a red U, white poles on top. */
function magnet(p) {
  const outer = 4.4, inner = 2, centre = [0, outer], poles = 7.6, top = 10;
  const t = p.thickness * 1.3; // thicker: a solid block of a magnet, still a red bar edge-on
  const u = [
    [-outer, poles],
    ...arc(centre, outer, 180, 360, 8),
    [outer, poles],
    [inner, poles],
    ...arc(centre, inner, 360, 180, 8),
    [-inner, poles],
  ];
  const pole = (x) => slab([[x - (outer - inner) / 2, poles], [x + (outer - inner) / 2, poles],
    [x + (outer - inner) / 2, top], [x - (outer - inner) / 2, top]], t, "magnet.pole", "magnet.poleside");
  const mid = (outer + inner) / 2;
  return merge(slab(u, t, "magnet", "magnet.side"), pole(-mid), pole(mid));
}

/** A "2", the "×" in the hollow left of its diagonal; mirrored in x, it reads right from -z. */
function double(p) {
  const hook = [0, 6.8], outer = 3.2, inner = 1.5, start = -40, end = 165;
  const two = [
    [-3.2, 0], [3.2, 0], [3.2, 1.8], [-0.6, 1.8],
    ...arc(hook, outer, start, end, 8),
    ...arc(hook, inner, end, start, 8),
    [-3.2, 1.8],
  ];
  const parts = [slab(two, p.thickness, "double", "double.side")];
  if (p.times) {
    // A plus sign of arms 0.7 m wide, 2.4 m across, turned by 45°.
    const a = 1.2, w = 0.35, c = [-2.2, 4.9];
    const plus = [[w, w], [a, w], [a, -w], [w, -w], [w, -a], [-w, -a], [-w, -w], [-a, -w], [-a, w], [-w, w], [-w, a], [w, a]];
    const k = Math.SQRT1_2;
    const times = plus.map(([x, y]) => [c[0] + k * (x - y), c[1] + k * (x + y)]);
    parts.push(slab(times, p.thickness * 0.8, "double.mark", "double.side"));
  }
  return merge(parts).scale([-1, 1, 1]);
}

/** An arrow up, its head light, fins at the foot: two blades crossed at right angles. */
function jump(p) {
  const t = p.thickness * 0.8;
  // A wide head over a long thin shaft, small swept fins at its foot (not a fir tree).
  const head = [[0, 10], [-3.8, 6.0], [3.8, 6.0]];
  const body = [[-1.0, 6.0], [-1.0, 2.6], [-2.6, 0.8], [-2.6, 0], [-1.0, 0.9], [1.0, 0.9], [2.6, 0], [2.6, 0.8], [1.0, 2.6], [1.0, 6.0]];
  const blade = merge(slab(head, t, "superjump.head", "superjump.side"), slab(body, t, "superjump", "superjump.side"));
  return merge(blade, blade.rotateY(Math.PI / 2));
}

/** A heater shield: a dark rim, a low faceted dome inside it on each face, light and shaded facets in turn. */
function shield(p) {
  const outline = [[0, 0], [2.3, 1.3], [3.8, 3.2], [4.5, 5.6], [4.7, 10], [-4.7, 10], [-4.5, 5.6], [-3.8, 3.2], [-2.3, 1.3]];
  const centre = [0, 6], inset = 0.72, rise = 0.7, h = p.thickness / 2;
  const dome = new Mesh();
  const base = outline.map(([x, y]) => [centre[0] + inset * (x - centre[0]), centre[1] + inset * (y - centre[1]), h - 0.01]);
  const apex = [centre[0], centre[1], h + rise];
  // The outline runs counter-clockwise seen from +z: (a, b, apex) faces +z.
  for (let i = 0; i < base.length; i++) {
    const a = base[i], b = base[(i + 1) % base.length];
    dome.triangle(a, b, apex, i % 2 ? "shield.shade" : "shield.light");
  }
  return merge(slab(outline, p.thickness, "shield", "shield.side"), dome, dome.scale([1, 1, -1]));
}

const BUILD = { afterburner, magnet, double, jump, shield };

/** The power-up for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  if (!KINDS.includes(p.kind)) throw new Error(`power-up: kind must be one of ${KINDS.join(", ")}, got "${p.kind}"`);
  if (!(p.thickness > 0.2 && p.thickness < 5)) throw new Error(`power-up: thickness must be between 0.2 and 5, got ${p.thickness}`);
  return BUILD[p.kind](p).scale(p.size / REFERENCE);
}
