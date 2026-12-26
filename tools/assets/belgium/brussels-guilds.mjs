// Grand-Place guild houses. The shop fronts meet z = 0 and the roofs stay
// within the width of the party walls, so the houses can stand side by side.
import { beam, box, cylinder, lathe, merge, prism, regularPolygon, repeat } from "../modeling/index.mjs";
import { barrow } from "./brussels-details.mjs";
import {
  arcade, block, brick, copper, cream, dormer, gold, hippedDormer, iron,
  limestone, panel, pediment, saddle, sides, slate, stone, windowBay, windowCross, wine, wood, zinc,
} from "./masonry.mjs";

function roundel(x, y, z, radius, color) {
  return prism(regularPolygon(10, radius), { length: 0.13, at: [x, y, z], color });
}

function finial(x, y, z, color = gold) {
  return lathe([[0.22, 0], [0.14, 0.45], [0.32, 0.79], [0, 1.26]],
    { sides: 6, color }).translate([x, y, z]);
}

function pilaster(x, y, z, height, color) {
  return merge(
    box({ size: [0.41, height - 0.32, 0.34], at: [x, y, z], color, top: false }),
    block(x, y + 0.05, z, 0.54, 0.22, 0.45, gold),
    box({ size: [0.4, 0.43, 0.38], topScale: 1.65, at: [x, y + height - 0.43, z], color: gold }),
  );
}

// Arcaded passage on rue Charles Buls under L'Étoile. Two arcades across
// the street and five smaller openings on the flanking walk.
function passage(width, depth) {
  return merge(
    sides.map((s) => merge(
      arcade(1, width - 0.74, 4.65, 0.74, 0.86, limestone).translate([0, 0, s * (depth / 2 - 0.43)]),
      repeat(4, (i) => block(s * (width / 2 - 0.39), 0, (i - 1.5) * 2.71, 0.73, 4.65, 0.68, limestone)),
    )),
    block(0, 4.48, 0, width - 0.33, 0.14, depth - 0.37, stone),
  ).translate([0, 0, -depth / 2]);
}

function shop(bays, span, color, awning) {
  return repeat(bays, (i) => {
    const x = (i - (bays - 1) / 2) * span;
    const door = i === Math.floor((bays - 1) / 2);
    const opening = door
      ? windowBay(span * 0.84, 3.82, stone, wood, "round")
      : merge(
        windowBay(span * 0.84, 3.24, color, iron).translate([0, 0.53, 0]),
        windowCross(span * 0.84, 3.24, wood).translate([0, 0.53, 0]),
      );
    return merge(
      opening,
      door && panel(0, 0.26, 0.09, 0.08, 2.69, stone),
      door && block(0, 0, 0.22, span * 0.92, 0.19, 0.49, limestone),
      !door && block(0, 0.39, 0.12, span * 0.87, 0.18, 0.41, stone),
      awning && !door && prism([[0, 0], [1.01, 0], [0, 0.64]],
        { length: span * 0.94, color: awning }).rotateY(-Math.PI / 2).translate([0, 3.08, 0.04]),
      awning && !door && block(0, 2.93, 1, span * 0.97, 0.19, 0.14, gold),
    ).translate([x, 0, 0]);
  });
}

function floor(bays, span, rise, color, arch) {
  return merge(
    repeat(bays, (i) => merge(
      windowBay(span * 0.8, rise - 0.88, color, iron, arch ? "round" : "square"),
      windowCross(span * 0.8, rise - 0.88, zinc),
    ).translate([(i - (bays - 1) / 2) * span, 0.62, 0])),
    repeat(bays + 1, (i) => pilaster((i - bays / 2) * span, 0.32, 0.18, rise - 0.31, color)),
  );
}

function cornice(width, color, depth = 0.56) {
  return merge(
    block(0, 0, 0.23, width + 0.12, 0.34, depth, color),
    panel(0, 0.13, depth / 2 + 0.27, width, 0.086, gold),
  );
}

