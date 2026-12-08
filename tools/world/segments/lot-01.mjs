/**
 * First lot of segments of the world of peaks (C07 T5), written from the
 * motifs of A4 (tools/world/motifs.mjs) and the rules of A5. `just segments`
 * adds their variants (mirror, shift), checks them with the game's
 * validator and writes assets/world/segments.json.
 *
 * Each segment: id, idea (one sentence), motifs, difficulty (1 to 5),
 * intensity (calme | soutenu | intense), reaction (the tightest class meant:
 * large | normal | serré | réflexe), biomes, variants, and the grid (A3):
 * the plane comes from the bottom, gaps in seconds after the row under.
 */
export const LOT = [
  {
    id: "porte-porteur",
    idea: "passer la porte, puis la charge d'un hélico et deux mâts : un couloir libre à trouver",
    motifs: ["porte", "porteur", "barriere"],
    difficulty: 1,
    intensity: "calme",
    reaction: "normal",
    grid: `
      +1.2  .A .A ..   ← deux mâts : sauter, ou aller à droite
      +1.2  .. .h ..   ← la charge : sauter, ou changer de couloir
      +0.9  ## .. ##   ← la porte
    `,
  },
  {
    id: "haut-ou-bas",
    idea: "deux fois la même question, sauter ou se baisser, dans un ordre différent",
    motifs: ["haut-bas", "porteur"],
    difficulty: 2,
    intensity: "calme",
    reaction: "normal",
    grid: `
      +1.3  .. .A .H   ← un mât au centre, un hélico à droite
      +1.3  .A .H ##   ← sauter à gauche ou se baisser au centre
      +0.9  .. .h ..   ← la charge au centre
    `,
  },
  {
    id: "grue-et-mat",
    idea: "une flèche de grue à passer dessous, puis un mât seul au centre",
    motifs: ["grue", "barriere"],
    difficulty: 2,
    intensity: "calme",
    reaction: "normal",
    grid: `
      +1.3  .. .A ..   ← un mât au centre
      +1.2  .G .G ..   ← la flèche : se baisser, ou aller à droite
    `,
  },
  {
    id: "escalier-toits",
    idea: "monter l'escalier sans sauter, puis un mât sur le toit à éviter",
    motifs: ["escalier", "toits"],
    difficulty: 1,
    intensity: "calme",
    reaction: "normal",
    grid: `
      +1.2  == =A ==   ← un mât sur le toit du centre
      +0.6  == == ==   ← les toits voisins commencent : rester au centre
      +0.5  .. == ..
      +0.5  .. 2. ..
      +1.0  .. 1. ..   ← l'escalier au centre
    `,
  },
  {
    id: "respiration-rampe",
    idea: "un répit, avec une rampe à prendre pour le plaisir et une charge à éviter",
    motifs: ["respiration", "montee", "porteur"],
    difficulty: 1,
    intensity: "calme",
    reaction: "large",
    grid: `
      +1.5  .. .. ..   ← la fin du toit
      +1.4  == .. ..   ← sur le toit de gauche, ou en bas
      +1.0  // .. .h   ← une rampe à gauche, une charge à droite
    `,
  },
  {
    id: "slalom-helicos",
    idea: "se baisser sous les hélicos, puis le slalom entre les tours",
    motifs: ["helicos", "slalom"],
    difficulty: 3,
    intensity: "soutenu",
    reaction: "serré",
    grid: `
      +1.4  .. ## ##   ← tout à gauche
      +1.4  ## ## ..   ← à droite
      +1.0  .H .H ##   ← se baisser
    `,
  },
  {
    id: "zigzag-barriere",
    idea: "un zigzag d'un couloir à la fois, conclu par une barrière de mâts",
    motifs: ["zigzag", "barriere"],
    difficulty: 3,
    intensity: "soutenu",
    reaction: "serré",
    grid: `
      +1.2  .A .A .A   ← sauter
      +1.3  .. ## ##
      +1.3  ## .. ##
      +0.9  ## ## ..
    `,
  },
  {
    id: "montee-toits",
    idea: "la rampe au centre, puis la route des toits et ses esquives",
    motifs: ["montee", "toits"],
    difficulty: 2,
    intensity: "soutenu",
    reaction: "normal",
    grid: `
      +1.0  == == ==
      +1.0  =H == =W   ← se baisser à gauche, sauter à droite, ou rester au centre
      +1.0  == =A ==   ← un mât au centre : changer de couloir
      +1.4  == == ==   ← en haut : trois toits côte à côte
      +1.0  .. // ..   ← la rampe au centre
    `,
  },
  {
    id: "montee-plongeon",
    idea: "monter sur les toits pour mieux en tomber, puis un mât à sauter à gauche",
    motifs: ["montee", "plongeon"],
    difficulty: 2,
    intensity: "soutenu",
    reaction: "normal",
    grid: `
      +1.3  .A ## ##   ← à gauche, sauter
      +0.5  .. .. ..   ← fin des toits : la chute
      +1.0  == == ==
      +1.4  == == ==
      +1.0  .. // ..   ← la rampe au centre
    `,
  },
  {
    id: "fourche",
    idea: "deux routes : la rampe et les toits à gauche, la vague d'en bas à droite",
    motifs: ["fourche"],
    difficulty: 2,
    intensity: "soutenu",
    reaction: "large",
    grid: `
      +1.5  =A ## .H
      +1.4  == .. .A
      +1.0  // ## ..   ← choisir : la rampe à gauche ou le bas à droite
    `,
  },
  {
    id: "grue-sur-les-toits",
    idea: "trois rampes, puis une flèche de grue au-dessus des toits",
    motifs: ["montee", "grue"],
    difficulty: 2,
    intensity: "soutenu",
    reaction: "normal",
    grid: `
      +1.0  == =G =G   ← la flèche : se baisser, ou aller à gauche
      +1.4  == == ==
      +1.0  // // //   ← trois rampes
    `,
  },
  {
    id: "vague-porte",
    idea: "la porte, puis la vague : sauter les mâts et se baisser à la retombée",
    motifs: ["porte", "vague"],
    difficulty: 3,
    intensity: "intense",
    reaction: "serré",
    grid: `
      +1.5  .H .H .H   ← se baisser à la retombée
      +1.0  .A .A .A   ← sauter
      +1.2  ## .. ##   ← la porte
    `,
  },
  {
    id: "marche-haute",
    idea: "un saut de côté sur un toit déjà commencé, ou rester en bas et sauter le mât",
    motifs: ["porteur", "marche-haute"],
    difficulty: 3,
    intensity: "soutenu",
    reaction: "normal",
    grid: `
      +1.2  == .. ..
      +1.0  == .A ##   ← sauter le mât, ou être déjà sur le toit
      +1.0  == .. ..   ← le toit de gauche commence : sauter de côté dessus
      +1.0  .. .h ..   ← la charge au centre
    `,
  },
  {
    id: "toits-slalom",
    idea: "sur les toits, un mât, un hélico puis un mât de l'autre côté",
    motifs: ["montee", "toits"],
    difficulty: 2,
    intensity: "soutenu",
    reaction: "serré",
    grid: `
      +1.0  == == ==
      +1.0  == == =A
      +1.0  =A =H ==   ← un mât à gauche, un hélico au centre
      +1.4  == == ==   ← le toit de droite commence : être sur une rampe
      +1.0  // // ..
    `,
  },
  {
    id: "couloir-des-mats",
    idea: "des mâts en quinconce : sauter à chaque rangée, ou se faufiler",
    motifs: ["porte", "barriere"],
    difficulty: 3,
    intensity: "intense",
    reaction: "serré",
    grid: `
      +0.9  .A .. .A
      +0.9  .. .A ..
      +0.9  .A .. .A
      +1.0  ## .. ##
    `,
  },
  {
    id: "double-vague",
    idea: "sauter, se baisser, sauter : la vague et sa réplique",
    motifs: ["vague", "barriere"],
    difficulty: 4,
    intensity: "intense",
    reaction: "serré",
    grid: `
      +1.5  .A .A .A   ← sauter encore
      +1.5  .H .H .H   ← se baisser
      +1.0  .A .A .A   ← sauter
    `,
  },
];
