/**
 * Basic shapes of the modeling library. Each returns a Mesh (mesh.mjs) in
 * metres, its base resting on `at` (centre of the base, default the origin).
 *
 * Colours are palette roles (palette.mjs). `color` paints the sides; `top`
 * and `bottom` paint the caps, or leave them out with `false`. Bottoms are
 * left out by default: most shapes stand on something, and a face nobody
 * sees still costs triangles.
 *
 *   box({ size: [20, 30, 15], color: "facade", top: "roof" })
 *   box({ size: [20, 30, 15], topScale: 0.8 })           // narrows with height
 *   cylinder({ radius: 2, height: 4, sides: 8, at: [3, 30, 0], color: "metal" })
 *   extrude([[0, 0], [10, 0], [10, 6], [4, 6], [0, 10]], { height: 12 })  // any contour, seen from above
 *   prism([[-5, 0], [5, 0], [0, 3]], { length: 12 })      // a profile (x, y) pushed along z: gable roof
 *   repeat(10, (i) => box({ … at: [0, i * 3, 0] }))       // one mesh from n copies
 *   beam([0, 0, 0], [4, 10, 0], { width: 0.2, color: "metal" })  // a bar between two points: lattices, cables, guy wires
 *   lathe([[0, 0], [3, 2], [4, 6], [0, 9]], { sides: 12 })  // a profile [radius, y] turned about y: balloons, tanks, tree crowns
 *   loft([{ z: 0, points: hexagon }, { z: 6, points: [[0, 0], [0, 0], …] }])  // sections along z: fuselages, a pointed nose
 *   tube([[0, 0, 0], [0, 4, 0], [3, 7, 0]], { radius: 0.5, sides: 8 })  // a round bar along a path: magnets, springs, pipes
 */
import { Mesh, merge } from "./mesh.mjs";

/* ------------------------------------------------------------------ contours */

// Contours are lists of [x, z] points, seen from above, in any order of turn.
const crossY = (u, v) => u[1] * v[0] - u[0] * v[1];

/** Twice the signed area of a contour, positive when its caps face +y in extrude's order. */
function signedArea(contour) {
  let s = 0;
  for (let i = 0; i < contour.length; i++) {
    const a = contour[i], b = contour[(i + 1) % contour.length];
    s += a[1] * b[0] - a[0] * b[1];
  }
  return s;
}

function insideTriangle(p, a, b, c) {
  const d1 = crossY([b[0] - a[0], b[1] - a[1]], [p[0] - a[0], p[1] - a[1]]);
  const d2 = crossY([c[0] - b[0], c[1] - b[1]], [p[0] - b[0], p[1] - b[1]]);
  const d3 = crossY([a[0] - c[0], a[1] - c[1]], [p[0] - c[0], p[1] - c[1]]);
  return d1 >= 0 && d2 >= 0 && d3 >= 0;
}

/** Ear clipping of a simple contour already in cap order: triangles as index triples. */
function triangulate(contour) {
  const left = contour.map((_, i) => i);
  const out = [];
  let guard = 0;
  while (left.length > 3) {
    if (guard++ > 10000) throw new Error("extrude: the contour crosses itself");
    let clipped = false;
    for (let k = 0; k < left.length; k++) {
      const i = left[(k + left.length - 1) % left.length], j = left[k], l = left[(k + 1) % left.length];
      const a = contour[i], b = contour[j], c = contour[l];
      if (crossY([b[0] - a[0], b[1] - a[1]], [c[0] - b[0], c[1] - b[1]]) <= 1e-12) continue; // reflex
      if (left.some((m) => m !== i && m !== j && m !== l && insideTriangle(contour[m], a, b, c))) continue;
      out.push([i, j, l]);
      left.splice(k, 1);
      clipped = true;
      break;
    }
    if (!clipped) throw new Error("extrude: the contour crosses itself");
  }
  out.push(left);
  return out;
}

/** Regular polygon of `sides` corners on a circle of `radius`, first corner at `rotation` (radians). */
export function regularPolygon(sides, radius, rotation = 0) {
  if (!(sides >= 3)) throw new Error(`regularPolygon: needs at least 3 sides, got ${sides}`);
  return Array.from({ length: sides }, (_, k) => {
    const a = rotation + (2 * Math.PI * k) / sides;
    return [radius * Math.cos(a), radius * Math.sin(a)];
  });
}

