// The hangar (C33, C53): every aircraft and sketch sits in the airliner's
// bounds and fills its collision box (decision 2), the crafts' liveries and
// prices follow the shop's rules.
import { describe, expect, test } from "bun:test";
import { readFileSync } from "node:fs";
import {
  AIRLINER_BOUNDS, CENTRE, CRAFTS, PLANE_BOX, SKETCHES, craftCatalog, craftMeshes, craftModel, craftRig, partModel, sketchMesh,
} from "../crafts.mjs";
import { FIT, boundsOf, fill, holds, swept } from "../craft-fit.mjs";
import { LIVERIES, TIERS, liveryCatalog } from "../liveries.mjs";
import { LIMITS } from "../model-list.mjs";
import { MODELS } from "../models.mjs";
import { buildPlaneMesh } from "../plane-model.mjs";
import { PALETTE } from "../modeling/palette.mjs";

const catalog = JSON.parse(readFileSync(new URL("../../../assets/catalog.json", import.meta.url), "utf8"));
const written = JSON.parse(readFileSync(new URL("../../../assets/crafts.json", import.meta.url), "utf8"));
// The build centres the GLBs individually. Reassemble the exported meshes
// from the local pivots before checking the whole character and the rig.
const origins = new Map();
for (const { body_at, parts, liveries: [look] } of written.crafts) {
  if (!body_at) continue;
  origins.set(look.model, body_at);
  parts.forEach(({ at, pivot }, i) => origins.set(look.parts[i], at.map((x, j) => x - pivot[j])));
}
const PAID = CRAFTS.slice(1);
const AIRCRAFT = PAID.filter((craft) => craft.family);
const CHARACTERS = PAID.filter((craft) => craft.source);
const variantOf = (id) => catalog.assets.find((e) => e.id === id)?.variants[0];
const near = (a, b, tolerance = 0.01) => a.every((v, i) => Math.abs(v - b[i]) <= tolerance);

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

