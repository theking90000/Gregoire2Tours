/**
 * The motifs (docs/chantiers/C07-monde.md, A4): the bricks of the segments
 * (B7). Each has its name (used in a segment's `motifs`), its grid in the
 * notation of A3, the manoeuvre it asks and its reaction class.
 *
 * A segment is two to five motifs one after the other (4 to 10 s), with an
 * idea in one sentence; never the same motif twice in a row (but the
 * zigzag); its difficulty is its hardest motif's, plus one when two tight
 * motifs follow each other; it ends on a row with at least two lanes free.
 *
 * A lane change forced by the next row leaves a window of at least 0.5 s
 * (tight), 0.7 s (normal) right after another forced change: the plane's
 * length and the obstacles' depth eat into the gap (two rows of masts 0.9 s
 * apart leave 0.5 s at 150 m/s). world-check measures it and alerts.
 */
export const MOTIFS = {
  gate: {
    title: "La porte",
    grid: "+0.9  ## .. ##",
    manoeuvre: "aller au centre",
    reaction: "normal",
    difficulty: 1,
  },
  slalom: {
    title: "Le slalom",
    grid: `
      +1.4  ## ## ..
      +0.9  .. ## ##`,
    manoeuvre: "à gauche, puis deux couloirs à droite après la tour",
    reaction: "tight",
    difficulty: 2,
  },
  zigzag: {
    title: "Le zigzag",
    grid: `
      +1.3  .. ## ##
      +1.3  ## .. ##
      +0.9  ## ## ..`,
    manoeuvre: "un couloir à la fois, D, C, G",
    reaction: "tight",
    difficulty: 2,
  },
  barrier: {
    title: "La barrière",
    grid: "+1.0  .A .A .A",
    manoeuvre: "sauter (retomber sur un mât : on s'y pose)",
    reaction: "normal",
    difficulty: 1,
  },
  helicopters: {
    title: "Sous les hélicos",
    grid: "+1.0  .H .H ##",
    manoeuvre: "se baisser en G ou en C",
    reaction: "normal",
    difficulty: 1,
  },
  wave: {
    title: "La vague",
    grid: `
      +1.5  .H .H .H
      +1.0  .A .A .A`,
    manoeuvre: "sauter, puis se baisser à la retombée",
    reaction: "tight",
    difficulty: 3,
  },
  "high-low": {
    title: "Haut ou bas ?",
    grid: "+1.0  .A .H ##",
    manoeuvre: "sauter en G ou se baisser en C : lire la hauteur",
    reaction: "normal",
    difficulty: 1,
  },
  carrier: {
    title: "L'hélico porteur",
    grid: "+0.9  .. .h ..",
    manoeuvre: "sauter la charge ou changer de couloir",
    reaction: "normal",
    difficulty: 1,
  },
  climb: {
    title: "La montée",
    grid: `
      +1.4  == == ==
      +1.0  .. // ..`,
    manoeuvre: "rejoindre C avant la rampe, monter",
    reaction: "normal",
    difficulty: 1,
  },
  stairs: {
    title: "L'escalier",
    grid: `
      +0.5  .. == ..
      +0.5  .. 3. ..
      +0.5  .. 2. ..
      +1.0  .. 1. ..`,
    manoeuvre: "rester en C, soulevé de marche en marche",
    reaction: "normal",
    difficulty: 1,
  },
  roofs: {
    title: "La route des toits",
    grid: `
      +1.0  == =A ==
      +1.0  =H == =W
      +1.0  == == ==`,
    manoeuvre: "les esquives d'en bas, sur les toits",
    reaction: "normal",
    difficulty: 2,
  },
  dive: {
    title: "Le plongeon",
    grid: `
      +1.3  .A ## ##
      +0.5  .. .. ..
      +1.0  == == ==`,
    manoeuvre: "tomber du toit, aller à gauche, sauter",
    reaction: "normal",
    difficulty: 2,
  },
  "high-step": {
    title: "La marche haute (l'appui)",
    grid: `
      +1.0  == .A ##
      +0.6  == .. ..
      +1.0  .A .. ..`,
    manoeuvre: "se poser sur le mât G, puis sauter sur le toit qui commence (route bonus) ; sinon, en bas, sauter le mât C",
    reaction: "normal",
    difficulty: 3,
  },
  fork: {
    title: "La fourche",
    grid: `
      +1.5  =A ## .H
      +1.4  == .. .A
      +1.0  // ## ..`,
    manoeuvre: "choisir : la rampe et les toits, ou la vague d'en bas",
    reaction: "wide",
    difficulty: 2,
  },
  breather: {
    title: "La respiration",
    grid: "+2.0  .. .. ..",
    manoeuvre: "rien : le décor fait le spectacle",
    reaction: "wide",
    difficulty: 1,
  },
  crane: {
    title: "La flèche de grue",
    grid: "+1.2  .G .G ..",
    manoeuvre: "se baisser sous la flèche, ou aller à droite",
    reaction: "normal",
    difficulty: 1,
  },
  // C08 (docs/chantiers/C08-obstacles.md, « Les types »).
  skybridge: {
    title: "La passerelle",
    grid: "+1.2  .P .P ..",
    manoeuvre: "se baisser sous la passerelle, ou aller à droite ; sur trois couloirs, se baisser",
    reaction: "normal",
    difficulty: 1,
  },
  "low-scaffold": {
    title: "L'échafaudage bas",
    grid: "+1.3  .s .s .s",
    manoeuvre: "sauter l'échafaudage sur toute la largeur ; sur un ou deux couloirs, sauter ou aller à côté",
    reaction: "normal",
    difficulty: 2,
  },
  "high-scaffold": {
    title: "L'échafaudage haut",
    grid: "+1.3  .S .S .S",
    manoeuvre: "se baisser sous l'échafaudage sur toute la largeur ; sur un ou deux couloirs, se baisser ou aller à côté",
    reaction: "normal",
    difficulty: 2,
  },
  "high-jib": {
    title: "La flèche haute",
    grid: "+1.2  .J .J ..",
    manoeuvre: "passer dessous en roulant, sans rien faire ; un saut dessous la heurte",
    reaction: "normal",
    difficulty: 1,
  },
  "high-jib-masts": {
    title: "Les mâts sous les flèches",
    grid: "+0.35 .J .J ..\n+0.35 .A .A ..\n+1.2  .J .J ..",
    manoeuvre: "deux mâts entre deux flèches hautes : on ne peut pas les sauter, aller à droite",
    reaction: "normal",
    difficulty: 2,
  },
};
