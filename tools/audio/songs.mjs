/**
 * The two music loops, written for the sequencer (sequencer.mjs): the race,
 * lively, and the menus, calm. Invented tunes. Notation: one line of 16
 * sixteenth-note steps per bar ("A4" note, "-" held, "." silence, "x" hit).
 */
import { arpeggio, repeat } from "./sequencer.mjs";

// --- Instruments (voices of synth.mjs without pitch) -------------------------

const KICK = [
  { wave: "sine", freq: 150, to: 45, glide: 0.12, attack: 0.001, decay: 0.3, gain: 1 },
  { wave: "noise", freq: 3000, attack: 0.001, decay: 0.012, gain: 0.25, filters: [{ type: "low", from: 3000 }] },
];
const SNARE = [
  { wave: "noise", freq: 6000, attack: 0.001, decay: 0.17, gain: 0.8, filters: [{ type: "band", from: 2200, q: 0.7 }] },
  { wave: "triangle", freq: 200, to: 150, attack: 0.001, decay: 0.08, gain: 0.5 },
];
const HAT = { wave: "noise", freq: 9000, attack: 0.001, decay: 0.035, filters: [{ type: "high", from: 7000 }] };
const SOFT_KICK = { wave: "sine", freq: 110, to: 50, glide: 0.1, attack: 0.002, decay: 0.25 };
const SHAKER = { wave: "noise", freq: 9000, attack: 0.01, decay: 0.05, filters: [{ type: "band", from: 6000, q: 1.2 }] };

/** A toy pulse lead: two slightly detuned pulses, a touch of vibrato. */
const LEAD = [
  { wave: "square", duty: 0.5, attack: 0.008, decay: 0.12, octave: -1, vibrato: { depth: 0.15, rate: 5.5, delay: 0.18 }, filters: [{ type: "low", from: 2600, q: 0.9 }] },
  { wave: "square", duty: 0.25, attack: 0.008, decay: 0.12, octave: -1, detune: 9, gain: 0.45, filters: [{ type: "low", from: 3200 }] },
];
const PLUCK = { wave: "square", duty: 0.25, attack: 0.002, decay: 0.11, filters: [{ type: "low", from: 2200, to: 900, sweep: 0.12 }] };
const BASS = [
  { wave: "square", attack: 0.004, decay: 0.09, filters: [{ type: "low", from: 900, to: 400, sweep: 0.12, q: 1.3 }] },
  { wave: "sine", attack: 0.004, decay: 0.1, gain: 0.7 },
];
const BELL = [
  { wave: "sine", attack: 0.004, decay: 1.1 },
  { wave: "sine", octave: 1, attack: 0.002, decay: 0.35, gain: 0.22 },
  { wave: "triangle", octave: 2, attack: 0.002, decay: 0.08, gain: 0.05 },
];
const PAD = [
  { wave: "triangle", attack: 0.6, decay: 1.2, filters: [{ type: "low", from: 1400 }] },
  { wave: "saw", attack: 0.8, decay: 1.2, detune: 7, gain: 0.18, filters: [{ type: "low", from: 900 }], tremolo: { depth: 0.25, rate: 0.75 } },
];
const SOFT_BASS = [
  { wave: "triangle", attack: 0.03, decay: 0.4 },
  { wave: "sine", attack: 0.03, decay: 0.4, gain: 0.8 },
];

// --- Race: 128 bpm, 16 bars = 30 s, A minor ----------------------------------

const RACE_ROOTS = ["A2", "F2", "C3", "G2", "A2", "F2", "G2", "G2", "F2", "G2", "E2", "A2", "F2", "G2", "C3", "E2"];
const RACE_CHORDS = {
  A2: "A4 C5 E5", F2: "F4 A4 C5", C3: "G4 C5 E5", G2: "G4 B4 D5", E2: "G#4 B4 E5",
};
const raceChords = RACE_ROOTS.map((r, bar) => (bar === 10 ? "G4 B4 E5" : RACE_CHORDS[r])); // bar 11: E minor

/** Driving eighths with an octave jump. */
const bassBar = (root) => {
  const up = root.replace(/\d/, (o) => String(Number(o) + 1));
  return `${root} . ${root} . ${up} . ${root} . ${root} . ${root} . ${up} . ${root} .`;
};

const RACE_LEAD = [
  "E5 - . A5 - . C6 - B5 . A5 - E5 - - .",
  "F5 - . A5 - . C6 - . . A5 - G5 - F5 -",
  "E5 - . G5 - . C6 - D6 . C6 - G5 - E5 -",
  "D5 - - - B4 - D5 - G5 - - - . . . .",
  "E5 - . A5 - . C6 - B5 . A5 - E5 - - .",
  "F5 - . A5 - . C6 - . . D6 - C6 - A5 -",
  "B5 - . D6 - . B5 - G5 . A5 - B5 - D6 -",
  "D6 - - - B5 - G5 - A5 - - - . . . .",
  "A5 . A5 . C6 . A5 . G5 - F5 - . . . .",
  "B5 . B5 . D6 . B5 . A5 - G5 - . . . .",
  "G5 . G5 . B5 . G5 . E5 - G5 - B5 - . .",
  "C6 - - - B5 - A5 - E5 - - - . . . .",
  "A5 . A5 . C6 . A5 . G5 - F5 - A5 - C6 -",
  "D6 . D6 . B5 . G5 . D6 - E6 - D6 - B5 -",
  "C6 - - - G5 - E5 - G5 - C6 - E6 - - -",
  "D6 - - - B5 - G#5 - E5 - - - . . . .",
];