/* ------------------------------------------------------------------ shapes */

/**
 * Extrusion of a contour ([x, z] points seen from above, convex or not) from
 * y = 0 up to `height`. `topScale` narrows (< 1) or widens the top contour
 * about the contour's origin.
 */
export function extrude(contour, { height, at = [0, 0, 0], topScale = 1, color = "facade", top = color, bottom = false } = {}) {
  if (!(height > 0)) throw new Error(`extrude: height must be > 0, got ${height}`);
  if (contour.length < 3) throw new Error(`extrude: a contour needs at least 3 points, got ${contour.length}`);
  const area = signedArea(contour);
  if (Math.abs(area) < 1e-12) throw new Error("extrude: the contour has no area");
  const c = area > 0 ? contour : [...contour].reverse();
  const [x, y, z] = at;
  const low = c.map(([u, v]) => [x + u, y, z + v]);
  const high = c.map(([u, v]) => [x + u * topScale, y + height, z + v * topScale]);
  const mesh = new Mesh();
  for (let i = 0; i < c.length; i++) {
    const j = (i + 1) % c.length;
    mesh.quad(low[i], low[j], high[j], high[i], color);
  }
  if (top || bottom) {
    const tris = triangulate(c);
    if (top) for (const [i, j, l] of tris) mesh.triangle(high[i], high[j], high[l], top);
    if (bottom) for (const [i, j, l] of tris) mesh.triangle(low[l], low[j], low[i], bottom);
  }
  return mesh;
}

/** Box of `size` [width (x), height (y), depth (z)], base centred on `at`. */
export function box({ size, at = [0, 0, 0], topScale = 1, color = "facade", top = color, bottom = false }) {
  const [w, h, d] = size;
  if (!(w > 0 && d > 0)) throw new Error(`box: size must be positive, got [${size}]`);
  const contour = [[-w / 2, -d / 2], [w / 2, -d / 2], [w / 2, d / 2], [-w / 2, d / 2]];
  return extrude(contour, { height: h, at, topScale, color, top, bottom });
}

/**
 * Upright cylinder with `sides` flat faces (a prism with few sides). A face,
 * not a corner, faces +z and +x when `sides` is a multiple of 4.
 */
export function cylinder({ radius, height, sides = 8, at = [0, 0, 0], radiusTop = radius, color = "metal", top = color, bottom = false }) {
  if (!(radius > 0)) throw new Error(`cylinder: radius must be > 0, got ${radius}`);
  return extrude(regularPolygon(sides, radius, Math.PI / sides), {
    height, at, topScale: radiusTop / radius, color, top, bottom,
  });
}

/**
 * A profile ([x, y] points, a section seen from the front) pushed along z
 * over `length`, centred on `at`: gable roofs, wedges, cornice profiles.
 * `ends` paints the two profile faces (false: open).
 */
export function prism(profile, { length, at = [0, 0, 0], color = "roof", ends = color }) {
  // Extrude along y, then turn y into z: a rotation of +90° about x maps
  // (x, y, z) to (x, -z, y), so the contour's second coordinate is -y.
  const along = extrude(profile.map(([x, y]) => [x, -y]), { height: length, color, top: ends, bottom: ends });
  return along.map(([x, y, z]) => [x + at[0], -z + at[1], y - length / 2 + at[2]]);
}

/** One mesh from `count` meshes made by `fn(i)`, i = 0 … count - 1. */
export function repeat(count, fn) {
  return merge(Array.from({ length: count }, (_, i) => fn(i)));
}

const norm = (v) => {
  const l = Math.hypot(...v);
  return v.map((x) => x / l);
};
const crossV = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];

/**
 * A square bar of `width` × `depth` from point `from` to point `to`: lattice
 * members, cables, guy wires, legs. Open ends unless `ends` is a colour.
 */
