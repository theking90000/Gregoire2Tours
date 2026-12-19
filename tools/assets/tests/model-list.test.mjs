// The model list (models.mjs) and its guards (model-list.mjs).
import { describe, expect, test } from "bun:test";
import { MODELS } from "../models.mjs";
import { LIMITS, checkMeasures, resolveModels } from "../model-list.mjs";
import { FAMILIES } from "../families/index.mjs";
import { toArrays } from "../modeling/index.mjs";

const family = (extra = {}) => ({ id: "tower.decor", category: "building", biomes: ["cimes"], family: "cimes-tower", ...extra });
const refused = (models, message) => expect(() => resolveModels(models)).toThrow(message);

describe("the game's list", () => {
  const variants = resolveModels(MODELS);

  test("holds the plane and the essential models", () => {
    const plane = variants.find((v) => v.id === "plane.airliner");
    expect(plane).toMatchObject({ essential: true, file: "models/plane.glb", silhouette: "plane.airliner", variant: "" });
    expect(variants.filter((v) => v.id === "tower.obstacle").every((v) => v.essential)).toBe(true);
  });

  test("says the biomes of every model (C16): the plane everywhere, the towers in the peaks", () => {
    expect(variants.find((v) => v.id === "plane.airliner").biomes).toEqual(["*"]);
    expect(variants.find((v) => v.id === "tower.obstacle").biomes).toEqual(["cimes"]);
    expect(variants.every((v) => v.biomes.length > 0)).toBe(true);
  });

  test("names variants after their id", () => {
    const b = variants.find((v) => v.id === "tower.decor" && v.variant === "b");
    expect(b.file).toBe("models/tower-decor-b.glb");
    expect(b.silhouette).toBe("tower.decor.b");
    expect(b.family).toBe("cimes-tower");
  });

  test("holds the coin (C11): an upright gold disc of 8 m, essential, light", () => {
    const coins = variants.filter((v) => v.id === "pickup.coin");
    expect(coins.map((v) => v.variant)).toEqual([""]);
    const [coin] = coins;
    expect(coin).toMatchObject({ essential: true, family: "coin", file: "models/pickup-coin.glb", collision: undefined });
    const mesh = FAMILIES.coin.build(coin.params);
    const { min, max } = mesh.bounds();
    expect(max[0] - min[0]).toBeCloseTo(8, 1); // its diameter, edge to edge
    expect(max[1] - min[1]).toBeCloseTo(8, 1);
    expect(min[1]).toBeCloseTo(0, 5);
    expect(max[2] - min[2]).toBeCloseTo(1.07, 1); // flat (C11, chosen on 2026-12-12): the star under the rim
    expect(mesh.triangleCount).toBeLessThanOrEqual(500); // hundreds on screen at once on a phone
    const small = FAMILIES.coin.build({ diameter: 6 }).bounds();
    expect(small.max[1] - small.min[1]).toBeCloseTo(6, 1); // scaled as a whole
    expect(() => FAMILIES.coin.build({ sides: 18 })).toThrow(/sides must be a multiple of 4/);
    expect(() => FAMILIES.coin.build({ starWaist: 2 })).toThrow(/starWaist must be between/);
  });

  test("every family model has a plausible size and fits its budget", () => {
    for (const v of variants.filter((v) => v.family)) {
      const mesh = FAMILIES[v.family].build(v.params);
      // Recentred as fitModel() does (base centred at the origin): where the collision boxes are.
      const { min, max } = mesh.bounds();
      const offset = [-(min[0] + max[0]) / 2, -min[1], -(min[2] + max[2]) / 2];
      const bounds = { min: min.map((x, a) => x + offset[a]), max: max.map((x, a) => x + offset[a]) };
      expect(checkMeasures(v, { triangles: mesh.triangleCount, bounds })).toEqual([]);
    }
  });
});

describe("every family", () => {
  test("builds the same arrays twice, base on the ground", () => {
    for (const v of resolveModels(MODELS).filter((v) => v.family)) {
      const a = toArrays(FAMILIES[v.family].build(v.params)), b = toArrays(FAMILIES[v.family].build(v.params));
      expect(Buffer.from(a.positions.buffer).equals(Buffer.from(b.positions.buffer))).toBe(true);
      expect(Buffer.from(a.indices.buffer).equals(Buffer.from(b.indices.buffer))).toBe(true);
      const mesh = FAMILIES[v.family].build(v.params);
      // A craft's spinning part (C33) is built round its axis; the common scale puts it on the ground.
      if (!v.part) expect(Math.abs(mesh.bounds().min[1])).toBeLessThan(0.1);
    }
  });

  test("names its settings in DEFAULTS and refuses a broken one clearly", () => {
    expect(() => FAMILIES["cimes-tower"].build({ crown: "dome" })).toThrow(/crown must be flat, spire, stepped or slant/);
    expect(() => FAMILIES["cimes-tower"].build({ width: 10, setbacks: [0.5, 0.7], inset: 4 })).toThrow(/fewer setbacks or a smaller inset/);
  });
});

