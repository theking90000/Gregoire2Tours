/**
 * Third lot of segments of the world of peaks (C08 T3): the scaffolds of a
 * building site, low (`s`, jump it) and high (`S`, duck under it), from
 * docs/chantiers/C08-obstacles.md, mixed with the obstacles of C07. Same
 * fields as lot-01.mjs. A scaffold comes from beside the grid (its tower):
 * its segments are not shifted by a lane (variants: mirror only).
 */
export const LOT = [
  {
    // The trial segment: `just dev --segment=scaffold-trial`.
    id: "scaffold-trial",
    idea: "les deux échafaudages : bas sur deux couloirs, haut sur un seul, puis chacun sur toute la largeur",
    motifs: ["low-scaffold", "high-scaffold"],
    difficulty: 2,
    intensity: "calm",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.6  .S .So .S   ← échafaudage haut sur toute la largeur : se baisser (les pièces dessous)
      +1.6  .s .so .s   ← échafaudage bas sur toute la largeur : sauter (les pièces en arc)
      +1.5  .. ..o .S   ← échafaudage haut à droite : se baisser, ou à côté
      +1.4  .s .so ..*  ← échafaudage bas sur deux couloirs : sauter, ou à droite (un bonus)
    `,
  },
  {
    id: "scaffold-gate",
    idea: "la porte, puis un échafaudage bas sur toute la largeur à sauter, puis un hélico à gauche",
    motifs: ["gate", "low-scaffold", "helicopters"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.3  .H ..o ..*  ← un hélico à gauche : se baisser, ou à côté (un bonus à droite)
      +1.4  .s .so .s   ← échafaudage bas : sauter
      +1.0  ## ..o ##   ← la porte
    `,
  },
  {
    id: "scaffold-high-low",
    idea: "haut puis bas : se baisser sous l'échafaudage haut, puis sauter le bas, sans échappatoire",
    motifs: ["high-scaffold", "low-scaffold"],
    difficulty: 3,
    intensity: "intense",
    reaction: "normal",
    lead: 0.8, // C09 T7: the shortest first gap that keeps its class (world-check)
    variants: ["mirror"],
    grid: `
      +1.4  .s .so .s   ← échafaudage bas : sauter
      +1.3  .S .So .S   ← échafaudage haut : se baisser
    `,
  },
  {
    id: "scaffold-sides",
    biomes: ["cimes", "port", "campagne", "cote", "canyon", "mons", "bruxelles"],
    idea: "un échafaudage bas à gauche, un haut à droite, le centre libre : sauter, se baisser, ou rester au centre",
    motifs: ["low-scaffold", "high-scaffold", "barrier"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.3  .Ao .. .Ao   ← deux mâts : sauter, ou au centre
      +1.3  .so ..* .So  ← sauter à gauche, se baisser à droite, ou au centre (un bonus)
    `,
  },
  {
    id: "scaffold-roofs",
    idea: "sur les toits, un échafaudage haut au-dessus : se baisser en roulant, ou redescendre à droite",
    motifs: ["climb", "high-scaffold"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.2  =S =So ..o   ← sur les toits : se baisser, ou descendre à droite
      +1.3  == ==o ..o   ← sur les toits
      +0.9  // //o ..o   ← deux rampes : monter, ou rester en bas à droite
    `,
  },
];
