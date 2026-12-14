/**
 * Every sound of the game, described in data: its identifier, its file in
 * assets/sounds/, what it is for (in French, shown by the gallery), its kind
 * and how it is made. `just sounds` renders them all (build-sounds.mjs).
 *
 * - "effect": one shot, mono, from voices of synth.mjs;
 * - "loop": a seamless mono loop (the engine), from steady voices;
 * - "music": a stereo loop supplied by the user (C17 decision 15): a 16-bit
 *   44.1 kHz WAV of assets-src/audio/ (`source`), encoded as it is, its
 *   level kept (never normalised: Jet-Chase is quieter on purpose), its
 *   length exactly `frames` (C17 decision 16: 144 bpm, a bar is 73 500
 *   frames; the game reads every track on one clock, modulo its length).
 *
 * `volume` is the suggested playback level in the game (every synthesised
 * file peaks at -1 dBFS: the mixer balances them). The three music tracks
 * share one volume: the music bus's, applied once (their mix is in their
 * files and in the music law of C17 T5).
 */

const noteSemitone = 2 ** (1 / 12);
const DOWN_STEPS = [[0.09, noteSemitone ** -3], [0.18, noteSemitone ** -4]]; // G, E, C

/** A breath of filtered noise (lane change, duck…). */
const whoosh = ({ from, to, attack = 0.07, decay = 0.2, gain = 1, delay = 0, q = 1.1 }) => ({
  wave: "noise", freq: 9000, attack, decay, gain, delay,
  filters: [{ type: "band", from, to, q }],
});

/** The music's clock (C17 decision 16): 144 bpm in 4/4 at 44.1 kHz, a beat is 18 375 frames. */
export const BEAT_FRAMES = 18_375;
export const BAR_FRAMES = 4 * BEAT_FRAMES;
/**
 * The music bus's level, the same for every track: 0.8 (-1.9 dB; 0.5 until
 * the user found the music too quiet, 2026-12-14). Measured at that gain
 * (C17 decision 36): the race about -13 dBFS of stereo power (the menus'
 * -15.7), its peaks at -2.8 dBFS, under the limiter's -1 dBFS; the
 * effects' loudest 400 ms around -13.5 (coin, jump), the lane's -20.5.
 * `--music=` / `?music=` try another without a rebuild.
 */
export const MUSIC_VOLUME = 0.8;
/** Where the user's music sources live (C17 decision 15), in the repository. */
export const MUSIC_SOURCES = "assets-src/audio";

