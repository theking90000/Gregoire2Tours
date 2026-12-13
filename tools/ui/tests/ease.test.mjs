// The tools' easing curves are the engine's: same names, same ends.
import { expect, test } from "bun:test";
import { readFileSync } from "node:fs";
import { EASES, ease } from "../ease.mjs";

const source = readFileSync(new URL("../../../engine/anim/src/ease.cpp", import.meta.url), "utf8");
const names = [...source.match(/kEaseNames\{([\s\S]*?)\};/)[1].matchAll(/"([a-z-]+)"/g)].map((m) => m[1]);

test("every curve of the tools is named as in the engine", () => {
  expect(names).toContain("cubic-out");
  for (const name of Object.keys(EASES)) expect({ name, known: names.includes(name) }).toEqual({ name, known: true });
});

test("every curve runs from 0 to 1, clamped outside", () => {
  for (const name of Object.keys(EASES)) {
    expect(ease(name, 0)).toBeCloseTo(0, 6);
    expect(ease(name, 1)).toBeCloseTo(1, 6);
    expect(ease(name, -1)).toBeCloseTo(0, 6);
    expect(ease(name, 2)).toBeCloseTo(1, 6);
  }
});

test("back-out overshoots by about 10 %, in-out curves are symmetric", () => {
  const peak = Math.max(...Array.from({ length: 101 }, (_, i) => ease("back-out", i / 100)));
  expect(peak).toBeGreaterThan(1.08);
  expect(peak).toBeLessThan(1.12);
  expect(ease("sine-in-out", 0.5)).toBeCloseTo(0.5, 6);
  expect(ease("cubic-in-out", 0.25) + ease("cubic-in-out", 0.75)).toBeCloseTo(1, 6);
});

test("an unknown curve is an error", () => {
  expect(() => ease("wobble", 0.5)).toThrow();
});
