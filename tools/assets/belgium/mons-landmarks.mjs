// Historic Mons. Dimensions in metres, with some details thickened to
// preserve the silhouette at the scale of the surrounding city.
import { Mesh, beam, box, cylinder, lathe, merge, prism, repeat } from "../modeling/index.mjs";
import {
  arcade, block, clock, saddle, sides, dormer, hippedDormer, lancet, panel, pediment, windowBay, windowCross,
  brick, copper, cream, glass, gold, iron, limestone, slate, stone, wine, wood, zinc,
} from "./masonry.mjs";

function around(mesh, count = 4) {
  return repeat(count, (i) => mesh.rotateY(i * 2 * Math.PI / count));
}

function vane(y, size) {
  return merge(
    lathe([[0.16, 0], [0.12, 2.5], [0.4, 3], [0.13, 3.4], [0.1, 5.2], [0, 5.8]], { sides: 6, color: gold }),
    prism([[-0.65, 4], [1.9, 3.86], [1.35, 4.5], [1.9, 5.2], [-0.65, 4.93]], { length: 0.15, color: gold }),
  ).scale(size).translate([0, y, 0]);
}

function belfryRoof() {
  // Four small bulbs flank the central swelling roof and its open lantern.
  const corner = merge(
    lathe([[1.25, 0], [0.8, 1], [1.7, 2.6], [1.7, 3.8], [0.7, 5.45], [0.1, 6.3]], { sides: 7, color: slate }),
    cylinder({ at: [0, 6, 0], radius: 0.3, height: 1.65, radiusTop: 0, sides: 5, color: gold }),
  );
  const gable = merge(
    block(0, 0, -1.6, 4.2, 4.7, 3.2, stone),
    windowBay(2.5, 3.6, cream, iron, "round").translate([0, 0.8, 0]),
    pediment(5.1, 1.6, cream, 3.5).translate([0, 4.7, -1.6]),
    pediment(3.9, 1.1, stone).translate([0, 4.7, 0]),
  );
  return merge(
    box({ at: [0, 53, 0], size: [15.2, 6.6, 15.2], topScale: 0.35, color: slate }),
    around(gable.translate([0, 53.6, 6.75])),
    around(corner.translate([5.44, 53.1, 5.44])),
    lathe([
      [2.8, 58.9], [2.6, 60], [3.3, 60.5], [2.8, 61.5], [3.7, 62.3], [4.25, 64.4],
      [4.1, 66.9], [2.66, 70.7], [2.33, 72.9], [2.65, 73.3], [0, 73.3],
    ], { color: (side, band) => [1, 8].includes(band) ? zinc : slate }),
    around(merge(
      windowBay(1.38, 2.2, zinc, iron, "round").translate([0, 66.1, 4.18]),
      block(0, 66.1, 3.62, 1.4, 2.25, 1.12, slate),
    )),
    around(block(0, 73.25, 2.03, 0.32, 3.74, 0.32, iron), 8),
    lathe([[0, 76.9], [3.05, 76.9], [2.6, 77.8], [1.8, 78.1], [0.27, 81.7]], { sides: 8, color: slate }),
    around(cylinder({ at: [0, 77, 2.58], radius: 0.23, height: 1.67, radiusTop: 0, sides: 4, color: gold })),
    vane(81.2, 1),
  );
}

export function belfry() {
  const section = (width, y, height, color) => block(0, y, 0, width, height, width, color);
  const bay = (width, height, y) => merge(
    windowBay(width, height, cream, iron, "round"),
    windowCross(width, height, zinc, true),
    block(0, -0.3, 0, width + 0.5, 0.34, 0.68, cream),
  ).translate([0, y, 6.5]);
  const face = merge(
    windowBay(2.9, 5.9, cream, wood, "round").translate([0, 0, 6.5]),
    bay(3.1, 6.55, 9.3), bay(3.2, 6.32, 24.7),
    pediment(5.3, 1.4, cream, 0.88).translate([0, 31.15, 6.5]),
    clock(2.71, cream, iron, iron).translate([0, 35.6, 6.51]),
    windowBay(6.6, 7.57, cream, iron, "round").translate([0, 43.49, 6.5]),
    repeat(5, (i) => {
      const w = i === 4 ? 2.75 : 3, y = 44 + i * 1.12;
      return new Mesh().quad([-w, y, 6.97], [w, y, 6.97], [w, y + 0.37, 6.51], [-w, y + 0.37, 6.51], zinc);
    }),
    block(0, 42.8, 7.04, 13.95, 0.29, 0.33, cream),
    repeat(11, (i) => panel(i - 5, 41.56, 6.64, 0.5, 1.36, limestone)),
  );
  const corner = merge(
    block(0, 0, 0, 2.1, 19.8, 2.1, limestone),
    block(0, 19.9, 0, 1.99, 19.75, 1.99, cream),
    block(0, 40.1, 0, 1.65, 12.45, 1.65, limestone),
    ...[16.9, 37, 51].map((y) => block(0, y, 0, 2.37, 0.61, 2.37, cream)),
  );
  return merge(
    section(13, 0, 53, stone), around(face), around(corner.translate([5.84, 0, 5.84])),
    section(14.55, 0, 1.05, limestone), section(13.45, 6.25, 0.39, cream),
    ...[19.8, 40.28, 52.56].map((y) => merge(
      section(14.3, y - 1.07, 0.93, limestone), section(15.3, y - 0.36, 0.55, cream),
      section(15.61, y + 0.19, 0.29, zinc),
    )),
    belfryRoof(),
  );
}

