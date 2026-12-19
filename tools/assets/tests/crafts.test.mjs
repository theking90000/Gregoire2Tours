// The hangar's crafts (C33): every craft and sketch sits in the airliner's
// bounds and fills its collision box (decision 2), the crafts' liveries and
// prices follow the shop's rules.
import { describe, expect, test } from "bun:test";
import { readFileSync } from "node:fs";
import { AIRLINER_BOUNDS, CENTRE, CRAFTS, PLANE_BOX, SKETCHES, craftMeshes, sketchMesh } from "../crafts.mjs";
import { FIT, boundsOf, fill, holds, swept } from "../craft-fit.mjs";
import { LIVERIES, TIERS } from "../liveries.mjs";
import { MODELS } from "../models.mjs";
import { buildPlaneMesh } from "../plane-model.mjs";
import { PALETTE } from "../modeling/palette.mjs";

const catalog = JSON.parse(readFileSync(new URL("../../../assets/catalog.json", import.meta.url), "utf8"));
const NEW = CRAFTS.filter((craft) => craft.family);

/** A craft in its first livery, its parts at rest: { triangles, envelope (the parts swept round their axes) }. */
function assembled(craft) {
  const { body, parts } = craftMeshes(craft, 0);
  let triangles = body.triangles.map((t) => t.p);
  let points = triangles.flat();
  for (const part of parts) {
    const placed = part.mesh.triangles.map((t) => t.p.map((q) => q.map((v, a) => v - part.pivot[a] + part.at[a])));
    triangles = triangles.concat(placed);
    points = points.concat(swept(placed.flat(), part.at, part.axis));
  }
  return { triangles, envelope: boundsOf(points) };
}

/** The airliner at the common scale (48 m long, base centred at the origin). */
function airliner() {
  const m = buildPlaneMesh();
  const p = [];
  for (let i = 0; i < m.positions.length; i += 3) p.push([m.positions[i], m.positions[i + 1], m.positions[i + 2]]);
  const b = boundsOf(p), k = 48 / (b.max[2] - b.min[2]);
  const q = p.map((v) => [k * (v[0] - (b.min[0] + b.max[0]) / 2), k * (v[1] - b.min[1]), k * (v[2] - (b.min[2] + b.max[2]) / 2)]);
  const triangles = [];
  for (let i = 0; i < m.indices.length; i += 3) triangles.push([q[m.indices[i]], q[m.indices[i + 1]], q[m.indices[i + 2]]]);
  return triangles;
}

describe("the airliner is the reference", () => {
  const entry = catalog.assets.find((e) => e.id === "plane.airliner").variants[0];

  test("its box and bounds are the catalog's", () => {
    expect(entry.collision).toEqual([PLANE_BOX]);
    expect(entry.bounds.min.map((v, a) => Math.abs(v - AIRLINER_BOUNDS.min[a]) < 0.01)).toEqual([true, true, true]);
    expect(entry.bounds.max.map((v, a) => Math.abs(v - AIRLINER_BOUNDS.max[a]) < 0.01)).toEqual([true, true, true]);
    // The centre every craft is placed by: the airliner's bounds centre (what the view centres it by today).
    expect(Math.abs(CENTRE[1] - (entry.bounds.min[1] + entry.bounds.max[1]) / 2)).toBeLessThan(0.001);
  });

  test("it fills its own box more than any craft is asked to", () => {
    const f = fill(airliner(), PLANE_BOX);
    expect(f.rear).toBeGreaterThan(FIT.rear);
    expect(f.top).toBeGreaterThan(FIT.top);
    expect(f.side).toBeGreaterThan(FIT.side);
  });
});

