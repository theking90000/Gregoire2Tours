/**
 * coin — the coin the plane picks up along the run (C11, decision 6): a
 * low-poly gold disc with flat faces, bevelled faces, a notched edge and a
 * small invented airliner seen from above in relief on each face (nose up),
 * so that a line of coins reads at a glance as "the plane's money".
 *
 * Stands upright, its faces towards ±z (the plane sees one face coming);
 * the game spins it about y (decision 7). Hundreds of them are on screen
 * at once on a phone: about 230 triangles (body 124, two emblems 52 each).
 * The notches of the edge are painted (one facet in two darker), not cut:
 * cut ones would double the body's triangles for a detail seen edge-on for
 * a split second.
 *
 * Metres, base centred at the origin (resting on y = 0 like every model:
 * the centre of the disc is at y = diameter / 2).
 */
import { loft, merge, regularPolygon } from "../modeling/index.mjs";

export const DEFAULTS = {
  // Metres, facet to facet (flat top to flat bottom, side to side); decision
  // 6: reads at 200-275 m/s (the airliner spans 46 m).
  diameter: 6,
  thickness: 1, // metres, face to face without the emblems; chunky, like a game coin
  bevel: 0.3, // metres, how far the bevel of each face reaches in and towards the middle
  sides: 16, // facets around (flat faces); an even number, the edge alternates two colours
  relief: 0.12, // metres, height of the emblem over the face
  emblem: 0.62, // emblem's wingspan as a share of the diameter
  face: "coin", // faces and bevels
  edge: "coin.edge", // the edge's notches, one facet in two
  mark: "coin.emblem", // the airliner in relief
};

/**
 * The emblem's outline, [x, y] for a wingspan of 1: an invented airliner
 * seen from above, nose up (+y): a slim body, swept wings, a small
 * tailplane. Right half from the nose down to the tail, mirrored.
 */
const RIGHT_HALF = [
  [0.07, 0.48], // the nose tapers into the body
  [0.085, 0.13], // wing root, leading edge
  [0.5, -0.12], // wing tip
  [0.5, -0.21],
  [0.08, -0.07], // wing root, trailing edge
  [0.06, -0.38], // tailplane root
  [0.23, -0.5], // tailplane tip
  [0.23, -0.56],
];
const OUTLINE = [
  [0, 0.6], // nose
  ...RIGHT_HALF,
  [0, -0.52], // tail
  ...RIGHT_HALF.map(([x, y]) => [-x, y]).reverse(),
];

/** The emblem on the +z face, its base sunk a little in the face (no gap at the bevel). */
function emblem(p) {
  const span = p.emblem * p.diameter;
  const points = OUTLINE.map(([x, y]) => [x * span, y * span]);
  const z = p.thickness / 2;
  return loft([{ z: z - 0.01, points }, { z: z + p.relief, points }], { color: p.mark, front: p.mark });
}

/** The coin for `params` (DEFAULTS overridden by the model list). */
export function build(params) {
  const p = { ...DEFAULTS, ...params };
  if (!(p.sides >= 6 && p.sides % 2 === 0)) throw new Error(`coin: sides must be an even number from 6, got ${p.sides}`);
  if (!(2 * p.bevel < p.thickness && p.bevel < p.diameter / 4))
    throw new Error(`coin: bevel ${p.bevel} m is too big for a ${p.diameter} × ${p.thickness} m coin`);
  const r = p.diameter / 2;
  // Corners on either side of the top: the coin has a flat facet up, down
  // and on both sides, `r` from the centre (the corners a little further).
  const ring = (radius) => regularPolygon(p.sides, radius / Math.cos(Math.PI / p.sides), Math.PI / p.sides);
  const h = p.thickness / 2;
  const body = loft(
    [
      { z: -h, points: ring(r - p.bevel) },
      { z: -h + p.bevel, points: ring(r) },
      { z: h - p.bevel, points: ring(r) },
      { z: h, points: ring(r - p.bevel) },
    ],
    // Bands: back bevel, edge, front bevel.
    { color: (side, band) => (band === 1 && side % 2 === 0 ? p.edge : p.face), back: p.face, front: p.face },
  );
  const front = emblem(p);
  // The back's emblem, turned half about y: nose up too, seen from behind.
  return merge(body, front, front.rotateY(Math.PI)).translate([0, r, 0]);
}