function townHallLantern() {
  const opening = merge(
    block(1.22, 0, 2.96, 0.39, 4.52, 0.39, copper),
    prism([[-1.28, 4.58], [-1.28, 3.1], [-0.73, 3.82], [0, 4.02], [0.73, 3.82],
      [1.28, 3.1], [1.28, 4.58]], { length: 0.34, color: copper }).translate([0, 0, 2.95]),
  );
  return merge(
    lathe([
      [3.23, 24.7], [3.23, 32.8], [3.75, 33.65], [3.86, 34.05], [3.3, 34.2], [3.3, 35.4], [0, 35.4],
    ], { sides: 8, color: (side, band) => [2, 4].includes(band) ? "farm.fir" : copper }),
    around(merge(
      clock(0.98, iron, iron, cream).translate([0, 31.52, 2.988]),
      panel(0, 28.1, 3.01, 1.68, 1.65, "farm.fir"),
    )),
    around(opening.translate([0, 35.3, 0]), 8),
    lathe([
      [0, 39.83], [3.3, 39.83], [3.3, 40.94], [3.89, 41.32], [3.89, 41.76], [3.07, 42.24],
      [2.78, 42.82], [1, 43.62], [0.19, 44],
    ], { sides: 8, color: (side, band) => [1, 4].includes(band) ? "farm.fir" : copper }),
    vane(43.85, 0.84),
  );
}

// Three different folds keep the flags readable both from the square and from above.
function flag(x, stripes) {
  const cloth = new Mesh();
  const point = (i, bottom) => [
    x + i * 0.45, 3.34 - 1.94 * bottom - i * 0.22, 1.28 - bottom * 0.46 + (i % 2) * 0.35,
  ];
  for (const [i, color] of stripes.entries()) {
    const a = point(i, 0), b = point(i, 1), c = point(i + 1, 1), d = point(i + 1, 0);
    cloth.quad(a, b, c, d, color).quad(d, c, b, a, color);
  }
  return merge(beam([x, 0, 0], [x, 3.55, 1.36], { width: 0.1, color: gold, ends: gold }), cloth);
}

function townHallBalcony() {
  return merge(
    block(0, 0, 0.74, 8.33, 0.37, 1.9, zinc),
    block(0, 1.41, 1.53, 8.11, 0.12, 0.15, gold),
    repeat(21, (i) => panel((i - 10) * 0.39, 0.37, 1.54, 0.13, 1.08, iron)),
    sides.map((s) => block(s * 3.9, 0.37, 0.7, 0.15, 1.15, 1.47, iron)),
    flag(-3.05, [gold, gold, gold]), flag(-0.74, [iron, gold, "coast.red"]),
    flag(1.73, ["coast.red", "trim", "trim"]),
  ).translate([0, 8.84, 7.5]);
}

