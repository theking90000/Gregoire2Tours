/**
 * Signed distance field of a glyph outline (C12 T1, decision 4).
 *
 * The outline is rasterized at `supersample` times the atlas resolution
 * (non-zero winding: overlapping contours, as in instances of variable
 * fonts, are filled as one shape), then an exact Euclidean distance
 * transform (Felzenszwalb & Huttenlocher) gives each fine pixel its distance
 * to the other side of the outline; atlas pixels take the fine distance at
 * their centre. Only integer and IEEE double arithmetic, in a fixed order:
 * the same outline always gives the same bytes.
 *
 * A single-channel SDF and not an MSDF: our fonts are round, the corners
 * that an SDF softens barely exist, and one channel is a third of the
 * memory and a simpler shader.
 */

const INF = 1e20;

/**
 * Line segments of a path (opentype.js commands, font units, y up), mapped
 * by `map(x, y) → [X, Y]`; curves are cut into chords of about `step`
 * mapped units.
 */
export function flatten(commands, map, step) {
  const edges = []; // [x0, y0, x1, y1]
  let start = null, last = null;
  const line = (p) => {
    if (last[0] !== p[0] || last[1] !== p[1]) edges.push([last[0], last[1], p[0], p[1]]);
    last = p;
  };
  const pieces = (length) => Math.min(64, Math.max(2, Math.ceil(length / step)));
  const dist = (a, b) => Math.hypot(b[0] - a[0], b[1] - a[1]);
  for (const c of commands) {
    if (c.type === "M") {
      if (start && last) line(start);
      start = last = map(c.x, c.y);
    } else if (c.type === "L") line(map(c.x, c.y));
    else if (c.type === "Q") {
      const p0 = last, p1 = map(c.x1, c.y1), p2 = map(c.x, c.y);
      const n = pieces(dist(p0, p1) + dist(p1, p2));
      for (let i = 1; i <= n; i++) {
        const t = i / n, u = 1 - t;
        line(i === n ? p2 : [u * u * p0[0] + 2 * u * t * p1[0] + t * t * p2[0], u * u * p0[1] + 2 * u * t * p1[1] + t * t * p2[1]]);
      }
    } else if (c.type === "C") {
      const p0 = last, p1 = map(c.x1, c.y1), p2 = map(c.x2, c.y2), p3 = map(c.x, c.y);
      const n = pieces(dist(p0, p1) + dist(p1, p2) + dist(p2, p3));
      for (let i = 1; i <= n; i++) {
        const t = i / n, u = 1 - t;
        const a = u * u * u, b = 3 * u * u * t, d = 3 * u * t * t, e = t * t * t;
        line(i === n ? p3 : [a * p0[0] + b * p1[0] + d * p2[0] + e * p3[0], a * p0[1] + b * p1[1] + d * p2[1] + e * p3[1]]);
      }
    } else if (c.type === "Z") {
      if (start && last) line(start);
      last = start;
    }
  }
  if (start && last) line(start);
  return edges;
}

/** Coverage of `edges` on a width × height grid (1 = inside), non-zero winding, pixel centres sampled. */
export function rasterize(edges, width, height) {
  const inside = new Uint8Array(width * height);
  const crossings = [];
  for (let row = 0; row < height; row++) {
    const y = row + 0.5;
    crossings.length = 0;
    for (const [x0, y0, x1, y1] of edges) {
      if (y0 === y1) continue;
      const up = y1 > y0;
      const lo = up ? y0 : y1, hi = up ? y1 : y0;
      if (y < lo || y >= hi) continue; // half-open: a vertex counts once
      crossings.push([x0 + ((y - y0) / (y1 - y0)) * (x1 - x0), up ? 1 : -1]);
    }
    crossings.sort((a, b) => a[0] - b[0] || a[1] - b[1]);
    let winding = 0;
    for (let k = 0; k + 1 < crossings.length; k++) {
      winding += crossings[k][1];
      if (winding === 0) continue;
      // Pixels whose centre lies in [x_k, x_k+1).
      const from = Math.max(0, Math.ceil(crossings[k][0] - 0.5));
      const to = Math.min(width, Math.ceil(crossings[k + 1][0] - 0.5));
      inside.fill(1, row * width + from, row * width + Math.max(from, to));
    }
  }
  return inside;
}

