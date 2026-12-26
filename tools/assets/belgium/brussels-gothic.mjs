// The hall has an off-axis square tower that becomes an open octagon. Across
// the square the King's House is symmetrical, with a much shorter lantern.
import { beam, box, cylinder, lathe, merge, prism, repeat } from "../modeling/index.mjs";
import {
  arcade, block, brick, clock, copper, cream, gold, hippedDormer, iron, lancet,
  limestone, panel, saddle, sides, slate, stone, windowBay, zinc,
} from "./masonry.mjs";

function pinnacle(radius, height, color) {
  return lathe([[radius, 0], [radius * 1.24, height * 0.1], [radius * 1.24, height * 0.23], [0, height]],
    { sides: 4, color: (_, band) => band === 1 ? stone : color });
}

// One pier on each corner, a pierced arch on each facet of the lantern.
// Leave a clear line of sight through the tower even when seen from above.
function lantern(radius, height, color) {
  const offset = radius * Math.cos(Math.PI / 8);
  const half = radius * Math.sin(Math.PI / 8);
  const cell = merge(
    box({ size: [0.64, height, 0.68], at: [half, 0, offset], top: false, color }),
    panel(0, height - 1.94, offset + 0.35, 0.27, 1.47, stone),
    panel(0, height - 0.19, offset + 0.63, half * 1.24, 0.55, color),
    prism([[-half, 0], [0, 1.5], [half, 0], [half, 2.45], [-half, 2.45]],
      { length: 0.58, at: [0, height - 2.45, offset], color }),
    sides.map((s) => panel(0, 0, 0.085, 0.16, height - 0.85, stone).scale([1, 1, s]).translate([0, 0, offset])),
  );
  return merge(
    repeat(8, (i) => cell.rotateY(i * Math.PI / 4)),
    cylinder({ radius: radius + 0.64, height: 1.1, at: [0, height - 0.45, 0], color: stone, bottom: stone }),
  );
}

function weatherVane() {
  // Angular, gilded silhouette of the raised sword and wing.
  return merge(
    lathe([[0, 0], [0.94, 0.2], [0.39, 0.56], [0.7, 1.5], [0.32, 2], [0.45, 2.42], [0, 2.8]],
      { sides: 6, color: gold }),
    prism([[0.2, 1.2], [1.32, 1.94], [1.75, 3.3], [0.62, 2.36]], { length: 0.24, color: gold }),
    beam([-0.37, 1.53, 0], [-1.12, 2.13, 0], { width: 0.28, color: gold }),
    beam([-1.28, 1.74, 0], [-0.74, 4, 0], { width: 0.18, color: gold, ends: gold }),
  );
}

function hallTower() {
  const shaft = merge(
    box({ size: [9, 36, 9], color: cream, top: false }),
    [6, 12, 19.7, 27.5, 35.6].map((y) =>
      box({ size: [9.44, 0.56, 9.44], at: [0, y, 0], color: stone, bottom: stone })),
    windowBay(4.93, 5.95, stone, iron, "pointed").translate([-0.49, 0, 4.5]),
    // Banners hang against the two sides of the masonry below the lantern.
    [iron, gold, brick].map((color, i) => panel(-3.52 + i * 0.53, 14 - 0.23 * i, 4.63, 0.53, 5.5, color)),
    panel(3.55, 13.62, 4.63, 1.38, 5.5, "port.navy"),
    panel(3.55, 15.44, 4.67, 0.74, 0.76, gold),
    // Omit openings hidden by the wings or their roof.
    repeat(4, (side) => merge(
      [6.9, 13.42, 21, 28.5].filter((y) => side === 0 || (side !== 2 && y > 20)).map((y) => sides.map((s) => merge(
        lancet(1.74 * s, y, 4.56, 1.8, 5.08, iron),
        panel(1.74 * s, y, 4.64, 0.2, 4.42, stone),
      ))),
      box({ size: [0.75, 35.9, 0.76], at: [4.42, 0, 4.42], color: cream }),
    ).rotateY(side * Math.PI / 2)),
    box({ size: [10.26, 1.2, 10.26], at: [0, 36, 0], color: cream, bottom: stone }),
  );
  const turret = merge(
    cylinder({ radius: 0.84, height: 9.6, sides: 4, color: cream, top: false }),
    cylinder({ radius: 1.06, height: 0.6, sides: 4, at: [0, 4.1, 0], color: stone, bottom: stone }),
    pinnacle(0.9, 5.48, cream).translate([0, 9.6, 0]),
  );
  return merge(
    shaft,
    lantern(4.44, 12.35, cream).translate([0, 37, 0]),
    lantern(3.88, 11.6, cream).translate([0, 50, 0]),
    lantern(3.32, 8.6, cream).translate([0, 62.25, 0]),
    repeat(4, (i) => merge(
      turret.translate([4.32, 37.2, 4.32]),
      beam([4.32, 45, 4.32], [2.88, 47.55, 2.88], { width: 0.52, color: cream }),
      turret.scale(0.74).translate([0, 49.9, 4.68]),
      beam([0, 55.8, 4.68], [0, 57.3, 3.47], { width: 0.42, color: cream }),
    ).rotateY(i * Math.PI / 2)),
    // The stone ribs stand clear of the inner slate cone.
    cylinder({ radius: 3.28, height: 20.68, radiusTop: 0.25, at: [0, 71.4, 0], color: slate }),
    repeat(8, (i) => beam([0, 71.44, 3.48], [0, 91.9, 0.35],
      { width: 0.54, color: cream }).rotateY(i * Math.PI / 4 + Math.PI / 8)),
    [72.1, 76.8, 81.5, 86.2].map((y) =>
      cylinder({ radius: 3.98 - 0.16 * (y - 72.1), height: 0.34, at: [0, y, 0], color: stone })),
    weatherVane().translate([0, 92, 0]),
  );
}