const KICKS = "x . . . x . . . x . . . x . . .";
const KICK_FILL = "x . . . x . . . x . . x x . x .";
const SNARES = ". . . . x . . . . . . . x . . .";
const SNARE_FILL = ". . . . x . . . . . v . x v x x";
const HATS = "v . x . v . x . v . x . v . x .";
const eighth = (line, fill) => [...repeat(line, 7), fill];

export const RACE = {
  bpm: 128,
  bars: 16,
  seed: 17,
  tracks: [
    { name: "kick", instrument: KICK, gain: 0.95, bars: [...eighth(KICKS, KICK_FILL), ...eighth(KICKS, KICK_FILL)] },
    { name: "snare", instrument: SNARE, gain: 1.6, pan: -0.1, bars: [...eighth(SNARES, SNARE_FILL), ...eighth(SNARES, SNARE_FILL)] },
    { name: "hats", instrument: HAT, gain: 0.6, pan: 0.3, bars: repeat(HATS, 16) },
    { name: "bass", instrument: BASS, gain: 0.36, legato: 0.6, bars: RACE_ROOTS.map(bassBar) },
    {
      name: "arpeggio", instrument: PLUCK, gain: 0.13, pan: -0.35, legato: 0.3,
      echo: { steps: 3, feedback: 0.3, mix: 0.45, crossed: true },
      bars: arpeggio(raceChords),
    },
    {
      name: "lead", instrument: LEAD, gain: 0.4, pan: 0.1, legato: 0.85,
      echo: { steps: 3, feedback: 0.28, mix: 0.3, crossed: true, lowpass: 2200 },
      bars: RACE_LEAD,
    },
  ],
};

// --- Menus: 90 bpm, 12 bars = 32 s, C major -----------------------------------

const MENU_CHORDS = [
  "C4+E4+G4+B4", "A3+C4+E4+G4", "F3+A3+C4+E4", "G3+B3+D4",
  "C4+E4+G4+B4", "E3+G3+B3+D4", "F3+A3+C4+E4", "G3+B3+D4+F4",
  "A3+C4+E4+G4", "F3+A3+C4+E4", "D3+F3+A3+C4", "G3+B3+D4",
];
const MENU_ROOTS = [["C3", "G2"], ["A2", "E2"], ["F2", "C3"], ["G2", "D3"], ["C3", "G2"], ["E2", "B2"], ["F2", "C3"], ["G2", "D3"], ["A2", "E2"], ["F2", "C3"], ["D3", "A2"], ["G2", "D3"]];
const MENU_TUNE = [
  "E5 - - - G5 - - - B5 - - - . . . .",
  "C6 - - - B5 - A5 - - - - - . . . .",
  "A5 - - - C6 - - - E6 - - - D6 - C6 -",
  "B5 - - - - - - - . . . . D5 - G5 -",
  "E5 - - - G5 - - - C6 - - - B5 - G5 -",
  "B5 - - - - - - - . . . . . . . .",
  "A5 - - - G5 - - - F5 - - - E5 - - -",
  "D5 - - - - - - - . . . . . . . .",
  "C6 - - - E6 - - - D6 - C6 - B5 - A5 -",
  "C6 - - - - - - - A5 - - - G5 - - -",
  "F5 - - - A5 - - - C6 - - - A5 - - -",
  "B5 - - - - - - - D6 - - - . . . .",
];
const held = (token) => `${token} ${repeat("-", 15).join(" ")}`;

export const MENU = {
  bpm: 90,
  bars: 12,
  seed: 29,
  tracks: [
    { name: "pad", instrument: PAD, gain: 0.11, legato: 0.92, bars: MENU_CHORDS.map(held) },
    { name: "bass", instrument: SOFT_BASS, gain: 0.3, legato: 0.8, bars: MENU_ROOTS.map(([a, b]) => `${a} - - - - - - - ${b} - - - - - - -`) },
    { name: "kick", instrument: SOFT_KICK, gain: 0.4, bars: repeat("x . . . . . x . x . . . . . . .", 12) },
    { name: "shaker", instrument: SHAKER, gain: 0.35, pan: 0.35, bars: repeat("v . x . v . x v v . x . v . x .", 12) },
    {
      name: "bell", instrument: BELL, gain: 0.36, pan: -0.1, legato: 0.05,
      echo: { steps: 3, feedback: 0.35, mix: 0.4, crossed: true, lowpass: 2500 },
      bars: MENU_TUNE,
    },
  ],
};
