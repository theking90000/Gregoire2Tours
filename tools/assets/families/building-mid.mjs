/**
 * building.mid — an invented office block of about ten floors: shop-front
 * ground floor behind corner piers, window bands between pilasters, a
 * cornice, a parapet and roof clutter (stair house, water tank, air
 * conditioners, mast). Optionally set back for its last floors.
 *
 * Metres, base centred at the origin, entrance towards +z.
 */
import { box, cylinder, merge, repeat } from "../modeling/index.mjs";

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

const PILASTER_DEPTH = 0.5; // half of it sticks out of the wall
const BAND_OUT = 0.04; // window bands stand just proud of the wall

/** Pilasters along one face: `n` bays → n - 1 inner pilasters and two corner ones. */
function pilasters(w, d, y0, height, bay, color) {
  const parts = [];
  // Corner piers wrap both faces.
  for (const sx of [-1, 1])
    for (const sz of [-1, 1])
      parts.push(box({ size: [0.9, height, 0.9], at: [(sx * w) / 2, y0, (sz * d) / 2], color, top: false }));
  for (const [length, across, alongX] of [[w, d, true], [d, w, false]]) {
    const n = Math.max(1, Math.round(length / bay));
    for (let k = 1; k < n; k++) {
      const u = -length / 2 + (k * length) / n;
      for (const side of [-1, 1]) {
        const v = (side * across) / 2;
        parts.push(box({
          size: alongX ? [0.6, height, PILASTER_DEPTH] : [PILASTER_DEPTH, height, 0.6],
          at: alongX ? [u, y0, v] : [v, y0, u],
          color, top: false,
        }));
      }
    }
  }
  return merge(parts);
}

/** A block of `floors` floors from `y0`: wall, window bands, pilasters (its top is covered). */
function shaft(p, w, d, y0, floors) {
  const height = floors * p.floorHeight;
  const band = p.windowBand * p.floorHeight;
  return merge(
    box({ size: [w, height, d], at: [0, y0, 0], color: p.facade, top: false }), // under the cornice
    repeat(floors, (i) => box({
      size: [w + 2 * BAND_OUT, band, d + 2 * BAND_OUT],
      at: [0, y0 + i * p.floorHeight + (p.floorHeight - band) / 2, 0],
      color: p.glazing, top: false,
    })),
    pilasters(w, d, y0, height, p.bay, p.facade),
  );
}

/** Cornice slab (its top is the roof) and parapet walls around a roof of w × d at height y. */
function roofEdge(w, d, y) {
  const t = 0.3, h = 1.1;
  return merge(
    box({ size: [w + 1.2, 0.5, d + 1.2], at: [0, y, 0], color: "trim", top: "roof", bottom: "trim" }),
    box({ size: [w + 1.2, h, t], at: [0, y + 0.5, (d + 1.2 - t) / 2], color: "trim" }),
    box({ size: [w + 1.2, h, t], at: [0, y + 0.5, -(d + 1.2 - t) / 2], color: "trim" }),
    box({ size: [t, h, d + 1.2 - 2 * t], at: [(w + 1.2 - t) / 2, y + 0.5, 0], color: "trim" }),
    box({ size: [t, h, d + 1.2 - 2 * t], at: [-(w + 1.2 - t) / 2, y + 0.5, 0], color: "trim" }),
  );
}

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
  const parts = [];
  if (p.stairHouse)
    parts.push(
      box({ size: [3.4, 3, 4], at: [-w / 2 + 3, y, -d / 2 + 3], color: "rooftop" }),
      box({ size: [3.8, 0.25, 4.4], at: [-w / 2 + 3, y + 3, -d / 2 + 3], color: "trim", bottom: "trim" }),
    );
  if (p.waterTank) {
    const at = [w / 2 - 3.2, y, -d / 2 + 3.2];
    parts.push(
      [-1, 1].flatMap((sx) => [-1, 1].map((sz) =>
        box({ size: [0.25, 2.2, 0.25], at: [at[0] + sx * 0.9, y, at[2] + sz * 0.9], color: "metal", top: false }))),
      cylinder({ radius: 1.6, height: 2.8, sides: 8, at: [at[0], y + 2.2, at[2]], color: "trunk", bottom: "trunk" }),
      cylinder({ radius: 1.7, radiusTop: 0.15, height: 1, sides: 8, at: [at[0], y + 5, at[2]], color: "metal", bottom: "metal" }),
    );
  }
  parts.push(repeat(p.airConditioners, (i) =>
    box({ size: [1.3, 1, 2], at: [-w / 2 + 3 + i * 2.2, y, d / 2 - 2.6], color: "metal" })));
  if (p.mast) {
    const at = [w / 4, y, 0];
    parts.push(
      cylinder({ radius: 0.18, height: 9, sides: 4, at, color: "metal" }),
      box({ size: [0.5, 0.5, 0.5], at: [at[0], y + 9, at[2]], color: "beacon" }),
    );
  }
  return merge(parts);
}

/** The block for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  const lower = p.floors - p.setbackFloors;
  if (!(lower >= 1)) throw new Error(`setbackFloors (${p.setbackFloors}) must leave at least one floor below`);
  const parts = [groundFloor(p)];
  let w = p.width, d = p.depth;
  let y = p.groundHeight;
  parts.push(shaft(p, w, d, y, lower));
  y += lower * p.floorHeight;
  if (p.setbackFloors > 0) {
    // A terrace ledge, then the narrower top floors.
    parts.push(box({ size: [w + 0.6, 0.4, d + 0.6], at: [0, y, 0], color: "trim", top: "roof", bottom: "trim" }));
    w -= 2 * p.setbackInset;
    d -= 2 * p.setbackInset;
    y += 0.4;
    parts.push(shaft(p, w, d, y, p.setbackFloors));
    y += p.setbackFloors * p.floorHeight;
  }
  parts.push(roofEdge(w, d, y), rooftop(p, w, d, y + 0.5));
  return merge(parts);
}
