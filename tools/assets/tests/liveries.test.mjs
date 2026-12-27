// The liveries proposed for the shop (C15 T1): nine, Aerolis first and
// free, each one drawable by the plane's script, prices rising with tiers.
import { describe, expect, test } from "bun:test";
import { readFileSync } from "node:fs";
import { LIVERIES, TIERS, liveryCatalog, liveryModel, priceOf } from "../liveries.mjs";
import { MODELS } from "../models.mjs";
import { LIVERY, buildPlaneMesh, cleanText, resolveLivery } from "../plane-model.mjs";

describe("liveries", () => {
  test("nine, unique ids and names", () => {
    expect(LIVERIES).toHaveLength(9);
    expect(new Set(LIVERIES.map((l) => l.id)).size).toBe(9);
    expect(new Set(LIVERIES.map((l) => cleanText(l.livery.text))).size).toBe(9);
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
      // Paint cuts extra faces in the wings. Keep the same physical envelope.
      const shape = (m) => m.parts.filter(([name]) => !["title", "monogram", "wingL", "wingR"].includes(name));
      expect(shape(mesh)).toEqual(shape(reference));
      for (const axis of [0, 1, 2]) {
        const extent = (m) => m.positions.filter((_, i) => i % 3 === axis);
        expect(Math.max(...extent(mesh))).toBeCloseTo(Math.max(...extent(reference)), 3);
        expect(Math.min(...extent(mesh))).toBeCloseTo(Math.min(...extent(reference)), 3);
      }
      expect(mesh.indices.length / 3).toBeLessThanOrEqual(8000);
    }
  });

  test("the commons paint their fin in their main colour, the monogram in metal and accent (T3)", () => {
    for (const { tier, livery } of LIVERIES) {
      const { colors } = resolveLivery(livery);
      if (tier === "common") {
        expect(colors.tail).toBe(livery.color);
        expect(colors.mono1).toBe(colors.body); // never the fin's own colour
        expect(colors.mono2).toBe(colors.accent);
      } else expect(colors.tail).toBe(colors.body);
    }
  });

  test("one model each: Aerolis is today's plane, the others on demand (T3)", () => {
    expect(liveryModel(LIVERIES[0])).toBe("plane.airliner");
    for (const entry of LIVERIES.slice(1)) {
      const model = MODELS.find((m) => m.id === liveryModel(entry));
      expect(model).toMatchObject({ category: "plane", builder: "plane", livery: entry.id, onDemand: true });
    }
  });

  test("the game's livery catalog is written from this list (assets/liveries.json)", () => {
    const catalog = liveryCatalog();
    expect(catalog.liveries.map((l) => l.id)).toEqual(LIVERIES.map((l) => l.id));
    expect(catalog.liveries[1]).toEqual({
      id: "pivoine", name: "Pivoine", tier: "common", tier_name: "Commune", price: 400,
      model: "plane.airliner.pivoine", colors: { main: "#C2185B", accent: "#3A0CA3", body: "#C8CCD2" },
    });
    // `just assets` wrote it: the game reads what this list says.
    const written = JSON.parse(readFileSync(new URL("../../../assets/liveries.json", import.meta.url), "utf8"));
    expect(written).toEqual(catalog);
  });
});
