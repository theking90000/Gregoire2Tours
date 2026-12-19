// The game's sounds (sounds.mjs): all there, deterministic, the right
// length, never clipped, loops seamless, the committed files and the
// game's catalog (assets/sounds.json) in step.
import { beforeAll, expect, test } from "bun:test";
import { readFileSync, readdirSync, statSync } from "node:fs";
import { join } from "node:path";
import { renderSound } from "../render.mjs";
import { seamJump } from "../seam.mjs";
import { BAR_FRAMES, BEAT_FRAMES, COIN_STEPS, MUSIC_VOLUME, SOUNDS, coinPitch, fileOf } from "../sounds.mjs";
import { PEAK, SAMPLE_RATE, peakOf } from "../synth.mjs";
import { encodeWav } from "../wav.mjs";

// What C17's objective asks to hear.
const REQUIRED = [
  "sfx.lane", "sfx.jump", "sfx.duck", "sfx.coin", "sfx.bump", "sfx.crash", "sfx.powerup", "sfx.powerup-end",
  "sfx.shield-break", "sfx.afterburner", "sfx.jets-arrive", "sfx.jets-leave", "sfx.button", "sfx.count", "sfx.go",
  "loop.engine", "music.race",
  // The user's wishes after listening (C17 decisions 38, 39).
  "sfx.super-jump", "loop.afterburner", "music.menu", "music.jet-chase",
  // The celebrations (C37 decision 5).
  "sfx.tally", "sfx.mission", "sfx.record", "sfx.series", "sfx.reward",
];
const assets = join(import.meta.dir, "../../../assets");
const sounds = new Map();
beforeAll(() => {
  for (const s of SOUNDS) sounds.set(s.id, renderSound(s));
}, 30_000);

test("every sound of the objective is in the list, once, with its usage", () => {
  expect(SOUNDS.map((s) => s.id).sort()).toEqual([...REQUIRED].sort());
  expect(new Set(SOUNDS.map((s) => fileOf(s.id))).size).toBe(SOUNDS.length);
  for (const s of SOUNDS) {
    expect({ id: s.id, ok: /^(sfx|loop|music)\.[a-z-]+$/.test(s.id) }).toEqual({ id: s.id, ok: true });
    expect(s.usage.length).toBeGreaterThan(5);
    expect(s.volume > 0 && s.volume <= 1).toBe(true);
  }
});

test("the same description gives the same bytes", () => {
  for (const s of SOUNDS) {
    if (s.kind === "music") continue; // read from a file
    const again = renderSound(s);
    expect({ id: s.id, same: Bun.hash(encodeWav(again, SAMPLE_RATE)) === Bun.hash(encodeWav(sounds.get(s.id), SAMPLE_RATE)) }).toEqual({ id: s.id, same: true });
  }
});

test("lengths: effects short, the engine loop and the music as declared", () => {
  for (const s of SOUNDS) {
    const seconds = sounds.get(s.id)[0].length / SAMPLE_RATE;
    if (s.kind === "effect") expect({ id: s.id, ok: seconds >= 0.05 && seconds <= 2 }).toEqual({ id: s.id, ok: true });
    if (s.kind === "loop") expect(seconds).toBe(s.seconds);
    if (s.kind === "music") expect({ id: s.id, frames: sounds.get(s.id)[0].length }).toEqual({ id: s.id, frames: s.frames });
  }
});

test("effects and the engine are mono, music is stereo", () => {
  for (const s of SOUNDS) expect({ id: s.id, channels: sounds.get(s.id).length }).toEqual({ id: s.id, channels: s.kind === "music" ? 2 : 1 });
});

test("the music runs on one clock: 144 bpm, whole bars, the chase three times per race", () => {
  expect(BAR_FRAMES).toBe(73_500); // 44 100 × 60 / 144 × 4
  expect(BEAT_FRAMES * 144).toBe(44_100 * 60);
  const frames = (id) => SOUNDS.find((s) => s.id === id).frames;
  expect(frames("music.menu")).toBe(1_323_000);
  expect(frames("music.race")).toBe(1_323_000);
  expect(frames("music.jet-chase")).toBe(441_000);
  expect(frames("music.race") % frames("music.jet-chase")).toBe(0);
  // One music volume (the bus's): the tracks' balance is in their files.
  for (const s of SOUNDS.filter((x) => x.kind === "music")) expect(s.volume).toBe(MUSIC_VOLUME);
});

test("never clipped: every synthesised sound peaks at -1 dBFS, the user's music stays below 0 dBFS", () => {
  for (const s of SOUNDS.filter((x) => x.kind === "music")) expect(peakOf(sounds.get(s.id)) < 1).toBe(true);
  for (const s of SOUNDS.filter((x) => x.kind !== "music")) expect({ id: s.id, peak: Number(peakOf(sounds.get(s.id)).toFixed(5)) }).toEqual({ id: s.id, peak: Number(PEAK.toFixed(5)) });
});

test("effects start and end in silence (no click)", () => {
  for (const s of SOUNDS.filter((x) => x.kind === "effect")) {
    const [c] = sounds.get(s.id);
    expect({ id: s.id, start: Math.abs(c[0]) < 1e-3, end: Math.abs(c.at(-1)) < 1e-3 }).toEqual({ id: s.id, start: true, end: true });
  }
});

test("loops run on without a jump: the last sample leads into the first", () => {
  for (const s of SOUNDS.filter((x) => x.kind !== "effect")) {
    expect({ id: s.id, seamless: seamJump(sounds.get(s.id)) < 1.5 }).toEqual({ id: s.id, seamless: true });
  }
});

test("every pickup repeats the same two notes, even in a long row", () => {
  for (const rank of [0, 1, 7, 40]) expect(coinPitch(rank)).toBe(1);
  expect(sounds.get("sfx.coin")[0].length).toBeLessThan(0.15 * SAMPLE_RATE);
});

test("assets/sounds.json lists every sound, its file, volume and length", () => {
  const catalog = JSON.parse(readFileSync(join(assets, "sounds.json"), "utf8"));
  expect(catalog.version).toBe(1);
  expect(catalog.sampleRate).toBe(SAMPLE_RATE);
  expect(catalog.coinSteps).toEqual(COIN_STEPS);
  expect(catalog.sounds.map((s) => s.id)).toEqual(SOUNDS.map((s) => s.id));
  for (const [i, s] of SOUNDS.entries()) {
    const entry = catalog.sounds[i];
    expect(entry).toEqual({
      id: s.id, file: `sounds/${fileOf(s.id)}`, kind: s.kind, volume: s.volume, channels: s.kind === "music" ? 2 : 1,
      frames: sounds.get(s.id)[0].length, essential: s.kind !== "music",
    });
  }
});

test("assets/sounds holds one OGG per sound, nothing else, under 1 MB in all", () => {
  const dir = join(assets, "sounds");
  expect(readdirSync(dir).sort()).toEqual(SOUNDS.map((s) => fileOf(s.id)).sort());
  const total = SOUNDS.reduce((sum, s) => sum + statSync(join(dir, fileOf(s.id))).size, 0);
  expect(total).toBeLessThan(1024 * 1024);
});
