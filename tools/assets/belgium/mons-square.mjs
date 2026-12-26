// Neighbours on the Grand-Place. The sides can meet in a row. The street
// fronts have their own silhouettes, dormers, stonework and shop fittings.
import { box, cylinder, merge, prism, repeat } from "../modeling/index.mjs";
import {
  block, dormer, panel, pediment, saddle, sides, windowBay, windowCross,
  brick, cream, glass, gold, iron, limestone, slate, stone, wine, wood, zinc,
} from "./masonry.mjs";

function casement(width, height, frame, pane = glass) {
  return merge(windowBay(width, height, frame, pane), windowCross(width, height, frame));
}

function row(count, pitch, bay) {
  return repeat(count, (i) => bay.translate([(i - (count - 1) / 2) * pitch, 0, 0]));
}

function walls(width, height, depth, color) {
  const count = Math.floor(width / 6) * 2 + 1, floors = Math.floor(height / 4);
  const bay = repeat(floors, (i) => casement(1.7, 2.45, stone, i % 2 ? glass : iron)
    .translate([0, i * 4 + 0.98, 0]));
  const back = merge(
    row(count, width / count, bay),
    block(0, 0, 0, 1.77, 3.44, 0.37, wood),
    sides.map((s) => panel(s * width * 0.46, 0.82, 0.12, 0.16, height - 1, zinc)),
  );
  return merge(
    block(0, 0, -depth / 2, width, height, depth, color),
    block(0, 0, -depth / 2, width + 0.19, 0.69, depth + 0.3, limestone),
    block(0, height - 0.4, -depth / 2, width + 0.17, 0.48, depth + 0.8, stone),
    back.rotateY(Math.PI).translate([0, 0, -depth]),
    sides.map((s) => row(3, depth / 4, bay).rotateY(s * Math.PI / 2)
      .translate([s * width / 2, 0, -depth / 2])),
  );
}

function chimney(x, y, z) {
  return merge(
    block(x, y, z, 1.05, 2.48, 0.72, brick),
    block(x, y + 2.48, z, 1.23, 0.18, 0.88, limestone),
    sides.map((s) => cylinder({ at: [x + 0.28 * s, y + 2.66, z], radius: 0.17, height: 0.39, color: wine })),
  );
}

// The former chapel and the Golden Fleece flank the town hall. In plan the
// long ridges are perpendicular to the square, behind scrolled brick gables.
function steppedGable(chapel) {
  const half = chapel
    ? [[5.4, 0], [5.4, 2.7], [4.1, 3.5], [2.77, 5.2], [2.58, 6.72], [2.12, 7.25], [0.83, 7.4], [0.68, 8.29]]
    : [[5.4, 0], [5.4, 2.18], [4.1, 2.82], [2.84, 4], [2.4, 5.7], [2.4, 6.08], [0.1, 7.67]];
  const profile = [...half, ...half.toReversed().map(([x, y]) => [-x, y])];
  const base = chapel ? 15.8 : 15.1;
  return merge(
    walls(10.8, base, 16, chapel ? brick : stone),
    pediment(10.8, 6.93, slate, 16.41).translate([0, base + 0.08, -8.13]),
    prism(profile, { length: 0.63, at: [0, base, 0.12], color: limestone }),
    prism(profile, { length: 0.17, color: brick }).scale([0.9, 0.9, 1]).translate([0, base, 0.46]),
    block(0, base, 0.39, 10.77, 0.35, 0.51, limestone),
    block(0, base + 3.28, 0.43, 7.42, 0.27, 0.49, stone),
    block(0, base + 5.89, 0.44, 5.37, 0.27, 0.49, cream),
    block(0, base + 0.12, 0.58, 0.29, 6.24, 0.24, stone),
    ...[5.32, 10.25].map((y) => block(0, y, 0.03, 10.79, 0.27, 0.43, limestone)),
    sides.map((s) => merge(
      block(s * 5.13, 0.37, 0, 0.47, base - 0.41, 0.53, limestone),
      chapel && casement(1.37, 2.46, cream, iron).translate([s * 2.53, base + 0.59, 0.56]),
      chapel && pediment(1.98, 0.62, stone).translate([s * 2.53, base + 3.08, 0.64]),
      ...[5.32, 10.25].map((y) => panel(s * 1.6, y + 0.25, 0.06, 0.36, 4.75, cream)),
    )),
    chimney(-3.21, base + 2.57, -13.27),
  );
}

function shield(x, y, z, field, band) {
  return merge(
    prism([[-0.51, 0.33], [0, 0], [0.51, 0.33], [0.51, 1.2], [-0.51, 1.2]],
      { length: 0.11, color: field }),
    panel(0, 0.5, 0.08, 0.96, 0.23, band).map(([u, v, w]) => [u, 0.66 * u + v, w]),
  ).translate([x, y, z]);
}