// Read the rhythm of the sculpted niches at flight scale. The narrow
// canopy and sill project beyond a darker stone recess.
function niche(x, y, z) {
  return merge(
    lancet(x, y, z, 0.71, 3.43, stone),
    lancet(x, y + 0.28, z + 0.04, 0.41, 2.26, "trim"),
    box({ size: [0.95, 1.48, 0.81], at: [x, y + 2.79, z], topScale: 0, color: cream, bottom: stone }),
    box({ size: [0.45, 0.43, 0.58], at: [x, y - 0.41, z], topScale: 1.88, color: stone }),
  );
}

function hallWing(count, length) {
  const span = length / count;
  return merge(
    arcade(count, span, 5.6, 0.52, 0.86, cream).translate([0, 0, 7.72]),
    [5.56, 12.25, 19.4].map((y) => block(0, y, 7.1, length - 0.09, 0.72, 2.68, cream)),
    [5.71, 12.49, 19.68].map((y) => panel(0, y, 8.49, length, 0.31, stone)),
    block(0, 20.86, 8.23, length, 0.18, 0.37, cream),
    repeat(count * 2, (i) => box({
      size: [0.23, 0.78, 0.29], at: [(i + 0.5) * span / 2 - length / 2, 20.12, 8.23],
      color: cream, top: false,
    })),
    repeat(count, (i) => {
      const x = (i - (count - 1) / 2) * span;
      return merge(
        lancet(x, 0.3, 5.55, span * 0.62, 4.5, iron),
        [7, 13.4].map((y) => merge(
          lancet(x, y, 7.04, span * 0.66, 5.05, iron),
          panel(x, y, 7.1, 0.18, 4.64, cream),
          panel(x, y + 3.03, 7.15, span * 0.68, 0.2, stone),
        )),
        box({ size: [0.61, 14.1, 0.66], at: [x - span / 2, 6.27, 7.24], color: cream }),
        niche(x - span / 2, 8.42, 7.67),
        box({ size: [0.74, 2.16, 0.75], at: [x - span / 2, 20.1, 8.12], topScale: 0, color: cream }),
        repeat(4, (j) => {
          const y = 1.3 + j * 2.95;
          return hippedDormer(x + (j % 2) * 0.85, y + 20, 7 - y * 7 / 13, 1.48 - j * 0.14, limestone);
        }),
      );
    }),
  );
}

function rearWing(width, depth, floors, bays) {
  const h = floors * 5.6;
  return merge(
    box({ size: [width, h, depth], color: stone, top: false }),
    box({ size: [width + 0.34, 0.56, depth + 0.46], at: [0, h - 0.4, 0], color: cream, bottom: stone }),
    saddle(width, depth, 6, cream).translate([0, h + 0.16, 0]),
    sides.map((s) => repeat(bays, (i) => {
      const x = width * ((i + 0.5) / bays - 0.5);
      return merge(
        repeat(floors, (j) => panel(x, j * 5.6 + 1.1, depth / 2 + 0.06, 1.8, 3.28, iron)),
        i % 2 ? hippedDormer(x, h + 1.1, depth / 2 - 0.74, 1.3, cream) : null,
      );
    }).scale([1, 1, s])),
  );
}

