/** Canyon. The gaps between pillars narrow to one lane, then open out
 * onto the mesas. The first arch is the only unfamiliar obstacle at takeoff. */
export const LOT = [
  {
    id: "sandstone-gate",
    biomes: ["canyon"],
    idea: "Suivre les pièces entre la cheminée et l’arche de droite, puis se baisser sous la grande arche.",
    motifs: ["gate", "skybridge", "breather"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    variants: [],
    grid: `
      +1.8  ..  ..* .A
      +1.7  ##  ..o ##
      +1.7  .A  ..o ..
      +1.6  .P  .Po .P
      +1.2  ##  ..o .P
    `,
  },
  {
    id: "mesa-view",
    biomes: ["canyon"],
    idea: "Prendre la rampe du milieu pour voir les mesas puis retrouver le lit à sec.",
    motifs: ["climb", "gate", "breather"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    variants: [],
    grid: `
      +1.8  ..  ..o .A
      +1.9  ..  ==* ..
      +1.8  ##  ==o ##
      +1.4  ..  //o ..
    `,
  },
  {
    id: "rope-crossing",
    biomes: ["canyon"],
    idea: "Passer sous le pont de corde, puis longer la paroi ou plonger de nouveau.",
    motifs: ["high-scaffold", "gate"],
    difficulty: 2,
    intensity: "calm",
    reaction: "wide",
    lead: 1.3,
    variants: ["mirror"],
    grid: `
      +1.8  ..* ..o ##
      +1.9  ..  .So .S
      +1.8  ..  ..o .A
      +1.6  .S  .So .S
    `,
  },
  {
    id: "wind-gap",
    biomes: ["canyon"],
    idea: "Laisser les deux ballons dériver vers les parois avant de traverser le défilé.",
    motifs: ["helicopters", "gate", "breather"],
    difficulty: 2,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.9  ##  ..* ##
      +2.2  .[  ..  .A
      +2.0  ..  ..o ##
      +1.6  ##  ..  .]
    `,
  },
  {
    id: "scree-bed",
    biomes: ["canyon"],
    idea: "Sauter les éboulis qui barrent le lit à sec puis viser le passage au pied de la paroi.",
    motifs: ["low-scaffold", "gate", "slalom"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    lead: 1.2,
    variants: ["mirror"],
    grid: `
      +1.6  ..* ..  ##
      +1.7  ..o ##  ##
      +1.7  ..o ..  .s
      +1.6  .s  .so .s
    `,
  },
  {
    id: "rim-arch",
    biomes: ["canyon"],
    idea: "Monter les marches pour passer sous l’arche du rebord ou sauter les blocs en contrebas.",
    motifs: ["stairs", "skybridge", "fork"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.8  ==* ..o ##
      +1.8  =Po .Ao .A
      +0.5  ==o ..o ..
      +0.5  3.o ..o ..
      +0.5  2.o ..o ..
      +1.4  1.o ..o ##
    `,
  },
  {
    id: "split-mesa",
    biomes: ["canyon"],
    idea: "En haut, sauter le bloc de grès. En bas, passer sous le pont entre les plateaux.",
    motifs: ["climb", "roofs", "high-scaffold", "fork"],
    difficulty: 3,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.7  ==o ..o .A
      +1.7  =Wo .So .S
      +1.6  ==o ..o ##
      +1.4  //o ..o .A
    `,
  },
  {
    id: "slot-canyon",
    biomes: ["canyon"],
    idea: "Suivre le défilé d’un côté à l’autre avant de ressortir sous une arche.",
    motifs: ["slalom", "gate", "skybridge"],
    difficulty: 3,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.7  .P  .P  .Po
      +1.6  ##  ##  ..o
      +1.6  ##  ..  ##
      +1.6  ..  ##  ##
      +1.4  ##  ..  ##
    `,
  },
  {
    id: "stone-needles",
    biomes: ["canyon"],
    idea: "Contourner les aiguilles en alternant les sauts et les passages sous les ballons.",
    motifs: ["slalom", "carrier", "helicopters", "gate"],
    difficulty: 4,
    intensity: "intense",
    reaction: "normal",
    lead: 1.0,
    variants: ["mirror"],
    grid: `
      +1.5  ..  ..  ##
      +1.5  ##  .h  ##
      +1.5  ##  ##  .H
      +1.5  ##  ..  ##
      +1.5  .A  ##  ##
      +1.4  ##  ..  ##
    `,
  },
  {
    id: "red-rapids",
    biomes: ["canyon"],
    idea: "Sauter les pierres, passer sous les cordages et enchaîner les virages dans la gorge.",
    motifs: ["low-scaffold", "high-scaffold", "skybridge", "slalom"],
    difficulty: 5,
    intensity: "intense",
    reaction: "normal",
    lead: 1.1,
    variants: ["mirror"],
    grid: `
      +1.3  ..  ..  ##
      +1.3  .P  ##  ##
      +1.3  ##  .A  ##
      +1.3  ##  ##  .S
      +1.3  ##  .h  ##
      +1.3  .s  ##  ##
    `,
  },
];
