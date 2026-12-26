// Terraced houses. A common street line at z = 0 lets their bay windows,
// balconies and steps overlap the pavement without a gap between the walls.
import { Mesh, beam, box, extrude, merge, prism, regularPolygon, repeat, tube } from "../modeling/index.mjs";
import {
  arcade, block, brick, copper, cream, glass, gold, hippedDormer, iron, limestone, panel, pediment, saddle,
  sides, slate, stone, windowBay, windowCross, wine, wood, zinc,
} from "./masonry.mjs";

function casement(width, height, trim, pane = glass) {
  return merge(windowBay(width, height, trim, pane), windowCross(width, height, trim));
}

function terrace(width, height, depth, wall, bays) {
  // Gutters, blind party walls and a more regular garden facade.
  return merge(
    box({ size: [width, height, depth], at: [0, 0, -depth / 2], color: wall, top: zinc }),
    block(0, 0, -depth / 2, width + 0.04, 0.39, depth + 0.07, limestone),
    block(0, height - 0.28, -depth / 2, width + 0.06, 0.29, depth + 0.5, cream),
    block(width / 2 - 0.6, height, -depth * 0.56, 0.92, 3.91, 1.12, brick),
    block(width / 2 - 0.6, height + 3.91, -depth * 0.56, 1.1, 0.24, 1.28, limestone),
    repeat(bays, (i) => repeat(3, (floor) =>
      casement(width / bays * 0.52, height / 6, cream)
        .rotateY(Math.PI).translate([width * ((i + 0.5) / bays - 0.5), 1.02 + floor * height / 3, -depth]))),
    sides.map((s) => block(s * (width / 2 - 0.15), 0.37, -depth - 0.08, 0.14, height - 0.52, 0.17, zinc)),
  );
}

function oriel(x, y, width, height, trim) {
  const shape = [[-0.5, -0.02], [-0.5, 0.59], [-0.33, 1.12], [0.33, 1.12], [0.5, 0.59], [0.5, -0.02]];
  const slab = (level, thickness, color, k) =>
    extrude(shape, { at: [0, level, 0], height: thickness, color, bottom: stone }).scale([k * width, 1, k]);
  return merge(
    slab(0, height, trim, 1), slab(-0.15, 0.2, stone, 1.07), slab(height, 0.21, cream, 1.1),
    casement(width * 0.6, height - 0.56, trim).translate([0, 0.29, 1.12]),
    sides.map((s) => {
      const angle = Math.atan2(0.53, width * 0.17);
      return windowBay(Math.hypot(width * 0.17, 0.53) * 0.86, height - 0.56, trim)
        .rotateY(s * angle).translate([s * width * 0.415, 0.29, 0.855]);
    }),
  ).translate([x, y, 0]);
}

function balcony(width, depth) {
  const x = width / 2 - 0.06;
  return merge(
    block(0, -0.22, depth / 2, width + 0.12, 0.22, depth + 0.16, cream),
    repeat(8, (i) => beam([-x + 2 * x * i / 7, 0, depth], [-x + 2 * x * i / 7, 0.88, depth],
      { width: 0.068, color: iron })),
    [0.26, 0.85].map((y) => tube([[-x, y, 0], [-x, y, depth], [x, y, depth], [x, y, 0]],
      { sides: 4, radius: 0.075, color: iron })),
  );
}

// The studio's two circles are the fanlight and the round head of a stair
// window. The lower edge follows three stair treads. The coloured sectors
// and stems suggest stained glass without a texture.
function roundLight(x, y, z, radius) {
  const mesh = new Mesh();
  const circle = regularPolygon(20, 1);
  const point = (i, r, depth) => [circle[i][0] * r, circle[i][1] * r, depth];
  for (let i = 0; i < circle.length; ++i) {
    const j = (i + 1) % circle.length;
    mesh.triangle([0, 0, 0.06], point(i, 0.72, 0.06), point(j, 0.72, 0.06), "hangar.lamp");
    mesh.quad(point(i, 0.72, 0.06), point(i, 0.91, 0.06), point(j, 0.91, 0.06), point(j, 0.72, 0.06),
      i < 10 ? (i % 2 ? wine : brick) : copper);
    mesh.quad(point(i, 0.91, 0.06), point(i, 1, 0.16), point(j, 1, 0.16), point(j, 0.91, 0.06), cream);
  }
  return merge(
    mesh, panel(0, -0.02, 0.072, 1.86, 0.04, wood),
    sides.map((s) => panel(s * 0.32, -0.86, 0.085, 0.04, 1.72, wood)),
  ).scale(radius).translate([x, y, z]);
}

