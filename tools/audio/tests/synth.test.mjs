// The synthesiser and the sequencer's building blocks.
import { expect, test } from "bun:test";
import { STEPS_PER_BAR, arpeggio, parseBar, renderSong, songSeconds } from "../sequencer.mjs";
import { seamJump } from "../seam.mjs";
import { PEAK, SAMPLE_RATE, noteHz, peakOf, random, renderEffect, renderSteadyLoop, wrapTail } from "../synth.mjs";
import { decodeWav, encodeWav } from "../wav.mjs";

test("notes: A4 is 440 Hz, an octave doubles, accidentals move a semitone", () => {
  expect(noteHz("A4")).toBeCloseTo(440, 9);
  expect(noteHz("A5")).toBeCloseTo(880, 9);
  expect(noteHz("C4")).toBeCloseTo(261.6256, 3);
  expect(noteHz("C#4") / noteHz("C4")).toBeCloseTo(2 ** (1 / 12), 9);
  expect(noteHz("Bb3")).toBeCloseTo(noteHz("A#3"), 9);
  expect(() => noteHz("H2")).toThrow();
});

test("the seeded generator repeats itself and nothing else", () => {
  const a = random(42), b = random(42), c = random(43);
  const xs = Array.from({ length: 5 }, a), ys = Array.from({ length: 5 }, b);
  expect(xs).toEqual(ys);
  expect(Array.from({ length: 5 }, c)).not.toEqual(xs);
  expect(xs.every((x) => x >= 0 && x < 1)).toBe(true);
});

test("an effect peaks at -1 dBFS and fades in and out", () => {
  const [s] = renderEffect({ voices: [{ wave: "square", freq: 440, attack: 0, hold: 0.1, decay: 0 }] });
  expect(peakOf([s])).toBeCloseTo(PEAK, 6);
  expect(Math.abs(s[0])).toBeLessThan(1e-3);
  expect(Math.abs(s.at(-1))).toBeLessThan(1e-3);
});

test("a steady loop joins; a pitch that does not fit the loop is refused", () => {
  const voices = [{ wave: "saw", freq: 50, filters: [{ type: "low", from: 600 }] }, { wave: "noise", freq: 2000, gain: 0.5 }];
  const loop = renderSteadyLoop({ seconds: 1, voices });
  expect(loop[0].length).toBe(SAMPLE_RATE);
  expect(seamJump(loop)).toBeLessThan(1.5);
  expect(() => renderSteadyLoop({ seconds: 1, voices: [{ wave: "sine", freq: 50.3 }] })).toThrow(/whole cycles/);
});

test("the seam measure hears a click", () => {
  const c = Float32Array.from({ length: 1000 }, (_, i) => Math.sin((2 * Math.PI * i) / 100)); // 10 whole cycles
  expect(seamJump([c])).toBeLessThan(1.5);
  expect(seamJump([c.slice(0, 975)])).toBeGreaterThan(5); // cut mid-cycle
});

test("folding the tail puts what rings past the end back at the start", () => {
  const [loop] = wrapTail([Float32Array.from([1, 2, 3, 4, 10, 20])], 4);
  expect([...loop]).toEqual([11, 22, 3, 4]);
});

test("bar lines: 16 steps, held notes, silences, chords; errors are readable", () => {
  expect(parseBar("A3 - - . C4 . . . | x . . . v . . .")).toEqual([
    { step: 0, token: "A3", length: 3 },
    { step: 4, token: "C4", length: 1 },
    { step: 8, token: "x", length: 1 },
    { step: 12, token: "v", length: 1 },
  ]);
  expect(() => parseBar("A3 - -")).toThrow(/16 steps/);
  expect(() => parseBar("- . . . . . . . . . . . . . . .")).toThrow(/after nothing/);
  expect(arpeggio(["C4 E4 G4"], "x x . x x . x x x x x x x x x x")[0].split(" ").slice(0, 6)).toEqual(["C4", "E4", ".", "G4", "C4", "."]);
});

test("a song lasts its bars exactly, loops without a jump, renders the same bytes again", () => {
  const song = {
    bpm: 120, bars: 2,
    tracks: [
      { name: "bell", instrument: { wave: "sine", attack: 0.002, decay: 1.5 }, bars: ["C5 . . . . . . . . . . . . . . E5", "G5 . . . . . . . . . . . . . . C6"], echo: { steps: 3, feedback: 0.4, mix: 0.5, crossed: true } },
      { name: "pad", instrument: { wave: "triangle", attack: 0.5, decay: 1 }, pan: 0.5, bars: ["C4+E4+G4 - - - - - - - - - - - - - - -", "G3+B3+D4 - - - - - - - - - - - - - - -"] },
    ],
  };
  expect(songSeconds(song)).toBe(4);
  const out = renderSong(song);
  expect(out.length).toBe(2);
  expect(out[0].length).toBe(4 * SAMPLE_RATE);
  expect(seamJump(out)).toBeLessThan(1.5);
  expect(peakOf(out)).toBeCloseTo(PEAK, 6);
  expect(STEPS_PER_BAR).toBe(16);
  const again = renderSong(song);
  expect(Bun.hash(encodeWav(again, SAMPLE_RATE))).toBe(Bun.hash(encodeWav(out, SAMPLE_RATE)));
});

test("WAV: written and read back to the same 16-bit samples", () => {
  const left = Float32Array.from([0, 0.5, -0.5, 1, -1]), right = Float32Array.from([0.25, 0, 0, 0, 0]);
  const bytes = encodeWav([left, right], SAMPLE_RATE);
  expect(bytes.length).toBe(44 + 5 * 2 * 2);
  const { channels, sampleRate, frames } = decodeWav(bytes);
  expect([sampleRate, frames, channels.length]).toEqual([SAMPLE_RATE, 5, 2]);
  channels[0].forEach((x, i) => expect(x).toBeCloseTo(left[i], 4));
  expect(channels[1][0]).toBeCloseTo(0.25, 4);
});
