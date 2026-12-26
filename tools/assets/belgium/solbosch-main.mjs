// Solbosch, viewed from avenue Franklin Roosevelt. The three facades
// follow the successive setbacks of the avenue. The central block wraps
// two patios, each of the smaller wings has one courtyard.
import { beam, box, cylinder, lathe, merge, prism, repeat } from "../modeling/index.mjs";
import {
  arcade, block, brick, clock, cream, gold, hippedDormer, iron, limestone, panel,
  pediment, saddle, sides, slate, stone, windowBay, wine, wood, zinc,
} from "./masonry.mjs";

// Slender mullions and two transoms on the tall central windows.
function crossWindow(width, height, color, bars = 1) {
  return merge(
    panel(0, 0, 0.045, width, height, iron),
    panel(0, 0, 0.095, 0.17, height, color),
    repeat(bars, (i) => panel(0, (i + 1) * height / (bars + 1), 0.145, width, 0.17, color)),
  );
}

function gable(width, height, steps) {
  const edge = [];
  const rise = height / steps;
  for (let i = 0; i < steps; i++) {
    const x = steps - i;
    edge.push([x, i], [x, i + 1]);
  }
  const profile = [...edge, ...edge.toReversed().map(([x, y]) => [-x, y])];
  // The white stone follows the stair outline. The brickwork recedes
  // towards the top, leaving a white coping and alternating dressings.
  return merge(
    prism(profile, { length: 0.62, color: cream }).scale([width / (2 * steps), rise, 1]),
    repeat(steps - 1, (i) => panel(0, (i + 0.16) * rise, 0.36,
      width * (steps - i - 0.52) / steps, rise * 0.73, brick)),
  );
}

function gableWindow(width, height) {
  return merge(
    block(0, 0, 0.41, width, height, 0.26, stone),
    crossWindow(width - 0.47, height - 0.38, cream).translate([0, 0.19, 0.54]),
    pediment(width + 0.52, width / 2, cream, 0.83).translate([0, height, 0.23]),
    pediment(width - 0.2, width / 3, stone, 0.1).translate([0, height + 0.08, 0.69]),
  );
}

function endGable() {
  return merge(
    gable(8.92, 9.2, 7),
    gableWindow(3.08, 3.19).translate([0, 0.56, 0]),
    windowBay(1.47, 1.94, stone, iron).translate([0, 5.42, 0.37]),
    sides.map((s) => merge(
      block(4.29 * s, 0, 0.19, 0.56, 3.64, 0.67, cream),
      windowBay(1.51, 2.71, stone, slate, "round").translate([2.57 * s, 0.61, 0.36]),
      box({ size: [0.82, 1.84, 0.46], at: [2.57 * s, 0.61, 0.6], topScale: 0.52, color: limestone }),
    )),
    box({ size: [0.84, 1.14, 0.67], at: [0, 9.2, 0], topScale: 0.21, color: stone }),
  );
}

function dormerRow(count, pitch) {
  const face = merge(
    gable(3.92, 4.86, 4),
    panel(0, 0.49, 0.41, 1.11, 1.89, iron),
    pediment(1.88, 0.86, cream, 0.58).translate([0, 2.38, 0.26]),
    block(0, 0.22, 0.37, 1.71, 0.22, 0.44, stone),
  );
  return repeat(count, (i) => face.translate([(i - (count - 1) / 2) * pitch, 0, 0]));
}

function entrance() {
  return merge(
    windowBay(3.5, 6.42, limestone, iron, "round"),
    repeat(4, (i) => panel((i - 1.5) * 0.63, 0.12, 0.09, 0.06, 5.4, zinc)),
    repeat(6, (i) => panel(0, i * 0.76 + 0.34, 0.13, 3.16, 0.06, zinc)),
    sides.map((s) => merge(
      block(s * 2.04, 0, 0.16, 0.71, 6.36, 0.77, limestone),
      repeat(6, (i) => panel(s * 2.04, 0.73 + i * 0.88, 0.6, 0.88, 0.31, cream)),
    )),
    block(0, 6.34, 0.27, 4.88, 0.49, 0.94, zinc),
    pediment(4.85, 1.34, stone, 0.86).translate([0, 6.83, 0.24]),
    // A projecting balcony on a corbel directly over the arched door.
    box({ size: [1.32, 1.04, 1.03], at: [0, 7.61, 0.52], topScale: 2, color: limestone, bottom: zinc }),
    block(0, 8.64, 0.76, 3.37, 0.28, 1.79, stone),
    repeat(7, (i) => box({ size: [0.14, 0.94, 0.19], at: [(i - 3) * 0.46, 8.92, 1.46], color: limestone, top: false })),
    block(0, 9.85, 0.75, 3.34, 0.23, 1.73, stone),
  );
}