function guildHouse({ width, bays, floors, color, crown, awning, open = false, rounded = false }) {
  const depth = 14, span = (width - 0.73) / bays;
  const start = open ? 4.65 : 0;
  let height = 4.65;
  const levels = floors.map((rise, i) => {
    const y = height;
    height += rise;
    return merge(
      cornice(width, color, i === 0 ? 1.02 : 0.56),
      floor(bays, span, rise, color, rounded && i === floors.length - 1),
    ).translate([0, y, 0]);
  });
  return merge(
    block(0, start, -depth / 2, width, height - start, depth, color),
    open ? passage(width, depth) : shop(bays, span, color, awning),
    levels, cornice(width, cream, 0.94).translate([0, height, 0]),
    crown.translate([0, height + 0.32, 0]),
    // Backs are simpler, with brick end walls and sparse side windows.
    panel(0, start, depth + 0.04, width, height - start, brick).rotateY(Math.PI),
    repeat(floors.length + (open ? 0 : 1), (j) => {
      const y = start + 1.12 + j * (height - start) / (floors.length + (open ? 0 : 1));
      return merge(
        repeat(bays, (i) => {
          const x = (i - (bays - 1) / 2) * span;
          return merge(
            panel(x, y, depth + 0.09, span * 0.58, 2.24, slate),
            panel(x, y + 1.57, depth + 0.13, span * 0.63, 0.14, stone),
          );
        }),
        block(0, y - 0.19, depth + 0.04, width - 0.08, 0.21, 0.27, stone),
      );
    }).rotateY(Math.PI),
    sides.map((s) => repeat(3, (i) => repeat(floors.length, (j) =>
      panel((i - 1) * 3.16, 5.57 + j * (height - 4.65) / floors.length, width / 2 + 0.06, 1.45, 2.18, iron)))
      .rotateY(s * Math.PI / 2).translate([0, 0, -7])),
    block(0, height - 0.31, -depth / 2, width + 0.08, 0.35, depth + 0.32, slate),
    block(width * 0.28, height - 0.3, -10.66, 0.94, 4.13, 1.28, brick),
    block(width * 0.28, height + 3.75, -10.66, 1.1, 0.32, 1.45, stone),
  );
}

// A pitched roof runs into the central bay of the gable. The curved wings
// and pediments have their own skyline for each trade.
function gableRoof(width, rise) {
  return prism([[-width / 2, -0.32], [width / 2, -0.32], [0, rise]],
    { length: 13.94, at: [0, 0, -7], color: slate, ends: brick });
}

function scrolls(width, neck, rise, color) {
  const half = width / 2 - 0.08, n = neck / 2;
  const wing = prism([[n - 0.18, 0], [half, 0], [half, 0.97], [half - 0.38, 1.28],
    [half - 0.84, 1.14], [n + 0.45, 1.58], [n, rise], [n - 0.18, rise]], { length: 0.91, color });
  return sides.map((s) => merge(
    wing,
    roundel(half - 0.5, 0.84, 0.46, 0.33, gold),
    finial(half - 0.47, 1.22, 0),
  ).scale([s, 1, 1]));
}

function archedCrown(width, color, rise) {
  const r = width / 2;
  const profile = [[-r, 0], [r, 0], [0.67 * r, 0.65 * rise], [0, rise], [-0.67 * r, 0.65 * rise]];
  return merge(
    prism(profile, { length: 1.33, color }),
    prism(profile, { length: 1.43, color: cream }).scale([0.87, 0.73, 1]).translate([0, 0.06, 0]),
    roundel(0, rise * 0.37, 0.74, rise * 0.27, gold),
  );
}

export function fox() {
  const width = 8.38;
  const crown = merge(
    gableRoof(width, 3.8),
    scrolls(width, 4.28, 2.86, stone),
    block(0, 0, 0, 4.28, 3.05, 0.96, stone),
    windowBay(1.7, 2.98, gold, iron, "round").translate([0, 0, 0.48]),
    sides.map((s) => pilaster(1.63 * s, 0, 0.51, 3.07, stone)),
    archedCrown(5.36, slate, 1.6).translate([0, 3.05, 0]),
    finial(0, 4.46, 0, iron).scale([1.66, 1, 1.66]),
  );
  return guildHouse({ width, bays: 3, floors: [5.26, 4.75, 4.01], color: limestone, crown });
}

export function horn() {
  // Boatmen's guild. A ship's stern flares out over a curved gallery.
  const width = 7.87;
  const stern = prism([[-2.45, 0], [2.45, 0], [2.09, 1.8], [1.24, 2.45], [0, 2.69],
    [-1.24, 2.45], [-2.09, 1.8]], { length: 2.8, color: stone });
  const crown = merge(
    gableRoof(width, 4.66),
    block(0, 0, 0, 5.9, 2.02, 0.96, stone),
    repeat(5, (i) => windowBay(0.94, 1.87, cream, iron, "round").translate([(i - 2) * 1.09, 0, 0.48])),
    block(0, 1.95, 0, 6.42, 0.41, 1.83, cream),
    stern.translate([0, 2.32, -0.51]),
    roundel(0, 3.74, 0.94, 0.86, gold),
    roundel(0, 3.74, 1.04, 0.53, wine),
    sides.map((s) => beam([0.37 * s, 2.61, 1], [1.77 * s, 4.11, 1], { width: 0.21, color: cream, ends: cream })),
    block(0, 4.84, 0, 2.61, 0.38, 1.46, gold),
    finial(0, 5.18, 0),
  );
  return guildHouse({ width, bays: 3, floors: [4.67, 4.55, 4.54, 3.27], color: stone, rounded: true, crown });
}

