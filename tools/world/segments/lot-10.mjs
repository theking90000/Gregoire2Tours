/** Coast. Read from the water up. The full span teaches one duck before
 * the first climb. The later forks keep a low route beside the cliff. */
export const LOT = [
  {
    id: "channel-bridge",
    biomes: ["cote"],
    idea: "Se baisser sous le pont suspendu puis suivre le chenal entre les balises.",
    motifs: ["skybridge", "gate", "breather"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    lead: 1.3,
    variants: [],
    grid: `
      +1.8  .A  ..* ..
      +1.8  ##  ..o ##
      +1.8  ..  ..o .A
      +1.8  .A  ..o ..
      +1.8  .P  .Po .P   ← le tablier barre les trois voies
    `,
  },
  {
    id: "chalk-path",
    biomes: ["cote"],
    idea: "Monter au belvédère au centre puis redescendre entre les deux phares.",
    motifs: ["climb", "gate", "breather"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    variants: [],
    grid: `
      +1.9  ##  ..o ##
      +1.9  ..  ==* ..
      +1.8  ##  ==o .A
      +1.4  ..  //o ..
    `,
  },
  {
    id: "tidal-arch",
    biomes: ["cote"],
    idea: "Plonger sous l’arche puis remonter en longeant la falaise.",
    motifs: ["high-scaffold", "climb", "roofs"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    lead: 1.4,
    variants: ["mirror"],
    grid: `
      +1.9  ==o ..* ..
      +1.9  ==o .A  ##
      +1.9  //o ..o ..
      +1.5  ##  .So .S
    `,
  },
  {
    id: "gull-colony",
    biomes: ["cote"],
    idea: "Suivre les mouettes vers le large ou passer sous le surplomb.",
    motifs: ["helicopters", "crane", "breather"],
    difficulty: 2,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +2.1  ..  ..* ##
      +2.1  .G  .Go ..
      +2.1  ..  ..o .A
      +1.6  .[  ..  ##
    `,
  },
  {
    id: "headland",
    biomes: ["cote"],
    idea: "Gravir les marches de craie pour longer le pont ou se baisser deux fois au ras de la mer.",
    motifs: ["stairs", "skybridge", "crane"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.8  .G  .Go ==*
      +1.8  .P  .Po ==o
      +0.5  ..  ..o ==o
      +0.5  ..  ..o 3.o
      +0.5  ..  ..o 2.o
      +1.4  .A  ..o 1.o
    `,
  },
  {
    id: "regatta",
    biomes: ["cote"],
    idea: "Traverser la flotte entre deux vols de mouettes et sauter la dernière balise.",
    motifs: ["gate", "helicopters", "barrier"],
    difficulty: 3,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.8  ##  .Ao ##
      +2.0  .[  ..  .A
      +1.9  ##  .ho ##
      +1.4  .A  ..  .]
    `,
  },
  {
    id: "sea-stacks",
    biomes: ["cote"],
    idea: "Passer d’un promontoire à l’autre ou sauter les obstacles bas en mer.",
    motifs: ["roofs", "fork", "low-scaffold", "climb"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.6  ==* ==  ..
      +1.6  ==o =W  .so
      +1.6  =A  ==o .Ao
      +1.6  ==  ==o ##
      +1.3  //  //o ..
    `,
  },
  {
    id: "narrows",
    biomes: ["cote"],
    idea: "Viser la passe entre les phares, esquiver les mouettes et plonger sous le pont.",
    motifs: ["gate", "skybridge", "carrier", "slalom"],
    difficulty: 4,
    intensity: "intense",
    reaction: "normal",
    lead: 1.0,
    variants: ["mirror"],
    grid: `
      +1.5  ##  ..  ..
      +1.6  .P  .P  .P
      +1.5  ##  ##  .A
      +1.5  ##  .h  ##
      +1.5  .A  ##  ##
      +1.4  ##  ..  ##
    `,
  },
  {
    id: "reef-race",
    biomes: ["cote"],
    idea: "Remonter le chenal en zigzag en alternant les sauts et les passages sous les mouettes.",
    motifs: ["slalom", "helicopters", "low-scaffold"],
    difficulty: 5,
    intensity: "intense",
    reaction: "normal",
    lead: 1.0,
    variants: ["mirror"],
    grid: `
      +1.3  ..  ..  ##
      +1.3  .s  ##  ##
      +1.3  ##  .H  ##
      +1.3  ##  ##  .A
      +1.3  ##  .h  ##
      +1.3  .s  ##  ##
    `,
  },
];
