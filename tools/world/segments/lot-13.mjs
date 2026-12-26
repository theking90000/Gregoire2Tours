/** Brussels. Start on the left around the kiosks. The later tram stops
 * swap sides so either edge can lead back to the middle of the avenue. */
export const LOT = [
  {
    id: "brussels-flagey",
    biomes: ["bruxelles"],
    idea: "Passer à gauche des kiosques de Flagey puis revenir au milieu de l’avenue.",
    motifs: ["zigzag", "gate", "breather"],
    difficulty: 2,
    intensity: "calm",
    reaction: "wide",
    variants: [],
    grid: `
      +1.8  ..  ..o .A
      +1.9  ##  ..o ##
      +1.8  ..o ##  ##
      +1.9  ..o .A  .A
    `,
  },
  {
    id: "brussels-solbosch",
    biomes: ["bruxelles"],
    idea: "Suivre la terrasse centrale ou se baisser sous le bras de caténaire côté Janson.",
    motifs: ["climb", "fork", "crane"],
    difficulty: 2,
    intensity: "steady",
    reaction: "wide",
    variants: [],
    grid: `
      +1.8  .A  ==o ..
      +1.8  ..  ==o .Go
      +1.9  ##  ==o ..o
      +1.6  .A  //o ..o
    `,
  },
  {
    id: "brussels-ponds",
    biomes: ["bruxelles"],
    idea: "Longer les étangs au centre ou sauter les kiosques en bordure de l’avenue.",
    motifs: ["breather", "barrier", "gate"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +2.0  ..  ..* .A
      +1.9  ##  ..o ##
      +2.0  .Ao ..o ..
      +1.6  ..o ..o .A
    `,
  },
  {
    id: "brussels-arcade",
    biomes: ["bruxelles"],
    idea: "Se glisser sous les galeries au centre ou suivre le trottoir opposé.",
    motifs: ["skybridge", "gate", "breather"],
    difficulty: 2,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.9  ..  ..* ##
      +1.9  ..  .Po .P
      +1.9  ##  ..o ..
      +1.6  .P  ..o .A
    `,
  },
  {
    id: "brussels-tram",
    biomes: ["bruxelles"],
    idea: "Suivre les pièces sous les bras de caténaire ou les contourner en changeant de rail.",
    motifs: ["crane", "zigzag", "barrier"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.6  ..* ..  .A
      +1.7  .G  .Go ..
      +1.7  ..  .Go .G
      +1.7  .G  .Go ..
      +1.4  .A  ..o ##
    `,
  },
  {
    id: "brussels-gables",
    biomes: ["bruxelles"],
    idea: "Monter par les gradins jusqu’aux pignons ou franchir les barrières de la rue.",
    motifs: ["stairs", "roofs", "fork", "low-scaffold"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.7  .A  ==* ..
      +1.8  ##  =Wo .so
      +1.7  .A  ==o ..o
      +0.5  ..  ==o ..o
      +0.5  ..  3.o ..o
      +0.5  ..  2.o ..o
      +1.5  ..  1.o ..o
    `,
  },
  {
    id: "brussels-boulevard",
    biomes: ["bruxelles"],
    idea: "Traverser le boulevard entre deux hélicoptères puis ressortir sous la passerelle.",
    motifs: ["helicopters", "zigzag", "skybridge"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.7  ..  ..* .A
      +1.8  .P  .Po .P
      +1.8  ##  ..  .>
      +1.6  ##  ..o ##
      +1.6  .<  ..  ##
    `,
  },
  {
    id: "brussels-square",
    biomes: ["bruxelles"],
    idea: "Entrer par la rue de gauche puis contourner les façades pour traverser la Grand-Place.",
    motifs: ["zigzag", "gate", "high-scaffold"],
    difficulty: 3,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.6  .A  ..* ..
      +1.6  ##  ..o ##
      +1.7  .S  .S  .So
      +1.5  ##  ##  ..o
      +1.5  ##  ..  ##
      +1.4  ..  ##  ##
    `,
  },
  {
    id: "brussels-switchback",
    biomes: ["bruxelles"],
    idea: "Rejoindre le centre entre deux virages et sauter les kiosques à la sortie.",
    motifs: ["slalom", "crane", "gate", "barrier"],
    difficulty: 4,
    intensity: "intense",
    reaction: "normal",
    lead: 1.1,
    variants: ["mirror"],
    grid: `
      +1.4  ..  .A  ..
      +1.4  ##  .A  ##
      +1.6  .G  ##  ##
      +1.4  ##  ..  ##
      +1.5  ##  ##  .G
      +1.4  ##  ..  ##
    `,
  },
  {
    id: "brussels-kiosks",
    biomes: ["bruxelles"],
    idea: "Enchaîner les sauts de kiosque en kiosque en passant d’un trottoir à l’autre.",
    motifs: ["zigzag", "barrier", "low-scaffold", "carrier"],
    difficulty: 5,
    intensity: "intense",
    reaction: "normal",
    lead: 1.0,
    variants: ["mirror"],
    grid: `
      +1.3  ..  ##  ..
      +1.3  ##  .A  ##
      +1.3  ##  ##  .s
      +1.3  ##  .h  ##
      +1.3  .A  ##  ##
      +1.3  ##  .A  ##
    `,
  },
];
