/**
 * A small sfxr-like synthesiser: a sound is a few voices described in data
 * (waveform, pitch that glides, vibrato, envelope, filters), rendered to
 * floating-point samples. Everything is deterministic: the only randomness
 * comes from seeded generators, so the same description always gives the
 * same samples.
 *
 * Voice description (every field but `wave` and `freq` is optional):
 *   wave      "sine" | "square" | "triangle" | "saw" | "noise"
 *   duty      pulse width of "square" (0.5 = square)
 *   freq      start pitch in Hz (for "noise": how fast the noise changes)
 *   to        end pitch in Hz, or `slide` in semitones; reached after `glide` s
 *             (default: the whole voice), exponentially
 *   jumps     [[time s, ratio], …]: the pitch is multiplied at these times
 *   vibrato   { depth (semitones), rate (Hz), delay (s) }
 *   tremolo   { depth (0-1), rate (Hz) }
 *   attack, hold, decay   envelope in seconds (linear rise, flat, curved fall)
 *   punch     extra level at the start of the hold, fading over it (0-1)
 *   filters   [{ type: "low" | "high" | "band", from (Hz), to (Hz), q }, …]
 *   gain      level of the voice; delay: start time in the sound (s)
 *   detune    cents (layers of an instrument)
 */

export const SAMPLE_RATE = 44100;
/** Peak level of every finished sound: -1 dBFS, never clipped. */
export const PEAK = 10 ** (-1 / 20);

