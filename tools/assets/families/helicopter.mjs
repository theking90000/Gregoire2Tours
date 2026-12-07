/**
 * helicopter — an invented light helicopter hovering still (C07, decision
 * 17): it takes the balloons' roles in the world of peaks. Alone (`H`), it
 * hovers high: the plane ducks under its skids. Carrying a load (`h`, `load:
 * true`), a glass facade panel for a tower under construction hangs under it
 * at the plane's riding height: the plane jumps over it.
 *
 * Cabin with its glazed nose, engine hump, tail boom, fin and tail rotor,
 * skids, a four-blade main rotor (still: its spin is for C18), lights.
 *
 * Metres, base centred at the origin (the skids, or the load's bottom),
 * nose towards +z.
 */
import { beam, box, cylinder, merge, repeat } from "../modeling/index.mjs";

export const DEFAULTS = {
  body: "obstacle", // main colour
  stripe: "obstacle.white",
  load: false, // a facade panel hanging under it
  loadHeight: 8, // the panel, from its bottom (the model's base) up
  cable: 4, // from the panel's top to the skids
};

const ROTOR = 6.6; // blade length from the axis

function helicopter(p) {
  const cabinY = 1.1;
  return merge(
    // Skids and struts.
    [-1, 1].map((s) => beam([s * 1.5, 0.15, -2.6], [s * 1.5, 0.15, 2.8], { width: 0.2, color: "metal", ends: "metal" })),
    [-1, 1].flatMap((s) => [-1.3, 1.6].map((z) => beam([s * 1.5, 0.15, z], [s * 1.0, cabinY + 0.2, z], { width: 0.14, color: "metal" }))),
    // Cabin, a stripe, the glazed nose, the engine hump.
    box({ size: [2.8, 2.6, 5.2], at: [0, cabinY, -0.3], color: p.body, bottom: p.body, topScale: 0.9 }),
    box({ size: [2.86, 0.5, 5.26], at: [0, cabinY + 0.9, -0.3], color: p.stripe, top: false }),
    box({ size: [2.4, 2.1, 1.8], at: [0, cabinY + 0.2, 3.1], color: "glazing.dark", bottom: p.body, topScale: 0.7 }),
    box({ size: [1.8, 1.1, 3.2], at: [0, cabinY + 2.4, -0.8], color: p.body, top: p.stripe }),
    // Tail boom, fin, stabiliser, tail rotor.
    beam([0, cabinY + 1.6, -2.6], [0, cabinY + 2.1, -9.2], { width: 0.7, depth: 0.9, color: p.body, ends: p.body }),
    box({ size: [0.25, 2.2, 1.4], at: [0, cabinY + 1.9, -9], color: p.stripe }),
    box({ size: [2.6, 0.15, 0.8], at: [0, cabinY + 1.9, -8.2], color: p.body, bottom: p.body }),
    box({ size: [0.1, 2.4, 0.3], at: [0.3, cabinY + 2.1, -9.4], color: "metal" }),
    // Main rotor: mast, hub, four blades.
    cylinder({ radius: 0.25, height: 0.8, sides: 6, at: [0, cabinY + 3.5, -0.6], color: "metal" }),
    cylinder({ radius: 0.5, height: 0.3, sides: 6, at: [0, cabinY + 4.3, -0.6], color: "metal", bottom: "metal" }),
    repeat(4, (i) => box({ size: [0.45, 0.12, ROTOR], at: [0, cabinY + 4.45, ROTOR / 2 + 0.2], color: "cimes.graphite", bottom: "cimes.graphite" })
      .rotateY(Math.PI / 4 + (i * Math.PI) / 2).translate([0, 0, -0.6])),
    // Lights: under the cabin, on the fin.
    box({ size: [0.35, 0.35, 0.35], at: [0, cabinY - 0.35, 0], color: "beacon", top: "beacon" }),
    box({ size: [0.3, 0.3, 0.3], at: [0, cabinY + 3.1, -9], color: "beacon" }),
  );
}

/** A glass facade panel on its way to a tower: frame, bands, lifting beam. */
function panel(p) {
  const w = 10, h = p.loadHeight, d = 0.8;
  return merge(
    box({ size: [w, h, d], color: "cimes.glass", bottom: "cimes.trim", top: "cimes.trim" }),
    repeat(Math.floor(h / 2), (i) => box({ size: [w + 0.1, 0.35, d + 0.1], at: [0, 1.6 + i * 2, 0], color: "cimes.trim", top: false })),
    [-1, 1].map((s) => box({ size: [0.4, h, d + 0.2], at: [s * (w / 2 - 0.2), 0, 0], color: "obstacle.yellow", top: "obstacle.yellow" })),
    box({ size: [w + 0.6, 0.5, 1], at: [0, h, 0], color: "obstacle.yellow", bottom: "obstacle.yellow" }),
  );
}

/** The helicopter for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  if (!p.load) return helicopter(p);
  const skids = p.loadHeight + 0.5 + p.cable;
  const hook = [0, skids + 0.6, -0.4];
  return merge(
    panel(p),
    [-1, 1].map((s) => beam([s * 4.5, p.loadHeight + 0.5, 0], hook, { width: 0.1, color: "metal" })),
    helicopter(p).translate([0, skids, 0]),
  );
}
