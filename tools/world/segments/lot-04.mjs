/**
 * Fourth lot of segments of the world of peaks (C08 T4): the high crane's
 * jib (`J`, docs/chantiers/C08-obstacles.md), ridden under without a move,
 * never jumped, mixed with the obstacles of C07. Same fields as
 * lot-01.mjs. A jib comes from beside the grid (its mast): its segments are
 * not shifted by a lane (variants: mirror only).
 *
 * A jib is thin: a jump that clears a mast lands before a jib 0.35 s after
 * it (the shortest gap). So a jump is forbidden by two jibs around the
 * thing to jump, 0.35 s before and after it: the jump has no room between
 * them, at 150 as at 275 m/s.
 */
export const LOT = [
  {
    // The trial segment: `just dev --segment=high-jib-trial`.
    id: "high-jib-trial",
    idea: "les flèches hautes : passer dessous en roulant, puis deux mâts entre deux flèches, qu'on ne saute pas : aller à droite",
    motifs: ["high-jib", "high-jib-masts"],
    difficulty: 2,
    intensity: "calm",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.4  .. .J .J   ← une flèche haute depuis la droite : passer dessous
      +0.35 .J .J ..   ← une flèche haute au-dessus de la retombée
      +0.35 .A .A ..   ← deux mâts entre deux flèches : on ne saute pas, aller à droite
      +1.3  .J .J ..   ← une flèche haute avant les mâts
      +1.5  .J .J ..   ← une flèche haute sur deux couloirs : passer dessous en roulant, sans rien faire
    `,
  },
  {
    id: "high-jib-masts",
    idea: "deux mâts entre deux flèches hautes : aller à droite, puis la grue basse : se baisser, ou revenir à gauche",
    motifs: ["high-jib-masts", "crane"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.3  .. .G .G   ← la grue basse depuis la droite : se baisser, ou à gauche
      +0.35 .J .J ..   ← une flèche haute au-dessus de la retombée
      +0.35 .A .A ..   ← deux mâts entre deux flèches : aller à droite
      +1.2  .J .J ..   ← une flèche haute avant les mâts
    `,
  },
  {
    id: "high-jib-barrier",
    idea: "une barrière de mâts, deux flèches hautes sur deux couloirs : sauter, mais à droite seulement",
    motifs: ["high-jib-masts", "barrier"],
    difficulty: 3,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.3  .. .h ..   ← la charge d'un hélico au centre : sauter, ou à côté
      +0.35 .J .J ..   ← une flèche haute au-dessus de la retombée
      +0.35 .A .A .A   ← barrière de mâts : sauter, à droite seulement
      +1.2  .J .J ..   ← une flèche haute avant la barrière
    `,
  },
  {
    id: "high-jib-roofs",
    idea: "sur les toits, deux châteaux d'eau entre deux flèches hautes : on ne les saute pas, aller à droite",
    motifs: ["climb", "high-jib-masts", "roofs"],
    difficulty: 2,
    intensity: "steady",
    reaction: "normal",
    variants: ["mirror"],
    grid: `
      +1.2  == == ==   ← les toits continuent
      +0.35 =J =J ==   ← une flèche haute au-dessus de la retombée
      +0.35 =W =W ==   ← deux châteaux d'eau entre deux flèches : aller à droite
      +1.2  =J =J ==   ← une flèche haute avant les châteaux d'eau
      +1.3  == == ==   ← sur les toits
      +1.0  // // //   ← trois rampes : monter
    `,
  },
];
