/**
 * cimes-mast — the telecom tower to jump over in the world of peaks (C07,
 * `A`), drawn like a game prop (T2 review): squat and thick, as wide as
 * most of a lane, red and white bands, a ring of big dishes, a cabin and a
 * spike with a light. Its top is CIMES.mastTop metres above the surface it
 * stands on.
 *
 * - On the floor (`host: true`): it stands on the roof of a lower tower
 *   whose top is `hostTop` metres under the floor; the tower rises from the
 *   cut like every tower of the peaks (cimes-tower), so the model's y = 0
 *   is the cut.
 * - On a roof (`host: false`): the mast alone, its base on the roof.
 *
 * collision(params): its box, from the surface it stands on to its top
 * (landing on it is landing, C07 question 2), in the model's coordinates.
 *
 * Metres, base centred at the origin.
 */
import { beam, box, cylinder, merge, recentredBoxes, repeat } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { build as tower } from "./cimes-tower.mjs";

export const DEFAULTS = {
  host: true,
  hostTop: -12, // the host tower's roof, under the floor
  hostWidth: 30,
  foot: 22, // width of the mast at its foot
  head: 9, // width at the top of the lattice
  bands: 4, // painted bands, red at the bottom
  dishes: 3,
  facade: "cimes.slate",
};

const LEG = 2.2; // thick legs: it must read from far away
const BRACE = 1.1;
const CABIN = 4; // the cabin on top, its height
const SPIKE = 5; // the spike over the cabin, its light included

/**
 * A leg from `from` to `to` whose square section stays level and square to
 * the axes (a beam's would turn with the leg's slope and read as a twisted
 * blade): an upright box, sheared.
 */
function post(from, to, width, color) {
  const h = to[1] - from[1];
  const dx = to[0] - from[0], dz = to[2] - from[2];
  return box({ size: [width, h, width], color })
    .map(([x, y, z]) => [from[0] + x + (dx * y) / h, from[1] + y, from[2] + z + (dz * y) / h]);
}

function parts(params) {
  const p = { ...DEFAULTS, ...params };
  const base = p.host
    ? tower({ top: p.hostTop, width: p.hostWidth, depth: p.hostWidth, setbacks: [], crown: "flat", facade: p.facade, fins: 1 })
    : null;
  // The flat crown's machine room is narrower than the mast's foot: stand on the roof slab.
  const foot = base ? fromFloor(p.hostTop) + 1.2 : 0;
  const top = p.host ? fromFloor(CIMES.mastTop) : CIMES.mastTop;
  const lattice = top - foot - CABIN - SPIKE;
  if (!(lattice > 8)) throw new Error(`the mast would be ${lattice.toFixed(1)} m tall: lower hostTop`);
  const half = (y) => (p.foot + (p.head - p.foot) * (y / lattice)) / 2; // half width at height y
  const band = lattice / p.bands;
  const color = (b) => (b % 2 ? "obstacle.white" : "obstacle");
  const corner = (y, k) => {
    const h = half(y);
    return [[-h, -h], [h, -h], [h, h], [-h, h]][k];
  };
  // The legs start inside their feet: a sloped bar's corners would dip under the surface.
  const at = (y, k) => {
    const [x, z] = corner(y, k);
    return [x, foot + Math.max(y, 0.6), z];
  };
  // A solid tapered core in bands, four legs at its corners, horizontal
  // rings between the bands. No diagonal braces: a sloped bar's square
  // section turns with its direction, and crossing ones read as twisted
  // planks (T2 review).
  const coreWidth = (y) => 0.5 * p.foot + (0.75 * p.head - 0.5 * p.foot) * (y / lattice);
  const mast = merge(
    repeat(p.bands, (b) => {
      const y0 = b * band, w0 = coreWidth(y0), w1 = coreWidth(y0 + band);
      return box({ size: [w0, band, w0], at: [0, foot + y0, 0], topScale: w1 / w0, color: color(b), top: b + 1 === p.bands ? color(b) : false });
    }),
    // Legs, one piece per band so that each carries its colour.
    repeat(p.bands, (b) => [0, 1, 2, 3].map((k) => post(at(b * band, k), at((b + 1) * band, k), LEG, color(b)))),
    // Rings: horizontal bars between the legs, and struts to the core, at each band's top.
    repeat(p.bands - 1, (b) => {
      const y = (b + 1) * band;
      return [0, 1, 2, 3].map((k) => {
        const [x, z] = corner(y, k);
        const inner = coreWidth(y) / 2;
        return [
          beam(at(y, k), at(y, (k + 1) % 4), { width: BRACE * 1.3, color: "obstacle.white", ends: "obstacle.white" }),
          beam(at(y, k), [Math.sign(x) * inner, foot + y, Math.sign(z) * inner], { width: BRACE, color: "metal" }),
        ];
      });
    }),
    // Feet.
    [0, 1, 2, 3].map((k) => box({ size: [LEG * 1.8, 1, LEG * 1.8], at: [...at(0, k)].map((v, a) => (a === 1 ? foot : v)), color: "cimes.concrete" })),
  );
  // Big dishes on the core's faces, two thirds up, facing out: a drum turned
  // from +y to +z (a proper rotation about x keeps its faces outward), then
  // round the core.
  const dishY = lattice * 0.6;
  const reach = half(dishY) + 0.4; // just outside the legs' line
  const dishes = repeat(p.dishes, (i) => {
    const a = Math.PI + (2 * Math.PI * i) / p.dishes; // the first one towards the plane (-z)
    const dish = merge(
      cylinder({ radius: 3.4, height: 1, sides: 10, at: [0, 0.9, 0], color: "cimes.graphite", top: "obstacle.white", bottom: "cimes.graphite" }),
      cylinder({ radius: 0.5, height: 1.6, sides: 6, at: [0, 1.9, 0], color: "metal" }), // the feed
      // The mount, back into the core.
      box({ size: [1.4, reach - coreWidth(dishY) / 2 + 1, 1.4], at: [0, -(reach - coreWidth(dishY) / 2), 0], color: "metal", top: false }),
    ).map(([x, y, z]) => [x, -z, y]);
    return dish.rotateY(a).translate([reach * Math.sin(a), foot + dishY, reach * Math.cos(a)]);
  });
  // The cabin, its roof, the spike and its light.
  const cabinY = foot + lattice;
  const crown = merge(
    box({ size: [p.head + 1.5, CABIN, p.head + 1.5], at: [0, cabinY, 0], color: "obstacle", bottom: "obstacle", top: "obstacle.white" }),
    box({ size: [p.head + 1.9, 0.9, p.head + 1.9], at: [0, cabinY + 1.4, 0], color: "obstacle.white", top: false }),
    cylinder({ radius: 0.9, radiusTop: 0.3, height: SPIKE - 1.2, sides: 6, at: [0, cabinY + CABIN, 0], color: "obstacle.white" }),
    box({ size: [1.2, 1.2, 1.2], at: [0, top - 1.2, 0], color: "beacon" }),
  );
  const mesh = merge(base, mast, dishes, crown);
  const s = p.foot / 2 - 1;
  const from = p.host ? fromFloor(0) : 0;
  return { mesh, boxes: [{ min: [-s, from, -s], max: [s, top - SPIKE, s] }] };
}

/** The mast for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  return parts(params).mesh;
}

/** Its collision box, in the model's coordinates (see above). */
export function collision(params) {
  const { mesh, boxes } = parts(params);
  return recentredBoxes(mesh, boxes);
}