function centralFacade() {
  const wing = merge(
    repeat(5, (i) => {
      const x = 4.42 + i * 4.18;
      return merge(
        crossWindow(2.81, 6.02, cream).translate([x, 1.4, 0]),
        crossWindow(2.81, 5.69, cream, 2).translate([x, 9.77, 0]),
        prism([[-0.59, 0.91], [0.59, 0.91], [0.5, 0.21], [0, -0.15], [-0.5, 0.21]],
          { length: 0.28, color: stone, at: [x, 8.07, 0.09] }),
        block(x + 2.09, 0.38, 0.12, 0.68, 15.91, 0.52, cream),
      );
    }),
    sides.map((s) => block(28 + 3.63 * s, 0.5, 0.16, 1.11, 15.72, 0.67, cream)),
    [1.38, 9.77].map((y) => repeat(4, (i) =>
      panel(28 + (i - 1.5) * 1.43, y, 0.05, 1.17, 5.69, iron))),
    block(28, 3.8, 0.32, 5.47, 0.46, 0.97, stone),
    block(28, 4.23, 0.42, 4.73, 2.23, 1.22, cream),
    crossWindow(3.62, 1.75, stone).translate([28, 4.47, 1.03]),
    block(28, 6.45, 0.43, 4.98, 0.38, 1.37, stone),
    endGable().translate([27.62, 16.56, 0]),
  );
  return merge(
    wing, wing.scale([-1, 1, 1]),
    block(0, 0, 0, 64.32, 1.04, 0.63, limestone),
    block(0, 16, 0, 64.68, 0.62, 1.37, stone),
    block(0, 15.71, 0.24, 64.28, 0.29, 0.75, cream),
    panel(0, 16.4, 0.71, 64.5, 0.17, cream),
    [4.4, 11.67, 13.56].map((y) => panel(0, y, 0.24, 63.18, 0.18, cream)),
    entrance().translate([0, 0, 0.34]),
    crossWindow(2.93, 5.85, cream, 2).translate([0, 9.71, 0]),
    dormerRow(5, 8.45).translate([0, 16.57, 0]),
    pediment(3.86, 2.3, cream, 0.84).translate([0, 19.21, 0]),
    windowBay(1.63, 2.44, stone, iron, "round").translate([0, 17.12, 0.43]),
    repeat(6, (i) => hippedDormer((i - 2.5) * 8.45, 21.47, -3.49, 1.13, zinc)),
  );
}

// The campanile has two clock faces, lower gables fore and aft, and
// a tall slate shaft between them carrying the glazed lookout.
function campanile() {
  const base = merge(
    box({ size: [8.52, 28.84, 8.52], color: brick, top: false }),
    [0, 8.91, 18.59, 28.51].map((y) => block(0, y, 0, 9.51, 0.5, 9.51, stone)),
    repeat(4, (i) => merge(
      block(4.04, 0.32, 4.04, 1.18, 28.65, 1.19, cream),
      block(0, 0.38, 4.37, 0.78, 28.54, 0.39, cream),
      sides.map((s) => [3.7, 12.06, 20.86].map((y) => merge(
        panel(s * 1.84, y, 4.3, 1.17, 2.84, stone),
        panel(s * 1.84, y + 0.24, 4.38, 0.79, 2.37, iron),
      ))),
    ).rotateY(i * Math.PI / 2)),
  );
  const crown = merge(
    block(0, 28.82, 0, 9.68, 0.72, 9.68, limestone),
    block(0, 29.54, 0, 8.78, 6.92, 8.78, stone),
    saddle(8.82, 8.72, 4.51, brick).rotateY(Math.PI / 2).translate([0, 36.46, 0]),
    repeat(4, (i) => merge(
      block(4.22, 29.45, 4.22, 0.69, 8.96, 0.7, cream),
      box({ size: [0.89, 1.51, 0.89], at: [4.22, 38.41, 4.22], color: stone, topScale: 0.08 }),
      block(0, 29.49, 4.43, 8.32, 0.55, 0.61, stone),
      sides.map((s) => crossWindow(1.86, 3.51, limestone).translate([s * 1.92, 31.05, 4.39])),
      panel(0, 30, 4.48, 7.67, 0.41, slate),
    ).rotateY(i * Math.PI / 2)),
    sides.map((s) => merge(
      gable(8.41, 6.51, 5).translate([0, 36.25, 4.42]),
      clock(3.25, slate, iron, gold).translate([0, 33.62, 4.78]),
      block(0, 37.76, 4.7, 2.21, 1.44, 0.36, stone),
      pediment(1.91, 0.77, cream).translate([0, 39.2, 4.73]),
    ).scale([1, 1, s])),
    lathe([[2.33, 38], [2.03, 43.13], [2.32, 43.48], [2.31, 45.42], [2.89, 45.57],
      [1.76, 46.7], [1.21, 47.76], [1.29, 48.62], [1.02, 49.12], [0, 49.72]], {
      sides: 8, color: (_, j) => [slate, zinc, iron, zinc, slate, slate, zinc, slate, iron][j],
    }),
    repeat(8, (i) => panel(0, 43.5, 2.18, 0.18, 1.91, limestone).rotateY(i * Math.PI / 4)),
    cylinder({ radius: 0.11, height: 2.31, sides: 5, at: [0, 49.36, 0], color: iron }),
    beam([-0.76, 50.96, 0], [0.76, 50.96, 0], { width: 0.11, color: zinc, ends: zinc }),
  );
  return merge(base, crown);
}

