// Shapes, flat faces, palette and determinism of the modeling library.
import { describe, expect, test } from "bun:test";
import { mkdtempSync, readFileSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import {
  Mesh, PALETTE, beam, box, cylinder, dodgeArrow, extrude, lathe, linearColor, loft, merge, prism, repeat, toArrays, tube,
} from "../modeling/index.mjs";
import { createIO, writeMesh } from "../modeling/glb.mjs";
import { build as cimesTower } from "../families/cimes-tower.mjs";
import { build as cimesHangar, doorway } from "../families/cimes-hangar.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";

const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];

/** Signed volume (positive when every face points outwards). */
function volume(mesh) {
  let v = 0;
  for (const { p } of mesh.triangles) v += dot(p[0], cross(p[1], p[2])) / 6;
  return v;
}

/** True when every edge is shared by two faces in opposite directions. */
function closed(mesh) {
  const key = (p) => p.map((x) => x.toFixed(5)).join(",");
  const edges = new Map();
  for (const { p } of mesh.triangles)
    for (let k = 0; k < 3; k++) {
      const e = `${key(p[k])}>${key(p[(k + 1) % 3])}`;
      edges.set(e, (edges.get(e) ?? 0) + 1);
    }
  for (const [e, n] of edges) {
    const [a, b] = e.split(">");
    if (n !== 1 || edges.get(`${b}>${a}`) !== 1) return false;
  }
  return true;
}

describe("shapes", () => {
  test("a closed box has 12 outward triangles and the right volume and bounds", () => {
    const b = box({ size: [2, 3, 4], at: [1, 5, 0], bottom: "facade" });
    expect(b.triangleCount).toBe(12);
    expect(closed(b)).toBe(true);
    expect(volume(b)).toBeCloseTo(24, 6);
    expect(b.bounds()).toEqual({ min: [0, 5, -2], max: [2, 8, 2] });
  });

  test("a box without bottom keeps its sides outward", () => {
    const b = box({ size: [2, 2, 2] });
    expect(b.triangleCount).toBe(10);
    for (const { p } of b.triangles) {
      const n = cross(sub(p[1], p[0]), sub(p[2], p[0]));
      const centre = p.reduce((s, v) => s.map((x, a) => x + v[a] / 3), [0, 0, 0]);
      expect(dot(n, sub(centre, [0, 1, 0]))).toBeGreaterThan(0);
    }
  });

  test("a contour gives the same solid in either turning order", () => {
    const l = [[0, 0], [4, 0], [4, 1], [1, 1], [1, 3], [0, 3]]; // an L, not convex
    for (const contour of [l, [...l].reverse()]) {
      const m = extrude(contour, { height: 2, bottom: "facade" });
      expect(closed(m)).toBe(true);
      expect(volume(m)).toBeCloseTo(2 * 6, 6);
    }
  });

  test("a self-crossing contour is refused", () => {
    expect(() => extrude([[0, 0], [2, 2], [2, 0], [0, 2]], { height: 1 })).toThrow(/crosses itself|no area/);
  });

  test("a tapered cylinder narrows with height", () => {
    const c = cylinder({ radius: 2, radiusTop: 1, height: 3, sides: 8, bottom: "metal" });
    expect(closed(c)).toBe(true);
    expect(c.triangleCount).toBe(8 * 2 + 6 * 2);
    const tops = c.triangles.flatMap((t) => t.p).filter((v) => v[1] === 3);
    for (const v of tops) expect(Math.hypot(v[0], v[2])).toBeCloseTo(1, 6);
    // Faces, not corners, look along +x and +z.
    expect(c.bounds().max[0]).toBeCloseTo(2 * Math.cos(Math.PI / 8), 6);
  });

  test("a prism pushes a front profile along z, centred", () => {
    const p = prism([[-2, 0], [2, 0], [0, 1]], { length: 6, at: [0, 10, 0] });
    expect(closed(p)).toBe(true);
    expect(volume(p)).toBeCloseTo(2 * 6, 6);
    const { min, max } = p.bounds();
    expect(min).toEqual([-2, 10, -3]);
    expect(max).toEqual([2, 11, 3]);
  });

  test("repeat and merge add triangles up", () => {
    const row = repeat(5, (i) => box({ size: [1, 1, 1], at: [2 * i, 0, 0] }));
    expect(row.triangleCount).toBe(50);
    expect(merge(row, null, [row]).triangleCount).toBe(100);
  });

  test("mirroring keeps faces outward", () => {
    const b = box({ size: [1, 2, 3], bottom: "facade" }).scale([-1, 1, 1]).rotateY(0.3).translate([5, 0, 0]);
    expect(volume(b)).toBeCloseTo(6, 6);
  });
});

