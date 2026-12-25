import { describe, expect, test } from "bun:test";
import { FAMILIES } from "../families/index.mjs";
import { MODELS } from "../models.mjs";
import { resolveModels } from "../model-list.mjs";
import { LANES } from "../lanes.mjs";

const variants = resolveModels(MODELS);
const named = (id) => variants.filter((v) => v.id === id);
const build = (v) => FAMILIES[v.family].build(v.params);

describe("the countryside", () => {
  test("all seasons join the same grass strip and the same outer hills", () => {
    for (const v of named("farm.meadow")) {
      const tile = build(v);
      expect(tile.bounds().min).toEqual([-240, 0, -120]);
      const points = tile.triangles.flatMap((t) => t.p);
      for (const face of [-120, 120]) {
        const grass = points.filter(([x, y, z]) => Math.abs(x) <= 1.5 * LANES.laneSpacing && y !== 0 && z === face);
        expect(grass.length).toBeGreaterThan(0);
        expect([...new Set(grass.map((p) => p[1]))]).toEqual([8]);
      }
      expect(points.filter(([, y]) => y > 8).every(([x]) => Math.abs(x) > 1.5 * LANES.laneSpacing)).toBe(true);
    }
    for (const id of ["farm.hills", "farm.ridge"]) {
      const tiles = named(id).map(build);
      const seam = (tile, z) => [...new Set(tile.triangles.flatMap((t) => t.p)
        .filter((p) => p[2] === z).map(([x, y]) => [x, y].join(",")))].sort();
      for (const tile of tiles) {
        expect(seam(tile, -120)).toEqual(seam(tiles[0], 120));
        expect(seam(tile, 120)).toEqual(seam(tiles[0], 120));
        for (const p of tile.triangles.flatMap((t) => t.p)) {
          if (p[0] === -240 && p[1] > 8) expect(p[1]).toBe(id === "farm.ridge" ? 88 : 8);
        }
      }
    }
  });

  test("the turf runway shares the common takeoff surface", () => {
    expect(named("runway.campagne")[0].collision).toEqual(named("runway.cimes")[0].collision);
  });

  test("the rotor pivot and clearance survive recentering", () => {
    const rotor = build(named("farm.rotor")[0]);
    const { min, max } = rotor.bounds();
    expect(min[0] + max[0]).toBeCloseTo(0, 5);
    expect(min[1]).toBeCloseTo(0, 5);
    expect(min[2] + max[2]).toBeCloseTo(0, 5);
    const radius = Math.max(...rotor.triangles.flatMap((t) => t.p.map(([x, y]) => Math.hypot(x, y - 24))));
    expect(radius).toBeCloseTo(48, 5);
    expect(build(named("farm.turbine")[0]).bounds().min[2]).toBe(-10);
  });
});