// Rear and courtyard faces use the same brick courses with shorter bays.
function range(width, depth, eaves, rise, bays, floors, street = false) {
  const pitch = width / bays, storey = eaves / floors;
  const windows = repeat(bays, (i) => repeat(floors, (j) =>
    panel((i - (bays - 1) / 2) * pitch, (j + 0.21) * storey, depth / 2 + 0.06,
      pitch * 0.54, storey * 0.64, iron)));
  return merge(
    box({ size: [width, eaves, depth], color: brick, top: false }),
    saddle(width, depth, rise, brick).translate([0, eaves, 0]),
    repeat(floors, (i) => block(0, storey * i + 0.24, 0, width + 0.16, 0.32, depth + 0.23, cream)),
    street ? null : windows, windows.rotateY(Math.PI),
  ).translate([0, 0, -depth / 2]);
}

function sideFaculty() {
  const terminal = merge(
    gable(6.6, 6.42, 6).translate([14, 8.29, 0]),
    gableWindow(2.26, 2.49).translate([14, 8.5, 0]),
    crossWindow(2.15, 4.93, cream).translate([14, 1.98, 0.17]),
    block(14, 1.86, 0.02, 6.43, 5.79, 0.27, cream),
    sides.map((s) => panel(14 + s * 2.11, 1.98, 0.19, 0.92, 4.93, iron)),
    sides.map((s) => block(14 + s * 3.01, 0.46, 0.12, 0.61, 7.24, 0.47, cream)),
    repeat(3, (i) => merge(
      crossWindow(2.12, 4.93, cream).translate([3.44 + i * 2.72, 1.98, 0]),
      panel(4.79 + i * 2.72, 1.98, 0.19, 0.41, 4.97, cream),
    )),
  );
  return merge(
    range(34.84, 9.2, 8.08, 5.84, 11, 2, true),
    block(0, 7.72, 0, 35.1, 0.58, 0.95, cream),
    block(0, 7.09, 0, 35.01, 0.49, 0.43, cream),
    block(0, 1.48, 0, 34.93, 0.38, 0.63, stone),
    terminal, terminal.scale([-1, 1, 1]),
    dormerRow(3, 5.96).scale(0.79).translate([0, 8.27, 0]),
    block(0, 0.6, 0.24, 4.41, 7.2, 0.36, cream),
    windowBay(3.21, 4.76, limestone, wood, "round").translate([0, 0.61, 0.42]),
    panel(0, 0.72, 0.51, 0.07, 4.31, iron),
    panel(0, 5.74, 0.49, 3.18, 1.46, stone),
    repeat(4, (i) => block(0, 0, 1.86 - i * 0.39, 3.96, 0.17 * (i + 1), 0.39, limestone)),
    range(34.84, 8.2, 10.36, 4.24, 12, 2).translate([0, 0, -28]),
    sides.map((s) => merge(
      range(18.8, 7.6, 9.5, 4.12, 6, 2).rotateY(s * Math.PI / 2).translate([s * 17.42, 0, -18.6]),
      repeat(3, (i) => crossWindow(1.7, 4.92, stone).translate([(i - 1) * 2.62, 1.88, 17.42]))
        .rotateY(s * Math.PI / 2).translate([0, 0, -4.6]),
      block(s * 14.28, 8.42, -20.1, 1.08, 6.35, 1.56, brick),
      block(s * 14.28, 14.68, -20.1, 1.3, 0.51, 1.85, stone),
    )),
  );
}

