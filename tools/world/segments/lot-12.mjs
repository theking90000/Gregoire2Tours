/** Mons. Keep the first view facing the station. The later gantries
 * alternate between track level and the roofs, with a choice at each climb. */
export const LOT = [
  {
    id: "mons-station",
    biomes: ["mons"],
    idea: "Se baisser sous le portique de la gare puis passer entre les halles.",
    motifs: ["skybridge", "gate", "breather"],
    difficulty: 1,
    intensity: "calm",
    reaction: "normal",
    variants: [],
    grid: `
      +1.8  ..  ..o .A
      +2.1  ##  ..o ##
      +2.0  .A  ..o ..
      +1.8  .P  .Po .P
    `,
  },
  {
    id: "mons-houdain",
    biomes: ["mons"],
    idea: "Prendre la rampe face à la Polytech ou sauter l’abri dans la rue.",
    motifs: ["climb", "fork", "roofs"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: [],
    grid: `
      +1.7  ..  ==o .A
      +1.7  .Ao ==o ##
      +1.9  ..o ==o ..
      +1.5  ..o //o .A
    `,
  },
  {
    id: "mons-platforms",
    biomes: ["mons"],
    idea: "Suivre les pièces sous les deux portiques ou changer de quai dans la trouée.",
    motifs: ["skybridge", "barrier", "breather"],
    difficulty: 2,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.8  ..  ..* ##
      +1.9  ..  .Po .P
      +1.8  ..  ..o .A
      +1.5  .P  .Po ..
    `,
  },
  {
    id: "mons-belfry",
    biomes: ["mons"],
    idea: "Gravir les marches pour voir le beffroi ou rester sous les portiques au niveau de la rue.",
    motifs: ["stairs", "roofs", "skybridge"],
    difficulty: 2,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.9  ==* ..o ##
      +1.8  =Ao .Po .P
      +0.5  ==o ..o ..
      +0.5  3.o ..o ..
      +0.5  2.o ..o ..
      +1.4  1.o ..o .A
    `,
  },
  {
    id: "mons-switches",
    biomes: ["mons"],
    idea: "Changer de voie avant le bras de caténaire ou se glisser dessous au centre.",
    motifs: ["crane", "gate", "breather"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.9  .A  ..* ..
      +1.9  ##  ..o ##
      +1.9  ..  .Go .G
      +1.5  .A  ..o ..
    `,
  },
  {
    id: "mons-houzeau",
    biomes: ["mons"],
    idea: "Passer sous la traverse du toit ou sauter la barrière basse avant de redescendre sur le boulevard.",
    motifs: ["climb", "skybridge", "low-scaffold", "dive"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.9  .A  ..* ..
      +1.8  ..  ..  ..o  ← laisser la place pour la chute
      +1.9  =Po =P  .so
      +1.9  ==o ==  ..o
      +1.5  //o //  ..o
    `,
  },
  {
    id: "mons-market",
    biomes: ["mons"],
    idea: "Sauter les étals de la place, passer sous la traverse haute et ressortir côté théâtre.",
    motifs: ["barrier", "high-scaffold", "gate", "low-scaffold"],
    difficulty: 3,
    intensity: "steady",
    reaction: "normal",
    lead: 1.2,
    variants: ["mirror"],
    grid: `
      +1.7  ##  ..  ..*
      +1.7  .s  .so .s
      +1.6  ##  ..o ##
      +1.8  .S  .So .S
      +1.5  .A  .Ao .A
    `,
  },
  {
    id: "mons-arches",
    biomes: ["mons"],
    idea: "Rejoindre le passage de gauche puis plonger sous les deux traverses successives.",
    motifs: ["gate", "slalom", "skybridge", "high-scaffold"],
    difficulty: 3,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.6  ..* ..  .A
      +1.6  .So .S  ##
      +1.6  .Po ##  ##
      +1.5  ..o ##  ##
      +1.4  ##  ..  ##
    `,
  },
  {
    id: "mons-rail-yard",
    biomes: ["mons"],
    idea: "Plonger sous les deux portiques puis sortir du triage en sautant les abris.",
    motifs: ["skybridge", "zigzag", "barrier"],
    difficulty: 4,
    intensity: "intense",
    reaction: "normal",
    lead: 1.0,
    variants: ["mirror"],
    grid: `
      +1.4  ..  ..  ##
      +1.6  .A  ##  ##
      +1.4  ##  ..  ##
      +1.5  ##  ##  .P
      +1.5  ##  ..  ##
      +1.4  .P  ##  ##
    `,
  },
  {
    id: "mons-dragon",
    biomes: ["mons"],
    idea: "Onduler entre les façades en passant sous les portiques et les hélicoptères.",
    motifs: ["slalom", "high-scaffold", "helicopters", "skybridge"],
    difficulty: 5,
    intensity: "intense",
    reaction: "normal",
    lead: 1.0,
    variants: ["mirror"],
    grid: `
      +1.3  ..  ..  ##
      +1.3  .S  ##  ##
      +1.3  ##  .H  ##
      +1.3  ##  ##  .P
      +1.3  ##  .H  ##
      +1.3  .P  ##  ##
    `,
  },
];
