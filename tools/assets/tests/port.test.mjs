import { describe, expect, test } from "bun:test";
import { readFileSync } from "node:fs";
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

  test("the crossing closes the waterfront under the deck and just above the sea", () => {
    const { edge, layers } = JSON.parse(readFileSync(new URL("../../../assets/world/biomes/port.json", import.meta.url), "utf8"));
    const wall = build(named(edge.model)[0]);
    const { min, max } = wall.bounds();
    expect(max[0] - min[0]).toBeGreaterThanOrEqual(edge.spacing);
    const left = edge.x + min[0], right = edge.x + (edge.count - 1) * edge.spacing + max[0];
    for (const layer of layers.filter((row) => ["port.quay", "port.sea", "port.city"].includes(row.model))) {
      const tile = build(named(layer.model)[0]).bounds();
      expect(layer.x + tile.min[0]).toBeGreaterThanOrEqual(left);
      expect(layer.x + tile.max[0]).toBeLessThanOrEqual(right);
    }
    expect(edge.y + max[1]).toBeGreaterThan(-10);
    expect(edge.y + max[1]).toBeLessThan(0);
    expect(edge.y + min[1]).toBeLessThan(-220);
    expect(wall.triangleCount).toBeLessThanOrEqual(1000);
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

describe("playable cargo", () => {
  test("barriers keep the same passage and lane coverage in either direction", () => {
    for (const [id, min, max] of [
      ["port.gantry", 14.5, 44], ["port.hoist", 14.5, 44], ["port.bridge", 2, 14.5], ["port.bridge-high", 14.5, 44],
      ["city.passage", 14.5, 44], ["city.board", 14.5, 44],
    ]) {
      for (const [index, v] of named(id).entries()) {
        const [box] = v.collision;
        const width = (index + 1) * LANES.laneSpacing - (index === 2 ? 0 : 1);
        expect(box.max[0] - box.min[0]).toBeCloseTo(width, 4);
        expect([box.min[1], box.max[1]]).toEqual([260 + min, 260 + max]);
        // In the lane centres, the first visible face of either model is
        // the underside of the actual span, never a slab across the opening.
        for (const mesh of [build(v), FAMILIES[v.family].silhouette(v.params)]) {
          const points = mesh.triangles.filter(({ p }) =>
            p.some(([x]) => x < 0) && p.some(([x]) => x > -width)).flatMap((t) => t.p);
          expect(Math.min(...points.map((p) => p[1]))).toBeCloseTo(box.min[1], 3);
          const signs = mesh.triangles.filter((t) => t.color === "dodge");
          for (let lane = 0; lane <= index; ++lane) {
            for (const side of [-1, 1]) {
              const x = -(lane + 0.5) * LANES.laneSpacing;
              expect(signs.some((t) => t.p.every(([u, , z]) => Math.abs(u - x) <= 10 && z * side > 0))).toBe(true);
            }
          }
        }
      }
    }
  });

  test("authored silhouettes retain the anchors and dodge colors of their full models", () => {
    const open = variants.filter((v) => v.silhouette.endsWith(".open"));
    expect(open.length).toBeGreaterThan(0);
    for (const v of open) {
      const mesh = build(v), silhouette = FAMILIES[v.family].silhouette(v.params);
      expect(silhouette.triangleCount).toBeLessThanOrEqual(192);
      const arrows = (shape) => shape.triangles.some((t) => t.color === "dodge");
      expect(arrows(silhouette)).toBe(arrows(mesh));
      expect(silhouette.bounds().min[1]).toBeCloseTo(0, 5);
    }
  });
});