export function townHall() {
  // A longer east wing and narrower west wing around the square shaft.
  const corner = merge(
    cylinder({ radius: 2.03, height: 32.6, color: cream }),
    [6, 19.5, 26.4].map((y) =>
      cylinder({ radius: 2.45, height: 0.86, at: [0, y, 0], color: stone, bottom: stone })),
    pinnacle(2.15, 7.6, cream).translate([0, 32.6, 0]),
    [8.8, 14, 21.3, 28.4].map((y) => lancet(0, y, 1.93, 0.54, 2.25, iron)),
  );
  return merge(
    box({ size: [68, 5.6, 12.5], at: [0, 0, -0.75], color: stone, top: false }),
    box({ size: [68, 14.4, 14], at: [0, 5.6, 0], color: cream, top: false, bottom: stone }),
    saddle(68, 14, 13, stone).translate([0, 20, 0]),
    hallWing(10, 34).translate([-17, 0, 0]),
    hallWing(7, 25).translate([21.5, 0, 0]),
    hallTower().translate([4.5, 0, 4.14]),
    clock(1.38, iron, stone, gold).translate([-34, 13, 9.36]),
    sides.map((s) => merge(
      corner.translate([s * 34, 0, 7.38]),
      rearWing(25, 10, 3, 7).rotateY(Math.PI / 2).translate([s * 29, 0, -19.5]),
      repeat(3, (i) => repeat(3, (j) =>
        lancet(i * 3.6 - 3.6, 1.1 + 6.6 * j, 34.06, 1.54, 4.3, iron))).rotateY(s * Math.PI / 2),
    )),
    rearWing(68, 10, 3, 17).translate([0, 0, -37]),
    sides.map((s) => repeat(2, (i) => repeat(3, (j) =>
      panel(i * 3.8 - 1.9, 1.1 + 5.6 * j, 34.06, 1.54, 3.3, iron)))
      .rotateY(s * Math.PI / 2).translate([0, 0, -37])),
    repeat(11, (i) => {
      const x = (i - 5) * 4.1;
      return merge(
        repeat(3, (j) => panel(x, 1.3 + 6.3 * j, 7.06, 2, 3.34, iron)),
        hippedDormer(x, 22.7, 5.55, 1.54, cream),
      ).rotateY(Math.PI);
    }),
  );
}

function kingTower() {
  const cap = lathe([[2.46, 0], [1.73, 1.16], [1.36, 2.92], [1.42, 3.8], [0.61, 4.93],
    [0.74, 5.12], [0.65, 6.27], [0.86, 6.46], [0, 7.24]], {
    sides: 8, color: (_, band) => [1, 3, 5].includes(band) ? zinc : slate,
  });
  return merge(
    block(0, 6.65, 7.12, 4.62, 18.18, 3.76, stone),
    sides.map((s) => block(s * 2.13, 0, 8.28, 0.71, 6.72, 1.48, stone)),
    sides.map((s) => merge(
      block(s * 2.17, 7.07, 9.01, 0.45, 18.21, 0.57, stone),
      pinnacle(0.35, 1.82, copper).translate([s * 2.17, 25.31, 9.01]),
      niche(s * 2.17, 17.12, 9.35),
    )),
    [7.6, 13.42, 19.33].map((y) => sides.map((s) => merge(
      windowBay(1.87, 4.71, limestone, iron, "pointed").translate([s * 0.94, y, 9]),
      panel(s * 0.94, y + 2.11, 9.18, 1.57, 0.12, stone),
    ))),
    [12.49, 18.36, 24.36].map((y) => block(0, y, 7.41, 5.34, 0.96, 4.23, limestone)),
    lantern(2.06, 4.66, stone).translate([0, 25.31, 7.21]),
    cap.translate([0, 30.6, 7.21]),
    cylinder({ radius: 0.084, height: 3.63, at: [0, 37.47, 7.21], color: iron, sides: 5 }),
    prism([[-0.66, 0], [0.99, 0.25], [-0.66, 0.51]], { length: 0.12, at: [0, 40, 7.21], color: gold }),
  );
}

