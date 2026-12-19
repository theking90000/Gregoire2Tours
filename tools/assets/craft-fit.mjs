/**
 * How a craft sits in the plane's collision box (C33, decision 2: every craft
 * has the airliner's box). Two measures, in the model's final coordinates
 * (metres, base centred at the origin, nose towards +z):
 *
 * - its envelope: the bounds of the model and of its spinning parts swept
 *   round their axes, to be held in the airliner's own bounds (a craft never
 *   reaches further than the plane the player knows);
 * - its fill: the share of the box's face covered by the craft's outline,
 *   seen from behind (as the game's camera sees it), from above and from
 *   the side, so that the player is never hit "in thin air".
 *
 * No Node API here: the gallery shows the same numbers.
 */

/**
 * The least share of the box a craft must fill in each view (tested,
 * tests/crafts.test.mjs). The airliner fills 46 % from behind, 45 % from
 * above, 83 % from the side: a craft must come close from behind and above
 * (the camera's view, the hits from the front and from above), and fill at
 * least half of it from the side (its long tube is hard to match).
 */
export const FIT = { rear: 0.4, top: 0.35, side: 0.5 };

/** The views: the two axes each one projects on ([x, y] from behind, [x, z] from above, [z, y] from the side). */
export const VIEWS = { rear: [0, 1], top: [0, 2], side: [2, 1] };

/**
 * The share (0 to 1) of `box`'s face seen along `view` covered by the
 * triangles' outline: the face cut in square cells of `cell` metres, a
 * cell counted when its centre falls in a projected triangle.
 */
export function cover(triangles, box, view, cell = 0.25) {
  const [u, v] = VIEWS[view];
  const nu = Math.max(1, Math.round((box.max[u] - box.min[u]) / cell));
  const nv = Math.max(1, Math.round((box.max[v] - box.min[v]) / cell));
  const du = (box.max[u] - box.min[u]) / nu, dv = (box.max[v] - box.min[v]) / nv;
  const hit = new Uint8Array(nu * nv);
  for (const [a, b, c] of triangles) {
    const p = [a, b, c].map((q) => [q[u], q[v]]);
    const area = (p[1][0] - p[0][0]) * (p[2][1] - p[0][1]) - (p[2][0] - p[0][0]) * (p[1][1] - p[0][1]);
    if (Math.abs(area) < 1e-9) continue; // seen edge-on
    const lo = (k) => Math.min(p[0][k], p[1][k], p[2][k]), hi = (k) => Math.max(p[0][k], p[1][k], p[2][k]);
    const i0 = Math.max(0, Math.ceil((lo(0) - box.min[u]) / du - 0.5)), i1 = Math.min(nu - 1, Math.floor((hi(0) - box.min[u]) / du - 0.5));
    const j0 = Math.max(0, Math.ceil((lo(1) - box.min[v]) / dv - 0.5)), j1 = Math.min(nv - 1, Math.floor((hi(1) - box.min[v]) / dv - 0.5));
    for (let i = i0; i <= i1; i++) {
      const x = box.min[u] + (i + 0.5) * du;
      for (let j = j0; j <= j1; j++) {
        if (hit[i * nv + j]) continue;
        const y = box.min[v] + (j + 0.5) * dv;
        const e = (s, t) => ((p[t][0] - p[s][0]) * (y - p[s][1]) - (p[t][1] - p[s][1]) * (x - p[s][0])) * Math.sign(area);
        if (e(0, 1) >= 0 && e(1, 2) >= 0 && e(2, 0) >= 0) hit[i * nv + j] = 1;
      }
    }
  }
  let n = 0;
  for (const h of hit) n += h;
  return n / hit.length;
}

/** The fill of `box` seen from behind, above and the side: { rear, top, side }. */
export function fill(triangles, box) {
  return Object.fromEntries(Object.keys(VIEWS).map((view) => [view, cover(triangles, box, view)]));
}

/** Bounds { min, max } of points. */
export function boundsOf(points) {
  const min = [Infinity, Infinity, Infinity], max = [-Infinity, -Infinity, -Infinity];
  for (const q of points)
    for (let a = 0; a < 3; a++) {
      min[a] = Math.min(min[a], q[a]);
      max[a] = Math.max(max[a], q[a]);
    }
  return { min, max };
}

/** `q` turned by `angle` radians about the axis (unit) through `at` (right-hand rule). */
export function turnAbout(q, at, axis, angle) {
  const d = [q[0] - at[0], q[1] - at[1], q[2] - at[2]];
  const c = Math.cos(angle), s = Math.sin(angle);
  const k = axis, kd = k[0] * d[0] + k[1] * d[1] + k[2] * d[2];
  const kx = [k[1] * d[2] - k[2] * d[1], k[2] * d[0] - k[0] * d[2], k[0] * d[1] - k[1] * d[0]];
  return [0, 1, 2].map((a) => at[a] + d[a] * c + kx[a] * s + k[a] * kd * (1 - c));
}

/** The points of a part swept round its axis (every `step` radians): what it covers while it spins. */
export function swept(points, at, axis, step = Math.PI / 36) {
  const out = [];
  for (let angle = 0; angle < 2 * Math.PI - 1e-9; angle += step) for (const q of points) out.push(turnAbout(q, at, axis, angle));
  return out;
}

/** True when `inner` lies in `outer`, give or take `slack` metres. */
export const holds = (outer, inner, slack = 0.01) =>
  inner.min.every((v, a) => v >= outer.min[a] - slack) && inner.max.every((v, a) => v <= outer.max[a] + slack);
