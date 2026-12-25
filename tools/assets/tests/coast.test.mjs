import { expect, test } from "bun:test";
import { readFileSync } from "node:fs";
import { FAMILIES } from "../families/index.mjs";
import { MODELS } from "../models.mjs";
import { resolveModels } from "../model-list.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { LANES } from "../lanes.mjs";

const biome = (name) => JSON.parse(readFileSync(new URL(`../../../assets/world/biomes/${name}.json`, import.meta.url), "utf8"));
const coast = biome("cote");
const port = biome("port");
const variants = resolveModels(MODELS);
const named = (id) => variants.filter((v) => v.id === id);
const build = (v) => FAMILIES[v.family].build(v.params);

test("the coast keeps the common grid and loads every role", () => {
  for (const [role, id] of Object.entries(port.pieces)) {
    const models = named(coast.pieces[role]);
    expect(models.length).toBe(named(id).length);
    expect(models[0].category).toBe(named(id)[0].category);
    expect(models[0].biomes).toContain(coast.biome);
  }
  for (const [role, id] of [["crane", "coast.shelf"], ["helicopter", "coast.flock"], ["loaded-helicopter", "coast.flock-low"]]) {
    expect(named(id).map((v) => v.collision)).toEqual(named(port.pieces[role]).map((v) => v.collision));
  }
});

test("shared spans match their lane edges, with the duck sign visible while streaming", () => {
  for (const id of ["coast.span", "coast.arch"]) {
    for (const [i, v] of named(id).entries()) {
      const [box] = v.collision;
      const span = (i + 1) * LANES.laneSpacing - (i === 2 ? 0 : 1);
      expect(box.max[0] - box.min[0]).toBeCloseTo(span, 4);
      expect([box.min[1], box.max[1]]).toEqual([fromFloor(CIMES.duckBottom), fromFloor(CIMES.roof)]);
      for (const mesh of [build(v), FAMILIES[v.family].silhouette(v.params)]) {
        const { min, max } = mesh.bounds();
        expect((min[0] + max[0]) / 2 + box.max[0]).toBeCloseTo(0, 4);
        expect(max[1]).toBeCloseTo(box.max[1], 4);
        for (let lane = 0; lane <= i; ++lane) {
          const x = -(lane + 0.5) * LANES.laneSpacing;
          for (const side of [-1, 1]) {
            expect(mesh.triangles.some(({ p, color }) => color === "dodge" &&
              p.every(([u, , z]) => Math.abs(u - x) < 12 && z * side > box.max[2]))).toBe(true);
          }
        }
      }
    }
  }
});

test("water meets the wake on all tile edges, including at takeoff", () => {
  for (const rows of [coast.layers, coast.departure]) {
    const [ground] = rows;
    const water = build(named(ground.model)[0]);
    const { min, max } = water.bounds();
    expect(max[2] - min[2]).toBe(ground.spacing);
    expect(ground.phase).toBe(ground.spacing / 2);
    const rim = water.triangles.flatMap(({ p }) => p).filter(([x, y, z]) =>
      y > 0 && (Math.abs(x) === max[0] || Math.abs(z) === max[2]));
    expect(new Set(rim.map(([, y]) => y + ground.y))).toEqual(new Set([coast.waterLevel]));
  }
});