export function townHall() {
  // A real passage connects the square to the court between the eight lower bays.
  const pointed = (h) => merge(windowBay(2.76, h, cream, iron, "pointed"), windowCross(2.76, h, stone, true));
  const facade = merge(
    repeat(10, (i) => {
      const x = (i - 4.5) * 3.3;
      return merge(
        pointed(6.56).translate([x, 10.1, 0]),
        Math.abs(x) > 3 && pointed(5.41).translate([x, 2.29, 0]),
        ...[-0.74, 0, 0.74].map((dx) => panel(x + dx, 17.12, 0.07, 0.35, 1.32, limestone)),
      );
    }),
    repeat(11, (i) => block(i * 3.3 - 16.5, 9.93, 0, 0.35, 9.05, 0.54, cream)),
    ...[-11.55, -4.95, 4.95, 11.55].map((x) => dormer(2.22, 2.3, zinc).translate([x, 19.54, -0.65])),
  );
  const court = merge(
    repeat(10, (i) => {
      const x = (i - 4.5) * 3.3;
      return merge(
        lancet(x, 10.96, 0.06, 2.02, 5.84, glass),
        panel(x, 11, 0.09, 0.16, 5.7, cream),
        Math.abs(x) > 3 && lancet(x, 2.6, 0.06, 2.18, 5.13, iron),
      );
    }),
    ...[-11.55, -4.95, 4.95, 11.55].map((x) => hippedDormer(x, 20.25, -0.26, 2.15, zinc)),
  );
  return merge(
    sides.map((s) => merge(
      block(s * 9.99, 0, 0, 13.02, 8.57, 15, stone),
      block(s * 10, 0, 0, 13.22, 1.35, 15.41, limestone),
    )),
    arcade(1, 6.5, 8.57, 0.52, 15.18, limestone),
    block(0, 8.57, 0, 33, 10.68, 15, stone),
    block(0, 9.5, 0, 33.36, 0.46, 15.59, cream),
    block(0, 18.87, 0, 33.48, 0.71, 15.85, limestone),
    facade.translate([0, 0, 7.5]),
    court.rotateY(Math.PI).translate([0, 0, -7.5]),
    around(repeat(4, (i) => merge(
      windowBay(1.86, 4.42, limestone, glass, "pointed").translate([(i - 1.5) * 3.12, 11, 16.5]),
      panel((i - 1.5) * 3.12, 3.8, 16.55, 1.16, 2.21, iron),
    )).rotateY(Math.PI / 2), 2),
    saddle(33.1, 15.67, 9.3, brick).translate([0, 19.58, 0]),
    sides.map((s) => beam([s * 16.42, 19.44, 7.75], [s * 16.42, 29.39, -0.3],
      { width: 0.43, color: stone, ends: stone })),
    townHallBalcony(), townHallLantern(),
  );
}

// A narrow double lancet in each side chapel and clerestory.
function tracery(width, height) {
  return merge(
    lancet(0, 0, 0.05, width, height, iron),
    panel(0, 0, 0.09, 0.19, height - 0.65, stone),
    panel(0, height * 0.68, 0.11, width, 0.15, zinc),
  );
}

function flyingButtress() {
  // Upper and lower edges taper apart towards the nave, leaving sky below.
  return merge(
    block(0, 0, 14.48, 1.07, 18.33, 2.45, stone),
    box({ at: [0, 18.33, 14.48], size: [1.32, 4.7, 1.38], topScale: 0, color: zinc }),
    prism([[6.4, 25.32], [7, 21.74], [10, 20.48], [13.7, 16.25], [13.7, 18.31]],
      { length: 0.71, color: stone }).rotateY(-Math.PI / 2),
  );
}

function churchSide() {
  // Draw the aisle facing +z, with the six nave bays on the right and the five choir bays left.
  const bay = merge(
    tracery(4.14, 9.35).translate([0, 3.14, 14.5]),
    tracery(4.28, 8.53).translate([0, 17.57, 6.5]),
    prism([[-3.25, 0], [3.25, 0], [0, 3.95]], { length: 8.61, color: slate, ends: limestone })
      .translate([0, 13.35, 10.77]),
    flyingButtress().translate([3.25, 0, 0]),
  );
  return merge(
    repeat(6, (i) => bay.translate([9.75 + i * 6.5, 0, 0])),
    repeat(5, (i) => bay.translate([-9.75 - i * 6.5, 0, 0])),
    flyingButtress().translate([-39, 0, 0]),
    tracery(3.83, 10.55).translate([53.15, 15.88, 10.36]),
    tracery(4.44, 9.11).translate([48.25, 4, 14.5]),
    pediment(6.2, 3.4, slate, 8.44).translate([48.42, 13.35, 10.62]),
    windowBay(8.82, 16.67, cream, glass, "pointed").translate([0, 8.4, 16]),
    ...[-2.2, 0, 2.2].map((x) => panel(x, 8.62, 16.14, 0.23, 14.55 - Math.abs(x), limestone)),
    windowBay(4.1, 6.68, stone, wood, "pointed").translate([0, 0, 16]),
    sides.map((s) => merge(
      block(5.96 * s, 0, 16.16, 1.62, 29.64, 2.11, stone),
      box({ at: [5.96 * s, 29.64, 16.16], size: [1.66, 5.41, 1.77], topScale: 0, color: zinc }),
    )),
    pediment(13.45, 9.68, limestone, 0.54).translate([0, 27.1, 16.48]),
    lancet(0, 28.1, 16.81, 2.9, 5.45, zinc),
  );
}