describe("a badly set model is refused with a clear message", () => {
  test("no biomes", () => refused([family({ biomes: undefined })], /biomes must list the biomes .* \["cimes"\], or \["\*"\]/));
  test("bad biome", () => refused([family({ biomes: ["Cimes"] })], /biomes must list/));
  test("every biome and one more", () => refused([family({ biomes: ["*", "cimes"] })], /biomes must list/));
  test("misspelt field", () => refused([family({ colision: {} })], 'models.mjs: tower.decor: unknown field "colision"'));
  test("bad id", () => refused([family({ id: "Building Mid" })], /id must be lowercase/));
  test("listed twice", () => refused([family(), family()], "models.mjs: tower.decor: listed twice"));
  test("unknown category", () => refused([family({ category: "skyscraper" })], /unknown category "skyscraper" \(expected plane, building/));
  test("builder and family", () => refused([family({ builder: "plane" })], /give one of family .*, source .* or builder/));
  test("unknown family", () => refused([family({ family: "castle" })], /unknown family "castle" \(known: cimes-crane, cimes-hangar, cimes-long/));
  test("builder without file", () => refused([{ id: "plane.x", category: "plane", biomes: ["*"], builder: "plane" }], /needs its file/));
  test("bad size", () => refused([family({ size: { height: -3 } })], /size must be one of/));
  test("unknown setting", () =>
    refused([family({ variants: [{ name: "b", params: { tpo: 3 } }] })],
      /models.mjs: tower.decor b: unknown setting "tpo" \(settings of cimes-tower: top, width, depth/));
  test("setting of the wrong type", () => refused([family({ params: { top: "10" } })], /setting "top" must be a number, got "10"/));
  test("unnamed variant", () => refused([family({ variants: [{ params: {} }] })], /variant needs a name/));
  test("variant twice", () => refused([family({ variants: [{ name: "a" }, { name: "a" }] })], /variant listed twice/));
  test("bad collision box", () =>
    refused([family({ collision: { min: [0, 0, 0], max: [1, -1, 1] } })], /collision min is above max/));
  test("two models on one file", () =>
    refused([
      { id: "plane.a", category: "plane", biomes: ["*"], builder: "plane", file: "models/plane.glb" },
      { id: "plane.b", category: "plane", biomes: ["*"], builder: "plane", file: "models/plane.glb" },
    ], /file models\/plane.glb is already used/));
});

describe("guards on built models", () => {
  const [mid] = resolveModels([family()]);
  const bounds = { min: [-10, 0, -8], max: [10, 40, 8] };

  test("a plausible model passes without warning", () => {
    expect(checkMeasures(mid, { triangles: 500, bounds })).toEqual([]);
  });
  test("a too heavy model passes with a readable warning", () => {
    expect(checkMeasures(mid, { triangles: LIMITS.building.triangles + 1, bounds }))
      .toEqual(["tower.decor: 2501 triangles, over the indicative building budget of 2500"]);
  });
  test("an implausible size is refused", () => {
    expect(() => checkMeasures(mid, { triangles: 500, bounds: { min: [-10, 0, -8], max: [10, 4000, 8] } }))
      .toThrow("tower.decor: height 4000.0 m is not plausible for a building (expected 3 to 560 m)");
  });
  test("collision boxes: one or a list, always resolved as a list", () => {
    const one = { min: [-10, 0, -8], max: [10, 30, 8] };
    const two = [one, { min: [-1, 0, -1], max: [1, 40, 1] }];
    expect(resolveModels([family({ collision: one })])[0].collision).toEqual([one]);
    expect(resolveModels([family({ collision: two })])[0].collision).toEqual(two);
    expect(resolveModels([family()])[0].collision).toBeUndefined();
  });
  test("too many or no collision boxes are refused", () => {
    const box = { min: [0, 0, 0], max: [1, 1, 1] };
    refused([family({ collision: [] })], /collision needs 1 to 8 boxes/);
    refused([family({ collision: Array(9).fill(box) })], /collision needs 1 to 8 boxes/);
    refused([family({ collision: [box, { min: [0, 0, 0], max: [1, -1, 1] }] })], /collision\[1\]: collision min is above max/);
  });
  test("a collision box outside the model is refused", () => {
    const [boxed] = resolveModels([family({ collision: { min: [-10, 0, -8], max: [10, 45, 8] } })]);
    expect(() => checkMeasures(boxed, { triangles: 500, bounds })).toThrow(/collision box .* goes outside the model/);
  });
});
