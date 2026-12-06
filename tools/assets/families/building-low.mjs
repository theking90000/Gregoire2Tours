/**
 * building.low — an invented low block of 3 or 4 floors: shop fronts under
 * an awning, window bands between pilasters, balconies with railings on the
 * front, a cornice and a flat roof with its stair house (and, if asked, a
 * water tank or air conditioners).
 *
 * Metres, base centred at the origin, front (shops, balconies) towards +z.
 */
import { box, merge, prism, repeat } from "../modeling/index.mjs";
import { airConditioners, railing, roofEdge, shaft, stairHouse, waterTank } from "./parts.mjs";

export const DEFAULTS = {
  width: 16, // x
  depth: 12, // z
  floors: 3, // above the ground floor
  floorHeight: 3.1,
  groundHeight: 4,
  windowBand: 0.45, // share of a floor taken by its window band
  bay: 3.2, // distance between pilasters
  facade: "facade.rose",
  glazing: "glazing",
  awning: "facade.mint", // shop awning over the ground floor, front side
  balconies: 2, // per floor, on the front
  waterTank: false,
  airConditioners: 0,
};

/** Ground floor: shop windows between piers, a sloping awning on the front. */
function groundFloor(p) {
  const { width: w, depth: d, groundHeight: h } = p;
  return merge(
    box({ size: [w - 0.6, h, d - 0.6], color: "glazing.dark", top: false }),
    repeat(4, (i) => {
      // Piers at both ends and between the shops of the front.
      const x = -w / 2 + 0.6 + (i * (w - 1.2)) / 3;
      return box({ size: [1.2, h, d], at: [x, 0, 0], color: p.facade, top: false });
    }),
    box({ size: [w + 0.3, 0.5, d + 0.3], at: [0, h - 0.5, 0], color: "trim", top: false, bottom: "trim" }),
    // Awning: a wedge sloping down and out from the wall, over the shops.
    prism([[0, 0.9], [0, 0.6], [1.8, 0]], { length: w - 2, at: [0, h - 1.6, 0], color: p.awning, ends: p.awning })
      .rotateY(-Math.PI / 2) // the profile's outward x now points to +z
      .translate([0, 0, d / 2 + 0.01]),
  );
}

/** Balconies on the front face: a slab and a railing on three sides. */
function balconies(p, w, d, y0) {
  if (p.balconies <= 0) return null;
  const width = 2.8, out = 1.2;
  return repeat(p.floors, (f) => repeat(p.balconies, (i) => {
    const x = -w / 2 + ((i + 0.5) * w) / p.balconies;
    const y = y0 + f * p.floorHeight;
    const z = d / 2;
    const a = [x - width / 2, y + 0.25, z + out], b = [x + width / 2, y + 0.25, z + out];
    return merge(
      box({ size: [width, 0.25, out], at: [x, y, z + out / 2], color: "trim", bottom: "trim" }),
      railing(a, b, { spacing: 0.7 }),
      railing([a[0], a[1], z + 0.1], a, { spacing: out }),
      railing([b[0], b[1], z + 0.1], b, { spacing: out }),
    );
  }));
}

/** The block for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  const w = p.width, d = p.depth;
  const y0 = p.groundHeight;
  const top = y0 + p.floors * p.floorHeight;
  const roof = top + 0.5;
  return merge(
    groundFloor(p),
    shaft({ w, d, y0, floors: p.floors, floorHeight: p.floorHeight, windowBand: p.windowBand, bay: p.bay, facade: p.facade, glazing: p.glazing }),
    balconies(p, w, d, y0),
    roofEdge(w, d, top, { parapet: 0.9 }),
    stairHouse([-w / 2 + 2.6, roof, -d / 2 + 2.8]),
    p.waterTank ? waterTank([w / 2 - 2.6, roof, -d / 2 + 2.6], { radius: 1.3, legs: 1.8, height: 2.2 }) : null,
    airConditioners(p.airConditioners, [-w / 2 + 6.5, roof, d / 2 - 2.2]),
  );
}