/** 1D squared distance transform of f (length n) into d, with scratch v (n) and z (n + 1). */
function transform1d(f, d, v, z, n) {
  let k = 0;
  v[0] = 0;
  z[0] = -INF;
  z[1] = INF;
  for (let q = 1; q < n; q++) {
    let s = (f[q] + q * q - (f[v[k]] + v[k] * v[k])) / (2 * q - 2 * v[k]);
    while (s <= z[k]) {
      k--;
      s = (f[q] + q * q - (f[v[k]] + v[k] * v[k])) / (2 * q - 2 * v[k]);
    }
    k++;
    v[k] = q;
    z[k] = s;
    z[k + 1] = INF;
  }
  k = 0;
  for (let q = 0; q < n; q++) {
    while (z[k + 1] < q) k++;
    const r = q - v[k];
    d[q] = r * r + f[v[k]];
  }
}

/** Squared distance from each pixel to the nearest pixel where `seed` is set. */
export function squaredDistance(seed, width, height) {
  const grid = new Float64Array(width * height);
  for (let i = 0; i < grid.length; i++) grid[i] = seed[i] ? 0 : INF;
  const n = Math.max(width, height);
  const f = new Float64Array(n), d = new Float64Array(n), v = new Int32Array(n), z = new Float64Array(n + 1);
  for (let x = 0; x < width; x++) {
    for (let y = 0; y < height; y++) f[y] = grid[y * width + x];
    transform1d(f, d, v, z, height);
    for (let y = 0; y < height; y++) grid[y * width + x] = d[y];
  }
  for (let y = 0; y < height; y++) {
    for (let x = 0; x < width; x++) f[x] = grid[y * width + x];
    transform1d(f, d, v, z, width);
    for (let x = 0; x < width; x++) grid[y * width + x] = d[x];
  }
  return grid;
}

/**
 * The SDF of a glyph: `commands` in font units, `scale` atlas pixels per
 * font unit; the atlas rectangle spans x in [left, left + width) and y in
 * (top - height, top] atlas pixels around the glyph's origin (y up). Each
 * byte is 255 × (0.5 + d / range), d the signed distance in atlas pixels
 * (positive inside), clamped; rows from the top.
 */
export function glyphSdf(commands, { scale, left, top, width, height, range, supersample: k }) {
  const fineWidth = width * k, fineHeight = height * k;
  const edges = flatten(commands, (x, y) => [(x * scale - left) * k, (top - y * scale) * k], 0.5 * k);
  const inside = rasterize(edges, fineWidth, fineHeight);
  const outside = new Uint8Array(inside.length);
  for (let i = 0; i < inside.length; i++) outside[i] = 1 - inside[i];
  const toInside = squaredDistance(inside, fineWidth, fineHeight);
  const toOutside = squaredDistance(outside, fineWidth, fineHeight);
  // Signed distance of a fine pixel, in fine pixels, the outline half a pixel away from the last pixel on its side.
  const fine = (x, y) => {
    const i = y * fineWidth + x;
    return inside[i] ? Math.sqrt(toOutside[i]) - 0.5 : 0.5 - Math.sqrt(toInside[i]);
  };
  const bytes = new Uint8Array(width * height);
  const half = k >> 1;
  for (let y = 0; y < height; y++)
    for (let x = 0; x < width; x++) {
      // An atlas pixel's centre lies between four fine pixels (k is even).
      const fx = x * k + half, fy = y * k + half;
      const d = (fine(fx - 1, fy - 1) + fine(fx, fy - 1) + fine(fx - 1, fy) + fine(fx, fy)) / (4 * k);
      bytes[y * width + x] = Math.min(255, Math.max(0, Math.round((0.5 + d / range) * 255)));
    }
  return bytes;
}
