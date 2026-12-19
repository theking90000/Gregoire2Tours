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

import { random } from "./synth.mjs";

const noteSemitone = 2 ** (1 / 12);

/**
 * The reward's rain of coins (C37): `count` pings of the coin's metal (two
 * bright partials), falling over `seconds`, closer together at first,
 * scattered in pitch and level by a seeded draw (same sound every time).
 */
function coinRain({ count, seconds, seed }) {
  const draw = random(seed);
  const notes = [2093, 2349, 2637, 3136, 3520];
  return Array.from({ length: count }, (_, i) => {
    const delay = seconds * (i / count) ** 1.35 + 0.012 * draw();
    const freq = notes[Math.floor(draw() * notes.length)] * 2 ** ((draw() - 0.5) * 0.3 / 12);
    const gain = (0.55 + 0.45 * draw()) * (1 - 0.5 * (i / count));
    return [
      { wave: "sine", freq, delay, attack: 0.002, hold: 0.012, decay: 0.09 + 0.06 * draw(), gain },
      { wave: "sine", freq: freq * 2.76, delay, attack: 0.001, decay: 0.035, gain: gain * 0.18 },
    ];
  }).flat();
}

/** A breath of filtered noise (lane change, duck…). */
const whoosh = ({ from, to, attack = 0.07, decay = 0.2, gain = 1, delay = 0, q = 1.1 }) => ({
  wave: "noise", freq: 9000, attack, decay, gain, delay,
  filters: [{ type: "band", from, to, q }],
});

/** The music's clock (C17 decision 16): 144 bpm in 4/4 at 44.1 kHz, a beat is 18 375 frames. */
export const BEAT_FRAMES = 18_375;
export const BAR_FRAMES = 4 * BEAT_FRAMES;
/**
 * The music bus's level, the same for every track: 0.65 (-3.7 dB). 0.5 until
 * the user found the music too quiet, then 0.8, a little too loud for the user
 * (2026-12-14). Measured at 0.8
 * (C17 decision 36): the race about -13 dBFS of stereo power (the menus'
 * -15.7), its peaks at -2.8 dBFS, under the limiter's -1 dBFS.
 * `--music=` / `?music=` try another without a rebuild.
 */
export const MUSIC_VOLUME = 0.65;
/** Where the user's music sources live (C17 decision 15), in the repository. */
export const MUSIC_SOURCES = "assets-src/audio";

