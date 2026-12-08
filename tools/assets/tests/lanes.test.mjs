// The flight grid exists twice: here for the tools (lanes.mjs) and in the
// game (game/sim/include/g2t/sim/lanes.hpp). C01, decision 8: one source,
// lanes.mjs; this test fails as soon as the C++ copy differs.
import { expect, test } from "bun:test";
import { readFileSync } from "node:fs";
import { LANES, laneX, poses } from "../lanes.mjs";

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

test("lanes.hpp places lanes like lanes.mjs", () => {
  // The C++ formula, transcribed: (1 - lane) × spacing.
  expect(header).toContain("static_cast<f32>(1 - lane) * lanes.lane_spacing");
  expect([0, 1, 2].map((i) => laneX(LANES, i))).toEqual([46, 0, -46]);
});

test("the plane's heights stay over the street and in order", () => {
  const ys = poses(LANES).map((p) => p.y);
  expect(ys).toEqual([12, 18, 45, 62]);
  // Ducked, the wheels (7.75 m under the centre) stay off the street.
  expect(ys[0] - 7.75).toBeGreaterThan(3);
});

test("the flight takes its heights from lanes.hpp", () => {
  const flight = readFileSync(
    new URL("../../../game/sim/include/g2t/sim/flight.hpp", import.meta.url),
    "utf8",
  );
  expect(flight).toContain("Lanes lanes = kLanes;");
  for (const name of ["ground_height", "upper_height", "jump_height", "duck_depth"]) {
    expect(flight).not.toMatch(new RegExp(`f32 ${name}\\s*=`));
  }
});
