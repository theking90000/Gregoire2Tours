// The game's sounds (sounds.mjs): all there, deterministic, the right
// length, never clipped, loops seamless, the committed files in step.
import { beforeAll, expect, test } from "bun:test";
import { readdirSync, statSync } from "node:fs";
import { join } from "node:path";
import { renderSound } from "../render.mjs";
import { seamJump } from "../seam.mjs";
import { songSeconds } from "../sequencer.mjs";
import { COIN_STEPS, SOUNDS, fileOf } from "../sounds.mjs";
import { PEAK, SAMPLE_RATE, peakOf } from "../synth.mjs";
import { encodeWav } from "../wav.mjs";

// What C17's objective asks to hear.
const REQUIRED = [
  "sfx.lane", "sfx.jump", "sfx.duck", "sfx.coin", "sfx.bump", "sfx.crash", "sfx.powerup", "sfx.powerup-end",
  "sfx.shield-break", "sfx.afterburner", "sfx.jets-arrive", "sfx.jets-leave", "sfx.button", "sfx.count", "sfx.go",
  "loop.engine", "music.race", "music.menu",
];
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
    if (s.kind === "music") continue; // a second each: the sequencer's own test covers it
    const again = renderSound(s);
    expect({ id: s.id, same: Bun.hash(encodeWav(again, SAMPLE_RATE)) === Bun.hash(encodeWav(sounds.get(s.id), SAMPLE_RATE)) }).toEqual({ id: s.id, same: true });
  }
});

test("lengths: effects short, the engine loop and the music as declared", () => {
  for (const s of SOUNDS) {
    const seconds = sounds.get(s.id)[0].length / SAMPLE_RATE;
    if (s.kind === "effect") expect({ id: s.id, ok: seconds >= 0.05 && seconds <= 2 }).toEqual({ id: s.id, ok: true });
    if (s.kind === "loop") expect(seconds).toBe(s.seconds);
    if (s.kind === "music") {
      expect(seconds).toBeCloseTo(songSeconds(s.song), 6);
      expect(seconds >= 30 && seconds <= 60).toBe(true);
    }
  }
});

test("effects and the engine are mono, music is stereo", () => {
  for (const s of SOUNDS) expect({ id: s.id, channels: sounds.get(s.id).length }).toEqual({ id: s.id, channels: s.kind === "music" ? 2 : 1 });
});

test("never clipped: every sound peaks at -1 dBFS", () => {
  for (const s of SOUNDS) expect({ id: s.id, peak: Number(peakOf(sounds.get(s.id)).toFixed(5)) }).toEqual({ id: s.id, peak: Number(PEAK.toFixed(5)) });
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

test("coins of a row climb a major scale, then stay at the top", () => {
  expect(COIN_STEPS[0]).toBe(0);
  expect(COIN_STEPS.at(-1)).toBe(12);
  expect(COIN_STEPS.every((x, i) => i === 0 || x > COIN_STEPS[i - 1])).toBe(true);
});

test("assets/sounds holds one OGG per sound, nothing else, under 1 MB in all", () => {
  const dir = join(import.meta.dir, "../../../assets/sounds");
  expect(readdirSync(dir).sort()).toEqual(SOUNDS.map((s) => fileOf(s.id)).sort());
  const total = SOUNDS.reduce((sum, s) => sum + statSync(join(dir, fileOf(s.id))).size, 0);
  expect(total).toBeLessThan(1024 * 1024);
});