describe("every classic aircraft sits in the airliner and fills its box (decision 2)", () => {
  for (const craft of AIRCRAFT) {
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
  test("the airliner first and free, then paid crafts by increasing price", () => {
    expect(CRAFTS.map((c) => c.id)).toEqual(["airliner", "biplane", "helicopter", "flying-wing",
      "aerobatic", "bizjet", "seaplane", "cargo",
      "tung", "tralalero", "chimpanzini", "bombardino", "lirili", "patapim", "cappuccina"]);
    expect(CRAFTS[0].price).toBe(0);
    const prices = PAID.map((c) => c.price);
    expect([...prices].sort((a, b) => a - b)).toEqual(prices);
    // Decision 7: 2 000 to 6 000 coins.
    expect(prices.every((p) => p >= 2000 && p <= 6000)).toBe(true);
  });

  test("the first livery comes with each aircraft, extras follow the shop tiers", () => {
    for (const craft of AIRCRAFT) {
      expect(craft.liveries).toHaveLength(["biplane", "helicopter", "flying-wing"].includes(craft.id) ? 4 : 3);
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
    const ids = [...LIVERIES.map((l) => l.id), ...PAID.flatMap((c) => c.liveries.map((l) => l.id))];
    expect(new Set(ids).size).toBe(ids.length);
    const names = PAID.flatMap((c) => c.liveries.map((l) => l.name));
    expect(new Set(names).size).toBe(names.length);
    for (const craft of PAID)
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

describe("the crafts' models and catalog (T2)", () => {
  test("one body per craft and livery, and its spinning parts, on demand in the catalog", () => {
    for (const craft of PAID)
      for (const livery of craft.liveries) {
        const ids = [craftModel(craft, livery), ...craft.parts.map((part) => partModel(craft, livery, part))];
        for (const [i, id] of ids.entries()) {
          const family = i && craft.propeller ? "craft-biplane" : craft.family;
          const builder = craft.source ? { builder: "character" } : { family };
          expect(MODELS.find((m) => m.id === id)).toMatchObject({ category: "plane", onDemand: true, ...builder, ...(i ? { part: true } : {}) });
          const entry = catalog.assets.find((e) => e.id === id);
          expect(entry).toMatchObject({ category: "plane", on_demand: true, biomes: ["*"] });
        }
      }
  });

  test("a craft and its parts stay well within the plane's triangle budget", () => {
    for (const craft of PAID)
      for (const livery of craft.liveries) {
        const triangles = [craftModel(craft, livery), ...craft.parts.map((part) => partModel(craft, livery, part))]
          .reduce((n, id) => n + variantOf(id).triangles, 0);
        expect(triangles).toBeLessThanOrEqual(LIMITS.plane.triangles);
        expect(triangles).toBeGreaterThan(500);
      }
  });

  for (const craft of CHARACTERS) {
    test(`${craft.id}: one included look and a complete assembly in the airliner's bounds`, () => {
      expect(craft.liveries).toHaveLength(1);
      const [livery] = craft.liveries;
      const ids = [craftModel(craft, livery), ...craft.parts.map((part) => partModel(craft, livery, part))];
      const bounds = boundsOf(ids.flatMap((id) => {
        const { min, max } = variantOf(id).bounds;
        return [min, max].map((point) => point.map((x, i) => x + origins.get(id)[i]));
      }));
      expect(holds(AIRLINER_BOUNDS, bounds)).toBe(true);
      expect(near([bounds.min[0] + bounds.max[0], bounds.min[1], bounds.min[2] + bounds.max[2]], [0, 0, 0], 0.1)).toBe(true);
      expect(bounds.max[1]).toBeGreaterThan(15);
      const { trails, nozzles, parts } = craftRig(craft, origins);
      for (const point of [...trails, ...nozzles])
        expect(holds(bounds, { min: point, max: point })).toBe(true);
      expect(parts.map((part) => part.name)).toEqual(craft.parts);
      for (const part of parts) {
        const mesh = variantOf(partModel(craft, livery, part.name)).bounds;
        expect(holds(mesh, { min: part.pivot, max: part.pivot }, 0.5)).toBe(true);
        expect(holds(bounds, { min: part.at, max: part.at })).toBe(true);
      }
    });
  }

  test("a part's pivot is where its model puts it, the same in every livery, and on its craft", () => {
    for (const craft of AIRCRAFT) {
      const rig = craftRig(craft);
      craft.liveries.forEach((livery, index) => {
        const { body, parts } = craftMeshes(craft, index);
        expect(near(variantOf(craftModel(craft, livery)).bounds.min, body.bounds().min)).toBe(true);
        parts.forEach((part, i) => {
          // The model as written measures as the mesh the pivot was found on.
          const written = variantOf(partModel(craft, livery, part.name)).bounds;
          expect(near(written.min, part.mesh.bounds().min)).toBe(true);
          expect(near(written.max, part.mesh.bounds().max)).toBe(true);
          expect(part.pivot).toEqual(rig.parts[i].pivot);
          expect(part.at).toEqual(rig.parts[i].at);
          expect(holds(body.bounds(), { min: part.at, max: part.at })).toBe(true);
          expect(Math.hypot(...part.axis)).toBeCloseTo(1, 6);
        });
      });
    }
  });

  test("the airliner's points are the game's (craft_look.hpp, kAirlinerLook)", () => {
    // The game draws the airliner with these until crafts.json has arrived.
    const header = readFileSync(new URL("../../../game/view/include/g2t/view/craft_look.hpp", import.meta.url), "utf8");
    const point = (name) => {
      const [, x, y, z] = header.match(new RegExp(`\\.${name}\\s*=\\s*\\{?\\s*Vec3\\{([-\\d.]+)f,\\s*([-\\d.]+)f,\\s*([-\\d.]+)f\\}`)).map(Number);
      return [x, y, z];
    };
    const rig = craftRig(CRAFTS[0]);
    const [tx, ty, tz] = point("trails");
    expect(near(rig.trails[0], [tx, ty, tz], 0.001)).toBe(true);
    expect(near(rig.trails[1], [-tx, ty, tz], 0.001)).toBe(true);
    const [nx, ny, nz] = point("nozzles");
    expect(near(rig.nozzles[0], [nx, ny, nz], 0.001)).toBe(true);
    expect(near(rig.nozzles[1], [-nx, ny, nz], 0.001)).toBe(true);
    expect(near(point("centre"), CENTRE, 0.001)).toBe(true);
    expect(rig.explosion).toEqual(CENTRE);
    expect(rig.parts).toEqual([]);
  });

  test("trails and flames leave from both sides, the explosion from the craft", () => {
    for (const craft of AIRCRAFT) {
      const { trails, explosion, nozzles } = craftRig(craft);
      const { body } = craftMeshes(craft, 0);
      expect(trails).toHaveLength(2);
      expect(trails[0][0]).toBeGreaterThan(0); // left first (+x)
      expect(trails[1]).toEqual([-trails[0][0], trails[0][1], trails[0][2]]);
      expect(nozzles).toHaveLength(2);
      expect(nozzles[0][0]).toBeGreaterThan(0);
      expect(nozzles[1]).toEqual([-nozzles[0][0], nozzles[0][1], nozzles[0][2]]);
      for (const q of [...trails, ...nozzles, explosion]) expect(holds(body.bounds(), { min: q, max: q }, 0.5)).toBe(true);
    }
  });

  test("the game's craft catalog is written from this list (assets/crafts.json)", () => {
    expect(written).toEqual(craftCatalog(origins));
    expect(written.crafts.map((c) => c.id)).toEqual(CRAFTS.map((c) => c.id));
    // The airliner's liveries are liveries.json's, unchanged.
    expect(written.crafts[0].liveries.map(({ parts, ...l }) => l)).toEqual(liveryCatalog().liveries);
    for (const craft of written.crafts) {
      expect(craft.liveries[0].price).toBe(0);
      for (const livery of craft.liveries) {
        expect(variantOf(livery.model)).toBeDefined();
        expect(livery.parts).toHaveLength(craft.parts.length);
        for (const id of livery.parts) expect(variantOf(id)).toBeDefined();
      }
    }
  });
});