describe("every craft sits in the airliner and fills its box (decision 2)", () => {
  for (const craft of NEW) {
    test(`${craft.id}: in the airliner's bounds, spinning parts swept`, () => {
      const { envelope } = assembled(craft);
      expect(holds(AIRLINER_BOUNDS, envelope)).toBe(true);
    });
    test(`${craft.id}: fills the box from behind, above and the side`, () => {
      const f = fill(assembled(craft).triangles, PLANE_BOX);
      expect(f.rear).toBeGreaterThanOrEqual(FIT.rear);
      expect(f.top).toBeGreaterThanOrEqual(FIT.top);
      expect(f.side).toBeGreaterThanOrEqual(FIT.side);
    });
  }
  for (const sketch of SKETCHES) {
    test(`sketch ${sketch.id}: in the airliner's bounds, fills the box`, () => {
      const mesh = sketchMesh(sketch);
      expect(holds(AIRLINER_BOUNDS, mesh.bounds())).toBe(true);
      const f = fill(mesh.triangles.map((t) => t.p), PLANE_BOX);
      expect(f.rear).toBeGreaterThanOrEqual(FIT.rear);
      expect(f.top).toBeGreaterThanOrEqual(FIT.top);
      expect(f.side).toBeGreaterThanOrEqual(FIT.side);
    });
  }
});

describe("crafts, liveries and prices", () => {
  test("the airliner first and free, then the three chosen, dearer one after the other", () => {
    expect(CRAFTS.map((c) => c.id)).toEqual(["airliner", "biplane", "helicopter", "flying-wing"]);
    expect(CRAFTS[0].price).toBe(0);
    const prices = NEW.map((c) => c.price);
    expect([...prices].sort((a, b) => a - b)).toEqual(prices);
    // Decision 7: 2 000 to 6 000 coins.
    expect(prices.every((p) => p >= 2000 && p <= 6000)).toBe(true);
  });

  test("three liveries each: the first comes with the craft, two at the shop's tiers", () => {
    for (const craft of NEW) {
      expect(craft.liveries).toHaveLength(3);
      expect(craft.liveries[0].tier).toBe("free");
      for (const livery of craft.liveries.slice(1)) {
        expect(livery.tier in TIERS).toBe(true);
        expect(TIERS[livery.tier].price).toBeGreaterThan(0);
      }
      const order = craft.liveries.map((l) => TIERS[l.tier].price);
      expect([...order].sort((a, b) => a - b)).toEqual(order);
    }
  });

  test("livery ids and names are unique across every craft (the save keeps one set of bought liveries)", () => {
    const ids = [...LIVERIES.map((l) => l.id), ...NEW.flatMap((c) => c.liveries.map((l) => l.id))];
    expect(new Set(ids).size).toBe(ids.length);
    const names = NEW.flatMap((c) => c.liveries.map((l) => l.name));
    expect(new Set(names).size).toBe(names.length);
    for (const craft of NEW)
      for (const { colors } of craft.liveries)
        for (const key of ["body", "main", "accent"]) expect(colors[key]).toMatch(/^#[0-9A-F]{6}$/);
  });

  test("the player's helicopter never wears the obstacle helicopter's coral or amber", () => {
    const hue = (hex) => {
      const [r, g, b] = [1, 3, 5].map((i) => parseInt(hex.slice(i, i + 2), 16) / 255);
      const max = Math.max(r, g, b), d = max - Math.min(r, g, b);
      if (!d) return null;
      const h = max === r ? ((g - b) / d) % 6 : max === g ? (b - r) / d + 2 : (r - g) / d + 4;
      return (h * 60 + 360) % 360;
    };
    const obstacle = ["obstacle", "obstacle.amber"].map((role) => hue(PALETTE[role].hex));
    for (const { colors } of CRAFTS.find((c) => c.id === "helicopter").liveries) {
      const h = hue(colors.body);
      if (h === null) continue;
      for (const o of obstacle) expect(Math.min(Math.abs(h - o), 360 - Math.abs(h - o))).toBeGreaterThan(60);
    }
  });

  test("the sketches stay out of the game", () => {
    for (const sketch of SKETCHES) expect(MODELS.some((m) => m.id.includes(sketch.id))).toBe(false);
  });
});
