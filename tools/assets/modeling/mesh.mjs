/**
 * A model under construction: a list of triangles, each with its palette
 * role (see palette.mjs). Shapes (shapes.mjs) make meshes, meshes are moved
 * and merged, and toArrays() turns the result into what a .glb holds: flat
 * faces (one normal per triangle) and vertex colours.
 *
 * Units are metres, y up, front towards +z (the common scale, scale.mjs).
 * Triangles are counter-clockwise seen from outside.
 *
 * Meshes are values: every operation returns a new mesh.
 */
import { linearColor } from "./palette.mjs";

const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];

export class Mesh {
  /** @param {{ p: number[][], color: string }[]} triangles */
  constructor(triangles = []) {
    this.triangles = triangles;
  }

  get triangleCount() {
    return this.triangles.length;
  }

  /** Adds one triangle (counter-clockwise seen from outside). Degenerate ones are dropped. */
  triangle(a, b, c, color) {
    if (typeof color !== "string") throw new Error(`triangle: colour must be a palette role, got ${color}`);
    if (Math.hypot(...cross(sub(b, a), sub(c, a))) > 1e-9) this.triangles.push({ p: [a, b, c], color });
    return this;
  }

  /** Adds a planar quad a b c d (counter-clockwise seen from outside). */
  quad(a, b, c, d, color) {
    return this.triangle(a, b, c, color).triangle(a, c, d, color);
  }

  /** A new mesh with every point moved by `fn(point) → point`. */
  map(fn) {
    return new Mesh(this.triangles.map(({ p, color }) => ({ p: p.map(fn), color })));
  }

  translate([x, y, z]) {
    return this.map((p) => [p[0] + x, p[1] + y, p[2] + z]);
  }

  /** Rotation about the y axis (radians, counter-clockwise seen from above: +x towards -z). */
  rotateY(angle) {
    const c = Math.cos(angle), s = Math.sin(angle);
    return this.map(([x, y, z]) => [c * x + s * z, y, -s * x + c * z]);
  }

  /** Scale about the origin; a negative factor mirrors and keeps faces outward. */
  scale(factor) {
    const k = typeof factor === "number" ? [factor, factor, factor] : factor;
    const flip = k[0] * k[1] * k[2] < 0;
    return new Mesh(this.triangles.map(({ p, color }) => {
      const q = p.map((v) => [v[0] * k[0], v[1] * k[1], v[2] * k[2]]);
      return { p: flip ? [q[0], q[2], q[1]] : q, color };
    }));
  }

  /** Same shape, every triangle in `color`. */
  paint(color) {
    return new Mesh(this.triangles.map(({ p }) => ({ p, color })));
  }

  /** Axis-aligned bounds { min, max } (empty mesh: null). */
  bounds() {
    if (!this.triangles.length) return null;
    const min = [Infinity, Infinity, Infinity], max = [-Infinity, -Infinity, -Infinity];
    for (const { p } of this.triangles)
      for (const v of p)
        for (let a = 0; a < 3; a++) {
          min[a] = Math.min(min[a], v[a]);
          max[a] = Math.max(max[a], v[a]);
        }
    return { min, max };
  }
}

/**
 * Boxes ({ min, max }) given around a mesh as it was built, moved as the
 * common scale moves the model (scale.mjs: base centred at the origin, x
 * and z centred on its bounds), rounded to the millimetre: collision boxes
 * in the model's final coordinates.
 */
export function recentredBoxes(mesh, boxes) {
  const { min, max } = mesh.bounds();
  const shift = [-(min[0] + max[0]) / 2, -min[1], -(min[2] + max[2]) / 2];
  const r = (v) => Math.round(v * 1000) / 1000;
  return boxes.map((b) => ({ min: b.min.map((v, a) => r(v + shift[a])), max: b.max.map((v, a) => r(v + shift[a])) }));
}

/** One mesh holding the triangles of all `meshes` (nested arrays and nulls allowed). */
export function merge(...meshes) {
  const out = new Mesh();
  for (const m of meshes.flat(Infinity)) if (m) out.triangles.push(...m.triangles);
  return out;
}

/** Area-weighted normals across paint seams, with hard edges above the
 * given angle in degrees. Adjacency is local to one assembled part. */
export function creaseNormals(triangles, degrees, key) {
  const faces = triangles.map(({ p }) => cross(sub(p[1], p[0]), sub(p[2], p[0])));
  const unit = faces.map((n) => n.map((v) => v / Math.hypot(...n)));
  const around = new Map();
  triangles.forEach(({ p }, face) => p.forEach((v) => {
    const k = key(v);
    if (!around.has(k)) around.set(k, []);
    around.get(k).push(face);
  }));
  const cos = Math.cos(degrees * Math.PI / 180);
  return (face, vertex) => {
    const normal = [0, 0, 0], n = unit[face];
    for (const i of around.get(key(vertex))) {
      const m = unit[i];
      if (n[0] * m[0] + n[1] * m[1] + n[2] * m[2] >= cos)
        for (let a = 0; a < 3; a++) normal[a] += faces[i][a];
    }
    const length = Math.hypot(...normal);
    return normal.map((x) => x / length);
  };
}

/**
 * Indexed arrays for a .glb: positions, flat normals unless a crease is supplied,
 * linear vertex colours from the palette, indices. Vertices of coplanar
 * neighbours with the same colour are shared; any other corner is
 * duplicated so that faces stay flat. Same mesh in, same arrays out.
 */
export function toArrays(mesh, crease = 0) {
  const P = [], N = [], C = [], I = [];
  const index = new Map();
  const colors = new Map();
  const key = (v) => v.map((x) => (Math.abs(x) < 5e-7 ? 0 : x).toFixed(6)).join(",");
  const normalAt = crease ? creaseNormals(mesh.triangles, crease, key) : null;
  for (const [face, { p, color }] of mesh.triangles.entries()) {
    const n = cross(sub(p[1], p[0]), sub(p[2], p[0]));
    const l = Math.hypot(...n);
    const flat = n.map((x) => x / l);
    if (!colors.has(color)) colors.set(color, linearColor(color));
    const rgb = colors.get(color);
    for (const v of p) {
      const normal = normalAt ? normalAt(face, v) : flat;
      const k = `${key(v)}|${key(normal)}|${color}`;
      if (!index.has(k)) {
        index.set(k, P.length / 3);
        P.push(...v);
        N.push(...normal);
        C.push(...rgb);
      }
      I.push(index.get(k));
    }
  }
  return {
    positions: new Float32Array(P),
    normals: new Float32Array(N),
    colors: new Float32Array(C),
    indices: P.length / 3 > 65535 ? new Uint32Array(I) : new Uint16Array(I),
  };
}