/** A small seeded generator in [0, 1) (mulberry32): same seed, same numbers. */
export function random(seed) {
  let s = seed >>> 0;
  return () => {
    s = (s + 0x6d2b79f5) >>> 0;
    let t = s;
    t = Math.imul(t ^ (t >>> 15), t | 1);
    t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

/** A hash of an integer to [-1, 1): periodic noise for loops. */
function hashNoise(seed, n) {
  let h = Math.imul((n >>> 0) ^ Math.imul(seed, 0x9e3779b1), 0x85ebca6b);
  h ^= h >>> 13;
  h = Math.imul(h, 0xc2b2ae35);
  h ^= h >>> 16;
  return ((h >>> 0) / 4294967296) * 2 - 1;
}

/** Note name ("A4", "C#3", "Bb2") to Hz, A4 = 440. */
export function noteHz(name) {
  const m = /^([A-G])([#b]?)(-?\d)$/.exec(name);
  if (!m) throw new Error(`bad note: ${name}`);
  const base = { C: -9, D: -7, E: -5, F: -4, G: -2, A: 0, B: 2 }[m[1]];
  const accidental = m[2] === "#" ? 1 : m[2] === "b" ? -1 : 0;
  return 440 * 2 ** ((base + accidental + (Number(m[3]) - 4) * 12) / 12);
}

/** Correction of a naive step at phase t (polyBLEP): fewer aliasing whistles. */
function blep(t, dt) {
  if (t < dt) {
    const x = t / dt;
    return x + x - x * x - 1;
  }
  if (t > 1 - dt) {
    const x = (t - 1) / dt;
    return x * x + x + x + 1;
  }
  return 0;
}

/** A state-variable filter (topology-preserving: stable while it sweeps). */
export function svf() {
  let ic1 = 0, ic2 = 0;
  let lastCutoff = NaN, lastQ = NaN, k = 0, a1 = 0, a2 = 0, a3 = 0;
  return (x, type, cutoff, q) => {
    if (cutoff !== lastCutoff || q !== lastQ) {
      const g = Math.tan((Math.PI * Math.min(cutoff, SAMPLE_RATE * 0.45)) / SAMPLE_RATE);
      k = 1 / q;
      a1 = 1 / (1 + g * (g + k));
      a2 = g * a1;
      a3 = g * a2;
      lastCutoff = cutoff;
      lastQ = q;
    }
    const v3 = x - ic2;
    const v1 = a1 * ic1 + a2 * v3;
    const v2 = ic2 + a2 * ic1 + a3 * v3;
    ic1 = 2 * v1 - ic1;
    ic2 = 2 * v2 - ic2;
    return type === "low" ? v2 : type === "band" ? v1 : x - k * v1 - v2;
  };
}

/** The voice's length in seconds (envelope only, without its delay). */
export const voiceLength = (v) => (v.attack ?? 0.005) + (v.hold ?? 0) + (v.decay ?? 0.2);

/**
 * Renders one voice into `out` (mono) or `[left, right]` at `offset` samples,
 * scaled by `level`. `seed` drives its noise; `noisePeriod` (in noise steps)
 * makes the noise repeat, for loops.
 */
export function renderVoice(v, out, { offset = 0, level = 1, seed = 1, noisePeriod = 0, length } = {}) {
  const sr = SAMPLE_RATE;
  const attack = v.attack ?? 0.005, hold = v.hold ?? 0, decay = v.decay ?? 0.2;
  const total = length ?? Math.round((attack + hold + decay) * sr);
  const start = offset + Math.round((v.delay ?? 0) * sr);
  const channels = Array.isArray(out) ? out : [out];
  const pan = v.pan ?? 0; // constant power, -1 left … 1 right
  const gains = channels.length === 2
    ? [Math.cos(((pan + 1) * Math.PI) / 4), Math.sin(((pan + 1) * Math.PI) / 4)]
    : [1];
  const freq = v.freq * 2 ** ((v.detune ?? 0) / 1200);
  const to = v.to !== undefined ? v.to * 2 ** ((v.detune ?? 0) / 1200) : freq * 2 ** ((v.slide ?? 0) / 12);
  const glide = v.glide ?? attack + hold + decay;
  const jumps = v.jumps ?? [];
  const filters = (v.filters ?? []).map((f) => ({ ...f, run: svf(), q: f.q ?? 0.707 }));
  const rng = random(seed);
  const gain = (v.gain ?? 1) * level;
  const duty = v.duty ?? 0.5;
  let phase = 0, cycles = 0, noise = 0, noiseStep = -1;

  for (let i = 0; i < total; i++) {
    const at = start + i;
    if (at >= channels[0].length) break;
    const t = i / sr;
    // Pitch: exponential glide, jumps, vibrato.
    let f = t < glide ? freq * (to / freq) ** (t / glide) : to;
    for (const [when, ratio] of jumps) if (t >= when) f *= ratio;
    if (v.vibrato && t >= (v.vibrato.delay ?? 0)) f *= 2 ** ((v.vibrato.depth * Math.sin(2 * Math.PI * v.vibrato.rate * t)) / 12);
    const dt = f / sr;

    let s;
    switch (v.wave) {
      case "sine": s = Math.sin(2 * Math.PI * phase); break;
      case "triangle": s = 1 - 4 * Math.abs(phase - 0.5); break;
      case "saw": s = 2 * phase - 1 - blep(phase, dt); break;
      case "square": {
        const p2 = (phase + 1 - duty) % 1;
        s = (phase < duty ? 1 : -1) + blep(phase, dt) - blep(p2, dt);
        break;
      }
      case "noise": {
        // Sample-and-hold noise, 16 values per cycle: its pitch colours it.
        const step = Math.floor((cycles + phase) * 16);
        if (step !== noiseStep) {
          noiseStep = step;
          noise = noisePeriod ? hashNoise(seed, step % noisePeriod) : rng() * 2 - 1;
        }
        s = noise;
        break;
      }
      default: throw new Error(`unknown wave: ${v.wave}`);
    }
    phase += dt;
    if (phase >= 1) {
      cycles += Math.floor(phase);
      phase -= Math.floor(phase);
    }

    for (const flt of filters) {
      const u = Math.min(t / (flt.sweep ?? glide), 1);
      const cutoff = flt.to === undefined ? flt.from : flt.from * (flt.to / flt.from) ** u;
      s = flt.run(s, flt.type, cutoff, flt.q);
    }

    // Envelope.
    let e;
    if (length !== undefined) e = 1;
    else if (t < attack) e = t / attack;
    else if (t < attack + hold) e = 1 + (v.punch ?? 0) * (1 - (t - attack) / hold);
    else e = (1 - Math.min((t - attack - hold) / decay, 1)) ** 2;
    if (v.tremolo) e *= 1 - v.tremolo.depth * (0.5 - 0.5 * Math.cos(2 * Math.PI * v.tremolo.rate * t));

    const y = s * e * gain;
    for (let c = 0; c < channels.length; c++) channels[c][at] += y * gains[c];
  }
}

/** Largest absolute sample over every channel. */
export const peakOf = (channels) => channels.reduce((m, c) => c.reduce((a, x) => Math.max(a, Math.abs(x)), m), 0);

/** Scales every channel so the loudest sample is `peak` (-1 dBFS). */
export function normalize(channels, peak = PEAK) {
  const top = peakOf(channels);
  if (top === 0) throw new Error("silent sound");
  for (const c of channels) for (let i = 0; i < c.length; i++) c[i] *= peak / top;
  return channels;
}

/** Micro-fades at both ends (ms): no click when a sound starts or stops. */
export function fadeEnds(channels, inMs = 2, outMs = 8) {
  for (const c of channels) {
    const fi = Math.round((inMs / 1000) * SAMPLE_RATE), fo = Math.round((outMs / 1000) * SAMPLE_RATE);
    for (let i = 0; i < fi && i < c.length; i++) c[i] *= i / fi;
    for (let i = 0; i < fo && i < c.length; i++) c[c.length - 1 - i] *= i / fo;
  }
  return channels;
}

/**
 * A one-shot effect: its voices mixed (mono), seeded, faded at the ends,
 * normalised to -1 dBFS. Its length is that of its longest voice.
 */
export function renderEffect({ voices, seed = 1 }) {
  const seconds = Math.max(...voices.map((v) => (v.delay ?? 0) + voiceLength(v)));
  const out = new Float32Array(Math.ceil(seconds * SAMPLE_RATE));
  voices.forEach((v, i) => renderVoice(v, out, { seed: seed * 7919 + i }));
  return normalize(fadeEnds([out]));
}

/**
 * A seamless loop of `seconds` from steady voices (no envelope): every pitch
 * must make a whole number of cycles in the loop and the noise repeats with it,
 * so the signal is periodic. Rendered over two loops, the second is kept: the
 * filters have settled and its end runs on into its start.
 */
export function renderSteadyLoop({ seconds, voices, seed = 1 }) {
  const n = Math.round(seconds * SAMPLE_RATE);
  const out = new Float32Array(2 * n);
  voices.forEach((v, i) => {
    const cycles = v.freq * seconds;
    if (Math.abs(cycles - Math.round(cycles)) > 1e-9 || v.to !== undefined || v.slide || v.vibrato)
      throw new Error(`loop voice ${i}: ${v.freq} Hz must make whole cycles in ${seconds} s, without glide or vibrato`);
    if (v.tremolo && Math.abs(v.tremolo.rate * seconds - Math.round(v.tremolo.rate * seconds)) > 1e-9)
      throw new Error(`loop voice ${i}: tremolo must make whole cycles in ${seconds} s`);
    renderVoice(v, out, { seed: seed * 7919 + i, noisePeriod: Math.round(cycles) * 16, length: 2 * n });
  });
  return normalize([out.slice(n)]);
}

/**
 * Folds what rings past the end of a loop back onto its start (each channel
 * holds `n` samples plus a tail): the loop then runs on seamlessly.
 */
export function wrapTail(channels, n) {
  return channels.map((c) => {
    const loop = c.slice(0, n);
    for (let i = n; i < c.length; i++) loop[i % n] += c[i];
    return loop;
  });
}

/**
 * A feedback echo on a loop, computed around the circle: run over the loop a
 * few times so the echoes of its end reach its start, keep the last run.
 * `crossed` sends each echo to the other channel (ping-pong).
 */
export function loopEcho(channels, { seconds, feedback, mix, crossed = false, lowpass = 3000 }) {
  const n = channels[0].length;
  const d = Math.round(seconds * SAMPLE_RATE);
  const lines = channels.map(() => new Float32Array(d));
  const filters = channels.map(() => svf());
  const wet = channels.map(() => new Float32Array(n));
  const passes = Math.ceil(Math.log(1e-4) / Math.log(feedback) * d / n) + 1;
  let w = 0;
  for (let pass = 0; pass < passes; pass++) {
    for (let i = 0; i < n; i++) {
      const echoes = lines.map((l) => l[w]);
      channels.forEach((c, k) => {
        const back = echoes[crossed && channels.length === 2 ? 1 - k : k];
        lines[k][w] = filters[k](c[i] + back * feedback, "low", lowpass, 0.707);
        wet[k][i] = echoes[k];
      });
      w = (w + 1) % d;
    }
  }
  return channels.map((c, k) => c.map((x, i) => x + wet[k][i] * mix));
}