export function beam(from, to, { width = 0.3, depth = width, color = "metal", ends = false } = {}) {
  const d = [to[0] - from[0], to[1] - from[1], to[2] - from[2]];
  const length = Math.hypot(...d);
  if (!(length > 0)) throw new Error("beam: its two ends are the same point");
  const y = d.map((v) => v / length);
  const x = norm(crossV(Math.abs(y[1]) < 0.99 ? [0, 1, 0] : [1, 0, 0], y));
  const z = crossV(x, y); // (x, y, z) right-handed: faces stay outward
  return box({ size: [width, length, depth], color, top: ends, bottom: ends }).map((p) => [
    from[0] + p[0] * x[0] + p[1] * y[0] + p[2] * z[0],
    from[1] + p[0] * x[1] + p[1] * y[1] + p[2] * z[1],
    from[2] + p[0] * x[2] + p[1] * y[2] + p[2] * z[2],
  ]);
}

/**
 * A profile of [radius, y] points, listed from bottom to top, turned about
 * the y axis with `sides` flat faces, centred on `at`. A radius of 0 at an
 * end closes it in a point; otherwise that end stays open. `color` is a
 * role, or a function (side, band) → role for stripes (side 0 … sides - 1
 * around, band 0 … profile.length - 2 upwards).
 */
export function lathe(profile, { sides = 12, at = [0, 0, 0], rotation = Math.PI / sides, color = "facade" } = {}) {
  if (profile.length < 2) throw new Error(`lathe: a profile needs at least 2 points, got ${profile.length}`);
  const paint = typeof color === "function" ? color : () => color;
  // z = -r sin(a): rings turn the same way as extrude's contours, faces outward.
  const rings = profile.map(([r, y]) => Array.from({ length: sides }, (_, k) => {
    const a = rotation + (2 * Math.PI * k) / sides;
    return [at[0] + r * Math.cos(a), at[1] + y, at[2] - r * Math.sin(a)];
  }));
  const mesh = new Mesh();
  for (let j = 0; j + 1 < rings.length; j++)
    for (let k = 0; k < sides; k++) {
      const l = (k + 1) % sides;
      mesh.quad(rings[j][k], rings[j][l], rings[j + 1][l], rings[j + 1][k], paint(k, j));
    }
  return mesh;
}

/**
 * A skin through cross-sections along z, from back to front: fuselages,
 * nacelles, canopies. Each section is { z, points: [[x, y], …] }, a contour
 * seen from the front (any turning order, the same for all), every section
 * with as many points; sections go by increasing z. A section whose points
 * are all the same closes the skin in a point (a nose). `color` is a role,
 * or a function (side, band) → role (side 0 … points - 1 around, band 0 …
 * sections - 2 forwards); `back` and `front` paint the end sections, or
 * leave them open with `false`. Faces between two unlike sections are split
 * into flat triangles.
 */
export function loft(sections, { color = "metal", back = false, front = false } = {}) {
  if (sections.length < 2) throw new Error(`loft: needs at least 2 sections, got ${sections.length}`);
  const n = sections[0].points.length;
  if (n < 3) throw new Error(`loft: a section needs at least 3 points, got ${n}`);
  for (let j = 0; j < sections.length; j++) {
    if (sections[j].points.length !== n) throw new Error(`loft: section ${j} has ${sections[j].points.length} points, not ${n}`);
    if (j > 0 && !(sections[j].z > sections[j - 1].z)) throw new Error(`loft: sections must go by increasing z (section ${j})`);
  }
  // Twice the signed area seen from +z (positive: counter-clockwise, faces outward as built).
  const area = (points) => points.reduce((s, a, i) => {
    const b = points[(i + 1) % points.length];
    return s + a[0] * b[1] - b[0] * a[1];
  }, 0);
  const largest = sections.reduce((a, b) => (Math.abs(area(b.points)) > Math.abs(area(a.points)) ? b : a));
  if (Math.abs(area(largest.points)) < 1e-12) throw new Error("loft: every section is flat");
  const turn = area(largest.points) > 0 ? (pts) => pts : (pts) => [...pts].reverse();
  const rings = sections.map(({ z, points }) => turn(points).map(([x, y]) => [x, y, z]));
  const paint = typeof color === "function" ? color : () => color;
  const mesh = new Mesh();
  for (let j = 0; j + 1 < rings.length; j++)
    for (let k = 0; k < n; k++) {
      const l = (k + 1) % n;
      mesh.quad(rings[j][k], rings[j][l], rings[j + 1][l], rings[j + 1][k], paint(k, j));
    }
  // End caps, turned to face -z (back) or +z (front).
  const cap = (ring, facing, role) => {
    if (!role || Math.abs(area(ring)) < 1e-12) return;
    const flat = ring.map(([x, y]) => [x, y]); // ear clipping in (x, y), read as its (x, z)
    const order = signedArea(flat) > 0 ? flat.map((_, i) => i) : flat.map((_, i) => flat.length - 1 - i);
    for (const tri of triangulate(order.map((i) => flat[i]))) {
      let [a, b, c] = tri.map((t) => ring[order[t]]);
      const nz = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]);
      if (nz * facing < 0) [b, c] = [c, b];
      mesh.triangle(a, b, c, role);
    }
  };
  cap(rings[0], -1, back);
  cap(rings[rings.length - 1], 1, front);
  return mesh;
}

