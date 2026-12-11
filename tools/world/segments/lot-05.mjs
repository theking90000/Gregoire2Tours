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
    idea: "une flèche de grue sur un couloir, puis une sur deux : se baisser, ou passer à côté",
    motifs: ["crane"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.6  .. .G .G   ← la flèche de droite sur deux couloirs : se baisser, ou à gauche
      +1.2  .G .. ..   ← la flèche de gauche : se baisser, ou à côté
    `,
  },
  {
    id: "crane-past-tower",
    idea: "une tour puis une flèche de grue au même bord : rester au centre, ou se baisser sous la flèche",
    motifs: ["crane", "barrier"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.5  .. .A ..   ← un mât au centre : sauter, ou à côté
      +1.6  .G .. ..   ← la flèche à gauche : se baisser, ou à côté
      +1.2  ## .. ..   ← une tour à gauche
    `,
  },
  {
    id: "ramp-trial",
    idea: "une rampe et son toit sur un couloir, pour le plaisir, et un mât en bas",
    motifs: ["climb", "breather"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    grid: `
      +1.5  .. .. ..   ← fin du toit : la chute, rien dessous
      +1.4  == .. .A   ← un mât à droite : sauter, ou à côté
      +1.0  // .. ..   ← une rampe à gauche : la monter, ou rester en bas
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
      +1.5  .. .. ..   ← fin des toits : la chute
      +1.4  == =A ..   ← un mât sur le toit du centre : à gauche, ou sauter
      +1.4  == == ..
      +1.0  // // ..   ← deux rampes, ou rester en bas à droite
    `,
  },
  {
    id: "low-scaffold-pair",
    idea: "un échafaudage bas sur deux couloirs, puis un sur un seul : sauter, ou passer à côté",
    motifs: ["low-scaffold"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.6  .. .. .s   ← à droite : sauter, ou à côté
      +1.2  .s .s ..   ← sur deux couloirs depuis la gauche : sauter, ou à droite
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
      +1.5  .A .. ..   ← un mât à gauche : sauter, ou à côté
      +1.5  .. .. .s   ← l'échafaudage bas à droite : sauter, ou au centre
      +1.2  ## .. ..   ← une tour à gauche
    `,
  },
  {
    id: "high-scaffold-pair",
    idea: "un échafaudage haut sur un couloir, puis un sur deux : se baisser, ou passer à côté",
    motifs: ["high-scaffold"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.6  .. .S .S   ← sur deux couloirs depuis la droite : se baisser, ou à gauche
      +1.2  .S .. ..   ← à gauche : se baisser, ou à côté
    `,
  },
  {
    id: "water-tank-roofs",
    idea: "deux rampes, un château d'eau sur le toit du centre : le sauter, ou passer à droite",
    motifs: ["climb", "roofs"],
    difficulty: 2,
    intensity: "steady",
    reaction: "wide",
    grid: `
      +1.5  .. .. ..   ← fin des toits : la chute
      +1.4  .. =W ==   ← un château d'eau au centre : sauter, ou à droite
      +1.4  .. == ==
      +1.0  .. // //   ← deux rampes, ou rester en bas à gauche
    `,
  },
  {
    id: "stairs-side",
    idea: "un escalier sur le côté : le monter sans sauter, ou rester en bas et éviter le mât",
    motifs: ["stairs", "barrier"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    grid: `
      +1.5  .. .. ..   ← fin du toit : la chute, rien dessous
      +1.4  == .A ..   ← en bas, un mât au centre : sauter, ou à droite
      +0.5  == .. ..
      +0.5  3. .. ..
      +0.5  2. .. ..
      +1.0  1. .. ..   ← un escalier à gauche : le monter, ou rester en bas
    `,
  },
  {
    id: "twin-stairs",
    idea: "deux escaliers de part et d'autre d'un mât : monter d'un côté, ou sauter le mât au centre",
    motifs: ["stairs", "barrier"],
    difficulty: 2,
    intensity: "calm",
    reaction: "wide",
    grid: `
      +1.5  .. .. ..   ← fin des toits : la chute
      +1.4  == .A ==   ← un mât au centre : sauter, ou être sur un toit
      +0.5  == .. ==
      +0.5  3. .. 3.
      +0.5  2. .. 2.
      +1.0  1. .. 1.   ← deux escaliers, ou rester au centre
    `,
  },
];
