/**
 * cimes-tank — the water tank to jump over on a roof of the peaks (C07,
 * `W`), drawn like a game prop (T2 review): a big round tank on four thick
 * splayed legs, a white band, a cone roof with a light; its top
 * CIMES.waterTankTop metres above the roof.
 *
 * Metres, base centred at the origin.
 */
import { beam, box, lathe, merge } from "../modeling/index.mjs";
import { CIMES } from "../cimes.mjs";

export const DEFAULTS = {
  radius: 11, // the tank's
  legs: 9, // the legs' height
  tank: "obstacle",
  band: "obstacle.white",
};

/** The tank for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  const R = p.radius, H = p.legs;
  const roof = 3.2, body = CIMES.waterTankTop - H - roof - 1.2; // 1.2: the light on top
  if (!(body > 3)) throw new Error(`legs of ${H} m leave no room for the tank under ${CIMES.waterTankTop} m`);
  const foot = R * 0.85, head = R * 0.55;
  const corners = [[-1, -1], [1, -1], [1, 1], [-1, 1]];
  const legAt = (t, [sx, sz]) => {
    const r = foot + t * (head - foot);
    return [sx * r, t * H, sz * r];
  };
  const k = Math.SQRT1_2;
  return merge(
    // Legs from inside their feet: a sloped bar's corners would dip under the roof.
    corners.map((c) => beam(legAt(0.08, c), legAt(1, c), { width: 1.8, color: "metal", ends: "metal" })),
    corners.map((c) => box({ size: [3.2, 0.8, 3.2], at: legAt(0, c), color: "cimes.concrete" })),
    // A ring beam halfway up the legs.
    corners.map((c, i) => beam(legAt(0.5, c), legAt(0.5, corners[(i + 1) % 4]), { width: 1, color: "metal" })),
    // The tank: a closed rounded bottom, straight sides with a white band, a cone roof.
    lathe([
      [0, H], [R * 0.6, H], [R, H + 1.4], [R, H + body * 0.45], [R + 0.25, H + body * 0.45], [R + 0.25, H + body * 0.7],
      [R, H + body * 0.7], [R, H + body], [R + 0.6, H + body], [R * 0.15, H + body + roof], [0, H + body + roof],
    ], { sides: 12, color: (_, band) => (band === 4 ? p.band : band >= 8 ? "metal" : p.tank) }),
    box({ size: [1.2, 1.2, 1.2], at: [0, H + body + roof, 0], color: "beacon" }),
    // A ladder up one leg, for scale.
    beam([foot * k * 1.4, 0, 0], [R * 1.02, H + body * 0.45, 0], { width: 0.5, color: "metal" }),
  );
}