function studio() {
  return merge(
    terrace(6, 11.46, 9.2, stone, 2),
    saddle(6, 9.32, 2.86, brick).translate([0, 11.47, -4.6]),
    oriel(0, 8.53, 5.3, 2.85, "port.sand"),
    block(0, 11.52, 0.58, 5.96, 0.22, 1.62, copper),
    repeat(5, (i) => panel((i - 2) * 0.56, 8.86, 1.21, 0.052, 2.23, copper)),
    repeat(2, (i) => casement(1.59, 1.56, cream).translate([-1.53, 4.77 + 1.78 * i, 0])),
    casement(2.2, 1.16, limestone, iron).translate([1.13, 0.3, 0.05]),
    repeat(3, (i) => {
      const x = 0.44 + i * 0.69, sill = 2.05 + i * 0.59;
      return [
        windowBay(0.69, 7 - sill, cream, "hangar.lamp").translate([x, sill, 0]),
        panel(x, sill + 0.09, 0.07, 0.55, 0.5, copper),
        panel(x, sill + 0.7, 0.07, 0.55, 0.47, i === 1 ? brick : wine),
        panel(x, 5, 0.08, 0.63, 0.31, i === 1 ? copper : wine),
        panel(x, 3.64 + i * 0.37, 0.09, 0.58, 0.08, wood),
        block(x, sill - 0.1, 0.1, 0.76, 0.1, 0.29, cream),
      ];
    }),
    roundLight(1.13, 6.99, 0.14, 1.21),
    roundLight(-1.5, 3.04, 0.01, 1.22),
    block(-1.93, 0.29, 0.11, 1.29, 2.73, 0.22, wood),
    panel(-1.93, 1.94, 0.25, 0.98, 0.84, copper),
    block(-2.39, 1.5, 0.25, 0.09, 0.17, 0.13, gold),
    repeat(3, (i) => block(-1.93, i * 0.11, 0.37 - i * 0.12, 1.53, 0.11, 0.76 - i * 0.24, limestone)),
  );
}

function twins() {
  // Two interlocking bays change sides at the first floor. Delicate
  // curved iron ties the balconies together over the centre line.
  return merge(
    terrace(12, 13.72, 11, cream, 4),
    saddle(12, 11.35, 3.33, brick).translate([0, 13.73, -5.5]),
    block(0, 0, 0.06, 11.98, 2.98, 0.16, limestone),
    sides.map((s) => [
      windowBay(3.2, 2.35, stone, wood, "round").translate([s * 2.46, 0, 0.14]),
      windowBay(1.21, 2.68, cream, copper, "round").translate([s * 4.92, 0, 0.14]),
      oriel(s * 2.1, 3.04, 3.82, 3.43, "port.edge"),
      oriel(s * 3.91, 6.69, 3.78, 3.21, "port.edge"),
      casement(1.15, 2.65, stone).translate([s * 4.91, 3.27, 0]),
      casement(1.24, 2.67, stone).translate([s * 0.93, 6.77, 0]),
      repeat(3, (i) => windowBay(1.29, 2.28, stone, glass, "round").translate([s * (1 + 1.97 * i), 10.77, 0])),
      hippedDormer(s * 3.4, 14, 0, 1.37, zinc).scale([1, 1, 2.45]).translate([0, 0, -0.48]),
    ]),
    balcony(4.06, 1.27).translate([0, 6.76, 0]),
    balcony(11.62, 1.33).translate([0, 10.27, 0]),
    [6.76, 10.27].map((y) => sides.map((s) =>
      tube([[0, y + 0.06, 1.34], [s * 0.62, y + 0.64, 1.37], [s, y + 0.57, 1.37],
        [s * 1.5, y + 0.41, 1.37], [s * 1.94, y + 1.51, 1.33], [s * 1.95, y + 1.47, 0]],
      { sides: 4, radius: 0.066, color: iron }))),
  );
}

