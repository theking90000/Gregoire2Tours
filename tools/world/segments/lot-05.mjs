/**
 * Presentation lot of the world of peaks (C09 T6): simple segments that
 * show one obstacle type alone, on one lane or two, with wide gaps, so
 * that each type a tier unlocks has several presentations to be drawn
 * from (docs/chantiers/C09-difficulte.md, decision 5). Apart from the type
 * presented, only towers and masts (known from the start) and, for the
 * stairs, the roofs they lead to (unlocked before them). Same fields as
 * lot-01.mjs; difficulty 2 at most and never intense, as a presentation
 * must be. Once met, they are calm segments like the others: a breath late
 * in the game too.
 */
export const LOT = [
  {
    id: "crane-alone",
    biomes: ["cimes", "port", "mons", "bruxelles"],
    idea: "une flèche de grue sur un couloir, puis une sur deux : se baisser, ou passer à côté",
    motifs: ["crane"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.6  ..o .Go .G   ← la flèche de droite sur deux couloirs : se baisser, ou à gauche
      +1.2  .Go ..o ..*  ← la flèche de gauche : se baisser, ou à côté (un bonus à droite)
    `,
  },
  {
    id: "crane-past-tower",
    biomes: ["cimes", "campagne", "cote", "canyon"],
    idea: "une tour puis une flèche de grue au même bord : rester au centre, ou se baisser sous la flèche",
    motifs: ["crane", "barrier"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.5  ..* .Ao ..o  ← un mât au centre : sauter, ou à côté (un bonus à gauche)
      +1.6  .G ..o ..o   ← la flèche à gauche : se baisser, ou à côté
      +1.2  ## ..o ..o   ← une tour à gauche
    `,
  },
  {
    id: "ramp-trial",
    biomes: ["cimes", "port", "campagne", "cote", "canyon", "mons", "bruxelles"],
    idea: "une rampe et son toit sur un couloir, pour le plaisir, et un mât en bas",
    motifs: ["climb", "breather"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    grid: `
      +1.4  ==o ..o .A   ← un mât à droite : sauter, ou à côté
      +1.0  //o ..o ..*  ← une rampe à gauche : la monter (les pièces), ou rester en bas (un bonus à droite)
    `,
  },
  {
    id: "twin-ramps-mast",
    idea: "deux rampes, un mât sur le toit du centre : passer à gauche, sauter, ou rester en bas",
    motifs: ["climb", "roofs"],
    difficulty: 2,
    intensity: "steady",
    reaction: "wide",
    grid: `
      +1.4  ==o =Ao ..   ← un mât sur le toit du centre : à gauche, ou sauter
      +1.4  ==o ==o ..
      +1.0  //o //o ..   ← deux rampes, ou rester en bas à droite
    `,
  },
  {
    id: "low-scaffold-pair",
    biomes: ["cimes", "port", "campagne", "cote", "canyon", "mons", "bruxelles"],
    idea: "un échafaudage bas sur deux couloirs, puis un sur un seul : sauter, ou passer à côté",
    motifs: ["low-scaffold"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.6  ..* ..o .so  ← à droite : sauter, ou à côté (un bonus à gauche)
      +1.2  .s .so ..o   ← sur deux couloirs depuis la gauche : sauter, ou à droite
    `,
  },
  {
    id: "low-scaffold-masts",
    idea: "une tour, un échafaudage bas à droite, puis un mât : choisir son couloir ou sauter",
    motifs: ["low-scaffold", "barrier"],
    difficulty: 2,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.5  .A .. ..o   ← un mât à gauche : sauter, ou à côté
      +1.5  .. .. .so   ← l'échafaudage bas à droite : sauter, ou au centre
      +1.2  ## ..* ..o  ← une tour à gauche (un bonus au centre)
    `,
  },
  {
    id: "high-scaffold-pair",
    biomes: ["cimes", "port", "campagne", "cote", "canyon", "mons", "bruxelles"],
    idea: "un échafaudage haut sur un couloir, puis un sur deux : se baisser, ou passer à côté",
    motifs: ["high-scaffold"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.6  ..o .So .S   ← sur deux couloirs depuis la droite : se baisser, ou à gauche
      +1.2  .So ..o ..*  ← à gauche : se baisser, ou à côté (un bonus à droite)
    `,
  },
  {
    id: "water-tank-roofs",
    biomes: ["cimes", "port", "campagne", "cote", "canyon", "mons", "bruxelles"],
    idea: "deux rampes, un château d'eau sur le toit du centre : le sauter, ou passer à droite",
    motifs: ["climb", "roofs"],
    difficulty: 2,
    intensity: "steady",
    reaction: "wide",
    grid: `
      +1.4  .. =Wo ==o   ← un château d'eau au centre : sauter, ou à droite
      +1.4  .. ==o ==o
      +1.0  .. //o //o   ← deux rampes, ou rester en bas à gauche
    `,
  },
  {
    id: "stairs-side",
    biomes: ["cimes", "port", "mons", "bruxelles"],
    idea: "un escalier sur le côté : le monter sans sauter, ou rester en bas et éviter le mât",
    motifs: ["stairs", "barrier"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    grid: `
      +1.4  ==o .Ao ..   ← en bas, un mât au centre : sauter, ou à droite
      +0.5  ==o ..o ..
      +0.5  3.o ..o ..
      +0.5  2.o ..o ..
      +1.0  1.o ..o ..   ← un escalier à gauche : le monter, ou rester en bas
    `,
  },
  {
    id: "twin-stairs",
    biomes: ["cimes", "campagne", "cote", "canyon"],
    idea: "deux escaliers de part et d'autre d'un mât : monter d'un côté, ou sauter le mât au centre",
    motifs: ["stairs", "barrier"],
    difficulty: 2,
    intensity: "calm",
    reaction: "wide",
    grid: `
      +1.4  ==o .Ao ==o   ← un mât au centre : sauter (les pièces), ou être sur un toit
      +0.5  ==o ..o ==o
      +0.5  3.o ..o 3.o
      +0.5  2.o ..o 2.o
      +1.0  1.o ..o 1.o   ← deux escaliers, ou rester au centre
    `,
  },
];
