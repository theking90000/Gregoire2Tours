import { expect, test } from "bun:test";
import { readFileSync } from "node:fs";
import { cities } from "../cities.mjs";
import { FAMILIES } from "../families/index.mjs";
import { LANES } from "../lanes.mjs";
import { MODELS } from "../models.mjs";
import { resolveModels } from "../model-list.mjs";

const variants = resolveModels(MODELS);
const named = (id) => variants.filter((v) => v.id === id);
const edge = 1.5 * LANES.laneSpacing;

for (const city of cities) {
  const biome = JSON.parse(readFileSync(new URL(`../../../assets/world/biomes/${city}.json`, import.meta.url), "utf8"));

  test(`${city}: the avenue stays at flight level while streaming`, () => {
    const [ground] = biome.layers;
    const [tile] = named(ground.model);
    const family = FAMILIES[tile.family];
    const street = family.build(tile.params);
    const placeholder = family.silhouette(tile.params);
    // The catalog stretches each silhouette to the full bounds. A missing
    // lamp or treetop can otherwise put the street above the plane.
    expect(placeholder.bounds()).toEqual(street.bounds());
    for (const mesh of [street, placeholder]) {
      const points = mesh.triangles.flatMap((t) => t.p).filter(([x]) => Math.abs(x) <= edge);
      expect(Math.max(...points.map(([, y]) => y))).toBe(-ground.y);
      const z = points.filter(([, y]) => y === -ground.y).map((p) => p[2]);
      expect(Math.min(...z) + ground.phase).toBe(0);
      expect(Math.max(...z) + ground.phase).toBe(ground.spacing);
    }
  });

  test(`${city}: landmarks clear the lanes and fit on their own side of every transition`, () => {
    const [ground] = biome.layers;
    for (const layer of biome.layers.slice(1)) {
      for (const v of named(layer.model)) {
        const { min, max } = FAMILIES[v.family].build(v.params).bounds();
        const across = layer.turn % 2 ? 2 : 0;
        expect(Math.abs(layer.x) - (max[across] - min[across]) / 2).toBeGreaterThan(edge);
        // District tiles overlap by a recessed lip, the buildings do not.
        if (layer.model === "city.district") continue;
        const along = 2 - across;
        const half = (max[along] - min[along]) / 2;
        const center = layer.phase % ground.spacing;
        expect(layer.spacing % ground.spacing).toBe(0);
        expect(center - half).toBeGreaterThan(0);
        expect(center + half).toBeLessThan(ground.spacing);
      }
    }
  });
}

test("the loading meshes keep the same height and reach as the street obstacles", () => {
  for (const id of ["city.passage", "city.board", "city.catenary", "city.kiosk", "city.roof-kiosk", "city.pavilion"]) {
    for (const v of named(id)) {
      const family = FAMILIES[v.family];
      expect(family.silhouette(v.params).bounds()).toEqual(family.build(v.params).bounds());
    }
  }
});
