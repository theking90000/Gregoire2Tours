/**
 * helicopter — an invented helicopter hovering still (C07, decision 17),
 * drawn like a game prop (T2 review): a big round-shouldered cabin, thick
 * skids, a fat tail, a rotor as wide as a lane. It takes the balloons' roles
 * in the world of peaks. Alone (`H`), it hovers high: the plane ducks under
 * its skids. Carrying a load (`h`, `load: true`), a glass facade panel for a
 * tower under construction hangs under it at the plane's riding height: the
 * plane jumps over it.
 *
 * collision(params): the cabin and the skids (the load included), not the
 * thin rotor blades nor the tail, in the model's coordinates.
 *
 * Metres, base centred at the origin (the skids, or the load's bottom),
 * nose towards +z.
 */
import { beam, box, cylinder, merge, recentredBoxes, repeat } from "../modeling/index.mjs";

export const DEFAULTS = {
  body: "obstacle", // main colour
  stripe: "obstacle.white",
  load: false, // a facade panel hanging under it
  loadHeight: 8, // the panel, from its bottom (the model's base) up
  loadWidth: 30,
  cable: 3.5, // from the panel's top to the skids
};

const ROTOR = 15; // blade length from the axis: a 30 m disc
const CABIN = { w: 11, h: 8, l: 15, y: 1.8 }; // over the skids

function helicopter(p) {
  const { w, h, l, y } = CABIN;
  const top = y + h;
  return merge(
    // Thick skids, turned up at the front, and their struts.
    [-1, 1].map((s) => [
      beam([s * 6, 0.4, -7], [s * 6, 0.4, 6.5], { width: 0.9, color: "metal", ends: "metal" }),
      beam([s * 6, 0.4, 6.5], [s * 6, 1.6, 8.2], { width: 0.9, color: "metal", ends: "metal" }),
      ...[-3.5, 3.5].map((z) => beam([s * 6, 0.4, z], [s * 4.4, y + 0.6, z], { width: 0.7, color: "metal" })),
    ]),
    // The cabin: a wide, rounded-looking body (two stacked tapers), a stripe, the glazed nose.
    box({ size: [w, h * 0.6, l], at: [0, y, -0.5], color: p.body, bottom: p.body, topScale: 1.05 }),
    box({ size: [w * 1.05, h * 0.4, l * 1.05], at: [0, y + h * 0.6, -0.5], color: p.body, topScale: 0.8 }),
    box({ size: [w + 0.3, 1.2, l + 0.3], at: [0, y + h * 0.35, -0.5], color: p.stripe, top: false }),
    box({ size: [w * 0.85, h * 0.75, 3.6], at: [0, y + 0.4, l / 2 + 1.2], color: "glazing.dark", bottom: p.body, topScale: 0.65 }),
    // Engine hump with intakes.
    box({ size: [w * 0.6, 2.2, l * 0.55], at: [0, top, -1.5], color: p.body, top: p.stripe }),
    [-1, 1].map((s) => box({ size: [0.6, 1.2, 2], at: [s * w * 0.3, top + 0.5, 0.5], color: "cimes.graphite" })),
    // A fat tail boom, a big fin, the stabiliser, the tail rotor.
    beam([0, y + h * 0.55, -l / 2], [0, y + h * 0.75, -l / 2 - 11], { width: 2.4, depth: 2.8, color: p.body, ends: p.body }),
    box({ size: [0.9, 6, 3.6], at: [0, y + h * 0.6, -l / 2 - 11], color: p.stripe, topScale: 0.8 }),
    box({ size: [7, 0.6, 2.4], at: [0, y + h * 0.6, -l / 2 - 9], color: p.body, bottom: p.body }),
    box({ size: [0.4, 6, 1.1], at: [0.9, y + h * 0.75, -l / 2 - 11.8], color: "cimes.graphite" }),
    // Main rotor: mast, hub, four wide blades.
    cylinder({ radius: 0.7, height: 1.6, sides: 6, at: [0, top + 2.2, -1], color: "metal" }),
    cylinder({ radius: 1.4, height: 0.7, sides: 6, at: [0, top + 3.8, -1], color: "metal", bottom: "metal" }),
    repeat(4, (i) => box({ size: [1.8, 0.4, ROTOR], at: [0, top + 4, ROTOR / 2 + 0.6], color: "cimes.graphite", bottom: "cimes.graphite" })
      .rotateY((i * Math.PI) / 2).translate([0, 0, -1])),
    // Lights: under the cabin, on the fin, at the tail.
    box({ size: [1, 0.8, 1], at: [0, y - 0.8, 1], color: "beacon", top: "beacon" }),
    box({ size: [0.9, 0.9, 0.9], at: [0, y + h * 0.6 + 6, -l / 2 - 11], color: "beacon" }),
  );
}

/** A glass facade panel on its way to a tower: frame, bands, lifting beam. */
function panel(p) {
  const w = p.loadWidth, h = p.loadHeight, d = 3;
  return merge(
    box({ size: [w, h, d], color: "cimes.glass", bottom: "cimes.trim", top: "cimes.trim" }),
    repeat(Math.floor(h / 2.6), (i) => box({ size: [w + 0.2, 0.6, d + 0.2], at: [0, 1.8 + i * 2.6, 0], color: "cimes.trim", top: false })),
    [-1, 1].map((s) => box({ size: [1.4, h, d + 0.4], at: [s * (w / 2 - 0.7), 0, 0], color: "obstacle.yellow", top: "obstacle.yellow" })),
    box({ size: [w + 1, 1.2, d + 0.6], at: [0, h, 0], color: "obstacle.yellow", bottom: "obstacle.yellow" }),
  );
}

function parts(params) {
  const p = { ...DEFAULTS, ...params };
  const cabin = (y0) => ({ min: [-6.5, y0, -8], max: [6.5, y0 + CABIN.y + CABIN.h + 2.2, 9] });
  if (!p.load) return { mesh: helicopter(p), boxes: [cabin(0)] };
  const skids = p.loadHeight + 1.2 + p.cable;
  const hook = [0, skids + 1, 0];
  return {
    mesh: merge(
      panel(p),
      [-1, 1].map((s) => beam([s * (p.loadWidth / 2 - 3), p.loadHeight + 1.2, 0], hook, { width: 0.5, color: "metal" })),
      helicopter(p).translate([0, skids, 0]),
    ),
    boxes: [
      { min: [-p.loadWidth / 2, 0, -2], max: [p.loadWidth / 2, p.loadHeight + 1.2, 2] }, // the panel
      cabin(skids),
    ],
  };
}

/** The helicopter for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  return parts(params).mesh;
}

/** Its collision boxes, in the model's coordinates (see above). */
export function collision(params) {
  const { mesh, boxes } = parts(params);
  return recentredBoxes(mesh, boxes);
}
