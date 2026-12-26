/**
 * Late-game lot of the world of peaks (C09 T6): segments of difficulty 4
 * and 5 for the top of the curve (docs/chantiers/C09-difficulte.md,
 * decision 9). Dense, not tight: a manoeuvre at every row, read at a
 * glance (a gap in a wall of towers, and what stands in it), with the
 * generous gaps of lot-04.mjs between two different manoeuvres (1.5 s or
 * more between a jump and a duck, 1.3 s between two jumps or two ducks,
 * 1.15 s between two forced lane changes). Each one ends on a row that asks
 * only for a lane, and the densest (difficulty 5) give their first row a
 * long first gap, so that two segments joined at the tightest junction do
 * not chain a jump into a duck too fast. The difficulty 5 segments ask for
 * a lane and a jump or a duck at every row (a gap with something in it),
 * most of them one gesture at one rhythm: only so does the validator's
 * estimate (manoeuvres per second) reach 4 with generous gaps. Same fields
 * as lot-01.mjs.
 */
export const LOT = [
  {
    id: "threaded-gates",
    biomes: ["cimes", "port", "campagne", "cote", "canyon", "mons", "bruxelles"],
    idea: "des murs de tours, et dans chaque trou un obstacle : sauter le mât, se baisser sous l'hélico, sauter la charge, se baisser encore",
    motifs: ["slalom", "barrier", "helicopters", "carrier"],
    difficulty: 5,
    intensity: "intense",
    reaction: "normal",
    lead: 0.8, // C09 T7: the shortest first gap that keeps its class (world-check)
    variants: ["mirror"],
    grid: `
      +1.3  .. ## ..   ← sortie : à gauche ou à droite
      +1.6  ## .H ##   ← le trou au centre : se baisser sous l'hélico
      +1.5  ## ## .h   ← le trou à droite : sauter la charge
      +1.6  ## .H ##   ← le trou au centre : se baisser sous l'hélico
      +1.15 .A ## ##   ← le trou à gauche : sauter le mât
    `,
  },
  {
    id: "mast-maze",
    idea: "un labyrinthe de tours, un mât dans chaque trou : changer de couloir et sauter, cinq fois au même rythme",
    motifs: ["slalom", "barrier"],
    difficulty: 5,
    intensity: "intense",
    reaction: "normal",
    lead: 0.8, // C09 T7: the shortest first gap that keeps its class (world-check)
    variants: ["mirror"],
    grid: `
      +1.3  ## .. ..   ← sortie : au centre ou à droite
      +1.3  .A ## ##   ← à gauche : sauter
      +1.3  ## .A ##   ← au centre : sauter
      +1.3  ## ## .A   ← à droite : sauter
      +1.3  ## .A ##   ← au centre : sauter
      +1.3  .A ## ##   ← à gauche : sauter
    `,
  },
  {
    id: "under-holes",
    biomes: ["cimes", "port", "bruxelles"],
    idea: "un labyrinthe de tours, et dans chaque trou de quoi se baisser : grue, hélico, échafaudage haut, passerelle",
    motifs: ["slalom", "crane", "helicopters", "high-scaffold", "skybridge"],
    difficulty: 5,
    intensity: "intense",
    reaction: "normal",
    lead: 0.8, // C09 T7: the shortest first gap that keeps its class (world-check)
    variants: ["mirror"],
    grid: `
      +1.3  ## .. ..   ← sortie : au centre ou à droite
      +1.3  .P ## ##   ← à gauche : se baisser sous la passerelle
      +1.3  ## .H ##   ← au centre : se baisser sous l'hélico
      +1.3  ## ## .S   ← à droite : se baisser sous l'échafaudage haut
      +1.3  ## .H ##   ← au centre : se baisser sous l'hélico
      +1.3  .G ## ##   ← à gauche : se baisser sous la flèche
    `,
  },
  {
    id: "site-holes",
    idea: "le chantier dans les trous : sauter l'échafaudage bas, sauter le mât, se baisser sous l'échafaudage haut",
    motifs: ["gate", "low-scaffold", "high-scaffold", "barrier"],
    difficulty: 4,
    intensity: "intense",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.3  .. .. ##   ← sortie : à gauche ou au centre
      +1.6  .S ## ##   ← à gauche : se baisser sous l'échafaudage haut
      +1.3  ## .A ##   ← au centre : sauter le mât
      +1.4  ## ## .s   ← à droite : sauter l'échafaudage bas
      +1.0  ## .. ##   ← la porte
    `,
  },
  {
    id: "scaffold-slalom",
    biomes: ["cimes", "port", "campagne", "cote", "canyon", "mons", "bruxelles"],
    idea: "un slalom de tours coupé par les échafaudages : changer de couloir, sauter, changer, se baisser",
    motifs: ["slalom", "low-scaffold", "high-scaffold"],
    difficulty: 4,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.3  ..* ## ..  ← sortie : à gauche (un bonus) ou à droite
      +1.5  .S .S .S   ← se baisser
      +1.2  ## .. ##   ← au centre
      +1.5  .s .s .s   ← sauter
      +1.2  .. ## ##   ← à gauche
      +1.0  ## ## ..   ← à droite
    `,
  },
  {
    id: "bridge-slalom",
    biomes: ["cimes", "port", "mons"],
    idea: "la porte, à droite, se baisser sous la passerelle, à gauche, sauter les mâts, au centre",
    motifs: ["gate", "slalom", "skybridge", "barrier"],
    difficulty: 4,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.3  ## .. ..*  ← sortie : au centre ou à droite (un bonus)
      +1.3  .A .A .A   ← sauter
      +1.2  .. ## ##   ← à gauche
      +1.5  .P .P .P   ← se baisser
      +1.2  ## ## ..   ← à droite
      +1.0  ## .. ##   ← la porte
    `,
  },
  {
    id: "helicopter-switchbacks",
    biomes: ["cimes", "campagne", "cote", "canyon"],
    idea: "les tours renvoient d'un côté à l'autre, entre deux rangées d'hélicos : se baisser, puis sauter les charges",
    motifs: ["slalom", "helicopters", "carrier"],
    difficulty: 4,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.3  ## .. ..*  ← sortie : au centre ou à droite (un bonus)
      +1.5  .h .h .h   ← sauter les charges
      +1.15 .. ## ##   ← à gauche
      +1.2  ## .. ##   ← au centre
      +1.5  .H .H .H   ← se baisser
      +1.0  ## ## ..   ← à droite
    `,
  },
];
