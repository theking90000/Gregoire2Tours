/**
 * scenery.water-tower — an invented elevated water tank: four splayed legs
 * with ring beams and cross braces, a ladder, a rounded tank with a gallery
 * and a conical roof.
 *
 * Metres, base centred at the origin.
 */
import { beam, box, cylinder, lathe, merge, repeat } from "../modeling/index.mjs";

export const DEFAULTS = {
  legHeight: 15,
  tankRadius: 3.6,
  tank: "facade.mint",
  roof: "metal",
};

/** The water tower for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  const H = p.legHeight, R = p.tankRadius;
  const foot = R * 0.95, head = R * 0.62;
  const legAt = (t) => (k) => {
    const sx = k === 0 || k === 3 ? -1 : 1, sz = k < 2 ? -1 : 1;
    const r = foot + t * (head - foot);
    return [sx * r, t * H, sz * r];
  };
  const levels = [0, 1 / 3, 2 / 3, 1];
  const parts = [
    [0, 1, 2, 3].map((k) => merge(
      box({ size: [1.2, 0.5, 1.2], at: [legAt(0)(k)[0], 0, legAt(0)(k)[2]], color: "rooftop", top: "ground" }),
      beam(legAt(0)(k), legAt(1)(k), { width: 0.45, color: "metal" }),
    )),
    // Ring beams and one cross brace per face and storey.
    levels.slice(1).map((t, i) => [0, 1, 2, 3].map((k) => {
      const l = (k + 1) % 4;
      const below = levels[i];
      return [
        beam(legAt(t)(k), legAt(t)(l), { width: 0.22, color: "metal" }),
        beam(legAt(below)(k), legAt(t)(l), { width: 0.12, color: "metal" }),
        beam(legAt(below)(l), legAt(t)(k), { width: 0.12, color: "metal" }),
      ];
    })),
    // Ladder up the front (+z) right leg.
    repeat(2, (i) => beam([0.8 * (i ? 1 : -1) * 0.25, 0.5, foot + 0.3], [0.8 * (i ? 1 : -1) * 0.25, H + 0.3, head + 0.3], { width: 0.08, color: "metal" })),
  ];
  // Tank: rounded bottom, straight wall, a gallery, a conical roof and its finial.
  const y = H;
  parts.push(
    lathe([[0, -0.9], [R * 0.6, -0.5], [R * 0.95, 0.2], [R, 0.8], [R, 4.4]].map(([r, h]) => [r, y + h + 0.9]), { sides: 12, color: p.tank }),
    cylinder({ radius: R + 0.9, height: 0.25, sides: 12, at: [0, y + 1.6, 0], color: "metal", bottom: "metal" }),
    lathe([[R + 0.25, 0], [R * 0.6, 1.2], [0.4, 2.6], [0, 2.7]].map(([r, h]) => [r, y + 5.3 + h]), { sides: 12, color: p.roof }),
    // Roof overhang underside, so the roof reads closed from below.
    lathe([[0, 0], [R + 0.25, 0]].map(([r, h]) => [r, y + 5.3 + h]), { sides: 12, color: p.roof }),
    box({ size: [0.3, 0.6, 0.3], at: [0, y + 8, 0], color: "metal" }),
  );
  return merge(parts);
}
