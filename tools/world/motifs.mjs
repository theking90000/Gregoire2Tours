/**
 * The motifs (docs/chantiers/C07-monde.md, A4): the bricks of the segments
 * (B7). Each has its name (used in a segment's `motifs`), its grid in the
 * notation of A3, the manoeuvre it asks and its reaction class.
 *
 * A segment is two to five motifs one after the other (4 to 10 s), with an
 * idea in one sentence; never the same motif twice in a row (but the
 * zigzag); its difficulty is its hardest motif's, plus one when two tight
 * motifs follow each other; it ends on a row with at least two lanes free.
 */
export const MOTIFS = {
  porte: {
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
    reaction: "serré",
    difficulty: 2,
  },
  zigzag: {
    title: "Le zigzag",
    grid: `
      +1.3  .. ## ##
      +1.3  ## .. ##
      +0.9  ## ## ..`,
    manoeuvre: "un couloir à la fois, D, C, G",
    reaction: "serré",
    difficulty: 2,
  },
  barriere: {
    title: "La barrière",
    grid: "+1.0  .A .A .A",
    manoeuvre: "sauter (retomber sur un mât : on s'y pose)",
    reaction: "normal",
    difficulty: 1,
  },
  helicos: {
    title: "Sous les hélicos",
    grid: "+1.0  .H .H ##",
    manoeuvre: "se baisser en G ou en C",
    reaction: "normal",
    difficulty: 1,
  },
  vague: {
    title: "La vague",
    grid: `
      +1.5  .H .H .H
      +1.0  .A .A .A`,
    manoeuvre: "sauter, puis se baisser à la retombée",
    reaction: "serré",
    difficulty: 3,
  },
  "haut-bas": {
    title: "Haut ou bas ?",
    grid: "+1.0  .A .H ##",
    manoeuvre: "sauter en G ou se baisser en C : lire la hauteur",
    reaction: "normal",
    difficulty: 1,
  },
  porteur: {
    title: "L'hélico porteur",
    grid: "+0.9  .. .h ..",
    manoeuvre: "sauter la charge ou changer de couloir",
    reaction: "normal",
    difficulty: 1,
  },
  montee: {
    title: "La montée",
    grid: `
      +1.4  == == ==
      +1.0  .. // ..`,
    manoeuvre: "rejoindre C avant la rampe, monter",
    reaction: "normal",
    difficulty: 1,
  },
  escalier: {
    title: "L'escalier",
    grid: `
      +0.5  .. == ..
      +0.5  .. 2. ..
      +1.0  .. 1. ..`,
    manoeuvre: "rester en C, soulevé de marche en marche",
    reaction: "normal",
    difficulty: 1,
  },
  toits: {
    title: "La route des toits",
    grid: `
      +1.0  == =A ==
      +1.0  =H == =W
      +1.0  == == ==`,
    manoeuvre: "les esquives d'en bas, sur les toits",
    reaction: "normal",
    difficulty: 2,
  },
  plongeon: {
    title: "Le plongeon",
    grid: `
      +1.3  .A ## ##
      +0.5  .. .. ..
      +1.0  == == ==`,
    manoeuvre: "tomber du toit, aller à gauche, sauter",
    reaction: "normal",
    difficulty: 2,
  },
  "marche-haute": {
    title: "La marche haute",
    grid: `
      +1.0  == .A ##
      +1.0  == .. ..`,
    manoeuvre: "sauter de côté sur le toit G (route bonus), ou sauter le mât",
    reaction: "normal",
    difficulty: 3,
  },
  fourche: {
    title: "La fourche",
    grid: `
      +1.5  =A ## .H
      +1.4  == .. .A
      +1.0  // ## ..`,
    manoeuvre: "choisir : la rampe et les toits, ou la vague d'en bas",
    reaction: "large",
    difficulty: 2,
  },
  respiration: {
    title: "La respiration",
    grid: "+2.0  .. .. ..",
    manoeuvre: "rien : le décor fait le spectacle",
    reaction: "large",
    difficulty: 1,
  },
  grue: {
    title: "La flèche de grue",
    grid: "+1.2  .G .G ..",
    manoeuvre: "se baisser sous la flèche, ou aller à droite",
    reaction: "normal",
    difficulty: 1,
  },
};
