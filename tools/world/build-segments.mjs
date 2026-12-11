/**
 * `just segments`, first step: reads the lots of tools/world/segments/,
 * adds the automatic variants (B7: mirror, shift by a lane when the grid
 * leaves an outer lane empty; a variant identical to a segment already there
 * is dropped) and writes assets/world/segments.json, read by the game
 * (game/world, SegmentLibrary) and the gallery. The game's validator
 * (tools/world-check) then checks and measures it.
 *
 *     bun tools/world/build-segments.mjs [--out path]
 */
import { mkdirSync, readdirSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath, pathToFileURL } from "node:url";
import { CIMES } from "../assets/cimes.mjs";
import { MOTIFS } from "./motifs.mjs";
import { mirror, parseGrid, shift, signature } from "./grid.mjs";

const here = dirname(fileURLToPath(import.meta.url));
const repo = resolve(here, "../..");

const INTENSITIES = ["calm", "steady", "intense"];
const REACTIONS = ["wide", "normal", "tight", "reflex"];
const DEFAULT_VARIANTS = ["mirror", "shift"];

/** A segment of a lot, checked: what the JSON says of it, but the rows. */
function checkSegment(segment, where) {
  const fail = (message) => {
    throw new Error(`${where} "${segment.id ?? "?"}": ${message}`);
  };
  if (!/^[a-z0-9-]+$/.test(segment.id ?? "")) fail("id: lower case letters, digits and dashes");
  if (!segment.idea) fail("idea: one sentence");
  if (!Array.isArray(segment.motifs) || segment.motifs.length === 0) fail("motifs: at least one");
  for (const motif of segment.motifs) if (!MOTIFS[motif]) fail(`unknown motif "${motif}"`);
  if (!Number.isInteger(segment.difficulty) || segment.difficulty < 1 || segment.difficulty > 5)
    fail("difficulty: 1 to 5");
  if (!INTENSITIES.includes(segment.intensity)) fail(`intensity: ${INTENSITIES.join(" | ")}`);
  if (!REACTIONS.includes(segment.reaction)) fail(`reaction: ${REACTIONS.join(" | ")}`);
  let rows;
  try {
    rows = parseGrid(segment.grid ?? "");
  } catch (error) {
    fail(error.message);
  }
  // The space between two segments is the assembler's, tuned in the curve
  // (C09 T7): a segment ends on its last row with something in it.
  if (rows.at(-1).cells.every((cell) => cell === ".."))
    fail("the last row is empty: the junction gives the space after a segment");
  // The shortest its first gap may become late in the game (C09 T7), when
  // its reaction time is not enough there (world-check says so).
  if (segment.lead !== undefined && !(segment.lead >= 0.35 && segment.lead <= rows[0].gap))
    fail(`lead: from 0.35 s to its first gap (${rows[0].gap} s)`);
  return rows;
}

/** The base segment and its variants, as JSON objects. */
function expand(segment, rows) {
  const entry = (id, variant, variantRows) => ({
    id,
    family: segment.id,
    variant,
    idea: segment.idea,
    motifs: segment.motifs,
    biomes: segment.biomes ?? ["cimes"],
    difficulty: segment.difficulty,
    intensity: segment.intensity,
    reaction: segment.reaction,
    ...(segment.lead !== undefined && { lead: segment.lead }),
    rows: variantRows.map(({ gap, cells }) => ({ gap, cells })),
  });
  const out = [entry(segment.id, "base", rows)];
  const wanted = segment.variants ?? DEFAULT_VARIANTS;
  const mirrored = mirror(rows);
  if (wanted.includes("mirror")) out.push(entry(`${segment.id}.mirror`, "mirror", mirrored));
  if (wanted.includes("shift")) {
    for (const side of ["left", "right"]) {
      const shifted = shift(rows, side);
      if (shifted) out.push(entry(`${segment.id}.shift-${side}`, `shift-${side}`, shifted));
    }
  }
  return out;
}

/** Every segment of the lots, variants included, the identical ones dropped. */
export async function buildSegments(lotDir = join(here, "segments")) {
  const files = readdirSync(lotDir).filter((f) => f.endsWith(".mjs")).sort();
  const segments = [];
  const seen = new Map(); // signature → id
  const ids = new Set();
  const dropped = [];
  for (const file of files) {
    const { LOT } = await import(pathToFileURL(join(lotDir, file)).href);
    if (!Array.isArray(LOT)) throw new Error(`${file}: export const LOT = [...] expected`);
    LOT.forEach((segment, i) => {
      const rows = checkSegment(segment, `${file}: LOT[${i}]`);
      for (const candidate of expand(segment, rows)) {
        if (ids.has(candidate.id)) throw new Error(`${file}: two segments "${candidate.id}"`);
        const key = signature(candidate.rows);
        if (seen.has(key)) {
          if (candidate.variant === "base")
            throw new Error(`${file}: "${candidate.id}" is the same grid as "${seen.get(key)}"`);
          dropped.push(`${candidate.id} (= ${seen.get(key)})`);
          continue;
        }
        seen.set(key, candidate.id);
        ids.add(candidate.id);
        segments.push(candidate);
      }
    });
  }
  return { segments, dropped, lots: files };
}

/** The JSON of segments.json: the world's heights (cimes.mjs) and the segments. */
export function segmentsJson(segments) {
  const world = {
    cut: CIMES.cut,
    roof: CIMES.roof,
    steps: CIMES.steps,
    rampLength: CIMES.rampLength,
    duckBottom: CIMES.duckBottom,
    loadBottom: CIMES.loadBottom,
  };
  const lines = segments.map((s) => `    ${JSON.stringify(s)}`);
  return `{\n  "version": 1,\n  "world": ${JSON.stringify(world)},\n  "segments": [\n${lines.join(",\n")}\n  ]\n}\n`;
}

if (import.meta.main) {
  const at = process.argv.indexOf("--out");
  const out = at > 0 ? resolve(process.argv[at + 1]) : join(repo, "assets/world/segments.json");
  const { segments, dropped, lots } = await buildSegments();
  mkdirSync(dirname(out), { recursive: true });
  writeFileSync(out, segmentsJson(segments));
  const bases = segments.filter((s) => s.variant === "base").length;
  console.log(
    `segments: ${segments.length} segments (${bases} written, ${segments.length - bases} variants) ` +
      `from ${lots.join(", ")} → ${out}`,
  );
  if (dropped.length) console.log(`  variants identical to another, dropped: ${dropped.join(", ")}`);
}
