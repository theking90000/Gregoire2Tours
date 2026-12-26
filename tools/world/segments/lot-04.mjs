/**
 * Mixing lot of the world of peaks (C08 T5): the new obstacles of C08 (the
 * skybridge `P`, the low and high scaffolds `s` and `S`) mixed with those of
 * C07 (towers, roofs, ramps, stairs, masts, water towers, helicopters, the
 * crane), from docs/chantiers/C08-obstacles.md. Same fields as lot-01.mjs.
 *
 * Written after T4 was dropped (a "crane, jump, crane" chain looked
 * impossible to the user): two different manoeuvres one after the other are
 * far apart (1.5 s or more between a jump and a duck), so each segment reads
 * as easy as the validator proves it. A segment with an obstacle from beside
 * the grid (`G`, `P`, `s`, `S`) is not shifted by a lane (variants: mirror
 * only).
 */
export const LOT = [
  {
    id: "skybridge-or-roofs",
    idea: "la rampe et le toit à gauche, ou rester en bas et se baisser sous la passerelle",
    motifs: ["climb", "skybridge", "barrier"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.5  .. .Ao ..*  ← fin du toit ; en bas, un mât au centre : sauter, ou à côté (un bonus à droite)
      +1.3  =Wo .Po .P   ← en haut : sauter le château d'eau ; en bas : se baisser sous la passerelle
      +1.4  ==o ..o ..   ← le toit de gauche
      +1.0  //o ..o ..   ← une rampe à gauche, ou rester en bas
    `,
  },
  {
    id: "crossed-scaffolds",
    biomes: ["cimes", "port", "campagne", "cote", "canyon", "mons", "bruxelles"],
    idea: "deux rangées d'échafaudages croisés : lire la hauteur à chaque fois, sauter ou se baisser",
    motifs: ["low-scaffold", "high-scaffold"],
    difficulty: 3,
    intensity: "steady",
    reaction: "normal",
    lead: 0.8, // C09 T7: the shortest first gap that keeps its class (world-check)
    variants: ["mirror"],
    grid: `
      +1.7  .S .So .so   ← l'inverse : se baisser à gauche et au centre, ou sauter à droite
      +1.3  .s .so .So   ← sauter à gauche et au centre, ou se baisser à droite
    `,
  },
  {
    id: "stairs-over-the-site",
    idea: "l'escalier et le toit à droite, ou en bas sous le chantier : se baisser puis sauter",
    motifs: ["stairs", "high-scaffold", "low-scaffold"],
    difficulty: 3,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.6  .s .s =Ho   ← en bas : sauter l'échafaudage bas ; en haut : se baisser sous l'hélico
      +1.4  .S .So ==o   ← en bas : se baisser sous l'échafaudage haut ; en haut : rien
      +0.6  .. ..o ==o
      +0.5  .. ..o 3.o
      +0.5  .. ..o 2.o
      +1.0  ..* ..o 1.o  ← l'escalier à droite, ou rester en bas (un bonus à gauche)
    `,
  },
  {
    id: "under-high-or-low",
    biomes: ["cimes", "port", "mons"],
    idea: "en haut ou en bas, on finit dessous : la passerelle sur les toits, ou un mât puis l'hélico en bas à gauche",
    motifs: ["climb", "skybridge", "barrier", "helicopters"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.4  .Ho =Po =P   ← en bas : se baisser sous l'hélico ; sur les toits : se baisser sous la passerelle
      +1.0  ..o ==o ==
      +1.4  .Ao ==o ==   ← en bas : sauter le mât ; sur les toits : rien
      +1.0  ..o //o //   ← deux rampes, ou rester en bas à gauche
    `,
  },
  {
    id: "bridges-zigzag",
    biomes: ["cimes", "port", "mons", "bruxelles"],
    idea: "une grue puis une passerelle : se baisser deux fois au centre, ou les contourner en zigzag",
    motifs: ["crane", "skybridge"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.4  .A ..o ..o   ← un mât à gauche : rester au centre ou à droite
      +1.4  .. .Po .Po   ← la passerelle : se baisser, ou à gauche
      +1.2  .G .Go ..o   ← la grue : se baisser, ou à droite
    `,
  },
  {
    id: "towers-under-bridges",
    biomes: ["cimes", "port", "bruxelles"],
    idea: "se faufiler entre les tours en passant sous une passerelle et une grue",
    motifs: ["skybridge", "slalom", "crane"],
    difficulty: 3,
    intensity: "steady",
    reaction: "normal",
    lead: 0.8, // C09 T7: the shortest first gap that keeps its class (world-check)
    variants: ["mirror"],
    grid: `
      +1.4  .G ..* ..   ← la grue à gauche : se baisser, ou au centre (un bonus)
      +1.4  .. ## ##   ← tout à gauche
      +1.0  ## .P .P   ← sous la passerelle : se baisser au centre ou à droite
    `,
  },
  {
    id: "under-three-times",
    idea: "trois fois dessous : les hélicos, la passerelle sur toute la largeur, la grue",
    motifs: ["helicopters", "skybridge", "crane"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    lead: 0.8, // C09 T7: the shortest first gap that keeps its class (world-check)
    variants: ["mirror"],
    grid: `
      +1.3  ## .Go .G   ← la grue : se baisser
      +1.3  .P .Po .P   ← la passerelle : se baisser
      +1.0  .H .Ho ##   ← les hélicos : se baisser
    `,
  },
  {
    id: "site-wave",
    idea: "la vague du chantier, sans échappatoire : sauter l'échafaudage, se baisser sous la passerelle, sauter les mâts",
    motifs: ["low-scaffold", "skybridge", "barrier"],
    difficulty: 3,
    intensity: "intense",
    reaction: "normal",
    lead: 0.8, // C09 T7: the shortest first gap that keeps its class (world-check)
    variants: ["mirror"],
    grid: `
      +1.6  .A .A .A   ← sauter les mâts
      +1.57 .P .P .P   ← se baisser sous la passerelle
      +1.3  .s .s .s   ← sauter l'échafaudage bas
    `,
  },
  {
    id: "roofs-site-dive",
    idea: "sur les toits, se baisser sous l'échafaudage ou sauter le château d'eau, puis la chute et un échafaudage bas",
    motifs: ["climb", "high-scaffold", "dive", "low-scaffold"],
    difficulty: 3,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.6  .s .s ..   ← en bas : sauter l'échafaudage, ou à droite
      +1.4  .. .. ..*  ← fin des toits : la chute (un bonus à droite)
      +1.3  =S =So =Wo   ← se baisser à gauche ou au centre, ou sauter le château d'eau à droite
      +1.4  == ==o ==o
      +1.0  // //o //o   ← trois rampes
    `,
  },
  {
    id: "roofs-or-carriers",
    biomes: ["cimes", "campagne", "cote", "canyon"],
    idea: "par les toits sur les côtés, ou au milieu : sauter la charge puis se baisser sous l'hélico",
    motifs: ["climb", "carrier", "helicopters"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    grid: `
      +1.7  ==o .Ho =W   ← au centre : se baisser ; à droite : sauter le château d'eau
      +1.3  =Wo .ho ==   ← au centre : sauter la charge ; à gauche : sauter le château d'eau
      +1.4  ==o ..o ==
      +1.0  //o ..o //   ← deux rampes sur les côtés, ou rester au centre
    `,
  },
];
