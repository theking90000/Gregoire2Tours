import { describe, expect, test } from "bun:test";
import { FAMILIES } from "../families/index.mjs";
import { MODELS } from "../models.mjs";
import { checkMeasures, resolveModels } from "../model-list.mjs";
import { LANES } from "../lanes.mjs";

const variants = resolveModels(MODELS);
const named = (id) => variants.filter((v) => v.id === id);
const build = (v) => FAMILIES[v.family].build(v.params);

describe("the waterfront", () => {
  test("the quay meets the sea and its lanes join those of the next tile", () => {
    const quay = build(named("port.quay")[0]);
    const pavement = quay.triangles.filter((t) => t.p.every((p) => p[1] === 12) && t.color === "port.joint");
    const edges = new Set(pavement.flatMap((t) => t.p.map(([x]) => x - 88)));
    for (const k of [-1.5, -0.5, 0.5, 1.5]) {
      for (const side of [-1, 1]) expect([...edges].some((x) => Math.abs(x - k * LANES.laneSpacing - side * 0.6) < 1e-6)).toBe(true);
    }
    const { min, max } = quay.bounds();
    expect([min[0], max[0]]).toEqual([-180, 180]);
    const ends = pavement.flatMap((t) => t.p.map((p) => p[2]));
    expect([Math.min(...ends), Math.max(...ends)]).toEqual([-60, 60]);
    expect(min[2]).toBeLessThan(-60);
    expect(max[2]).toBeGreaterThan(60);
    for (const water of named("port.sea")) {
      const tile = build(water);
      for (const [x, y, z] of tile.triangles.flatMap((t) => t.p)) {
        if (Math.abs(x) === 240 || Math.abs(z) === 60) expect([0, 1]).toContain(y);
      }
      expect(tile.bounds().min).toEqual([-240, 0, -60]);
      expect(tile.bounds().max[0]).toBe(240);
      expect(tile.bounds().max[2]).toBe(60);
    }
  });

  test("only large scenery sections have broader size limits", () => {
    const tile = named("port.sea")[0];
    const measures = { bounds: build(tile).bounds(), triangles: 500 };
    expect(() => checkMeasures({ ...tile, tile: false }, measures)).toThrow(/width/);
    expect(() => resolveModels([{ ...MODELS[0], tile: true }])).toThrow(/large scenery/);
  });

  test("the pier and summit runways share the same takeoff deck", () => {
    expect(named("runway.port")[0].collision).toEqual(named("runway.cimes")[0].collision);
  });
});