function kingGallery() {
  // Nine arches on the square, subdivided into pairs only on the loggia.
  return merge(
    arcade(9, 3.6, 5.98, 0.46, 0.65, stone).translate([0, 0, 8.21]),
    arcade(18, 1.8, 5.43, 0.3, 0.43, stone).translate([0, 6.96, 8.21]),
    [5.98, 12.39, 18.15].map((y) => merge(
      block(0, y, 7.37, 33.26, 1.03, 2.71, limestone),
      panel(0, y + 0.17, 8.77, 33.2, 0.62, stone),
      repeat(18, (i) => lancet((i - 8.5) * 1.8, y + 0.21, 8.81, 0.86, 0.56, zinc)),
      repeat(10, (i) => panel((i - 4.5) * 3.6, y - 0.09, 8.89, 0.37, 1.16, cream)),
    )),
    repeat(10, (i) => {
      const x = (i - 4.5) * 3.6;
      return merge(
        box({ size: [0.48, 0.64, 0.68], at: [x, 4.18, 8.26], color: limestone, topScale: 1.67 }),
        box({ size: [0.37, 0.51, 0.54], at: [x, 11.17, 8.25], color: limestone, topScale: 1.66 }),
        box({ size: [0.43, 1.25, 0.44], at: [x, 19.17, 8.7], topScale: 0, color: stone }),
      );
    }),
    repeat(9, (i) => {
      const x = (i - 4) * 3.6;
      return merge(
        [0.48, 7.12].map((y) => merge(
          lancet(x, y, 6.24, 2.94, 5.12, iron),
          panel(x, y, 6.3, 0.18, 4.66, stone),
          panel(x, y + 3.26, 6.34, 2.98, 0.2, stone),
        )),
        sides.map((s) => merge(
          lancet(x + 0.88 * s, 13.61, 7.79, 1.33, 4.17, iron),
          panel(x + 0.88 * s, 15.58, 7.84, 1.35, 0.19, stone),
        )),
      );
    }),
  );
}

function kingGables() {
  return sides.map((s) => repeat(4, (i) => {
    const x = s * (3.77 + 3.51 * i);
    return merge(
      prism([[-0.96, 0], [0.96, 0], [0.96, 1.9], [0, 3.32], [-0.96, 1.9]],
        { length: 4.2, at: [x, 19.11, 5.46], color: stone }),
      windowBay(1.54, 2.18, limestone, iron, "pointed").translate([x, 19.14, 7.56]),
      pinnacle(0.26, 1.21, copper).translate([x, 22.14, 7.39]),
      hippedDormer(x, 24.61, 3.33, 1.01, stone),
      hippedDormer(x - s * 1.73, 22.84, 4.72, 1.06, stone),
    );
  }));
}

export function kingsHouse() {
  const turret = merge(
    cylinder({ radius: 0.85, height: 7.16, sides: 6, color: stone, top: false, bottom: stone }),
    [1.36, 4.77].map((y) =>
      cylinder({ radius: 1.03, height: 0.53, sides: 6, color: limestone, at: [0, y, 0], bottom: zinc })),
    pinnacle(0.94, 4.32, stone).translate([0, 7.16, 0]),
  );
  return merge(
    box({ size: [32.52, 13, 12.4], color: zinc, top: false }),
    block(0, 0, -0.07, 32.9, 0.52, 12.65, stone),
    [6.22, 12.69, 18.22].map((y) => block(0, y, -0.08, 32.91, 0.38, 12.83, limestone)),
    block(0, 13, 0.74, 32.52, 6, 13.92, stone),
    saddle(32.52, 14, 8.91, stone).translate([0, 19, 0.75]),
    block(0, 27.64, 0.75, 32.63, 0.35, 0.44, zinc),
    kingGallery(), kingTower(), kingGables(),
    sides.map((s) => merge(
      turret.translate([16.13 * s, 18.82, 7.42]),
      turret.scale(0.82).translate([16.15 * s, 23.62, 0.55]),
      turret.translate([16.13 * s, 18.82, -5.84]),
      repeat(3, (i) => repeat(3, (j) =>
        lancet(i * 3.5 - 3.5, 1 + j * 6.3, 16.32, 2.06, 4.4, iron))).rotateY(s * Math.PI / 2),
    )),
    repeat(9, (i) => merge(
      repeat(3, (j) => lancet(3.4 * (i - 4), 1.24 + j * 6.2, 6.32, 1.85, 4.1, iron)),
      hippedDormer(3.42 * (i - 4), 20.23, 5.32, 1.35, stone),
    )).rotateY(Math.PI),
    repeat(4, (i) => block(0, 0, 10.02 - 0.5 * i, 4.34, 0.14 * (i + 1), 0.5, limestone)),
  );
}
