/**
 * `just sounds`: renders every sound of sounds.mjs to a 16-bit WAV in
 * build/audio/, then to OGG Vorbis in assets/sounds/ (sox, with libvorbis),
 * checks the OGG (same length as the WAV, loops still seamless once decoded)
 * and prints each sound's length and weight, and the total.
 *
 * Deterministic: the WAVs are the same bytes at every run; sox runs with
 * -R (fixed "random" stream serial) and no comment, so the OGGs are too.
 * Usage: bun tools/audio/build-sounds.mjs [id …]   (default: every sound)
 */
import { spawnSync } from "node:child_process";
import { mkdirSync, readFileSync, readdirSync, rmSync, statSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { renderSound } from "./render.mjs";
import { SOUNDS, fileOf } from "./sounds.mjs";
import { SAMPLE_RATE } from "./synth.mjs";
import { decodeWav, encodeWav } from "./wav.mjs";
import { seamJump } from "./seam.mjs";

const repo = resolve(dirname(fileURLToPath(import.meta.url)), "../..");
const wavDir = join(repo, "build/audio");
const oggDir = join(repo, "assets/sounds");
/** Vorbis quality (-1 … 10): effects are short, music is most of the weight. */
export const QUALITY = { effect: 4, loop: 4, music: 2 };
const BUDGET = 1024 * 1024; // C17: under 1 MB in all

function sox(args, program = "sox") {
  const run = spawnSync(program, args, { encoding: "utf8" });
  if (run.error) throw new Error(`${program} not found (brew install sox): ${run.error.message}`);
  if (run.status !== 0) throw new Error(`${program} ${args.join(" ")}: ${run.stderr.trim()}`);
  return run.stdout.trim();
}

const wanted = process.argv.slice(2);
for (const id of wanted) if (!SOUNDS.some((s) => s.id === id)) throw new Error(`unknown sound: ${id}`);
mkdirSync(wavDir, { recursive: true });
mkdirSync(oggDir, { recursive: true });

const kb = (bytes) => `${(bytes / 1024).toFixed(1)} Ko`;
for (const sound of SOUNDS) {
  if (wanted.length && !wanted.includes(sound.id)) continue;
  const channels = renderSound(sound);
  const wav = join(wavDir, fileOf(sound.id).replace(/\.ogg$/, ".wav"));
  const ogg = join(oggDir, fileOf(sound.id));
  writeFileSync(wav, encodeWav(channels, SAMPLE_RATE));
  sox(["-R", wav, "--comment", "", "-C", String(QUALITY[sound.kind]), ogg]);

  // Decode the OGG back: same length; a loop still joins (lossy coding may blur its seam).
  const back = join(wavDir, "decoded.wav");
  sox(["-R", ogg, "-b", "16", back]);
  const decoded = decodeWav(readFileSync(back));
  rmSync(back);
  if (decoded.frames !== channels[0].length) throw new Error(`${sound.id}: the OGG holds ${decoded.frames} samples, the WAV ${channels[0].length}`);
  if (sound.kind !== "effect") {
    const jump = seamJump(decoded.channels);
    if (jump > 2) throw new Error(`${sound.id}: once decoded, the loop jumps at its seam (${jump.toFixed(2)}× its largest step)`);
  }
}

// The table, over every file of the list.
let total = 0;
const rows = SOUNDS.map((s) => {
  const bytes = statSync(join(oggDir, fileOf(s.id))).size;
  total += bytes;
  const ogg = join(oggDir, fileOf(s.id));
  const frames = Number(sox(["--i", "-s", ogg])), channels = Number(sox(["--i", "-c", ogg]));
  return `${s.id.padEnd(20)} ${(frames / SAMPLE_RATE).toFixed(2).padStart(6)} s  ${channels === 2 ? "stéréo" : "mono  "}  ${kb(bytes).padStart(9)}`;
});
const stray = readdirSync(oggDir).filter((f) => !SOUNDS.some((s) => fileOf(s.id) === f));
console.log(rows.join("\n"));
console.log(`total : ${SOUNDS.length} sons, ${kb(total)} (cible < ${kb(BUDGET)})`);
if (stray.length) console.warn(`assets/sounds : fichiers hors de la liste : ${stray.join(", ")}`);
if (total > BUDGET) throw new Error(`the sounds weigh ${kb(total)}, over the ${kb(BUDGET)} budget`);
