// The segments' grids (grid.mjs), their variants and segments.json
// (build-segments.mjs). The game checks the rows themselves when it reads
// the file, and the validator proves each one (just world-check).
import { expect, test } from "bun:test";
import { readFileSync } from "node:fs";
import { buildSegments, segmentsJson } from "../build-segments.mjs";
import { formatGrid, mirror, parseGrid, shift, signature } from "../grid.mjs";
import { MOTIFS } from "../motifs.mjs";

test("a grid is read from the plane on, notes aside", () => {
  const rows = parseGrid(`
    +1.4  ## ## ..   ← à droite
    +0.9  .. ## ##
  `);
  expect(rows).toEqual([
    { gap: 0.9, cells: ["..", "##", "##"], note: "" },
    { gap: 1.4, cells: ["##", "##", ".."], note: "à droite" },
  ]);
  expect(formatGrid(rows)).toBe("+1.4  ## ## ..\n+0.9  .. ## ##");
});

test("a bad cell or row is refused with what is wrong", () => {
  expect(() => parseGrid("+1.0  .A .X ..")).toThrow('bad cell ".X"');
  expect(() => parseGrid("+1.0  #. .. ..")).toThrow('bad cell "#."');
  expect(() => parseGrid("+1.0  =/ .. ..")).toThrow('bad cell "=/"');
  expect(() => parseGrid("+1.0  .. ..")).toThrow("a gap and three cells");
  expect(() => parseGrid("x  .. .. ..")).toThrow('bad gap "x"');
  expect(parseGrid("+1  ==o =A* //")[0].cells).toEqual(["==o", "=A*", "//"]);
});

test("mirror swaps left and right; shift needs an empty outer lane", () => {
  const rows = parseGrid("+1.2  .G .G ..\n+1.0  .. .A ..");
  expect(mirror(rows).map((r) => r.cells)).toEqual([
    ["..", ".A", ".."],
    ["..", ".G", ".G"],
  ]);
  expect(shift(rows, "right").map((r) => r.cells)).toEqual([
    ["..", "..", ".A"],
    ["..", ".G", ".G"],
  ]);
  expect(shift(rows, "left")).toBeNull();
});

test("every motif of A4 is written in the notation", () => {
  expect(Object.keys(MOTIFS).length).toBeGreaterThanOrEqual(15);
  for (const [name, motif] of Object.entries(MOTIFS)) {
    expect({ name, rows: parseGrid(motif.grid).length > 0 }).toEqual({ name, rows: true });
  }
});

test("the lots give about thirty distinct segments, variants included", async () => {
  const { segments } = await buildSegments();
  expect(segments.length).toBeGreaterThanOrEqual(25);
  const signatures = new Set(segments.map((s) => signature(s.rows)));
  expect(signatures.size).toBe(segments.length);
  const families = new Set(segments.map((s) => s.family));
  expect(families.size).toBeGreaterThanOrEqual(12);
  // A start that is easy enough: calm segments of difficulty 1.
  expect(segments.some((s) => s.intensity === "calm" && s.difficulty === 1)).toBe(true);
});

test("a segment never ends on an empty row (C09 T7)", async () => {
  const { segments } = await buildSegments();
  for (const segment of segments) {
    const last = segment.rows.at(-1).cells;
    expect({ id: segment.id, empty: last.every((cell) => cell === "..") }).toEqual({
      id: segment.id,
      empty: false,
    });
  }
});

test("assets/world/segments.json is up to date with the lots (just segments)", async () => {
  const { segments } = await buildSegments();
  const file = readFileSync(new URL("../../../assets/world/segments.json", import.meta.url), "utf8");
  expect(file).toBe(segmentsJson(segments));
});

test("sliding helicopters mirror the direction and keep room to depart", () => {
  const rows = parseGrid("+1.4  .. .> ..");
  expect(mirror(rows)[0].cells).toEqual(["..", ".<", ".."]);
  expect(shift(rows, "left")).toBeNull();
  expect(shift(rows, "right")[0].cells).toEqual(["..", "..", ".>"]);
});