export function wolf() {
  const width = 9.18;
  const crown = merge(
    gableRoof(width, 3.43),
    block(0, 0, 0, 4.07, 3.64, 0.79, limestone),
    scrolls(width, 4.07, 3.64, limestone),
    pediment(width, 2.22, stone, 1.28).translate([0, 0.04, 0]),
    pediment(width * 0.81, 1.72, cream, 1.41).translate([0, 0.09, 0]),
    roundel(0, 0.67, 0.76, 0.48, gold),
    block(0, 3.58, 0, 4.42, 0.27, 1, zinc),
    // A gilded phoenix over the triangular pediment.
    prism([[0, 0], [1.15, 0.72], [0.52, 0.84], [0, 0.46], [-0.52, 0.84], [-1.15, 0.72]],
      { length: 0.48, color: gold }).translate([0, 3.85, 0]),
    finial(0, 3.85, 0),
  );
  return guildHouse({ width, bays: 3, floors: [5.42, 4.47, 3.74], color: cream, rounded: true, crown });
}

export function bag() {
  const width = 8.48;
  const crown = merge(
    gableRoof(width, 4.12),
    block(0, 0, 0, 4.39, 3.38, 0.96, stone),
    sides.map((s) => merge(
      windowBay(1.71, 3.2, gold, iron, "round").translate([s * 1.02, 0, 0.48]),
      block(3.21 * s, 0, 0, 1.96, 1.72, 0.84, cream),
      roundel(3.21 * s, 0.88, 0.49, 0.69, gold),
      roundel(3.21 * s, 0.88, 0.58, 0.44, iron),
      finial(3.21 * s, 1.69, 0),
    )),
    block(0, 3.34, 0, 4.72, 0.32, 1.17, cream),
    archedCrown(3.45, stone, 1.97).translate([0, 3.66, 0]),
    finial(0, 5.51, 0),
  );
  return guildHouse({ width, bays: 4, floors: [4.23, 4.23, 3.55], color: cream, awning: wine, crown });
}

export function wheelbarrow() {
  const width = 8.56;
  const crown = merge(
    gableRoof(width, 4.65),
    scrolls(width, 4.48, 3.03, cream),
    block(0, 0, 0, 4.48, 3.12, 0.96, cream),
    sides.map((s) => windowBay(1.73, 2.92, gold, iron).translate([1.01 * s, 0.08, 0.48])),
    block(0, 3.05, 0, 4.86, 0.24, 1.32, cream),
    block(0, 3.28, 0, 2.84, 1.92, 0.8, stone),
    windowBay(1.87, 2.31, gold, zinc, "round").translate([0, 3.28, 0.41]),
    finial(0, 3.31, 0.73, cream),
    archedCrown(3.05, gold, 1.16).translate([0, 5.2, 0]),
  );
  const shade = prism([[0, 3.76], [1.19, 3.16], [1.19, 2.92], [1.1, 2.92], [1.1, 3.1], [0, 3.68]],
    { length: width - 0.21, color: "coast.red" }).rotateY(-Math.PI / 2);
  return merge(
    guildHouse({ width, bays: 4, floors: [4.22, 4.13, 3.58], color: stone, crown }),
    shade,
    repeat(18, (i) => panel((i - 8.5) * 0.46, 0, 0, 0.21, 1.17, "farm.fir")
      .map(([x, y]) => [x, 3.176 + y * 0.5, 1.19 - y])),
    sides.map((s) => barrow().translate([1.98 * s, 3.91, 0.08])),
  );
}

