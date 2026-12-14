/**
 * A small step sequencer for the music loops. A song is a tempo, a number of
 * bars and tracks; a track is an instrument (one or more voices of
 * synth.mjs, without pitch), a place in the stereo field and one line of
 * steps per bar.
 *
 * A bar line holds 16 tokens (sixteenth notes), separated by spaces:
 *   "A3"  a note (pitched tracks)      "x"  a hit (drums), "v" a soft one
 *   "C4+E4+G4"  a chord
 *   "."   silence                       "-"  the previous note goes on
 * Tokens may be grouped with "|" for readability; it is ignored.
 *
 * The loop is seamless: what rings past the last bar (decays, echoes) is
 * folded back onto the first.
 */
import { SAMPLE_RATE, noteHz, normalize, renderVoice, voiceLength, wrapTail, loopEcho } from "./synth.mjs";

export const STEPS_PER_BAR = 16;
const TAIL_SECONDS = 6;

/** Steps of one bar line: [{ step, token, length (in steps) }]. */
export function parseBar(line) {
  const tokens = line.split(/\s+/).filter((t) => t && t !== "|");
  if (tokens.length !== STEPS_PER_BAR) throw new Error(`a bar needs ${STEPS_PER_BAR} steps, got ${tokens.length}: "${line}"`);
  const events = [];
  tokens.forEach((token, step) => {
    if (token === ".") return;
    if (token === "-") {
      if (!events.length || events.at(-1).step + events.at(-1).length !== step) throw new Error(`"-" after nothing: "${line}"`);
      events.at(-1).length++;
      return;
    }
    events.push({ step, token, length: 1 });
  });
  return events;
}

/** Seconds of one song loop. */
export const songSeconds = (song) => (song.bars * 4 * 60) / song.bpm;

/**
 * Renders a song to two channels of exactly `songSeconds` (a seamless loop),
 * normalised to -1 dBFS unless `raw` (to compare the tracks' levels).
 */
export function renderSong(song, { raw = false } = {}) {
  const n = Math.round(songSeconds(song) * SAMPLE_RATE);
  const stepSeconds = 60 / song.bpm / 4;
  let master = [new Float32Array(n), new Float32Array(n)];
  song.tracks.forEach((track, trackIndex) => {
    if (track.bars.length !== song.bars) throw new Error(`${track.name}: ${track.bars.length} bars, the song has ${song.bars}`);
    const layers = Array.isArray(track.instrument) ? track.instrument : [track.instrument];
    let buffer = [new Float32Array(n + TAIL_SECONDS * SAMPLE_RATE), new Float32Array(n + TAIL_SECONDS * SAMPLE_RATE)];
    let hits = 0;
    track.bars.forEach((line, bar) => {
      for (const { step, token, length } of parseBar(line)) {
        const offset = Math.round((bar * STEPS_PER_BAR + step) * stepSeconds * SAMPLE_RATE);
        const drum = token === "x" || token === "v";
        const level = token === "v" ? 0.5 : 1;
        const pitches = drum ? [null] : token.split("+").map(noteHz);
        for (const pitch of pitches) for (const layer of layers) {
          // A note holds for its steps, minus its attack; drums keep their own envelope.
          const hold = drum ? layer.hold ?? 0 : Math.max(0, length * stepSeconds * (track.legato ?? 0.85) - (layer.attack ?? 0.005));
          const freq = drum ? layer.freq : pitch * 2 ** (layer.octave ?? 0);
          // Pitched layers glide with `slide` (semitones); drums with `to` (Hz).
          const voice = { ...layer, freq, to: drum ? layer.to : undefined, hold, pan: track.pan ?? 0 };
          if (voiceLength(voice) > TAIL_SECONDS) throw new Error(`${track.name}: a note longer than the tail`);
          renderVoice(voice, buffer, { offset, level: (track.gain ?? 1) * level, seed: (song.seed ?? 1) * 1009 + trackIndex * 7919 + hits++ });
        }
      }
    });
    buffer = wrapTail(buffer, n);
    if (track.echo) buffer = loopEcho(buffer, { ...track.echo, seconds: track.echo.steps * stepSeconds });
    for (let c = 0; c < 2; c++) for (let i = 0; i < n; i++) master[c][i] += buffer[c][i];
  });
  return raw ? master : normalize(master);
}

/**
 * Bar lines of an arpeggio: the chord's notes (names) cycled up, one per
 * step, `pattern` choosing which step plays ("x") or rests (".").
 */
export function arpeggio(chords, pattern = "x x x x x x x x x x x x x x x x") {
  const marks = pattern.split(/\s+/);
  return chords.map((chord) => {
    const notes = chord.split(/\s+/);
    let k = 0;
    return marks.map((m) => (m === "x" ? notes[k++ % notes.length] : m)).join(" ");
  });
}

/** One bar line repeated `count` times. */
export const repeat = (line, count) => Array.from({ length: count }, () => line);