function apse() {
  const chapel = merge(
    cylinder({ at: [0, 0, 11.74], radius: 3.66, height: 13.52, color: limestone }),
    cylinder({ at: [0, 13.52, 11.74], radius: 3.86, height: 4.45, radiusTop: 0, color: slate }),
    ...[-1, 0, 1].map((i) => lancet(0, 3.38, 3.44, 1.95, 8.87, iron)
      .rotateY(i * Math.PI / 4).translate([0, 0, 11.74])),
    tracery(2.36, 8.24).translate([0, 18, 6.48]),
  );
  return merge(
    cylinder({ radius: 11.7, height: 13.42, sides: 14, color: limestone }),
    cylinder({ radius: 6.63, height: 27.1, sides: 14, color: limestone }).rotateY(Math.PI / 14),
    cylinder({ at: [0, 27.1, 0], radius: 6.93, height: 10, radiusTop: 0, sides: 14, color: slate })
      .rotateY(Math.PI / 14),
    repeat(7, (i) => chapel.rotateY(Math.PI + (i - 3) * Math.PI / 7)),
    repeat(6, (i) => flyingButtress().rotateY(Math.PI + (i - 2.5) * Math.PI / 7)),
  ).translate([0, 0, -39]);
}

function westPortal() {
  return merge(
    block(0, 0, -4.4, 20.72, 30, 8.8, limestone),
    block(0, 29.74, -4.4, 21.37, 0.66, 9.35, stone),
    block(0, 13.86, -4.4, 21.08, 0.69, 10.52, stone),
    sides.map((s) => tracery(1.71, 8.75).translate([s * 12.32, 3.71, -6.3])),
    box({ at: [0, 30.4, -4.4], size: [21.37, 4.01, 9.35], topScale: 0.39, color: slate }),
    windowBay(10.21, 12.62, stone, zinc, "round"),
    windowBay(8.84, 11.4, cream, stone, "round").translate([0, 0, 0.18]),
    windowBay(6.64, 12.46, stone, iron, "pointed").translate([0, 14.92, 0]),
    repeat(5, (i) => panel((i - 2) * 1.06, 15, 0.12, 0.25, 11.7 - Math.abs(i - 2), stone)),
    sides.map((s) => merge(
      windowBay(3.2, 6.48, limestone, wine, "round").translate([s * 1.8, 0, 0.36]),
      block(s * 6.17, 0, 0.95, 2.89, 32.4, 4.14, stone),
      repeat(3, (i) => block(s * 6.17, 7.25 + 8.84 * i, 0.95, 3.2, 0.41, 4.47, limestone)),
      box({ at: [s * 6.17, 32.4, 0.95], size: [3.1, 1.36, 4.51], topScale: 0, color: slate }),
    )),
  ).translate([0, 0, 57.8]);
}

export function collegiateChurch() {
  const side = churchSide().scale([-1, 1, 1]).rotateY(Math.PI / 2);
  return merge(
    block(0, 0, 6.25, 29, 13.35, 90.5, limestone),
    block(0, 0, 5.7, 13, 27.1, 89.4, limestone),
    pediment(13.46, 10, slate, 90).translate([0, 27.1, 6]),
    block(0, 0, 0, 32, 27.12, 13, limestone),
    saddle(32.47, 13.5, 9.96, stone).translate([0, 27.12, 0]),
    lathe([[2.32, 33.65], [2, 37.25], [2.28, 38], [1.58, 38.51], [1.51, 40.2], [0, 48.51]],
      { sides: 8, color: (s, band) => band === 1 ? zinc : slate }),
    side, side.scale([-1, 1, 1]),
    around(tracery(4.56, 8.53).translate([11.34, 17.57, 6.5]), 2),
    around(tracery(4.56, 8.53).translate([-11.34, 17.57, 6.5]), 2),
    westPortal(), apse(),
  );
}
