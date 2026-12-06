/**
 * building.mid — an invented office block of about ten floors: shop-front
 * ground floor behind corner piers, window bands between pilasters, a
 * cornice, a parapet and roof clutter (stair house, water tank, air
 * conditioners, mast). Optionally set back for its last floors.
 *
 * Metres, base centred at the origin, entrance towards +z.
 */
import { box, merge } from "../modeling/index.mjs";
import { airConditioners, ledge, mast, roofEdge, shaft, stairHouse, waterTank } from "./parts.mjs";

export const DEFAULTS = {
  width: 22, // x
  depth: 16, // z
  floors: 10, // above the ground floor, setback floors included
  floorHeight: 3.3,
  groundHeight: 4.6,
  windowBand: 0.5, // share of a floor taken by its window band
  bay: 4.4, // distance between pilasters
  setbackFloors: 0, // last floors on a narrower footprint
  setbackInset: 2.4, // how much narrower, on each side
  facade: "facade",
  glazing: "glazing",
  stairHouse: true,
  waterTank: false,
  airConditioners: 2,
  mast: false,
};

/** A block of `floors` floors from `y0`, with the family's look. */
const block = (p, w, d, y0, floors) => shaft({
  w, d, y0, floors, floorHeight: p.floorHeight, windowBand: p.windowBand, bay: p.bay, facade: p.facade, glazing: p.glazing,
});

/** Ground floor: dark shop fronts behind corner piers, a canopy over the entrance (+z). */
function groundFloor(p) {
  const { width: w, depth: d, groundHeight: h } = p;
  return merge(
    box({ size: [w - 0.8, h, d - 0.8], color: "glazing.dark", top: false }),
    [-1, 1].flatMap((sx) => [-1, 1].map((sz) =>
      box({ size: [1.4, h, 1.4], at: [(sx * (w - 1.4)) / 2, 0, (sz * (d - 1.4)) / 2], color: p.facade, top: false }))),
    box({ size: [w + 0.4, 0.6, d + 0.4], at: [0, h - 0.6, 0], color: "trim", top: false, bottom: "trim" }),
    box({ size: [5, 0.3, 1.8], at: [0, 3.2, d / 2 + 0.9], color: "trim", bottom: "trim" }),
  );
}

/** Roof clutter on a roof of w × d at height y (inside the parapet). */
function rooftop(p, w, d, y) {
  return merge(
    p.stairHouse ? stairHouse([-w / 2 + 3, y, -d / 2 + 3]) : null,
    p.waterTank ? waterTank([w / 2 - 3.2, y, -d / 2 + 3.2]) : null,
    airConditioners(p.airConditioners, [-w / 2 + 3, y, d / 2 - 2.6]),
    p.mast ? mast([w / 4, y, 0]) : null,
  );
}

/** The block for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  const lower = p.floors - p.setbackFloors;
  if (!(lower >= 1)) throw new Error(`setbackFloors (${p.setbackFloors}) must leave at least one floor below`);
  const parts = [groundFloor(p)];
  let w = p.width, d = p.depth;
  let y = p.groundHeight;
  parts.push(block(p, w, d, y, lower));
  y += lower * p.floorHeight;
  if (p.setbackFloors > 0) {
    // A terrace ledge, then the narrower top floors.
    parts.push(ledge(w, d, y));
    w -= 2 * p.setbackInset;
    d -= 2 * p.setbackInset;
    y += 0.4;
    parts.push(block(p, w, d, y, p.setbackFloors));
    y += p.setbackFloors * p.floorHeight;
  }
  parts.push(roofEdge(w, d, y), rooftop(p, w, d, y + 0.5));
  return merge(parts);
}
