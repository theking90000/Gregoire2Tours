/**
 * Countryside. Give the first power line a long approach and keep its exit
 * clear. Early routes offer long views of the fields from the middle lane.
 * Even the late slaloms leave extra space between changes of gesture.
 */
export const LOT = [
  {
    id: "meadow-wire",
    biomes: ["campagne"],
    idea: "Suivre les pièces sous la ligne électrique puis longer les meules entre les deux silos.",
    motifs: ["skybridge", "barrier", "breather"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    lead: 1.3,
    variants: [],
    grid: `
      +1.8  ..  ..* .A   ← bonus après les champs
      +1.8  ..  ..o ##
      +1.8  ##  ..o ..
      +1.8  .A  ..o .A   ← le centre reste ouvert
      +1.8  .P  .Po .P   ← première ligne, se baisser sur les trois voies
    `,
  },
  {
    id: "barn-loft",
    biomes: ["campagne"],
    idea: "Prendre la rampe au milieu pour survoler les bottes de foin ou contourner la grange par la gauche.",
    motifs: ["climb", "barrier", "breather"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.8  ..* ==o ..
      +1.8  .Ao ==o .A   ← sur le toit, les pièces mènent tout droit
      +1.8  ..o ==o ##
      +1.3  ..o //o ..   ← premier accès au toit
    `,
  },
  {
    id: "balloon-festival",
    biomes: ["campagne"],
    idea: "Laisser les ballons s’écarter vers les champs ou les suivre pour passer sous leur nacelle.",
    motifs: ["helicopters", "breather"],
    difficulty: 2,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +2.0  ..  ..* .A
      +2.1  .[  ..  ..   ← le suivant part vers la gauche
      +2.0  .A  ..o ..
      +1.5  ..  ..  .]   ← trois secondes de dérive vers la droite
    `,
  },
  {
    id: "irrigation-row",
    biomes: ["campagne"],
    idea: "Longer la rangée de pylônes ou plonger deux fois sous les bras d’arrosage.",
    motifs: ["crane", "gate", "breather"],
    difficulty: 2,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.8  .A  ..* ..
      +1.9  ..  .Go .G
      +1.8  ##  ..o ##
      +1.6  .G  .Go ..   ← à droite pour éviter le premier bras
    `,
  },
  {
    id: "hay-steps",
    biomes: ["campagne"],
    idea: "Gravir les bottes de foin pour sauter sur le toit ou passer sous la ligne haute au sol.",
    motifs: ["stairs", "roofs", "high-scaffold"],
    difficulty: 2,
    intensity: "steady",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.8  ==o ..* ..
      +1.9  =Wo .So .S   ← deux itinéraires et deux gestes
      +1.8  ==o ..o ##
      +0.5  ==o ..o ..
      +0.5  3.o ..o ..
      +0.5  2.o ..o ..
      +1.4  1.o ..o ..
    `,
  },
  {
    id: "pylon-crossing",
    biomes: ["campagne"],
    idea: "Franchir les câbles bas puis changer de côté pour conserver le même geste sur la seconde ligne.",
    motifs: ["low-scaffold", "high-scaffold", "high-low"],
    difficulty: 3,
    intensity: "steady",
    reaction: "normal",
    lead: 1.1,
    variants: ["mirror"],
    grid: `
      +1.8  ##  ..* ..
      +2.0  .S  .S  .so
      +2.0  .so .S  .S   ← suivre les pièces pour sauter
      +1.5  .so .s  .s   ← ligne basse sur les trois voies
    `,
  },
  {
    id: "silo-balloon",
    biomes: ["campagne"],
    idea: "Prendre le passage entre les silos, plonger sous le ballon en dérive puis sauter la nacelle basse.",
    motifs: ["gate", "helicopters", "carrier"],
    difficulty: 3,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.9  ##  ..* ..
      +1.9  ##  .ho ##
      +2.1  ..  .]  ##   ← le ballon rejoint le centre
      +1.5  ##  ..o ##
    `,
  },
  {
    id: "double-barn",
    biomes: ["campagne"],
    idea: "Sauter les meules en bas ou rejoindre la deuxième grange au-dessus des lignes électriques.",
    motifs: ["climb", "fork", "roofs", "low-scaffold"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.8  ..* ==  =W
      +1.9  .so ==o =A
      +1.9  .Ao =W  ==o  ← changer de toit pour éviter les bottes
      +1.8  ..o ==  ==o
      +1.3  ..o //  //o
    `,
  },
  {
    id: "wind-farm",
    biomes: ["campagne"],
    idea: "Slalomer entre les mâts du parc éolien, passer sous la ligne puis sauter une meule du côté opposé.",
    motifs: ["zigzag", "skybridge", "barrier"],
    difficulty: 4,
    intensity: "intense",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.5  ..  ##  ..
      +1.5  ##  .A  ##
      +1.6  ##  ##  .A
      +1.7  .P  .P  .P
      +1.5  ..  ##  ##
      +1.3  ##  ..  ##
    `,
  },
  {
    id: "harvest-run",
    biomes: ["campagne"],
    idea: "Enchaîner les sauts au-dessus des meules et des lignes basses dans les trouées entre les silos.",
    motifs: ["slalom", "low-scaffold", "carrier", "barrier"],
    difficulty: 5,
    intensity: "intense",
    reaction: "normal",
    lead: 0.9,
    variants: ["mirror"],
    grid: `
      +1.4  ..  ..  ##
      +1.4  ##  ##  .A
      +1.4  ##  .h  ##
      +1.4  .s  ##  ##
      +1.4  ##  .A  ##
      +1.4  ##  ##  .s
    `,
  },
];
