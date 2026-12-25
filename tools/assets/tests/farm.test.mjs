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

describe("the rural grid", () => {
  test("each covered lane shows the dodge from both approaches, even before streaming", () => {
    for (const id of ["farm.cable", "farm.drop", "farm.line-low", "farm.line-high"]) {
      const low = id === "farm.line-low";
      for (const [i, v] of named(id).entries()) {
        const [box] = v.collision;
        const span = (i + 1) * LANES.laneSpacing - (i === 2 ? 0 : 1);
        expect(box.max[0] - box.min[0]).toBeCloseTo(span, 4);
        expect([box.min[1], box.max[1]]).toEqual(low ? [262, 274.5] : [274.5, 304]);
        for (const mesh of [build(v), FAMILIES[v.family].silhouette(v.params)]) {
          const points = mesh.triangles.flatMap((t) => t.p).filter(([x]) => x < 0 && x > -span);
          expect(Math.min(...points.map((p) => p[1]))).toBeCloseTo(box.min[1], 3);
          expect(Math.max(...points.map((p) => p[1]))).toBeLessThanOrEqual(box.max[1]);
          const arrows = mesh.triangles.filter((t) => t.color === "dodge");
          for (let lane = 0; lane <= i; ++lane) {
            const x = -(lane + 0.5) * LANES.laneSpacing;
            for (const side of [-1, 1]) {
              const vertices = arrows.flatMap((t) => t.p)
                .filter(([u, , z]) => Math.abs(u - x) <= 10 && z * side > box.max[2]);
              const ys = vertices.map((p) => p[1]);
              expect(Math.max(...ys) - Math.min(...ys)).toBeGreaterThan(8);
              const tip = vertices.find(([u]) => Math.abs(u - x) < 0.001);
              expect(tip[1]).toBe(low ? Math.max(...ys) : Math.min(...ys));
            }
          }
        }
      }
    }
  });

  test("the drift and haystack keep the common hanging and rideable boxes", () => {
    for (const [id, source] of [
      ["farm.drift", "port.suspended"], ["farm.drift-low", "port.suspended-low"],
      ["farm.hay", "port.stack"], ["farm.roof-hay", "port.roof-stack"], ["farm.rick", "port.pallet"],
      ["farm.irrigation", "port.jib"],
    ]) {
      expect(named(id).map((v) => v.collision)).toEqual(named(source).map((v) => v.collision));
    }
  });

  test("roofs, stairs and tower footprints retain the shared pitches", () => {
    for (const [id, source] of [["farm.barn", "port.roof"], ["farm.step", "port.step"], ["farm.tower", "port.funnel"]]) {
      for (const [i, v] of named(id).entries()) {
        const bounds = build(v).bounds();
        const reference = build(named(source)[i]).bounds();
        expect(bounds.min[2]).toBeCloseTo(reference.min[2], 3);
        expect(bounds.max[2]).toBeCloseTo(reference.max[2], 3);
        expect(bounds.max[1]).toBeCloseTo(reference.max[1], 3);
      }
    }
  });
});