export function chapel() {
  const bay = merge(
    casement(2.42, 3.99, stone, iron),
    pediment(2.92, 0.59, cream).translate([0, 3.96, 0]),
  );
  return merge(
    steppedGable(true),
    row(3, 3.18, bay).translate([0, 5.63, 0]),
    row(3, 3.18, bay).translate([0, 10.64, 0]),
    windowBay(3.66, 4.98, limestone, wood, "round"),
    block(0, 4.78, 0, 4.68, 0.35, 0.98, limestone),
    pediment(4.34, 0.72, stone, 0.67).translate([0, 5, 0]),
    sides.map((s) => merge(
      block(s * 1.98, 0, 0, 0.41, 4.89, 0.77, cream),
      windowBay(2.29, 3.52, limestone, iron, "round").translate([s * 3.61, 1.16, 0]),
      shield(s * 3.8, 16.47, 0.62, cream, gold),
    )),
    shield(0, 17.56, 0.85, gold, wine),
    block(0, 23.88, 0.05, 2.14, 0.38, 0.93, limestone),
    pediment(2.21, 0.69, stone, 0.85).translate([0, 24.26, 0.05]),
  );
}

export function goldenFleece() {
  const bay = merge(
    casement(2.44, 4.13, limestone, iron),
    pediment(2.64, 0.78, cream, 0.75).translate([0, 4.11, 0]),
  );
  return merge(
    steppedGable(false),
    block(0, 0.71, 0, 10.38, 4.35, 0.27, cream),
    sides.map((s) => merge(
      bay.translate([s * 3.28, 0.95, 0.17]),
      shield(s * 3.95, 15.99, 0.63, cream, wine),
    )),
    windowBay(2.04, 3.53, stone, wood, "round").translate([0, 0, 0.16]),
    pediment(3.05, 0.78, limestone).translate([0, 3.54, 0.21]),
    row(3, 3.27, bay).translate([0, 5.68, 0]),
    row(3, 3.27, casement(2.36, 3.81, cream, iron)).translate([0, 10.72, 0]),
    casement(1.98, 3.08, limestone, iron).translate([0, 15.56, 0.72]),
    shield(0, 19.65, 0.8, cream, wine),
    pediment(5.58, 1.96, limestone, 1.06).translate([0, 21.02, 0.29]),
    pediment(4.32, 1.51, cream, 0.18).translate([0, 21.11, 0.84]),
  );
}

export function crownHotel() {
  const bay = merge(
    casement(1.95, 3.19, limestone),
    block(0, -0.13, 0.06, 2.12, 0.19, 0.33, cream),
  );
  return merge(
    walls(23.8, 15, 13.42, "facade"),
    saddle(23.95, 13.87, 6.14, brick).translate([0, 15.08, -6.71]),
    chimney(8.35, 20.25, -6.42), chimney(-8.48, 20.25, -6.42),
    sides.map((s) => merge(
      block(1.71 * s, 0.58, 0, 0.51, 14.24, 0.49, limestone),
      row(4, 2.45, bay).translate([6.7 * s, 1.14, 0]),
      ...[3.53, 6.66, 9.92].map((x) => dormer(1.63, 1.53, cream).translate([s * x, 15.1, -0.28])),
    )),
    ...[5.72, 10.36].map((y) => merge(
      block(0, y - 0.61, 0, 23.88, 0.31, 0.31, limestone),
      row(9, 2.56, bay).translate([0, y, 0]),
    )),
    windowBay(2.84, 4.93, stone, wood, "round"),
    block(0, 14.75, 0.32, 4.66, 0.55, 0.62, cream),
    pediment(5.5, 1.55, cream, 1.28).translate([0, 15.16, -0.16]),
    shield(0, 15.11, 0.68, wine, gold),
    dormer(2.14, 2.27, cream).translate([0, 15.22, -0.66]),
  );
}

function awning(width, color) {
  const stripe = width / 13;
  return repeat(13, (i) => {
    const cloth = i % 2 ? color : cream;
    const x = (i - 6) * stripe;
    return prism([[0, 0], [1.64, -0.72], [1.64, -1.02], [1.49, -1.02], [1.49, -0.83], [0, -0.15]],
      { length: stripe, color: cloth, ends: i === 0 || i === 12 ? cloth : false })
      .rotateY(-Math.PI / 2).translate([x, 0, 0]);
  });
}

// Yellow six-bay café and pink coach entrance share the same street line.
export function yellowCafe() {
  const bay = merge(
    casement(1.42, 3.2, stone, iron),
    casement(1.42, 2.64, stone, iron).translate([0, 4.22, 0]),
    casement(1.42, 2.62, stone, iron).translate([0, 8.19, 0]),
    casement(1.42, 2.03, stone, iron).translate([0, 12.11, 0]),
    repeat(3, (i) => block(0, 3.1 + i * 3.88, 0, 0.5, 0.88, 0.37, cream)),
  );
  return merge(
    walls(12.4, 15.61, 12, "hangar.lamp"),
    row(6, 1.97, bay).translate([0, 0.57, 0]),
    ...[4.17, 7.98, 11.96].map((y) => block(0, y, 0, 12.47, 0.16, 0.45, stone)),
    box({ at: [0, 15.69, -6], size: [12.42, 3.56, 12.5], topScale: 0.46, color: slate }),
    chimney(-1.11, 18.87, -7.5),
    sides.map((s) => merge(
      dormer(1.2, 1.66, cream).translate([s * 2.98, 15.7, -0.39]),
      awning(5.79, wine).translate([s * 3, 3.7, 0.26]),
    )),
  );
}

