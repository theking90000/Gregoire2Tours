/**
 * Harbor routes. Keep the first view oriented like the waterfront: stacks
 * by the sea, hoist on the warehouse side. Only the gantry is new there.
 * The next draw can introduce the ramp once roofs unlock at 12 s.
 */
export const LOT = [
  {
    id: "harbor-mouth",
    biomes: ["port"],
    idea: "Passer entre la pile et le palan, puis suivre les pièces sous le grand portique.",
    motifs: ["barrier", "skybridge", "breather"],
    difficulty: 1,
    intensity: "calm",
    reaction: "wide",
    variants: [],
    grid: `
      +1.6  .A  ..* ..   ← sortie sur le quai
      +1.6  .P  ..o ..   ← un palan côté mer
      +1.6  ..  ..o .A
      +1.6  .P  .Po .P   ← se baisser sous le portique
      +1.2  .A  ..o .P   ← conteneurs à gauche et palan à droite
    `,
  },
  {
    id: "quay-ascent",
    biomes: ["port"],
    idea: "Sous le portique, viser la rampe du milieu ou rester au ras du quai côté mer.",
    motifs: ["skybridge", "climb", "breather"],
    difficulty: 2,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.5  ..* ==o ..
      +1.5  ..  ==o .A   ← vue sur la mer depuis le toit
      +1.3  ..  //o .A   ← la rampe prolonge la file de pièces
      +1.6  .P  .Po .P
      +1.1  .A  ..o .A
    `,
  },
  {
    id: "dockside-cranes",
    biomes: ["port"],
    idea: "Longer les grues ou quitter la file de pièces pour contourner leurs flèches.",
    motifs: ["crane", "barrier", "breather"],
    difficulty: 2,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.6  ..  ..* .A
      +1.6  ..  .Go .G   ← longer la mer ou se baisser au centre
      +1.6  .A  ..o ..
      +1.2  .G  .Go ..   ← première grue, passage libre à droite
    `,
  },
  {
    id: "swinging-freight",
    biomes: ["port"],
    idea: "Laisser les charges gagner le centre en longeant le quai, ou se baisser à leur arrivée.",
    motifs: ["helicopters", "barrier"],
    difficulty: 2,
    intensity: "calm",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.6  .A  ..* ..
      +1.8  ..  .[  ..   ← la charge quitte la droite pour le centre
      +1.6  ..  ..  .A
      +1.2  ..  .>  ..   ← la charge arrive de gauche
    `,
  },
  {
    id: "drawbridge-channel",
    lead: 1.0,
    biomes: ["port"],
    idea: "Choisir un passage sur le pont levant, puis suivre le même geste en changeant de voie.",
    motifs: ["high-low", "low-scaffold", "high-scaffold", "skybridge"],
    difficulty: 3,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.7  .P  ..* ..
      +1.8  .S  .S  .so  ← rester à droite pour sauter de nouveau
      +1.8  .S  .s  .so
      +1.4  .s  .so .S   ← pont bas côté mer, haut côté ville
    `,
  },
  {
    id: "warehouse-steps",
    biomes: ["port"],
    idea: "Gravir les piles par paliers ou sauter la charge basse avant de passer sous la grue.",
    motifs: ["stairs", "roofs", "carrier", "crane"],
    difficulty: 3,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.6  ..* ..  ==
      +1.8  .G  .Go =Wo  ← en bas, se baisser ; en haut, sauter la palette
      +1.5  ##  .ho ==o
      +0.5  ..  ..o ==o
      +0.5  ..  ..o 3.o
      +0.5  ..  ..o 2.o
      +1.1  ..  ..o 1.o
    `,
  },
  {
    id: "terminal-fork",
    biomes: ["port"],
    idea: "Monter sur deux toits et passer entre les piles ou enchaîner les sauts côté mer.",
    motifs: ["fork", "climb", "roofs", "low-scaffold"],
    difficulty: 2,
    intensity: "steady",
    reaction: "wide",
    variants: ["mirror"],
    grid: `
      +1.6  ..* ==  =W
      +1.6  .so =Ao ==
      +1.6  .Ao ==o =W
      +1.2  ..o //o //
    `,
  },
  {
    id: "loading-bay",
    biomes: ["port"],
    idea: "Suivre la charge suspendue vers le centre, franchir le pont bas puis plonger sous le portique.",
    motifs: ["helicopters", "low-scaffold", "skybridge", "wave"],
    difficulty: 3,
    intensity: "intense",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.4  ..  ##  ..
      +1.8  .P  .P  .P
      +1.6  .s  .s  .s
      +1.5  ##  ..  ##   ← passer entre les cheminées
      +1.3  ..  .>  ##
    `,
  },
  {
    id: "dry-dock",
    lead: 1.0,
    biomes: ["port"],
    idea: "Traverser le bassin en diagonale entre deux ponts, puis quitter la voie de droite.",
    motifs: ["zigzag", "high-scaffold", "low-scaffold"],
    difficulty: 4,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.4  ..* ..  ##
      +1.5  .s  .s  .s
      +1.3  ##  ##  ..
      +1.3  ##  ..  ##
      +1.5  ..  ##  ##
      +1.3  .S  .S  .S
    `,
  },
  {
    id: "freighter-weave",
    biomes: ["port"],
    idea: "Slalomer entre les cheminées en passant au-dessus des ponts bas et des charges.",
    motifs: ["slalom", "low-scaffold", "carrier", "barrier"],
    difficulty: 5,
    intensity: "intense",
    reaction: "normal",
    lead: 0.8,
    variants: ["mirror"],
    grid: `
      +1.3  ##  ..  ..
      +1.3  .s  ##  ##
      +1.3  ##  .h  ##
      +1.3  ##  ##  .s
      +1.3  ##  .A  ##
      +1.3  .s  ##  ##
    `,
  },
];