/**
 * A round bar of `radius` (`sides` flat faces around) along a path of
 * points [x, y, z] (at least 2, no two in a row the same): bent bars,
 * horseshoe magnets, springs, pipes. The section stays square to the path
 * and turns as little as possible along it; `up` only sets where its first
 * corner starts. `color` is a role, or a function (side, segment) → role
 * (side 0 … sides - 1 around, segment 0 … points - 2 along); `ends` paints
 * the two end caps (default: the first segment's colour), or leaves them
 * open with `false`.
 */
export function tube(path, { radius, sides = 8, color = "metal", ends, up = [0, 0, 1] } = {}) {
  if (path.length < 2) throw new Error(`tube: a path needs at least 2 points, got ${path.length}`);
  if (!(radius > 0)) throw new Error(`tube: radius must be > 0, got ${radius}`);
  if (!(sides >= 3)) throw new Error(`tube: needs at least 3 sides, got ${sides}`);
  const d = (a, b) => [b[0] - a[0], b[1] - a[1], b[2] - a[2]];
  for (let i = 1; i < path.length; i++)
    if (Math.hypot(...d(path[i - 1], path[i])) < 1e-9) throw new Error(`tube: points ${i - 1} and ${i} are the same`);
  const n = path.length;
  const tangents = path.map((_, i) => norm(d(path[Math.max(i - 1, 0)], path[Math.min(i + 1, n - 1)])));
  // A first side direction square to the path, then carried along it.
  const t0 = tangents[0];
  let side = crossV(t0, up);
  if (Math.hypot(...side) < 1e-6) side = crossV(t0, Math.abs(t0[0]) < 0.9 ? [1, 0, 0] : [0, 1, 0]);
  side = norm(side);
  const rings = path.map((p, i) => {
    const t = tangents[i];
    const k = dot3(side, t);
    side = norm([side[0] - k * t[0], side[1] - k * t[1], side[2] - k * t[2]]);
    const other = crossV(t, side);
    return Array.from({ length: sides }, (_, j) => {
      const a = (2 * Math.PI * j) / sides, c = radius * Math.cos(a), s = radius * Math.sin(a);
      return [p[0] + c * side[0] + s * other[0], p[1] + c * side[1] + s * other[1], p[2] + c * side[2] + s * other[2]];
    });
  });
  const paint = typeof color === "function" ? color : () => color;
  if (ends === undefined) ends = paint(0, 0); // the caps: the first segment's colour
  const mesh = new Mesh();
  for (let i = 0; i + 1 < n; i++)
    for (let j = 0; j < sides; j++) {
      const l = (j + 1) % sides;
      mesh.quad(rings[i][j], rings[i][l], rings[i + 1][l], rings[i + 1][j], paint(j, i));
    }
  if (ends)
    for (let j = 0; j < sides; j++) {
      const l = (j + 1) % sides;
      mesh.triangle(path[0], rings[0][l], rings[0][j], ends);
      mesh.triangle(path[n - 1], rings[n - 1][j], rings[n - 1][l], ends);
    }
  return mesh;
}

const dot3 = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
