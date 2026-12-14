/**
 * `just sounds`: renders every synthesised sound of sounds.mjs to a 16-bit
 * WAV in build/audio/, takes the user's music WAVs of assets-src/audio/ as
 * they are, encodes both to OGG Vorbis in assets/sounds/ (sox, with
 * libvorbis), checks each OGG once decoded (exactly as many frames as its
 * source, loops still seamless, the music's level kept) and prints each
 * sound's length and weight, and the total. Then writes the game's sound
 * catalog, assets/sounds.json (soundCatalog()).
 *
 * Deterministic: the WAVs are the same bytes at every run; sox runs with
 * -R (fixed "random" stream serial) and no comment, so the OGGs are too.
 * Usage: bun tools/audio/build-sounds.mjs [id …]   (default: every sound)
 */
import { spawnSync } from "node:child_process";
import { mkdirSync, readFileSync, readdirSync, rmSync, statSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { renderSound, sourceOf } from "./render.mjs";
import { COIN_STEPS, SOUNDS, fileOf } from "./sounds.mjs";
import { SAMPLE_RATE } from "./synth.mjs";
import { decodeWav, encodeWav } from "./wav.mjs";
import { seamJump } from "./seam.mjs";

const repo = resolve(dirname(fileURLToPath(import.meta.url)), "../..");
const wavDir = join(repo, "build/audio");
const oggDir = join(repo, "assets/sounds");
/** Vorbis quality (-1 … 10): effects are short, music is most of the weight. */
const QUALITY = { effect: 4, loop: 4, music: 2 };
/** Lossy coding may move a music's level a little, never more than this (dB of RMS). */
const LEVEL_TOLERANCE_DB = 0.25;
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

const rmsOf = (channels) => {
  let sum = 0;
  for (const c of channels) for (const x of c) sum += x * x;
  return Math.sqrt(sum / (channels.length * channels[0].length));
};

const kb = (bytes) => `${(bytes / 1024).toFixed(1)} Ko`;
for (const sound of SOUNDS) {
  if (wanted.length && !wanted.includes(sound.id)) continue;
  const channels = renderSound(sound);
  const ogg = join(oggDir, fileOf(sound.id));
  // The user's music goes to the encoder as it is: no gain, no normalisation.
  const wav = sound.source ? sourceOf(sound) : join(wavDir, fileOf(sound.id).replace(/\.ogg$/, ".wav"));
  if (!sound.source) writeFileSync(wav, encodeWav(channels, SAMPLE_RATE));
  if (sound.frames !== undefined && channels[0].length !== sound.frames) {
    throw new Error(`${sound.id}: ${sound.source} holds ${channels[0].length} frames, the music's clock wants ${sound.frames}`);
  }
  sox(["-R", wav, "--comment", "", "-C", String(QUALITY[sound.kind]), ogg]);

  // Decode the OGG back: exactly as many frames (the music's loops count on
  // it, C17 decision 16); a loop still joins (lossy coding may blur its seam).
  const back = join(wavDir, "decoded.wav");
  sox(["-R", ogg, "-b", "16", back]);
  const decoded = decodeWav(readFileSync(back));
  rmSync(back);
  if (decoded.frames !== channels[0].length) throw new Error(`${sound.id}: the OGG holds ${decoded.frames} frames, its source ${channels[0].length}`);
  if (sound.kind !== "effect") {
    const jump = seamJump(decoded.channels);
    if (jump > 2) throw new Error(`${sound.id}: once decoded, the loop jumps at its seam (${jump.toFixed(2)}× its largest step)`);
  }
  if (sound.kind === "music") {
    const change = 20 * Math.log10(rmsOf(decoded.channels) / rmsOf(channels));
    if (Math.abs(change) > LEVEL_TOLERANCE_DB) throw new Error(`${sound.id}: encoding moved its level by ${change.toFixed(2)} dB`);
  }
}

// The table and the game's catalog, over every file of the list.
let total = 0;
const facts = [];
const rows = SOUNDS.map((s) => {
  const bytes = statSync(join(oggDir, fileOf(s.id))).size;
  total += bytes;
  const ogg = join(oggDir, fileOf(s.id));
  const frames = Number(sox(["--i", "-s", ogg])), channels = Number(sox(["--i", "-c", ogg]));
  facts.push({ frames, channels });
  return `${s.id.padEnd(20)} ${(frames / SAMPLE_RATE).toFixed(2).padStart(6)} s  ${channels === 2 ? "stéréo" : "mono  "}  ${kb(bytes).padStart(9)}`;
});
writeFileSync(join(repo, "assets/sounds.json"), soundCatalog(facts));
const stray = readdirSync(oggDir).filter((f) => !SOUNDS.some((s) => fileOf(s.id) === f));
console.log(rows.join("\n"));
console.log(`total : ${SOUNDS.length} sons, ${kb(total)} (cible < ${kb(BUDGET)})`);
if (stray.length) console.warn(`assets/sounds : fichiers hors de la liste : ${stray.join(", ")}`);
if (total > BUDGET) throw new Error(`the sounds weigh ${kb(total)}, over the ${kb(BUDGET)} budget`);

/**
 * assets/sounds.json, read by the game (audio::SoundCatalog, C17 T2): one
 * line per sound, in the order of the list. `essential`: loaded first (the
 * effects; the music comes after, C17 decision 9). `frames` and `channels`
 * are the OGG's, which the game checks once decoded.
 */
function soundCatalog(facts) {
  const lines = SOUNDS.map((s, i) => "    " + JSON.stringify({
    id: s.id, file: `sounds/${fileOf(s.id)}`, kind: s.kind, volume: s.volume,
    channels: facts[i].channels, frames: facts[i].frames, essential: s.kind !== "music",
  }));
  return `{\n  "version": 1,\n  "sampleRate": ${SAMPLE_RATE},\n  "coinSteps": ${JSON.stringify(COIN_STEPS)},\n  "sounds": [\n${lines.join(",\n")}\n  ]\n}\n`;
}