export function kingOfSpain() {
  const width = 16.28;
  // The bakers' roof lantern is set behind the stone balustrade.
  const lantern = merge(
    cylinder({ radius: 2.8, height: 4.2, sides: 8, color: cream, top: false }),
    repeat(8, (i) => merge(
      windowBay(1.36, 3.67, stone, iron).translate([0, 0.19, 2.59]),
      block(1.02, 0.08, 2.58, 0.18, 4.27, 0.18, gold),
    ).rotateY(i * Math.PI / 4)),
    lathe([[3.02, 4.15], [2.67, 5.16], [1.73, 6.41], [0.59, 7.07], [0, 7.24]],
      { sides: 8, color: (_, band) => band === 3 ? gold : slate }),
    repeat(8, (i) => merge(
      beam([0, 4.17, 3.04], [0, 5.23, 2.72], { width: 0.19, color: gold }),
      beam([0, 5.22, 2.72], [0, 6.47, 1.78], { width: 0.19, color: gold }),
      beam([0, 6.43, 1.78], [0, 7.22, 0.41], { width: 0.19, color: gold }),
    ).rotateY((i + 0.5) * Math.PI / 4)),
    finial(0, 7.1, 0),
  );
  const crown = merge(
    saddle(width, 10.36, 3.05, stone).translate([0, -0.32, -8.78]),
    block(0, -0.32, -1.84, width - 0.12, 0.36, 3.7, slate),
    lantern.translate([0, 0, -3.08]),
    block(0, 0.97, 0, width, 0.24, 0.49, cream),
    repeat(29, (i) => box({ size: [0.18, 1.02, 0.2], at: [(i - 14) * 0.56, 0, 0], color: stone, top: false })),
    sides.map((s) => [4.18, 7.42].map((x) => finial(s * x, 1.19, 0, stone))),
  );
  return merge(
    guildHouse({ width, bays: 7, floors: [5.92, 5.27], color: cream, awning: wine, crown }),
    block(0, 10.88, 0.26, 2.84, 4.83, 0.46, stone),
    roundel(0, 13.32, 0.53, 1.1, gold),
    roundel(0, 13.32, 0.64, 0.77, cream),
    pediment(4.09, 1.43, cream, 0.74).translate([0, 11, 0.45]),
  );
}

export function star() {
  const width = 6.65;
  const crown = merge(
    gableRoof(width, 3.95),
    scrolls(width, 3.34, 2.98, cream),
    block(0, 0, 0, 3.34, 3.21, 0.96, cream),
    windowBay(1.7, 2.44, stone, iron, "round").translate([0, 0, 0.48]),
    roundel(0, 2.73, 0.54, 0.39, gold),
    pediment(4.02, 1.08, cream, 1.17).translate([0, 3.21, 0]),
    prism(regularPolygon(10, 0.55, Math.PI / 2).map(([x, y], i) => i % 2 ? [0.42 * x, 0.42 * y] : [x, y]),
      { length: 0.22, at: [0, 4.61, 0], color: gold }),
  );
  return guildHouse({ width, bays: 3, floors: [4.29, 3.98], color: stone, open: true, crown });
}

export function swan() {
  const width = 8.82;
  const crown = merge(
    saddle(width, 14, 3.1, stone).translate([0, -0.32, -7]),
    pediment(width - 0.12, 1.66, cream, 1.09),
    sides.map((s) => merge(
      dormer(1.52, 1.7, stone).translate([1.48 * s, 0.86, -1.94]),
      finial(3.59 * s, 0.29, 0, stone),
      pediment(2.42, 0.61, slate).translate([2.68 * s, -5.34, 0.39]),
    )),
    roundel(0, 0.67, 0.58, 0.47, iron),
  );
  const bird = prism([[-0.96, 0.22], [-0.12, 0], [0.53, 0.07], [0.7, 0.47], [0.48, 0.87],
    [0.72, 1.09], [0.98, 1], [0.63, 1.38], [0.29, 1.02], [0.42, 0.57], [-0.7, 0.74], [-0.38, 0.39]],
    { length: 0.28, color: cream });
  return merge(
    guildHouse({ width, bays: 3, floors: [3.39, 4.22, 4.74], color: stone, crown }),
    block(0, 3.18, 0.36, 2.27, 1.51, 0.44, copper),
    bird.translate([0, 3.22, 0.64]),
    block(0, 7.98, 0.6, 3.14, 0.49, 1.31, iron),
    roundel(0, 12.35, 0.69, 0.95, gold),
    roundel(0, 12.35, 0.8, 0.67, wood),
  );
}

