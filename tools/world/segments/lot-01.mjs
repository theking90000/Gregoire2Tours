/**
 * First lot of segments of the world of peaks (C07 T5), written from the
 * motifs of A4 (tools/world/motifs.mjs) and the rules of A5. `just segments`
 * adds their variants (mirror, shift), checks them with the game's
 * validator and writes assets/world/segments.json.
 *
 * Each segment: id, idea (one sentence), motifs, difficulty (1 to 5),
 * intensity (calm | steady | intense), reaction (the tightest class meant:
 * wide | normal | tight | reflex), biomes, variants, and the grid (A3):
 * the plane comes from the bottom, gaps in seconds after the row under.
 */
export const LOT = [
  {
    id: "gate-carrier",
    biomes: ["cimes", "port", "campagne", "cote", "canyon", "mons", "bruxelles"],
    idea: "passer la porte, puis la charge d'un hélico et deux mâts : un couloir libre à trouver",
    motifs: ["gate", "carrier", "barrier"],
    difficulty: 1,
    intensity: "calm",
    reaction: "normal",
    grid: `
      +1.2  .A  .Ao ..o   ← deux mâts : sauter (les pièces), ou aller à droite
      +1.2  ..  .ho ..o   ← la charge : sauter, ou changer de couloir
      +0.9  ##  ..o ##   ← la porte
    `,
  },
  {
    id: "high-or-low",
    biomes: ["cimes", "port", "campagne", "cote", "canyon", "mons", "bruxelles"],
    idea: "deux fois la même question, sauter ou se baisser, dans un ordre différent",
    motifs: ["high-low", "carrier"],
    difficulty: 2,
    intensity: "calm",
    reaction: "normal",
    grid: `
      +1.3  ..o .Ao .H   ← un mât au centre, un hélico à droite
      +1.3  .Ao .Ho ##   ← sauter à gauche ou se baisser au centre
      +0.9  ..o .ho ..   ← la charge au centre
    `,
  },
  {
    id: "crane-and-mast",
    biomes: ["cimes", "campagne", "cote", "canyon"],
    idea: "une flèche de grue à passer dessous, puis un mât seul au centre",
    motifs: ["crane", "barrier"],
    difficulty: 2,
    intensity: "calm",
    reaction: "normal",
    grid: `
      +1.3  ..* .Ao ..  ← un mât au centre (un bonus à gauche, après la flèche)
      +1.2  .G .Go ..   ← la flèche : se baisser, ou aller à droite
    `,
  },
  {
    id: "stairs-roofs",
    biomes: ["cimes", "campagne", "cote", "canyon"],
    idea: "monter l'escalier sans sauter, puis un mât sur le toit à éviter",
    motifs: ["stairs", "roofs"],
    difficulty: 1,
    intensity: "calm",
    reaction: "normal",
    grid: `
      +1.2  ==* =Ao ==*  ← un mât sur le toit du centre : le sauter (les pièces), ou à côté (un bonus de chaque côté : le tronçon reste symétrique)
      +0.6  == ==o ==   ← les toits voisins commencent : rester au centre
      +0.5  .. ==o ..
      +0.5  .. 3.o ..
      +0.5  .. 2.o ..
      +1.0  .. 1.o ..   ← l'escalier au centre, et ses pièces
    `,
  },
  {
    id: "breather-ramp",
    biomes: ["cimes", "campagne", "cote", "canyon"],
    idea: "un répit, avec une rampe à prendre pour le plaisir et une charge à éviter",
    motifs: ["breather", "climb", "carrier"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    grid: `
      +1.4  ==o ..o ..*  ← sur le toit de gauche (les pièces), ou en bas (un bonus à droite)
      +1.0  //o ..o .h   ← une rampe à gauche, une charge à droite
    `,
  },
  {
    id: "helicopters-slalom",
    biomes: ["cimes", "port", "bruxelles"],
    idea: "se baisser sous les hélicos, puis le slalom entre les tours",
    motifs: ["helicopters", "slalom"],
    difficulty: 3,
    intensity: "steady",
    reaction: "tight",
    grid: `
      +1.4  ..* ## ##  ← tout à gauche (un bonus, le slalom passé)
      +1.4  ## ## ..   ← à droite
      +1.0  .H .H ##   ← se baisser
    `,
  },
  {
    id: "zigzag-barrier",
    idea: "un zigzag d'un couloir à la fois, conclu par une barrière de mâts",
    motifs: ["zigzag", "barrier"],
    difficulty: 3,
    intensity: "steady",
    reaction: "tight",
    grid: `
      +1.2  .A .A .A   ← sauter
      +1.3  .. ## ##
      +1.3  ## .. ##
      +0.9  ## ## ..
    `,
  },
  {
    id: "climb-roofs",
    idea: "la rampe au centre, puis la route des toits et ses esquives",
    motifs: ["climb", "roofs"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    grid: `
      +1.0  == ==* ==o  ← un bonus au centre, les esquives passées
      +1.1  =H ==o =Wo   ← se baisser à gauche, sauter à droite, ou revenir au centre
      +1.0  == =Ao ==o   ← un mât au centre : changer de couloir
      +1.4  == ==o ==o   ← en haut : trois toits côte à côte
      +1.0  .. //o ..   ← la rampe au centre
    `,
  },
  {
    id: "climb-dive",
    idea: "monter sur les toits pour mieux en tomber, puis un mât à sauter à gauche",
    motifs: ["climb", "dive"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    grid: `
      +1.3  .A ## ##   ← à gauche, sauter
      +0.5  .. .. ..   ← fin des toits : la chute
      +1.0  == ==o ==
      +1.4  == ==o ==
      +1.0  .. //o ..   ← la rampe au centre
    `,
  },
  {
    id: "fork",
    biomes: ["cimes", "port", "campagne", "cote", "canyon", "mons", "bruxelles"],
    idea: "deux routes : la rampe et les toits à gauche, la vague d'en bas à droite",
    motifs: ["fork"],
    difficulty: 2,
    intensity: "steady",
    reaction: "wide",
    grid: `
      +1.5  =Ao ## .Ho
      +1.4  ==o .. .Ao
      +1.0  //o ## ..o   ← choisir : la rampe à gauche ou le bas à droite
    `,
  },
  {
    id: "crane-over-roofs",
    biomes: ["cimes", "port", "mons"],
    idea: "trois rampes, puis une flèche de grue au-dessus des toits",
    motifs: ["climb", "crane"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    grid: `
      +1.0  ==o =Go =G   ← la flèche : se baisser, ou aller à gauche
      +1.4  ==o ==o ==
      +1.0  //o //o //*  ← trois rampes (un bonus sur celle de droite)
    `,
  },
  {
    id: "gate-wave",
    biomes: ["cimes", "port", "campagne", "cote", "canyon", "mons", "bruxelles"],
    idea: "la porte, puis la vague : sauter les mâts et se baisser à la retombée",
    motifs: ["gate", "wave"],
    difficulty: 3,
    intensity: "intense",
    reaction: "tight",
    grid: `
      +1.5  .H .H .H   ← se baisser à la retombée
      +1.0  .A .A .A   ← sauter
      +1.2  ## .. ##   ← la porte
    `,
  },
  {
    id: "high-step",
    idea: "se poser sur un mât pour sauter sur un toit qui commence (l'appui), ou rester en bas et sauter le mât",
    motifs: ["carrier", "high-step"],
    difficulty: 3,
    intensity: "steady",
    reaction: "normal",
    grid: `
      +1.2  ==o ..o ..*  ← un bonus à droite, après la tour
      +1.0  ==o .Ao ##   ← sauter le mât, ou être déjà sur le toit (les pièces : la route bonus)
      +0.6  ==o ..o ..   ← le toit de gauche commence : depuis le mât, sauter dessus
      +1.0  .A  .ho ..   ← la charge au centre ; un mât à gauche : s'y poser (l'appui)
    `,
  },
  {
    id: "foothold-roofs",
    idea: "un mât au centre pour monter sur les toits d'un saut (l'appui), ou rester en bas à droite",
    motifs: ["high-step", "roofs"],
    difficulty: 3,
    intensity: "steady",
    reaction: "normal",
    grid: `
      +1.0  ==* ==o ..  ← un bonus à gauche, après le mât
      +1.2  =A ==o ..   ← sur les toits : un mât à gauche (les pièces au centre : la route bonus)
      +0.6  == ==o ..   ← les toits G et C commencent : depuis le mât, sauter dessus
      +1.0  .. .A  ..   ← un mât au centre : s'y poser (l'appui), ou passer à droite
    `,
  },
  {
    id: "roofs-slalom",
    idea: "sur les toits, un mât, un hélico puis un mât de l'autre côté",
    motifs: ["climb", "roofs"],
    difficulty: 2,
    intensity: "steady",
    reaction: "tight",
    grid: `
      +1.0  ==* == ==  ← un bonus à gauche, après le mât
      +1.1  ==o ==o =A   ← un mât à droite : revenir à gauche ou au centre
      +1.0  =Ao =Ho ==   ← un mât à gauche, un hélico au centre
      +1.4  ==o ==o ==   ← le toit de droite commence : être sur une rampe
      +1.0  //o //o ..
    `,
  },
  {
    id: "mast-corridor",
    idea: "des mâts en quinconce : sauter à chaque rangée, ou se faufiler",
    motifs: ["gate", "barrier"],
    difficulty: 2,
    intensity: "intense",
    reaction: "normal",
    grid: `
      +1.15 .A .. .A   ← en se faufilant : retour au centre
      +1.15 .. .A ..   ← en se faufilant : à gauche ou à droite
      +0.9  .A .. .A
      +1.0  ## .. ##
    `,
  },
  {
    id: "double-wave",
    idea: "sauter, se baisser, sauter : la vague et sa réplique",
    motifs: ["wave", "barrier"],
    difficulty: 4,
    intensity: "intense",
    reaction: "tight",
    lead: 0.6, // C09 T7: the shortest first gap that keeps its class (world-check)
    grid: `
      +1.5  .A .A .A   ← sauter encore
      +1.5  .H .H .H   ← se baisser
      +1.0  .A .A .A   ← sauter
    `,
  },
];