export const SOUNDS = [
  {
    id: "sfx.lane", usage: "Changement de couloir : un souffle", kind: "effect", volume: 0.55,
    voices: [whoosh({ from: 500, to: 2400, attack: 0.08, decay: 0.2 }), whoosh({ from: 1200, to: 3800, attack: 0.05, decay: 0.12, gain: 0.35, delay: 0.04, q: 2 })],
  },
  {
    id: "sfx.jump", usage: "Saut : un « boing » qui monte", kind: "effect", volume: 0.6,
    voices: [
      { wave: "square", duty: 0.3, freq: 260, to: 700, glide: 0.16, attack: 0.004, hold: 0.04, decay: 0.16, filters: [{ type: "low", from: 3200 }] },
      { wave: "triangle", freq: 130, to: 350, glide: 0.16, attack: 0.004, hold: 0.04, decay: 0.16, gain: 0.6 },
      whoosh({ from: 800, to: 3000, attack: 0.03, decay: 0.16, gain: 0.35 }),
    ],
  },
  {
    id: "sfx.duck", usage: "Baissé : une glissade qui descend", kind: "effect", volume: 0.55,
    voices: [
      { wave: "square", duty: 0.3, freq: 560, to: 200, glide: 0.18, attack: 0.004, hold: 0.03, decay: 0.16, filters: [{ type: "low", from: 2400, to: 900 }] },
      whoosh({ from: 2600, to: 500, attack: 0.03, decay: 0.2, gain: 0.5 }),
    ],
  },
  {
    // One file, transposed by the game: each coin of a row one step higher (C17 decision 7).
    id: "sfx.coin", usage: "Pièce prise : un tintement (le jeu le monte d'une note à chaque pièce d'une file)", kind: "effect", volume: 0.5,
    voices: [
      { wave: "square", duty: 0.5, freq: 988, jumps: [[0.055, 4 / 3]], attack: 0.002, hold: 0.05, decay: 0.26, filters: [{ type: "low", from: 5000 }] },
      { wave: "sine", freq: 1976, jumps: [[0.055, 4 / 3]], attack: 0.002, hold: 0.04, decay: 0.3, gain: 0.35 },
    ],
  },
  {
    id: "sfx.bump", usage: "Heurt d'un obstacle (sans crash) : un « bonk » sourd", kind: "effect", volume: 0.75,
    voices: [
      { wave: "sine", freq: 180, to: 55, glide: 0.14, attack: 0.002, hold: 0.02, decay: 0.2 },
      { wave: "square", duty: 0.4, freq: 240, to: 90, glide: 0.1, attack: 0.002, decay: 0.12, gain: 0.45, filters: [{ type: "low", from: 1500 }] },
      { wave: "noise", freq: 3000, attack: 0.001, decay: 0.08, gain: 0.5, filters: [{ type: "low", from: 2500, to: 400 }] },
    ],
  },
  {
    id: "sfx.crash", usage: "Crash : l'explosion de l'avion", kind: "effect", volume: 0.9, seed: 3,
    voices: [
      { wave: "noise", freq: 1600, to: 260, glide: 1.0, attack: 0.003, hold: 0.12, punch: 0.6, decay: 1.25, filters: [{ type: "low", from: 5000, to: 500, sweep: 1.0 }] },
      { wave: "sine", freq: 95, to: 32, glide: 0.5, attack: 0.002, hold: 0.06, decay: 0.7, gain: 0.9 },
      { wave: "noise", freq: 5000, delay: 0.14, attack: 0.01, decay: 0.5, gain: 0.35, filters: [{ type: "band", from: 2500, to: 1200, q: 0.8 }] },
      { wave: "noise", freq: 700, delay: 0.32, attack: 0.02, decay: 0.9, gain: 0.4, filters: [{ type: "low", from: 900, to: 250 }] },
    ],
  },
  {
    id: "sfx.powerup", usage: "Bonus pris : un arpège qui monte", kind: "effect", volume: 0.6,
    voices: [
      { wave: "square", duty: 0.25, freq: 523, jumps: [[0.05, 5 / 4], [0.1, 6 / 5], [0.15, 4 / 3]], attack: 0.003, hold: 0.2, decay: 0.25, vibrato: { depth: 0.2, rate: 9, delay: 0.2 }, filters: [{ type: "low", from: 4000 }] },
      { wave: "triangle", freq: 261.6, jumps: [[0.05, 5 / 4], [0.1, 6 / 5], [0.15, 4 / 3]], attack: 0.003, hold: 0.2, decay: 0.25, gain: 0.6 },
      { wave: "sine", freq: 2093, delay: 0.15, attack: 0.002, decay: 0.3, gain: 0.25 },
    ],
  },
  {
    id: "sfx.powerup-end", usage: "Fin d'un bonus : trois notes qui redescendent", kind: "effect", volume: 0.5,
    voices: [
      { wave: "triangle", freq: 784, jumps: DOWN_STEPS, attack: 0.004, hold: 0.2, decay: 0.2, filters: [{ type: "low", from: 3000 }] },
      { wave: "square", duty: 0.2, freq: 392, jumps: DOWN_STEPS, attack: 0.004, hold: 0.2, decay: 0.2, gain: 0.25, filters: [{ type: "low", from: 1800 }] },
    ],
  },
  {
    id: "sfx.shield-break", usage: "Bouclier cassé : un éclat de verre", kind: "effect", volume: 0.7, seed: 5,
    voices: [
      { wave: "noise", freq: 9000, attack: 0.001, hold: 0.02, decay: 0.35, gain: 0.7, filters: [{ type: "high", from: 2600 }] },
      { wave: "square", duty: 0.5, freq: 1100, to: 220, glide: 0.3, attack: 0.002, decay: 0.3, gain: 0.35, filters: [{ type: "low", from: 3000 }] },
      ...[2637, 3520, 3136, 4186, 2794].map((f, i) => ({ wave: "sine", freq: f, delay: 0.015 * i + 0.01 * (i % 2), attack: 0.001, decay: 0.12 + 0.03 * i, gain: 0.25 })),
    ],
  },
  {
    id: "sfx.afterburner", usage: "Postcombustion lancée : un grondement qui s'emballe", kind: "effect", volume: 0.75,
    voices: [
      { wave: "noise", freq: 9000, attack: 0.18, hold: 0.25, decay: 0.55, filters: [{ type: "low", from: 300, to: 4000, sweep: 0.45, q: 1.4 }] },
      { wave: "saw", freq: 70, to: 170, glide: 0.45, attack: 0.1, hold: 0.25, decay: 0.5, gain: 0.5, filters: [{ type: "low", from: 400, to: 1500, sweep: 0.45 }] },
      { wave: "square", duty: 0.5, freq: 392, jumps: [[0.07, 4 / 3]], attack: 0.003, hold: 0.08, decay: 0.12, gain: 0.25, filters: [{ type: "low", from: 3000 }] },
    ],
  },
  {
    id: "sfx.jets-arrive", usage: "Les jets arrivent : deux passages qui montent en sifflant", kind: "effect", volume: 0.65, seed: 7,
    voices: [0, 0.22].flatMap((delay, i) => [
      { wave: "noise", freq: 9000, delay, attack: 0.45, decay: 0.45, gain: 0.7, filters: [{ type: "band", from: 700, to: 2600, sweep: 0.6, q: 1.3 }] },
      { wave: "saw", freq: i ? 620 : 560, to: i ? 470 : 420, glide: 0.9, delay, attack: 0.45, decay: 0.45, gain: 0.18, filters: [{ type: "low", from: 2500 }] },
    ]),
  },
  {
    id: "sfx.jets-leave", usage: "Les jets décrochent : deux passages qui s'éloignent", kind: "effect", volume: 0.6, seed: 11,
    voices: [0, 0.18].flatMap((delay, i) => [
      { wave: "noise", freq: 9000, delay, attack: 0.05, decay: 0.9, gain: 0.7, filters: [{ type: "band", from: 2400, to: 500, sweep: 0.9, q: 1.3 }] },
      { wave: "saw", freq: i ? 470 : 420, to: i ? 300 : 260, glide: 0.9, delay, attack: 0.05, decay: 0.9, gain: 0.18, filters: [{ type: "low", from: 2000, to: 700 }] },
    ]),
  },
  {
    id: "sfx.button", usage: "Bouton de l'interface touché : un petit « pop »", kind: "effect", volume: 0.45,
    voices: [
      { wave: "sine", freq: 620, to: 1100, glide: 0.04, attack: 0.002, decay: 0.07 },
      { wave: "triangle", freq: 1240, to: 2200, glide: 0.04, attack: 0.001, decay: 0.03, gain: 0.3 },
    ],
  },
  {
    id: "sfx.count", usage: "Compte à rebours : le bip de 3, 2 et 1", kind: "effect", volume: 0.5,
    voices: [
      { wave: "square", duty: 0.5, freq: 880, attack: 0.003, hold: 0.07, decay: 0.12, filters: [{ type: "low", from: 3500 }] },
      { wave: "sine", freq: 1760, attack: 0.003, hold: 0.05, decay: 0.12, gain: 0.3 },
    ],
  },
  {
    id: "sfx.go", usage: "Compte à rebours : « Go ! », un accord plus haut", kind: "effect", volume: 0.55,
    voices: [1047, 1319, 1568].map((freq, i) => ({
      wave: "square", duty: 0.5, freq, attack: 0.003, hold: 0.16, decay: 0.32, gain: i ? 0.6 : 1,
      vibrato: { depth: 0.12, rate: 7, delay: 0.12 }, filters: [{ type: "low", from: 4000 }],
    })).concat([{ wave: "sine", freq: 2093, attack: 0.003, hold: 0.1, decay: 0.35, gain: 0.3 }]),
  },
  {
    // The game plays it faster or slower with the plane's speed (pitch 1 = cruise).
    id: "loop.engine", usage: "Moteur de l'avion, en boucle (le jeu change sa hauteur selon la vitesse)", kind: "loop", volume: 0.35,
    seconds: 2, seed: 13,
    voices: [
      { wave: "saw", freq: 55, gain: 0.55, filters: [{ type: "low", from: 420, q: 1.1 }], tremolo: { depth: 0.18, rate: 2.5 } },
      { wave: "square", duty: 0.3, freq: 110.5, gain: 0.18, filters: [{ type: "low", from: 700 }] },
      { wave: "sine", freq: 55, gain: 0.35 },
      { wave: "noise", freq: 4000, gain: 0.45, filters: [{ type: "band", from: 1100, q: 0.6 }], tremolo: { depth: 0.25, rate: 8 } },
      { wave: "noise", freq: 400, gain: 0.5, filters: [{ type: "low", from: 280 }] },
    ],
  },
  {
    id: "music.menu", usage: "Musique des menus (en boucle ; 18 mesures à 144 bpm)", kind: "music", volume: MUSIC_VOLUME,
    source: "Menu.wav", frames: 18 * BAR_FRAMES,
  },
  {
    id: "music.race", usage: "Musique de la partie, « Backbeat » (en boucle ; 18 mesures à 144 bpm)", kind: "music", volume: MUSIC_VOLUME,
    source: "Backbeat.wav", frames: 18 * BAR_FRAMES,
  },
  {
    id: "music.jet-chase", usage: "Couche de poursuite, jouée par-dessus la partie quand les jets sont là (6 mesures, trois tours par tour de la partie)",
    kind: "music", volume: MUSIC_VOLUME, source: "Jet-Chase.wav", frames: 6 * BAR_FRAMES,
  },
];

/** The file of a sound in assets/sounds/: "sfx.jets-arrive" → "sfx-jets-arrive.ogg". */
export const fileOf = (id) => `${id.replace(".", "-")}.ogg`;

/** Semitones between two coins of a row (C17 decision 7): a major scale, then it stays at the top. */
export const COIN_STEPS = [0, 2, 4, 5, 7, 9, 11, 12];
export const coinPitch = (index) => noteSemitone ** COIN_STEPS[Math.min(index, COIN_STEPS.length - 1)];
