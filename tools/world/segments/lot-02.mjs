/**
 * Second lot of segments of the world of peaks (C08 T2): the skybridge
 * (`P`, docs/chantiers/C08-obstacles.md), mixed with the obstacles of C07.
 * Same fields as lot-01.mjs. A skybridge comes from beside the grid: its
 * segments are not shifted by a lane (variants: mirror only).
 */
export const LOT = [
  {
    // The trial segment: `just dev --segment=skybridge-trial`.
    id: "skybridge-trial",
    biomes: ["cimes", "campagne", "cote", "canyon"],
    idea: "les trois passerelles : sur deux couloirs, sur un seul, puis sur toute la largeur",
    motifs: ["skybridge"],
    difficulty: 2,
    intensity: "calm",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.6  .P .Po .P   ← toute la largeur : se baisser (les pièces dessous)
      +1.5  .. ..o .P   ← une passerelle à droite (ou une enseigne, une nacelle) : se baisser, ou à côté
      +1.3  .P .Po ..*  ← deux couloirs depuis la gauche : se baisser, ou à droite (un bonus)
    `,
  },
  {
    id: "skybridge-gate",
    idea: "la porte, puis une passerelle sur toute la largeur, puis deux mâts",
    motifs: ["gate", "skybridge", "barrier"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.3  ..o .Ao .A   ← deux mâts : sauter, ou à gauche
      +1.4  .Po .Po .P   ← toute la largeur : se baisser
      +1.0  ## ..o ##   ← la porte
    `,
  },
  {
    id: "skybridge-load",
    biomes: ["cimes", "campagne", "cote", "canyon"],
    idea: "une passerelle à gauche puis la charge d'un hélico : se baisser puis sauter, ou contourner",
    motifs: ["skybridge", "carrier"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.3  ..o .h ..o   ← la charge au centre : sauter, ou changer de couloir
      +1.2  .Po ## ..o   ← une passerelle à gauche : se baisser, ou à droite
    `,
  },
  {
    id: "skybridge-roofs",
    idea: "monter sur les toits, une passerelle au-dessus : se baisser en roulant, ou redescendre à droite",
    motifs: ["climb", "skybridge"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.2  =P =Po ..o   ← sur les toits : se baisser, ou descendre à droite
      +1.3  == ==o ..o   ← sur les toits
      +0.9  // //o ..o   ← deux rampes : monter, ou rester en bas à droite
    `,
  },
];