test("the harbor shares grids without admitting its own routes into the peaks", async () => {
  const { segments } = await buildSegments();
  const harbor = segments.filter((s) => s.biomes.includes("port"));
  const shared = harbor.filter((s) => s.biomes.includes("cimes"));
  const local = harbor.filter((s) => !s.biomes.includes("cimes"));
  expect(new Set(shared.map((s) => s.difficulty))).toEqual(new Set([1, 2, 3, 4, 5]));
  expect(new Set(local.map((s) => s.family)).size).toBeGreaterThanOrEqual(8);
  expect(new Set(local.map((s) => s.difficulty))).toEqual(new Set([1, 2, 3, 4, 5]));
  for (const segment of harbor) {
    const base = segments.find((s) => s.id === segment.family);
    expect(segment.biomes).toEqual(base.biomes);
  }
});

test("the countryside has its own open routes, slow balloons and both power line heights", async () => {
  const { segments } = await buildSegments();
  const rural = segments.filter((s) => s.biomes.includes("campagne"));
  const local = rural.filter((s) => s.biomes.length === 1 && s.variant === "base");
  const shared = rural.filter((s) => s.biomes.length > 1);
  expect(local.length).toBeGreaterThanOrEqual(10);
  for (const group of [local, shared]) {
    expect(new Set(group.map((s) => s.difficulty))).toEqual(new Set([1, 2, 3, 4, 5]));
  }
  const objects = new Set(local.flatMap((s) => s.rows.flatMap((r) => r.cells.map((c) => c[1]))));
  for (const object of ["[", "]", "s", "S", "P"]) expect(objects.has(object)).toBe(true);
  for (const segment of local.filter((s) => s.difficulty <= 3)) {
    // The approach is timed by the junction. Three quick steps form one continuous ascent.
    for (const row of segment.rows.slice(1)) {
      if (row.gap === 0.5 && row.cells.some((c) => "23=".includes(c[0]))) continue;
      expect(row.gap).toBeGreaterThanOrEqual(1.8);
    }
  }
});

test("the coast offers climbs, moving flocks and crossings at every difficulty", async () => {
  const { segments } = await buildSegments();
  const coast = segments.filter((s) => s.biomes.includes("cote") && s.variant === "base");
  const local = coast.filter((s) => s.biomes.length === 1);
  expect(local.length).toBeGreaterThanOrEqual(8);
  for (const group of [local, coast.filter((s) => s.biomes.length > 1)]) {
    expect(new Set(group.map((s) => s.difficulty))).toEqual(new Set([1, 2, 3, 4, 5]));
  }
  const cells = local.flatMap((s) => s.rows.flatMap((r) => r.cells));
  for (const symbol of ["[", "]", "P", "S", "G"]) {
    expect(cells.some((cell) => cell[1] === symbol)).toBe(true);
  }
  expect(cells.some((cell) => cell[0] === "/")).toBe(true);
});

test("the canyon has ten routes, a raised arch and a winding single-lane gorge", async () => {
  const { segments } = await buildSegments();
  const canyon = segments.filter((s) => s.biomes.includes("canyon") && s.variant === "base");
  const local = canyon.filter((s) => s.biomes.length === 1);
  expect(local.length).toBeGreaterThanOrEqual(10);
  for (const group of [local, canyon.filter((s) => s.biomes.length > 1)]) {
    expect(new Set(group.map((s) => s.difficulty))).toEqual(new Set([1, 2, 3, 4, 5]));
  }
  const cells = local.flatMap((s) => s.rows.flatMap((r) => r.cells));
  for (const object of ["=P", ".[", ".]", ".s", ".S"]) {
    expect(cells.some((cell) => cell.startsWith(object))).toBe(true);
  }
  const gorge = local.find((s) => s.id === "slot-canyon");
  const passes = gorge.rows.filter((r) => r.cells.filter((c) => c === "##").length === 2);
  expect(passes.map((r) => r.cells.findIndex((c) => c !== "##"))).toEqual([1, 0, 1, 2]);
});