export function brewersHouse() {
  const bay = merge(
    casement(2.12, 3.95, cream, glass),
    casement(2.12, 3.04, cream, iron).translate([0, 4.93, 0]),
    casement(2.12, 1.88, cream, glass).translate([0, 8.94, 0]),
  );
  return merge(
    walls(12.34, 16, 12.15, "facade.rose"),
    box({ at: [0, 16.08, -6.07], size: [12.57, 4.46, 12.52], topScale: 0.26, color: slate }),
    dormer(2.18, 2.09, cream).translate([0, 16.1, -0.86]),
    chimney(3.41, 18.38, -7.3),
    row(3, 3.85, bay).translate([0, 4.53, 0]),
    ...[-5.86, -1.92, 5.86].map((x) => block(x, 0.59, 0, 0.51, 15.09, 0.53, limestone)),
    block(0, 12.71, 0, 12.34, 0.61, 0.38, stone),
    row(2, 3.85, casement(2.88, 3.29, cream, iron)).translate([1.93, 0.61, 0]),
    windowBay(3.65, 4.26, stone, iron, "round").translate([-3.85, 0, 0]),
    block(-3.85, 4.24, 0.44, 3.65, 0.28, 1.25, stone),
    block(-3.85, 5.36, 1, 3.51, 0.09, 0.14, iron),
    row(11, 0.34, block(0, 0, 0, 0.08, 0.92, 0.08, iron)).translate([-3.85, 4.49, 1]),
    pediment(4.76, 1.11, cream).translate([-3.85, 9.03, 0.17]),
    awning(7.26, gold).translate([1.97, 3.98, 0.27]),
  );
}

export function theatre() {
  const pillar = merge(
    block(0, 0, 0, 0.88, 0.77, 0.91, stone),
    cylinder({ at: [0, 0.75, 0], radius: 0.34, radiusTop: 0.27, height: 5.3, color: cream }),
    block(0, 5.96, 0, 0.83, 0.43, 0.81, stone),
  );
  const gate = merge(
    windowBay(3.16, 4.88, stone, iron, "round"),
    panel(0, 0, 0.19, 0.15, 3.42, gold),
    panel(0, 3.14, 0.18, 2.94, 0.15, gold),
    sides.map((s) => shield(0.61 * s, 0.65, 0.2, gold, wood)),
  );
  return merge(
    walls(23.32, 17.42, 22, cream),
    box({ at: [0, 17.5, -11], size: [22.9, 1.92, 21.7], topScale: 0.68, color: zinc }),
    block(0, 18.34, -13, 13.56, 4.68, 11.9, limestone),
    saddle(14.03, 12.35, 2.42, stone).translate([0, 23.02, -13]),
    repeat(3, (i) => block(0, 0.19 * i, 1 - i * 0.36, 10.41, 0.19, 1.89 - i * 0.26, limestone)),
    row(4, 3.6, pillar).translate([0, 0, 0.32]),
    row(4, 3.6, pillar).translate([0, 6.76, 0.36]),
    row(3, 3.6, gate).translate([0, 0.57, 0]),
    row(3, 3.6, casement(1.94, 4.28, limestone)).translate([0, 7.39, 0]),
    row(3, 3.6, block(0, 0, 0, 2.53, 0.41, 0.83, stone)).translate([0, 11.88, 0.16]),
    sides.map((s) => merge(
      windowBay(3.12, 4.53, limestone, glass, "round").translate([s * 8.57, 1, 0]),
      casement(2.63, 4.26, stone).translate([s * 8.57, 7.52, 0]),
      pediment(3.31, 0.92, stone).translate([s * 8.57, 11.84, 0]),
      casement(1.96, 1.45, limestone).translate([s * 8.57, 14.93, 0]),
    )),
    block(0, 6, 0.37, 23.55, 0.37, 1.11, limestone),
    block(0, 6.37, 0.81, 11.85, 0.39, 1.86, stone),
    row(23, 0.46, block(0, 0, 0, 0.1, 0.98, 0.11, iron)).translate([0, 6.76, 1.5]),
    block(0, 7.74, 1.49, 10.37, 0.16, 0.15, gold),
    block(0, 13.12, 0, 23.61, 0.86, 1.61, limestone),
    pediment(13.45, 3.17, stone, 1.44).translate([0, 13.92, 0.45]),
    pediment(11.57, 2.55, cream).translate([0, 14.09, 1.17]),
  );
}