describe("flat faces and colours", () => {
  test("toArrays gives every face its own normal and shares coplanar corners", () => {
    const b = box({ size: [1, 1, 1], bottom: "facade" });
    const { positions, normals, colors, indices } = toArrays(b);
    expect(indices.length).toBe(36);
    expect(positions.length / 3).toBe(24); // 6 faces x 4 corners
    for (let i = 0; i < normals.length; i += 3)
      expect(Math.hypot(normals[i], normals[i + 1], normals[i + 2])).toBeCloseTo(1, 6);
    const facade = linearColor("facade");
    for (let i = 0; i < colors.length; i += 3) expect([...colors.slice(i, i + 3)]).toEqual(facade.map(Math.fround));
  });

  test("an unknown colour role is a clear error", () => {
    expect(() => toArrays(box({ size: [1, 1, 1], color: "facde" }))).toThrow(/unknown palette colour "facde" \(known: facade/);
  });

  test("the palette is well-formed", () => {
    for (const [role, { hex, group, note }] of Object.entries(PALETTE)) {
      expect(role).toMatch(/^[a-z]+(\.[a-z]+)?$/);
      expect(hex).toMatch(/^#[0-9A-F]{6}$/);
      expect(["buildings", "obstacles", "scenery", "planes", "pickups"]).toContain(group);
      expect(note.length).toBeGreaterThan(0);
    }
  });

  test("an empty mesh has no bounds", () => {
    expect(new Mesh().bounds()).toBeNull();
  });
});

describe("a tower of the peaks", () => {
  test("is a plausible tower, base centred at the cut, within budget", () => {
    const m = cimesTower({ top: 160 });
    const { min, max } = m.bounds();
    expect(min[1]).toBe(0);
    expect(Math.abs(min[0] + max[0])).toBeLessThan(1e-6);
    expect(max[1]).toBeGreaterThan(260 + 150); // the cut, then 160 m over the floor (its crown)
    expect(max[1]).toBeLessThan(260 + 260);
    expect(m.triangleCount).toBeLessThan(2500);
  });

  test("refuses a top under the cut", () => {
    expect(() => cimesTower({ top: -250 })).toThrow(/too low/);
  });
});

describe("the shop's hangar (C15 T2b)", () => {
  for (const params of [{}, { roof: "sheds", wall: 24 }]) {
    test(`${params.roof ?? "vault"}: a deck at the runway's height, a door the airliner goes through, within budget`, () => {
      const m = cimesHangar(params);
      const { min, max } = m.bounds();
      expect(min[1]).toBe(0);
      expect(Math.abs(min[0] + max[0])).toBeLessThan(1e-6);
      expect(Math.abs(min[2] + max[2])).toBeLessThan(1e-6);
      expect(m.triangleCount).toBeLessThan(1500);
      const door = doorway(params);
      expect(door.y).toBe(fromFloor(CIMES.runway.top));
      expect(door.width).toBeGreaterThan(46.4 + 4); // plane.airliner's span, with room
      expect(door.height).toBeGreaterThan(15.5 + 2); // and its height
      expect(door.z).toBeLessThan(max[2] - 40); // an apron in front of it
    });
  }

  test("refuses a door that does not fit under the vault", () => {
    expect(() => cimesHangar({ door: [54, 24] })).toThrow(/does not fit under the roof/);
  });
});

describe("determinism", () => {
  test("the same model is written to the same bytes", async () => {
    const dir = mkdtempSync(join(tmpdir(), "g2t-modeling-"));
    try {
      const io = createIO();
      const a = join(dir, "a.glb"), b = join(dir, "b.glb");
      const first = await writeMesh(io, cimesTower({ top: -45 }), a, "building");
      await writeMesh(io, cimesTower({ top: -45 }), b, "building");
      expect(first.triangles).toBe(cimesTower({ top: -45 }).triangleCount);
      expect(readFileSync(a).equals(readFileSync(b))).toBe(true);
    } finally {
      rmSync(dir, { recursive: true, force: true });
    }
  });
});

describe("beam and lathe", () => {
  test("a closed beam joins its two points with the right volume", () => {
    const b = beam([1, 2, 3], [4, 6, 3], { width: 0.5, ends: "metal" });
    expect(closed(b)).toBe(true);
    expect(volume(b)).toBeCloseTo(0.25 * 5, 6);
    const { min, max } = b.bounds();
    expect(min[1]).toBeCloseTo(2 - 0.25 * 0.6, 6);
    expect(max[1]).toBeCloseTo(6 + 0.25 * 0.6, 6);
  });

  test("a vertical beam works too", () => {
    expect(volume(beam([0, 0, 0], [0, 3, 0], { width: 1, ends: "metal" }))).toBeCloseTo(3, 6);
  });

  test("a lathe closed at both poles is a closed outward solid", () => {
    const l = lathe([[0, 0], [2, 1], [2, 3], [0, 4]], { sides: 8 });
    expect(closed(l)).toBe(true);
    expect(volume(l)).toBeGreaterThan(0);
    expect(l.triangleCount).toBe(8 * 4); // the pole bands lose their degenerate halves
  });

  test("a lathe paints stripes", () => {
    const l = lathe([[1, 0], [1, 2]], { sides: 6, color: (k) => (k % 2 ? "obstacle" : "obstacle.white") });
    expect(new Set(l.triangles.map((t) => t.color))).toEqual(new Set(["obstacle", "obstacle.white"]));
  });
});

describe("tube", () => {
  test("a straight tube with ends is a closed outward prism of the right volume", () => {
    const t = tube([[0, 0, 0], [0, 5, 0]], { radius: 1, sides: 4 });
    expect(closed(t)).toBe(true);
    expect(volume(t)).toBeCloseTo(2 * 5, 6); // a square of diagonal 2: area 2
    expect(t.triangleCount).toBe(4 * 2 + 2 * 4);
  });

  test("a bent path and a helix stay closed and outward, colours per side and segment", () => {
    const u = [[-3, 5, 0], [-3, 2, 0], [0, -1, 0], [3, 2, 0], [3, 5, 0]];
    const bent = tube(u, { radius: 0.8, sides: 8, color: (side, segment) => (segment === 2 ? "trim" : "metal") });
    expect(closed(bent)).toBe(true);
    expect(volume(bent)).toBeGreaterThan(0);
    expect(bent.triangles.some((t) => t.color === "trim")).toBe(true);
    const helix = Array.from({ length: 25 }, (_, i) => [3 * Math.cos(i / 4), i * 0.2, 3 * Math.sin(i / 4)]);
    const spring = tube(helix, { radius: 0.5, sides: 6, up: [0, 1, 0] });
    expect(closed(spring)).toBe(true);
    expect(volume(spring)).toBeGreaterThan(0);
  });

  test("refuses a path of one point or two points in a row the same", () => {
    expect(() => tube([[0, 0, 0]], { radius: 1 })).toThrow(/at least 2/);
    expect(() => tube([[0, 0, 0], [0, 0, 0]], { radius: 1 })).toThrow(/the same/);
  });
});

describe("loft", () => {
  const square = (z, h) => ({ z, points: [[-h, -h], [h, -h], [h, h], [-h, h]] });

  test("two squares with both ends make a closed outward box", () => {
    const l = loft([square(0, 1), square(3, 1)], { back: "metal", front: "metal" });
    expect(closed(l)).toBe(true);
    expect(volume(l)).toBeCloseTo(12, 6);
    expect(l.triangleCount).toBe(12);
  });

  test("either turning order gives the same outward solid, and a point closes it", () => {
    const nose = { z: 5, points: [[0, 0], [0, 0], [0, 0], [0, 0]] };
    for (const turn of [(s) => s, (s) => ({ z: s.z, points: [...s.points].reverse() })]) {
      const l = loft([square(0, 1), square(2, 1), nose].map(turn), { back: "metal" });
      expect(closed(l)).toBe(true);
      expect(volume(l)).toBeCloseTo(8 + 4 * 3 / 3, 6); // a box, then a pyramid
    }
  });

  test("paints bands and refuses bad sections", () => {
    const l = loft([square(0, 1), square(1, 1), square(2, 1)], { color: (k, j) => (j ? "obstacle" : "metal") });
    expect(new Set(l.triangles.map((t) => t.color))).toEqual(new Set(["metal", "obstacle"]));
    expect(() => loft([square(1, 1), square(0, 1)])).toThrow("increasing z");
    expect(() => loft([square(0, 1), { z: 1, points: [[0, 0], [1, 0], [0, 1]] }])).toThrow("points");
  });
});

describe("dodge arrow", () => {
  const points = (arrow) => arrow.triangles.flatMap((t) => t.p);
  test("points down or up, in the dodge colour, in relief on the surface it is given", () => {
    const down = dodgeArrow({ direction: "down", height: 10, at: [0, 2, 4] });
    expect(new Set(down.triangles.map((t) => t.color))).toEqual(new Set(["dodge"]));
    const low = points(down).reduce((a, b) => (b[1] < a[1] ? b : a));
    expect(low[0]).toBeCloseTo(0);
    expect(low[1]).toBeCloseTo(2);
    // Out of the surface and sunk into it: no face on the surface itself.
    const zs = points(down).map((v) => v[2]);
    expect(Math.max(...zs)).toBeCloseTo(4.4);
    expect(Math.min(...zs)).toBeCloseTo(3.9);
    const up = dodgeArrow({ direction: "up", height: 10, at: [0, 2, 4] });
    const high = points(up).reduce((a, b) => (b[1] > a[1] ? b : a));
    expect(high[0]).toBeCloseTo(0);
    expect(high[1]).toBeCloseTo(12);
    // Both faces of a slab 2 m thick.
    const both = points(dodgeArrow({ height: 4, side: "both", depth: 2 })).map((v) => v[2]);
    expect(Math.min(...both)).toBeCloseTo(-1.4);
    expect(Math.max(...both)).toBeCloseTo(1.4);
    expect(() => dodgeArrow({ height: 4, sink: 0 })).toThrow(/no face on the surface/);
  });
});
