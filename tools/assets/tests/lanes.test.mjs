// The flight grid exists twice: here for the tools (lanes.mjs) and in the
// game (game/sim/include/g2t/sim/lanes.hpp). C01, decision 8: one source,
// lanes.mjs; this test fails as soon as the C++ copy differs.
import { expect, test } from "bun:test";
import { readFileSync } from "node:fs";
import { LANES, altitudeY, laneX } from "../lanes.mjs";

const header = readFileSync(
  new URL("../../../game/sim/include/g2t/sim/lanes.hpp", import.meta.url),
  "utf8",
);

/** The default value of a `f32 snake_case = 12.0f;` member of struct Lanes. */
function cppValue(name) {
  const snake = name.replace(/[A-Z]/g, (c) => `_${c.toLowerCase()}`);
  const match = header.match(new RegExp(`f32 ${snake}\\s*=\\s*([0-9.]+)f;`));
  if (!match) throw new Error(`lanes.hpp has no member ${snake}`);
  return Number(match[1]);
}

test("lanes.hpp has the dimensions of lanes.mjs", () => {
  for (const [name, value] of Object.entries(LANES)) {
    expect({ name, value: cppValue(name) }).toEqual({ name, value });
  }
});

test("lanes.hpp places lanes and altitudes like lanes.mjs", () => {
  // The C++ formulas, transcribed: (1 - lane) × spacing, low + altitude × spacing.
  expect(header).toContain("static_cast<f32>(1 - lane) * lanes.lane_spacing");
  expect(header).toContain(
    "lanes.low_altitude + (static_cast<f32>(altitude) * lanes.altitude_spacing)",
  );
  expect([0, 1, 2].map((i) => laneX(LANES, i))).toEqual([56, 0, -56]);
  expect([0, 1, 2].map((j) => altitudeY(LANES, j))).toEqual([14, 32, 50]);
});
