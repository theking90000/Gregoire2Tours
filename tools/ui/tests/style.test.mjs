// The interface charter (C12): plain data the game can transcribe.
import { expect, test } from "bun:test";
import { FONTS } from "../fonts.mjs";
import { EASES } from "../ease.mjs";
import { MENU_STYLE } from "../menu-style.mjs";
import { UI_STYLE } from "../style.mjs";

/** Every [path, value] leaf of an object. */
const leaves = (value, path = "") =>
  value && typeof value === "object"
    ? Object.entries(value).flatMap(([k, v]) => leaves(v, path ? `${path}.${k}` : k))
    : [[path, value]];

test("the charter's font is one of the fonts", () => {
  expect(FONTS.map((f) => f.id)).toContain(UI_STYLE.font);
});

test("colours are #RRGGBB, opacities in [0, 1], lengths positive numbers", () => {
  for (const [path, value] of leaves(UI_STYLE)) {
    if (typeof value === "string" && value.startsWith("#")) expect({ path, value }).toEqual({ path, value: value.match(/^#[0-9A-F]{6}$/)?.[0] });
    else if (path.endsWith("opacity")) expect(value >= 0 && value <= 1).toBe(true);
    else if (typeof value === "number" && !path.includes("offset")) expect({ path, positive: value > 0 }).toEqual({ path, positive: true });
    else expect(["string", "boolean", "number"]).toContain(typeof value);
  }
});

test("the menus' charter: colours, opacities, positive lengths, small tilts, the engine's curves", () => {
  for (const [path, value] of leaves(MENU_STYLE)) {
    if (path.endsWith("ease")) expect({ path, known: value in EASES }).toEqual({ path, known: true });
    else if (path.endsWith("tilt")) expect(Math.abs(value)).toBeLessThan(15); // degrees, a little
    else if (typeof value === "string" && value.startsWith("#")) expect({ path, value }).toEqual({ path, value: value.match(/^#[0-9A-F]{6}$/)?.[0] });
    else if (path.endsWith("opacity")) expect(value >= 0 && value <= 1).toBe(true);
    else if (path.endsWith("gravity")) expect({ path, downwards: value >= 0 }).toEqual({ path, downwards: true }); // C37: 0, none
    else if (typeof value === "number") expect({ path, positive: value > 0 }).toEqual({ path, positive: true });
    else expect(["string", "boolean"]).toContain(typeof value);
  }
});

test("the countdown lasts about 1.5 s (C13 decision 7)", () => {
  expect(MENU_STYLE.countdown.step * 4).toBeCloseTo(1.5, 5);
});
