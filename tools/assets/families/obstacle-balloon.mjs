/**
 * obstacle.balloon — an invented hot-air balloon: an envelope of striped
 * gores, its mouth, the burner frame, ropes and a wicker basket. Floats
 * with its basket's bottom at y = 0 (the game sets the altitude).
 *
 * Metres, base centred at the origin.
 */
import { beam, box, lathe, merge } from "../modeling/index.mjs";

export const DEFAULTS = {
  // Widest radius of the envelope. 4.5 m makes the whole balloon 15.9 m
  // tall, so that it fits in one cell of the flight grid (18 m, lanes.mjs).
  radius: 4.5,
  gores: 12, // flat faces around
  stripes: ["obstacle", "obstacle.white"], // gore colours, repeated around
  crown: "obstacle", // colour of the top cap
};

/** Envelope profile [radius, y] for a widest radius of 1, mouth at y = 0, bottom to top. */
const PROFILE = [[0, 0.06], [0.2, 0], [0.3, 0.25], [0.66, 0.73], [0.92, 1.2], [1, 1.58], [0.95, 1.95], [0.76, 2.3], [0.42, 2.58], [0, 2.68]];

/** The balloon for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  const R = p.radius;
  const basket = 1.15, gap = R * 0.6; // basket height, from basket top to mouth
  const mouth = basket + gap;
  const bands = PROFILE.length - 1;
  const envelope = lathe(PROFILE.map(([r, y]) => [r * R, mouth + y * R]), {
    sides: p.gores,
    color: (side, band) => (band === 0 ? "metal" : band >= bands - 1 ? p.crown : p.stripes[side % p.stripes.length]),
  });
  const mouthR = 0.2 * R;
  const corners = [[-0.7, -0.7], [0.7, -0.7], [0.7, 0.7], [-0.7, 0.7]];
  return merge(
    envelope,
    box({ size: [1.6, basket, 1.6], color: "trunk", top: "trunk", bottom: "trunk" }),
    box({ size: [1.75, 0.18, 1.75], at: [0, basket - 0.18, 0], color: "trim", bottom: "trim" }), // basket rim
    box({ size: [0.7, 0.6, 0.7], at: [0, basket + 1.6, 0], color: "metal", bottom: "metal" }), // burner
    corners.map(([x, z]) => beam([x, basket, z], [0, basket + 1.6, 0], { width: 0.07, color: "metal" })),
    corners.map(([x, z]) => beam([x, basket, z], [x * mouthR * 1.3, mouth + 0.2, z * mouthR * 1.3], { width: 0.06, color: "trunk" })),
  );
}
