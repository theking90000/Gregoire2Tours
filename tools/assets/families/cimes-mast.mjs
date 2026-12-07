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
import { beam, box, cylinder, lathe, merge, recentredBoxes, repeat } from "../modeling/index.mjs";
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
  const mast = merge(
    // Legs, one piece per band so that each carries its colour.
    repeat(p.bands, (b) => [0, 1, 2, 3].map((k) => beam(at(b * band, k), at((b + 1) * band, k), { width: LEG, color: color(b) }))),
    // A ring and an X on every face of every band.
    repeat(p.bands, (b) => [0, 1, 2, 3].map((k) => {
      const l = (k + 1) % 4, y0 = b * band, y1 = (b + 1) * band;
      return [
        beam(at(y1, k), at(y1, l), { width: BRACE * 1.3, color: color(b) }),
        beam(at(y0, k), at(y1, l), { width: BRACE, color: color(b) }),
        beam(at(y0, l), at(y1, k), { width: BRACE, color: color(b) }),
      ];
    })),
    // Feet.
    [0, 1, 2, 3].map((k) => box({ size: [LEG * 1.8, 1, LEG * 1.8], at: [...at(0, k)].map((v, a) => (a === 1 ? foot : v)), color: "cimes.concrete" })),
  );
  // A ring of big dishes two thirds up, facing out.
  const ringY = foot + lattice * 0.62;
  const r = half(lattice * 0.62);
  const dishes = merge(
    cylinder({ radius: r * 1.45, height: 1.2, sides: 8, at: [0, ringY - 0.6, 0], color: "metal", bottom: "metal" }),
    repeat(p.dishes, (i) => {
      const a = Math.PI / 4 + (2 * Math.PI * i) / p.dishes;
      const dish = lathe([[0, 0], [3.2, 1.1], [3.6, 1.7], [0, 0.7]], { sides: 10, color: "obstacle.white" })
        .map(([x, y, z]) => [x, z, y])
        .scale([-1, 1, 1]);
      return dish.rotateY(a).translate([(r + 0.8) * Math.sin(a), ringY + 2.4, (r + 0.8) * Math.cos(a)]);
    }),
  );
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