export const SOUNDS = [
  {
    id: "sfx.lane", usage: "Changement de couloir : un souffle", kind: "effect", volume: 0.55,
    voices: [
      whoosh({ from: 650, to: 2700, attack: 0.024, decay: 0.105, q: 1.5 }),
      { wave: "sine", freq: 380, to: 135, glide: 0.065, attack: 0.008, decay: 0.085, gain: 0.22 },
    ],
  },
  {
    id: "sfx.jump", usage: "Saut : une impulsion puis un souffle ascendant", kind: "effect", volume: 0.6,
    voices: [
      { wave: "sine", freq: 145, to: 470, glide: 0.105, attack: 0.005, hold: 0.025, decay: 0.13 },
      { wave: "triangle", freq: 290, to: 940, glide: 0.105, attack: 0.008, decay: 0.1, gain: 0.32 },
      whoosh({ from: 480, to: 3200, attack: 0.042, decay: 0.15, gain: 1.4 }),
    ],
  },
  {
    // Played instead of sfx.jump while the super-jump acts (C17 decision 38).
    id: "sfx.super-jump", usage: "Super saut : un ressort qui rebondit, puis l'envolée", kind: "effect", volume: 0.62, seed: 19,
    voices: [
      // The spring: a low twang that wobbles fast, then the bounce up.
      { wave: "sine", freq: 118, to: 92, attack: 0.003, hold: 0.02, decay: 0.2, gain: 0.55, vibrato: { depth: 3, rate: 26 } },
      { wave: "sine", freq: 175, to: 760, glide: 0.3, attack: 0.004, hold: 0.07, decay: 0.36, vibrato: { depth: 1.4, rate: 21 } },
      { wave: "triangle", freq: 350, to: 1520, glide: 0.3, attack: 0.006, hold: 0.04, decay: 0.3, gain: 0.3, vibrato: { depth: 1.4, rate: 21 } },
      whoosh({ from: 420, to: 4800, attack: 0.09, decay: 0.38, gain: 1.3 }),
      // A sparkle at the top.
      { wave: "sine", freq: 2093, delay: 0.2, attack: 0.003, decay: 0.2, gain: 0.18 },
      { wave: "sine", freq: 2637, delay: 0.26, attack: 0.003, decay: 0.24, gain: 0.15 },
    ],
  },
  {
    id: "sfx.duck", usage: "Baissé : une glissade qui descend", kind: "effect", volume: 0.55,
    voices: [
      whoosh({ from: 2800, to: 360, attack: 0.017, decay: 0.15 }),
      { wave: "triangle", freq: 420, to: 105, glide: 0.085, attack: 0.004, decay: 0.13, gain: 0.48 },
      { wave: "sine", freq: 155, to: 78, delay: 0.054, attack: 0.006, decay: 0.09, gain: 0.45 },
    ],
  },
  {
    id: "sfx.coin", usage: "Pièce prise : deux notes brèves, sol puis do", kind: "effect", volume: 0.42,
    // Keep the rise inside each pickup so a long row repeats the same two notes.
    voices: [
      { wave: "sine", freq: 1568, attack: 0.002, hold: 0.021, decay: 0.017 },
      { wave: "sine", freq: 6272, attack: 0.002, hold: 0.01, decay: 0.024, gain: 0.1 },
      { wave: "sine", freq: 2093, delay: 0.031, attack: 0.003, hold: 0.008, decay: 0.103, gain: 0.58 },
      { wave: "sine", freq: 8372, delay: 0.031, attack: 0.002, decay: 0.055, gain: 0.055 },
    ],
  },
  {
    id: "sfx.bump", usage: "Heurt d'un obstacle (sans crash) : un « bonk » sourd", kind: "effect", volume: 0.75,
    voices: [
      { wave: "sine", freq: 180, to: 55, glide: 0.14, attack: 0.002, hold: 0.02, decay: 0.2 },
      { wave: "triangle", freq: 510, to: 185, glide: 0.045, attack: 0.001, decay: 0.085, gain: 0.6 },
      { wave: "noise", freq: 6400, attack: 0.001, decay: 0.055, gain: 0.85, filters: [{ type: "low", from: 2500, to: 400 }] },
    ],
  },
  {
    id: "sfx.crash", usage: "Crash : l'explosion de l'avion", kind: "effect", volume: 0.9, seed: 3,
    voices: [
      { wave: "noise", freq: 1600, to: 260, glide: 1.0, attack: 0.003, hold: 0.065, punch: 0.8, decay: 0.88, filters: [{ type: "low", from: 5000, to: 500, sweep: 1.0 }] },
      { wave: "sine", freq: 155, to: 38, glide: 0.24, attack: 0.002, hold: 0.06, decay: 0.7, gain: 0.9 },
      { wave: "noise", freq: 5000, delay: 0.14, attack: 0.01, decay: 0.5, gain: 0.35, filters: [{ type: "band", from: 2500, to: 1200, q: 0.8 }] },
      { wave: "noise", freq: 700, delay: 0.24, attack: 0.02, decay: 0.62, gain: 0.4, filters: [{ type: "low", from: 900, to: 250 }] },
    ],
  },
  {
    id: "sfx.powerup", usage: "Bonus pris : un arpège qui monte", kind: "effect", volume: 0.6,
    voices: [
      { wave: "sine", freq: 190, to: 760, glide: 0.13, attack: 0.006, hold: 0.055, decay: 0.15, gain: 0.8 },
      ...[523, 659, 784, 1047].map((freq, i) => ({
        wave: "sine", freq: freq * 0.89, to: freq, glide: 0.022, delay: 0.045 * i,
        attack: 0.003, hold: 0.025, decay: i === 3 ? 0.28 : 0.105,
      })),
      { wave: "sine", freq: 2093, delay: 0.14, attack: 0.003, decay: 0.18, gain: 0.24 },
    ],
  },
  {
    id: "sfx.powerup-end", usage: "Fin d'un bonus : trois notes qui redescendent", kind: "effect", volume: 0.5,
    voices: [784, 659, 523].map((freq, i) => ({
      wave: "triangle", freq, slide: -1, delay: 0.075 * i, attack: 0.005, hold: 0.018, decay: 0.15, gain: 1 - 0.15 * i,
    })),
  },
  {
    id: "sfx.shield-break", usage: "Bouclier cassé : un éclat de verre", kind: "effect", volume: 0.7, seed: 5,
    voices: [
      { wave: "noise", freq: 9000, attack: 0.001, hold: 0.01, decay: 0.19, gain: 0.6, filters: [{ type: "high", from: 2600 }] },
      { wave: "sine", freq: 880, to: 115, glide: 0.105, attack: 0.002, decay: 0.18, gain: 0.8 },
      ...[2637, 3520, 3136, 4186, 2794].map((f, i) => ({ wave: "sine", freq: f, delay: 0.015 * i + 0.01 * (i % 2), attack: 0.001, decay: 0.12 + 0.03 * i, gain: 0.25 })),
    ],
  },
  {
    id: "sfx.afterburner", usage: "Postcombustion lancée : un grondement qui s'emballe", kind: "effect", volume: 0.75,
    voices: [
      { wave: "noise", freq: 9000, attack: 0.18, hold: 0.25, decay: 0.55, filters: [{ type: "low", from: 300, to: 4000, sweep: 0.45, q: 1.4 }] },
      { wave: "saw", freq: 70, to: 170, glide: 0.45, attack: 0.1, hold: 0.25, decay: 0.5, gain: 0.5, filters: [{ type: "low", from: 400, to: 1500, sweep: 0.45 }] },
      { wave: "triangle", freq: 220, to: 880, glide: 0.19, attack: 0.005, hold: 0.09, decay: 0.19, gain: 0.4 },
    ],
  },
  {
    id: "sfx.jets-arrive", usage: "Les jets arrivent : deux passages qui montent en sifflant", kind: "effect", volume: 0.65, seed: 7,
    voices: [0, 0.22].flatMap((delay, i) => [
      { wave: "noise", freq: 9000, delay, attack: 0.45, decay: 0.45, gain: 0.7, filters: [{ type: "band", from: 700, to: 2600, sweep: 0.6, q: 1.3 }] },
      { wave: "triangle", freq: i ? 470 : 420, to: i ? 740 : 660, glide: 0.38, delay, attack: 0.28, decay: 0.42, gain: 0.22 },
    ]),
  },
  {
    id: "sfx.jets-leave", usage: "Les jets décrochent : deux passages qui s'éloignent", kind: "effect", volume: 0.6, seed: 11,
    voices: [0, 0.18].flatMap((delay, i) => [
      { wave: "noise", freq: 9000, delay, attack: 0.05, decay: 0.9, gain: 0.7, filters: [{ type: "band", from: 2400, to: 500, sweep: 0.9, q: 1.3 }] },
      { wave: "triangle", freq: i ? 740 : 660, to: i ? 300 : 260, glide: 0.52, delay, attack: 0.035, decay: 0.72, gain: 0.22 },
    ]),
  },
  {
    id: "sfx.button", usage: "Bouton de l'interface touché : un petit « pop »", kind: "effect", volume: 0.45,
    voices: [
      { wave: "sine", freq: 690, to: 310, glide: 0.035, attack: 0.002, decay: 0.075 },
      { wave: "sine", freq: 1380, to: 620, glide: 0.035, attack: 0.001, decay: 0.024, gain: 0.28 },
    ],
  },
  {
    id: "sfx.count", usage: "Compte à rebours : le bip de 3, 2 et 1", kind: "effect", volume: 0.5,
    voices: [
      { wave: "triangle", freq: 880, attack: 0.003, hold: 0.055, decay: 0.12 },
      { wave: "sine", freq: 1760, attack: 0.003, hold: 0.05, decay: 0.12, gain: 0.3 },
    ],
  },
  {
    id: "sfx.go", usage: "Compte à rebours : « Go ! », un accord plus haut", kind: "effect", volume: 0.55,
    voices: [1047, 1319, 1568, 2093].map((freq, i) => ({
      wave: "sine", freq, delay: i * 0.012, attack: 0.003, hold: 0.09, decay: 0.29, gain: 1 / (1 + i * 0.7),
    })),
  },
  // C37: the celebrations of the player's achievements.
  {
    // Played once per tick of the end's score as it counts, higher and higher (the game sets its pitch).
    id: "sfx.tally", usage: "Le score qui compte en fin de partie : un « tic » court (le jeu le monte d'un tic à l'autre)", kind: "effect", volume: 0.35,
    voices: [
      { wave: "sine", freq: 1175, attack: 0.001, hold: 0.006, decay: 0.045 },
      { wave: "triangle", freq: 2350, attack: 0.001, decay: 0.022, gain: 0.25 },
      { wave: "sine", freq: 4700, attack: 0.001, decay: 0.01, gain: 0.08 },
    ],
  },
  {
    id: "sfx.mission", usage: "Mission accomplie (en vol, et chaque étoile de la fin de partie) : deux notes claires qui montent", kind: "effect", volume: 0.5,
    voices: [
      { wave: "triangle", freq: 1047, attack: 0.003, hold: 0.04, decay: 0.09 },
      { wave: "sine", freq: 2093, attack: 0.002, hold: 0.03, decay: 0.07, gain: 0.25 },
      { wave: "triangle", freq: 1568, delay: 0.075, attack: 0.003, hold: 0.06, decay: 0.24, vibrato: { depth: 0.12, rate: 7, delay: 0.08 } },
      { wave: "sine", freq: 3136, delay: 0.075, attack: 0.002, hold: 0.03, decay: 0.16, gain: 0.22 },
      { wave: "sine", freq: 4186, delay: 0.1, attack: 0.002, decay: 0.12, gain: 0.08 },
    ],
  },
  {
    id: "sfx.record", usage: "Nouveau record (en vol et en fin de partie) : un petit accord brillant qui s'ouvre", kind: "effect", volume: 0.6, seed: 23,
    voices: [
      // A quick rise into a bright major chord (C6 E6 G6 C7), shimmering.
      { wave: "sine", freq: 523, to: 1047, glide: 0.07, attack: 0.004, hold: 0.02, decay: 0.08, gain: 0.5 },
      ...[1047, 1319, 1568, 2093].map((freq, i) => ({
        wave: "triangle", freq, delay: 0.05 + i * 0.022, attack: 0.004, hold: 0.12, decay: 0.42 - 0.04 * i,
        gain: 1 / (1 + i * 0.45), vibrato: { depth: 0.1, rate: 6.5, delay: 0.12 },
      })),
      { wave: "sine", freq: 4186, delay: 0.14, attack: 0.003, decay: 0.3, gain: 0.12 },
      { wave: "sine", freq: 5274, delay: 0.2, attack: 0.003, decay: 0.28, gain: 0.09 },
      whoosh({ from: 1500, to: 7000, attack: 0.06, decay: 0.22, gain: 0.35 }),
    ],
  },
  {
    // The strongest: under it the game lowers the music for a moment (C37 decision 5).
    id: "sfx.series", usage: "Série terminée : une courte fanfare (ta-ta-ta-taaa), le nouveau multiplicateur", kind: "effect", volume: 0.65, seed: 29,
    voices: [
      // Three short notes then the long one, a little brass (a filtered saw over a triangle).
      ...[[0, 784, 0.06], [0.1, 784, 0.06], [0.2, 784, 0.06], [0.3, 1047, 0.62]].flatMap(([delay, freq, decay], i) => [
        { wave: "saw", freq, delay, attack: 0.008, hold: i === 3 ? 0.14 : 0.03, decay, gain: 0.45, filters: [{ type: "low", from: 2600, q: 0.9 }],
          vibrato: i === 3 ? { depth: 0.15, rate: 6, delay: 0.12 } : undefined },
        { wave: "triangle", freq, delay, attack: 0.006, hold: i === 3 ? 0.14 : 0.03, decay, gain: 0.7 },
      ]),
      // The long note's chord, and its sparkle.
      ...[1319, 1568].map((freq) => ({
        wave: "triangle", freq, delay: 0.31, attack: 0.01, hold: 0.12, decay: 0.58, gain: 0.45, vibrato: { depth: 0.15, rate: 6, delay: 0.12 },
      })),
      { wave: "sine", freq: 523, delay: 0.3, attack: 0.006, hold: 0.1, decay: 0.5, gain: 0.4 },
      ...[2093, 2637, 3136, 4186].map((freq, i) => ({ wave: "sine", freq, delay: 0.34 + 0.05 * i, attack: 0.002, decay: 0.22, gain: 0.12 })),
    ],
  },
  {
    id: "sfx.reward", usage: "Défi du jour payé : une pluie de pièces", kind: "effect", volume: 0.55,
    voices: coinRain({ count: 14, seconds: 0.55, seed: 31 }),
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
    // While the afterburner flies the plane (C17 decision 39): the game
    // starts it with the ignition roar (sfx.afterburner), raises its pitch
    // and level as the plane climbs, lowers them as it comes down.
    id: "loop.afterburner", usage: "Postcombustion, en boucle pendant tout le vol : la poussée d'un réacteur dorsal", kind: "loop", volume: 0.45,
    seconds: 3, seed: 17,
    voices: [
      // The rumble and its sub, breathing slowly.
      { wave: "noise", freq: 300, gain: 0.9, filters: [{ type: "low", from: 170, q: 0.9 }], tremolo: { depth: 0.22, rate: 3 } },
      { wave: "saw", freq: 41, gain: 0.3, filters: [{ type: "low", from: 230 }], tremolo: { depth: 0.15, rate: 5 } },
      // The roar of the thrust, and its hiss.
      { wave: "noise", freq: 2756, gain: 0.75, filters: [{ type: "band", from: 850, q: 0.55 }], tremolo: { depth: 0.3, rate: 7 / 3 } },
      { wave: "noise", freq: 2756, gain: 0.3, filters: [{ type: "high", from: 2600 }], tremolo: { depth: 0.35, rate: 11 } },
      // The flame's crackle: a bright band that flutters.
      { wave: "noise", freq: 700, gain: 0.55, filters: [{ type: "band", from: 4200, q: 2 }], tremolo: { depth: 0.85, rate: 17 } },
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

/** Semitone offsets by rank. The last offset applies to the rest of the row. */
export const COIN_STEPS = [0];
export const coinPitch = (index) => noteSemitone ** COIN_STEPS[Math.min(index, COIN_STEPS.length - 1)];
