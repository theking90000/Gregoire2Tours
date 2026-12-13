/**
 * power-up-halo — the luminous ring around every power-up (C25, decision 5):
 * one model the five share, a ring facing ±z (the game's camera) with four
 * small sparkles on its diagonals. The game draws only opaque models (no
 * transparency in shaders/lit.glsl), so no bubble: a ring frames the
 * power-up instead, white outside, ice blue inside; the game makes it glow
 * like the coins (T4). It does not have to spin with the power-up: facing
 * the camera, it stays a full circle.
 *
 * Centred on the power-up: its centre at y = size / 2, like a 10 m power-up
 * whose centre is 5 m up when the ring is 14 m across (or place both by
 * their centres).
 *
 * Metres, base centred at the origin (resting on y = 0 like every model).
 */
import { lathe, merge, Mesh } from "../modeling/index.mjs";

export const DEFAULTS = {
  size: 14, // metres, outside to outside: the power-up (10 m) fits inside with room to spare
  tube: 0.9, // metres, the ring's thickness (radially and front to back)
  sides: 24, // segments around the ring
  sparkles: true, // four small four-pointed sparkles on the ring's diagonals
  sparkleSize: 2.2, // metres, a sparkle point to point
};

/** A flat four-pointed sparkle in the plane z = 0, centred on `at`, a ridge towards ±z: 8 triangles. */
function sparkle([x, y], size, depth) {
  const r = size / 2, w = r * 0.28, mesh = new Mesh();
  // Points up, right, down, left, with waists between them.
  const rim = [];
  for (let k = 0; k < 8; k++) {
    const a = (k * Math.PI) / 4, d = k % 2 ? w : r;
    rim.push([x + d * Math.sin(a), y + d * Math.cos(a), 0]);
  }
  for (const side of [1, -1]) {
    const apex = [x, y, side * depth];
    for (let k = 0; k < 8; k++) {
      const a = rim[k], b = rim[(k + 1) % 8];
      // The rim runs clockwise seen from +z: (b, a, apex) faces +z.
      if (side > 0) mesh.triangle(b, a, apex, k % 2 ? "halo.shade" : "halo");
      else mesh.triangle(a, b, apex, k % 2 ? "halo.shade" : "halo");
    }
  }
  return mesh;
}

/** The halo for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  if (!(p.sides >= 8)) throw new Error(`power-up-halo: sides must be at least 8, got ${p.sides}`);
  if (!(p.tube > 0 && p.tube < p.size / 4)) throw new Error(`power-up-halo: tube must be between 0 and a quarter of size, got ${p.tube}`);
  const R = (p.size - p.tube) / 2, t = p.tube / 2;
  // A diamond section turned about y (a closed loop: outer half white, inner
  // half ice blue), then stood up to face ±z.
  const section = [[R, -t], [R + t, 0], [R, t], [R - t, 0], [R, -t]];
  const ring = lathe(section, { sides: p.sides, rotation: 0, color: (_, band) => (band < 2 ? "halo" : "halo.shade") })
    .map(([x, y, z]) => [x, -z, y]);
  const parts = [ring];
  if (p.sparkles) {
    const d = R * Math.SQRT1_2;
    for (const [sx, sy] of [[1, 1], [-1, 1], [1, -1], [-1, -1]]) parts.push(sparkle([sx * d, sy * d], p.sparkleSize, t * 0.9));
  }
  return merge(parts).translate([0, p.size / 2, 0]);
}