function flemishGable() {
  return merge(
    terrace(8, 10.42, 10, brick, 3),
    prism([[-4, 0], [4, 0], [0, 4.64]], { length: 10.28, color: slate, ends: brick }).translate([0, 10.43, -5]),
    sides.map((s) => [
      beam([s * 4, 10.43, 0.16], [0, 15.18, 0.16], { width: 0.21, color: limestone, ends: limestone }),
      casement(1.49, 1.63, cream).translate([s * 1.12, 10.61, 0.14]),
      casement(2.55, 2.58, cream).translate([-2.28, 3.45 + s * 2.22, 0]),
      block(s * 3.75, 4.89, 0.04, 0.42, 4.37, 0.43, stone),
    ]),
    block(0, 9.8, 0.02, 8.09, 0.18, 0.36, cream),
    windowBay(0.6, 0.92, cream, iron).translate([0, 13.1, 0.14]),
    // Recessed paired loggia supporting the white timber window.
    panel(1.47, 0.04, 0.04, 4.28, 3.76, iron),
    windowBay(1.26, 2.94, stone, wood).translate([0.49, 0.05, 0.07]),
    windowBay(1.36, 2.13, stone, glass).translate([2.57, 1.01, 0.07]),
    arcade(2, 2, 3.87, 0.31, 0.82, cream).translate([1.47, 0, 0.68]),
    block(1.47, 3.87, 0.6, 4.41, 5.16, 1.19, cream),
    repeat(3, (i) => [
      casement(1.31, 2.65, cream).translate([0.11 + 1.36 * i, 5.83, 1.195]),
      panel(0.11 + 1.36 * i, 4.18, 1.21, 1.17, 1.22, stone),
      pediment(0.68, 0.61, cream, 0.12).translate([0.11 + 1.36 * i, 4.47, 1.25]),
    ]),
    block(1.47, 9.03, 0.58, 4.62, 0.32, 1.55, zinc),
  );
}

function townHouse() {
  return merge(
    terrace(7.5, 13.12, 11, wine, 3),
    saddle(7.5, 11.3, 3.09, brick).translate([0, 13.13, -5.5]),
    oriel(-0.97, 5.17, 4.16, 3.39, cream),
    balcony(4.13, 1.37).translate([-0.97, 8.95, 0]),
    [-1.96, 0.02].map((x) => windowBay(1.73, 2.83, cream, glass, "round").translate([x, 9.04, 0])),
    pediment(4.18, 1.73, cream).translate([-0.97, 12.62, 0]),
    windowBay(1.05, 1.15, limestone, glass, "round").translate([-0.97, 12.71, 0.21]),
    windowBay(1.84, 3.74, cream, wood, "round").translate([2.22, 0.43, 0]),
    block(2.22, 0, 0.37, 1.91, 0.23, 0.85, limestone),
    block(2.22, 0.23, 0.2, 1.88, 0.21, 0.43, limestone),
    panel(2.22, 2.34, 0.05, 1.11, 0.9, glass),
    casement(3.82, 2.84, cream).translate([-0.97, 1.13, 0]),
    [5.67, 9.13].map((y) => casement(1.29, 2.61, cream).translate([2.23, y, 0])),
    [0.65, 4.53, 8.67, 12.29].map((y) => block(0, y, -5.5, 7.56, 0.14, 11.1, stone)),
    hippedDormer(2.17, 13.37, 0, 1.36, cream).scale([1, 1, 2.6]).translate([0, 0, -0.4]),
  );
}

export const houses = [
  { id: "sterner", name: "Atelier Sterner · rue du Lac", build: studio },
  { id: "twins", name: "Maisons jumelles · Klauwaerts", build: twins },
  { id: "flemish-gable", name: "Pignon flamand · Klauwaerts", build: flemishGable },
  { id: "town-house", name: "Maison à oriel · Éperons d’Or", build: townHouse },
];
