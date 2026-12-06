/**
 * Building parts shared by the building families: walls with window bands
 * and pilasters, cornice and parapet, terrace ledges, roof clutter (stair
 * house, water tank, air conditioners, mast). Metres; `at` is the centre of
 * a part's base.
 */
import { beam, box, cylinder, merge, repeat } from "../modeling/index.mjs";

const PILASTER_DEPTH = 0.5; // half of it sticks out of the wall
const BAND_OUT = 0.04; // window bands stand just proud of the wall

/** Pilasters on a w × d block: a pier at each corner, inner ones every `bay` metres. */
export function pilasters({ w, d, y0, height, bay, color }) {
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

/**
 * `floors` floors of a w × d block from `y0`: wall, one window band per
 * floor (`windowBand` = its share of the floor height), pilasters every
 * `bay` metres (0: none). Open at the top: a cornice or a ledge covers it.
 */
export function shaft({ w, d, y0, floors, floorHeight, windowBand, bay, facade, glazing }) {
  const height = floors * floorHeight;
  const band = windowBand * floorHeight;
  return merge(
    box({ size: [w, height, d], at: [0, y0, 0], color: facade, top: false }),
    repeat(floors, (i) => box({
      size: [w + 2 * BAND_OUT, band, d + 2 * BAND_OUT],
      at: [0, y0 + i * floorHeight + (floorHeight - band) / 2, 0],
      color: glazing, top: false,
    })),
    bay > 0 ? pilasters({ w, d, y0, height, bay, color: facade }) : null,
  );
}

/**
 * Cornice slab (its top is the roof) and parapet walls around a roof of
 * w × d at height y; the roof itself is 0.5 m higher.
 */
export function roofEdge(w, d, y, { parapet = 1.1, color = "trim" } = {}) {
  const t = 0.3, h = parapet;
  return merge(
    box({ size: [w + 1.2, 0.5, d + 1.2], at: [0, y, 0], color, top: "roof", bottom: color }),
    h > 0 ? [
      box({ size: [w + 1.2, h, t], at: [0, y + 0.5, (d + 1.2 - t) / 2], color }),
      box({ size: [w + 1.2, h, t], at: [0, y + 0.5, -(d + 1.2 - t) / 2], color }),
      box({ size: [t, h, d + 1.2 - 2 * t], at: [(w + 1.2 - t) / 2, y + 0.5, 0], color }),
      box({ size: [t, h, d + 1.2 - 2 * t], at: [-(w + 1.2 - t) / 2, y + 0.5, 0], color }),
    ] : null,
  );
}

/** A ledge of `height` around a w × d block at y, where a narrower block starts. */
export function ledge(w, d, y, height = 0.4) {
  return box({ size: [w + 0.6, height, d + 0.6], at: [0, y, 0], color: "trim", top: "roof", bottom: "trim" });
}

/** Stair house: a small room with a flat slab, on a roof at `at`. */
export function stairHouse(at) {
  return merge(
    box({ size: [3.4, 3, 4], at, color: "rooftop" }),
    box({ size: [3.8, 0.25, 4.4], at: [at[0], at[1] + 3, at[2]], color: "trim", bottom: "trim" }),
  );
}

/** Wooden water tank with a conical lid, on four legs, standing at `at`. */
export function waterTank(at, { radius = 1.6, legs = 2.2, height = 2.8 } = {}) {
  const [x, y, z] = at;
  const leg = radius * 0.5625;
  return merge(
    [-1, 1].flatMap((sx) => [-1, 1].map((sz) =>
      box({ size: [0.25, legs, 0.25], at: [x + sx * leg, y, z + sz * leg], color: "metal", top: false }))),
    cylinder({ radius, height, sides: 8, at: [x, y + legs, z], color: "trunk", bottom: "trunk" }),
    cylinder({ radius: radius + 0.1, radiusTop: 0.15, height: 1, sides: 8, at: [x, y + legs + height, z], color: "metal", bottom: "metal" }),
  );
}

/** `count` air conditioners in a row along x from `at`. */
export function airConditioners(count, at) {
  return repeat(count, (i) => box({ size: [1.3, 1, 2], at: [at[0] + i * 2.2, at[1], at[2]], color: "metal" }));
}

/** A thin mast with a warning light on top. */
export function mast(at, height = 9) {
  return merge(
    cylinder({ radius: 0.18, height, sides: 4, at, color: "metal" }),
    box({ size: [0.5, 0.5, 0.5], at: [at[0], at[1] + height, at[2]], color: "beacon" }),
  );
}

/** A railing (posts and a top rail) along a straight line, `height` high. */
export function railing(from, to, { height = 1, spacing = 1.5, color = "trim" } = {}) {
  const length = Math.hypot(to[0] - from[0], to[2] - from[2]);
  const n = Math.max(1, Math.round(length / spacing));
  const lift = (p) => [p[0], p[1] + height, p[2]];
  return merge(
    beam(lift(from), lift(to), { width: 0.12, color }),
    repeat(n + 1, (i) => {
      const t = i / n;
      const p = [from[0] + t * (to[0] - from[0]), from[1], from[2] + t * (to[2] - from[2])];
      return beam(p, lift(p), { width: 0.1, color });
    }),
  );
}