export function goldenTree() {
  const width = 10.14;
  const horse = prism([[-1.28, 0], [-1.12, 0.96], [-0.58, 1.35], [0.54, 1.35], [0.87, 2.19],
    [1.64, 1.73], [1.62, 1.46], [1.02, 1.62], [1.16, 0.94], [0.76, 0.55], [1.12, 0],
    [0.72, 0], [0.15, 0.68], [-0.55, 0.68], [-1.02, 0]], { length: 0.65, color: gold });
  const crown = merge(
    gableRoof(width, 4.12),
    scrolls(width - 1.68, 3.54, 4.22, stone),
    block(0, 0, 0, 3.54, 4.38, 0.96, stone),
    archedCrown(width, stone, 2.25).translate([0, 0.04, 0]),
    block(0, 4.24, 0, 3.74, 0.41, 1.46, slate),
    horse.translate([0, 4.65, 0]),
    finial(0, 1.08, 0).scale([1.31, 1.16, 1.31]).translate([0, 4.65, 0]),
    beam([-0.25, 6.74, 0], [-1.08, 7.93, 0], { width: 0.18, color: gold, ends: gold }),
  );
  return merge(
    guildHouse({ width, bays: 3, floors: [5.17, 5.11], color: stone, crown }),
    repeat(4, (i) => {
      const x = (i - 1.5) * (width - 0.73) / 3;
      return merge(
        cylinder({ radius: 0.47, height: 9.72, at: [x, 5.03, 0.49], color: cream }),
        block(x, 5.06, 0.57, 0.82, 2.36, 0.82, gold),
        block(x, 14.19, 0.58, 1.1, 0.62, 0.96, gold),
      );
    }),
  );
}

// A single order of 20 giant pilasters unites the seven plots opposite
// the bakers. The upper windows sit behind the same projecting capitals.
export function dukes() {
  const width = 53.8, depth = 17, span = (width - 1.24) / 19;
  const attic = merge(
    block(0, 0, 0, 3.19, 2.71, 2.4, cream),
    roundel(0, 1.47, 1.21, 1.12, stone),
    roundel(0, 1.47, 1.31, 0.9, iron),
    panel(0, 0.63, 1.41, 0.12, 1.71, zinc),
    panel(0, 1.42, 1.45, 1.69, 0.13, zinc),
    pediment(3.63, 0.9, cream, 2.61).translate([0, 2.7, 0]),
    finial(0, 3.48, 0),
  );
  return merge(
    block(0, 0, -depth / 2, width, 20.25, depth, stone),
    saddle(width, depth, 5.26, stone).translate([0, 20.25, -depth / 2]),
    repeat(19, (i) => {
      const x = (i - 9) * span;
      const door = [2, 3, 8, 9, 15, 16].includes(i);
      return merge(
        door ? windowBay(2.26, 4.12, cream, wood, "round") : panel(0, 0.89, 0.05, 1.83, 3.15, iron),
        panel(0, 4.76, 0.05, 1.85, 1.68, iron),
        [7.71, 14.94].map((y) => merge(
          panel(0, y, 0.05, 1.95, 4.69, iron),
          windowCross(2, 4.69, zinc).translate([0, y, 0]),
        )),
        panel(0, 12.9, 0.08, 1.86, 1.54, i % 2 ? slate : gold),
        i % 2 ? panel(0, 13.18, 0.13, 1.12, 0.91, gold) : null,
        repeat(3, (j) => panel(0, 1.15 + j * 6.62, depth + 0.05, 1.68, 3.65, iron)).rotateY(Math.PI),
        i % 2 === 0 ? hippedDormer(0, 21.01, depth - 1.19, 1.44, cream).rotateY(Math.PI) : null,
      ).translate([x, 0, 0]);
    }),
    repeat(20, (i) => {
      const x = (i - 9.5) * span;
      return merge(
        block(x, 0, 0.16, 0.93, 7.24, 0.54, limestone),
        pilaster(x, 7.2, 0.18, 12.94, cream).map(([u, y, z]) => [x + 1.66 * (u - x), y, z]),
        panel(x, 7.57, 0.38, 0.57, 4.92, gold),
      );
    }),
    [6.82, 20.05].map((y) => cornice(width, cream, 1.31).translate([0, y, 0])),
    block(0, 20.35, -0.02, width - 0.18, 0.79, 0.61, stone),
    block(0, 21.11, 0, width - 0.07, 0.19, 0.66, cream),
    block(0, 20.38, -0.28, 17.14, 4.07, 1.46, stone),
    archedCrown(17.21, cream, 4.02).translate([0, 20.39, 0]),
    block(0, 24.44, -0.28, 17.43, 0.19, 1.74, cream),
    repeat(4, (i) => finial((i - 1.5) * 5.45, 24.63, 0)),
    sides.map((s) => merge(
      [13, 21.3].map((x) => attic.translate([x * s, 20.4, -0.96])),
      repeat(6, (i) => repeat(3, (j) =>
        panel((i - 2.5) * 2.56, 1.1 + 6.58 * j, width / 2 + 0.04, 1.44, 3.82, iron)))
        .rotateY(s * Math.PI / 2).translate([0, 0, -depth / 2]),
    )),
  );
}