function buildingA() {
  const faculty = sideFaculty();
  return merge(
    centralFacade(),
    box({ size: [64, 16.4, 12], at: [0, 0, -6], color: cream, top: false }),
    saddle(64, 12, 8.71, brick).translate([0, 16.4, -6]),
    gable(10.75, 9.36, 7).rotateY(-Math.PI / 2).translate([-32, 16.35, -6]),
    windowBay(1.36, 2.68, stone, iron).rotateY(-Math.PI / 2).translate([-32.39, 18.84, -6]),
    repeat(17, (i) => repeat(3, (j) => panel((i - 8) * 3.7, 1.08 + j * 5.4, 12.06, 1.95, 3.75, iron)))
      .rotateY(Math.PI),
    range(64, 9, 15.36, 5.97, 23, 3).translate([0, 0, -25]),
    repeat(11, (i) => hippedDormer((i - 5) * 5.46, 16.86, 32.87, 1.34, cream)).rotateY(Math.PI),
    [-28.5, 0, 28.5].map((x) =>
      range(13, 7, 14.47, 5.31, 4, 3).rotateY(Math.PI / 2).translate([x + 3.5, 0, -18.5])),
    sides.map((s) => repeat(3, (i) => repeat(3, (j) =>
      panel((i - 1) * 3.56, 1.41 + 5.34 * j, 32.06, 2.05, 3.76, iron)))
      .rotateY(s * Math.PI / 2).translate([0, 0, -6])),
    campanile().translate([36.24, 0, -4.21]),
    // In plan, the western and eastern courts are shifted in opposite
    // directions. Short galleries join them to the higher reading rooms.
    faculty.translate([-59.42, 0, 22]),
    range(10.03, 9, 10.1, 3.59, 3, 2).translate([-37, 0, -3.2]),
    faculty.translate([59.42, 0, -13]),
    range(10.03, 9, 10.1, 3.59, 3, 2).translate([37, 0, -16]),
  );
}

// Short modules for the approach from Roosevelt, also usable on the lawns.
function steps() {
  const rail = merge(
    block(0, 0, 0, 7.36, 0.4, 0.51, limestone),
    arcade(8, 0.89, 0.83, 0.16, 0.33, stone).translate([0, 0.4, 0]),
    block(0, 1.23, 0, 7.4, 0.17, 0.46, zinc),
    block(3.56, 0, 0, 0.48, 1.35, 0.59, limestone),
  );
  const pier = merge(
    block(0, 0, 0, 0.94, 0.41, 0.94, limestone),
    box({ size: [0.85, 0.24, 0.85], topScale: 0.81, at: [0, 0.41, 0], color: stone }),
    block(0, 0.65, 0, 0.68, 1.44, 0.68, stone),
    panel(0, 0.78, 0.37, 0.45, 1.16, limestone),
    block(0, 2.06, 0, 0.81, 0.19, 0.81, limestone),
    block(0, 2.25, 0, 1.06, 0.16, 1.06, stone),
    box({ size: [0.93, 0.17, 0.93], topScale: 0.47, at: [0, 2.41, 0], color: zinc }),
  );
  return merge(
    sides.map((s) => merge(
      pier.translate([s * 2.73, 0, 0]),
      rail.scale([s, 1, 1]).translate([s * 6.79, 0, 0]),
      beam([s * 2.15, 1.17, 0.15], [s * 2.15, 1.91, -1.8], { width: 0.066, color: iron }),
      block(s * 2.15, 0, 0.15, 0.067, 1.21, 0.067, iron),
      block(s * 2.15, 0.81, -1.8, 0.067, 1.13, 0.067, iron),
    )),
    repeat(6, (i) => block(0, 0, 0.22 - i * 0.42, 4.8, 0.16 * (i + 1), 0.42, limestone)),
  );
}

function brickColumn() {
  return merge(
    block(0, 0, 0, 0.86, 0.69, 0.86, limestone),
    box({ size: [0.85, 0.16, 0.85], at: [0, 0.69, 0], color: stone, topScale: 0.74 }),
    block(0, 0.85, 0, 0.61, 2.97, 0.61, wine),
    repeat(3, (i) => block(0, 1.21 + 0.86 * i, 0, 0.67, 0.38, 0.67, limestone)),
    block(0, 3.78, 0, 0.74, 0.21, 0.74, stone),
    block(0, 3.99, 0, 0.91, 0.13, 0.91, zinc),
  );
}

export const solboschMain = [
  { id: "building-a", name: "Bâtiment A · avenue Franklin Roosevelt", build: buildingA },
  { id: "faculty-steps", name: "Perron de la faculté de Droit", build: steps },
  { id: "brick-column", name: "Colonne de la pelouse du Solbosch", build: brickColumn },
];
