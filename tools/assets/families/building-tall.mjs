/**
 * building.tall — an invented slender skyscraper: a podium, then tiers that step
 * back as they rise (window bands between pilasters), a crown and an
 * antenna with warning lights.
 *
 * Metres, base centred at the origin, entrance towards +z.
 */
import { box, cylinder, merge } from "../modeling/index.mjs";
import { airConditioners, ledge, roofEdge, shaft, stairHouse } from "./parts.mjs";

export const DEFAULTS = {
  width: 24, // x, of the first tier
  depth: 24, // z, of the first tier
  podiumFloors: 2,
  podiumMargin: 3, // how much wider than the first tier the podium is, on each side
  tiers: [18, 8, 5], // floors of each tier, bottom to top
  tierInset: 3, // each tier is this much narrower than the one below, on each side
  floorHeight: 3.5,
  groundHeight: 6,
  windowBand: 0.55, // share of a floor taken by its window band
  bay: 3,
  facade: "facade.lilac",
  glazing: "glazing",
  podium: "facade", // podium walls
  antenna: 22, // height of the antenna above the crown (0: none)
};

/** Podium: a tall glazed lobby, then a few wider floors under a terrace. */
function podium(p) {
  const w = p.width + 2 * p.podiumMargin, d = p.depth + 2 * p.podiumMargin;
  const h = p.groundHeight;
  const top = h + p.podiumFloors * p.floorHeight;
  return {
    top: top + 0.4,
    mesh: merge(
      box({ size: [w - 1.2, h, d - 1.2], color: "glazing.dark", top: false }),
      [-1, 1].flatMap((sx) => [-1, 1].map((sz) =>
        box({ size: [1.8, h, 1.8], at: [(sx * (w - 1.8)) / 2, 0, (sz * (d - 1.8)) / 2], color: p.podium, top: false }))),
      box({ size: [8, 0.4, 3], at: [0, 4, d / 2 + 1.5 - 0.6], color: "trim", bottom: "trim" }), // entrance canopy
      shaft({ w, d, y0: h, floors: p.podiumFloors, floorHeight: p.floorHeight, windowBand: 0.4, bay: 0, facade: p.podium, glazing: p.glazing }),
      ledge(w, d, top),
    ),
  };
}

/** The skyscraper for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  if (!p.tiers.length || p.tiers.some((n) => !(n >= 1))) throw new Error("tiers must list at least one tier of 1 floor or more");
  const base = podium(p);
  const parts = [base.mesh];
  let w = p.width, d = p.depth, y = base.top;
  p.tiers.forEach((floors, i) => {
    if (i > 0) {
      parts.push(ledge(w, d, y));
      y += 0.4;
      w -= 2 * p.tierInset;
      d -= 2 * p.tierInset;
      if (!(w > 4 && d > 4)) throw new Error(`tier ${i + 1} would be ${w.toFixed(1)} × ${d.toFixed(1)} m: fewer tiers or a smaller tierInset`);
    }
    parts.push(shaft({ w, d, y0: y, floors, floorHeight: p.floorHeight, windowBand: p.windowBand, bay: p.bay, facade: p.facade, glazing: p.glazing }));
    y += floors * p.floorHeight;
  });
  // Crown: cornice, a machine room, the antenna on top of it.
  parts.push(roofEdge(w, d, y, { parapet: 1.4 }));
  const roof = y + 0.5;
  parts.push(
    stairHouse([-w / 2 + 2.6, roof, -d / 2 + 2.8]),
    airConditioners(2, [w / 2 - 5.8, roof, d / 2 - 2.4]),
    box({ size: [w * 0.45, 3.2, d * 0.45], at: [0, roof, 0], color: "rooftop", top: "roof" }),
  );
  if (p.antenna > 0) {
    const foot = roof + 3.2;
    parts.push(
      cylinder({ radius: 0.9, radiusTop: 0.6, height: 2, sides: 6, at: [0, foot, 0], color: "metal" }),
      cylinder({ radius: 0.35, radiusTop: 0.08, height: p.antenna, sides: 4, at: [0, foot + 2, 0], color: "metal" }),
      box({ size: [0.6, 0.6, 0.6], at: [0, foot + 2 + p.antenna, 0], color: "beacon" }),
      box({ size: [0.5, 0.5, 0.5], at: [0, foot + 2 + p.antenna * 0.55, 0], color: "beacon", bottom: "beacon" }),
    );
  }
  return merge(parts);
}
