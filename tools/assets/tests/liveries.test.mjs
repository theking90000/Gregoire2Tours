// The liveries proposed for the shop (C15 T1): eight, Aerolis first and
// free, each one drawable by the plane's script, prices rising with tiers.
import { describe, expect, test } from "bun:test";
import { LIVERIES, TIERS, priceOf } from "../liveries.mjs";
import { LIVERY, buildPlaneMesh, cleanText, resolveLivery } from "../plane-model.mjs";

describe("liveries", () => {
  test("eight, unique ids and names", () => {
    expect(LIVERIES).toHaveLength(8);
    expect(new Set(LIVERIES.map((l) => l.id)).size).toBe(8);
    expect(new Set(LIVERIES.map((l) => cleanText(l.livery.text))).size).toBe(8);
  });

  test("Aerolis, today's plane, comes first and is free", () => {
    const [first] = LIVERIES;
    expect(first.id).toBe("aerolis");
    expect(first.livery).toEqual(LIVERY);
    expect(priceOf(first)).toBe(0);
    expect(LIVERIES.slice(1).every((l) => priceOf(l) > 0)).toBe(true);
  });

  test("tiers rise, and the shop goes from the cheapest to the dearest", () => {
    const prices = Object.values(TIERS).map((t) => t.price);
    expect([...prices].sort((a, b) => a - b)).toEqual(prices);
    const order = LIVERIES.map(priceOf);
    expect([...order].sort((a, b) => a - b)).toEqual(order);
    expect(LIVERIES.every((l) => l.tier in TIERS)).toBe(true);
  });

  test("the script draws every name and monogram, letter for letter", () => {
    for (const { livery } of LIVERIES) {
      const { title, monogram } = resolveLivery(livery);
      expect(title).toBe(livery.text.toUpperCase());
      expect(monogram.length).toBeGreaterThan(0);
      expect(monogram.length).toBeLessThanOrEqual(2);
    }
  });

  test("every livery builds the same plane, in its own colours", () => {
    const reference = buildPlaneMesh(LIVERY);
    for (const { livery } of LIVERIES) {
      const mesh = buildPlaneMesh(livery);
      // Same shape: the same parts but the painted letters.
      const shape = (m) => m.parts.filter(([name]) => name !== "title" && name !== "monogram");
      expect(shape(mesh)).toEqual(shape(reference));
    }
  });
});
