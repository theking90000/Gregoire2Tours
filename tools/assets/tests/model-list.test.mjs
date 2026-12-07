// The model list (models.mjs) and its guards (model-list.mjs).
import { describe, expect, test } from "bun:test";
import { MODELS } from "../models.mjs";
import { LIMITS, checkMeasures, resolveModels } from "../model-list.mjs";
import { FAMILIES } from "../families/index.mjs";
import { toArrays } from "../modeling/index.mjs";

const family = (extra = {}) => ({ id: "building.mid", category: "building", family: "building-mid", ...extra });
const refused = (models, message) => expect(() => resolveModels(models)).toThrow(message);

describe("the game's list", () => {
  const variants = resolveModels(MODELS);

  test("holds the plane and the essential models", () => {
    const plane = variants.find((v) => v.id === "plane.airliner");
    expect(plane).toMatchObject({ essential: true, file: "models/plane.glb", silhouette: "plane.airliner", variant: "" });
    expect(variants.filter((v) => v.id === "building.mid").every((v) => v.essential)).toBe(true);
  });

  test("names variants after their id", () => {
    const b = variants.find((v) => v.id === "building.mid" && v.variant === "b");
    expect(b.file).toBe("models/building-mid-b.glb");
    expect(b.silhouette).toBe("building.mid.b");
    expect(b.family).toBe("building-mid");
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
      expect(Math.abs(mesh.bounds().min[1])).toBeLessThan(0.1);
    }
  });

  test("names its settings in DEFAULTS and refuses a broken one clearly", () => {
    expect(() => FAMILIES["scenery-tree"].build({ kind: "palm" })).toThrow(/kind must be "broadleaf" or "conifer"/);
    expect(() => FAMILIES["building-tall"].build({ tiers: [5, 5, 5, 5, 5], tierInset: 4 })).toThrow(/fewer tiers or a smaller tierInset/);
  });
});

describe("a badly set model is refused with a clear message", () => {
  test("misspelt field", () => refused([family({ colision: {} })], 'models.mjs: building.mid: unknown field "colision"'));
  test("bad id", () => refused([family({ id: "Building Mid" })], /id must be lowercase/));
  test("listed twice", () => refused([family(), family()], "models.mjs: building.mid: listed twice"));
  test("unknown category", () => refused([family({ category: "skyscraper" })], /unknown category "skyscraper" \(expected plane, building/));
  test("builder and family", () => refused([family({ builder: "plane" })], /give one of family .*, source .* or builder/));
  test("unknown family", () => refused([family({ family: "castle" })], /unknown family "castle" \(known: building-low, building-mid/));
  test("builder without file", () => refused([{ id: "plane.x", category: "plane", builder: "plane" }], /needs its file/));
  test("bad size", () => refused([family({ size: { height: -3 } })], /size must be one of/));
  test("unknown setting", () =>
    refused([family({ variants: [{ name: "b", params: { flors: 3 } }] })],
      /models.mjs: building.mid b: unknown setting "flors" \(settings of building-mid: width, depth, floors/));
  test("setting of the wrong type", () => refused([family({ params: { floors: "10" } })], /setting "floors" must be a number, got "10"/));
  test("unnamed variant", () => refused([family({ variants: [{ params: {} }] })], /variant needs a name/));
  test("variant twice", () => refused([family({ variants: [{ name: "a" }, { name: "a" }] })], /variant listed twice/));
  test("bad collision box", () =>
    refused([family({ collision: { min: [0, 0, 0], max: [1, -1, 1] } })], /collision min is above max/));
  test("two models on one file", () =>
    refused([
      { id: "plane.a", category: "plane", builder: "plane", file: "models/plane.glb" },
      { id: "plane.b", category: "plane", builder: "plane", file: "models/plane.glb" },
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
      .toEqual(["building.mid: 2501 triangles, over the indicative building budget of 2500"]);
  });
  test("an implausible size is refused", () => {
    expect(() => checkMeasures(mid, { triangles: 500, bounds: { min: [-10, 0, -8], max: [10, 4000, 8] } }))
      .toThrow("building.mid: height 4000.0 m is not plausible for a building (expected 3 to 560 m)");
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
