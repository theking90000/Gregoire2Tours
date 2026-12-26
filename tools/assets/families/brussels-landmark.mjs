// The street is on +z. Keep the outlines from the studies in belgium/,
// with broader details for the oblique view from the flight lanes.
import { beam, box, extrude, lathe, merge, repeat } from "../modeling/index.mjs";
import { footprint, turret } from "../belgium/ixelles-flagey.mjs";
import { pond } from "../belgium/ixelles-square.mjs";
import { lettering } from "../belgium/lettering.mjs";
import {
  block, brick, clock, cream, glass, gold, hippedDormer, iron, lancet, limestone,
  panel, pediment, saddle, sides, slate, stone, wine, zinc,
} from "../belgium/masonry.mjs";
import { auditorium } from "../belgium/solbosch-janson.mjs";
import { atomium } from "../belgium/squares.mjs";
import { tree } from "./farm-meadow.mjs";

export const DEFAULTS = { kind: "flagey" };

const ochre = "scaffold.plank";

function tram() {
  const car = merge(
    box({ size: [16, 1, 6], color: iron, top: false }),
    block(0, 1, 0, 17.5, 7.6, 6.8, "chrome.light"),
    panel(0, 2.8, 3.46, 17.3, 5.1, iron),
    sides.map((s) => panel(s * 5.44, 3.17, 3.56, 5.86, 3.83, glass)),
    panel(0, 1.12, 3.63, 4.12, 6.44, slate),
    panel(0, 1.12, 3.75, 0.26, 6.44, "chrome.light"),
    panel(0, 2.1, 3.58, 17.5, 0.7, ochre),
    box({ size: [13, 0.88, 5.4], at: [0, 8.6, 0], color: zinc }),
  );
  return merge(
    repeat(5, (i) => car.translate([19 * (i - 2), 0, 0])),
    block(0, 1.6, 0, 78, 6.5, 5.9, slate),
    sides.map((s) => merge(
      block(47.8, 0.96, 0, 4.1, 2.2, 6.55, "chrome"),
      box({ at: [47.8, 3.16, 0], size: [4.1, 5.43, 6.55], color: iron })
        .map(([x, y, z]) => [x - 0.24 * (y - 3.16), y, z]),
      panel(0, 2.08, 49.92, 4.62, 0.58, "hangar.lamp").rotateY(Math.PI / 2),
      panel(0, 0, 0, 119, 0.51, zinc).map(([x, y]) => [x, 0.19, 2 * s - y]),
    ).scale([s, 1, 1])),
    beam([5, 9.42, 0], [-4, 12.22, 0], { width: 0.52, color: iron }),
    beam([-4, 12.22, 0], [1, 15.8, 0], { width: 0.52, color: iron }),
  );
}

// The horizontal bands turn around both bows of the Maison de la Radio.
function flagey() {
  const profile = footprint(0, 2);
  const course = (y, height, color, top = false) => extrude(profile, { at: [0, y, 0], height, color, top });
  const radio = merge(
    course(0, 4.2, iron),
    repeat(5, (i) => [
      course(4.2 + i * 3.76, 1.57, ochre),
      course(5.77 + i * 3.76, 2.19, glass),
    ]),
    course(23, 1.65, ochre, zinc),
    repeat(7, (i) => panel((i - 3) * 8, 4.2, 35.1, 0.33, 18.8, iron)),
    extrude(footprint(1.28, 2), { at: [0, 3.63, 0], height: 0.47, color: zinc, top: limestone, bottom: stone }),
    turret(4, 7).translate([-27, 24.65, 29]),
    turret(1, 6).translate([27, 24.65, 29]),
    clock(1.74, cream, iron, iron).translate([-21.2, 23.86, 35.1]),
    block(-23, 24.65, 26, 1, 28.35, 1, iron),
    block(-23, 44, 26, 2.2, 0.87, 2.2, zinc),
    box({ size: [32, 4.1, 42], at: [0, 24.65, -1.5], topScale: 0.86, color: iron, top: slate }),
  );
  return merge(radio.scale(1.7), tram().translate([0, 0, 70]));
}

function ponds() {
  return merge(pond().scale(3.55),
    [-73, -45, -14, 16, 39, 68].map((x, i) => tree(x, 0, -46, 17 + 5 * (i % 3), "farm.hedge")));
}

// One shopfront, upper bays, a cornice and a roof. Gilded guild houses
// face the square. In Ixelles the same frontage has a brick or plaster bay.
function house(color, floors, guild) {
  const h = 7 + 4.9 * floors;
  const trim = guild ? gold : cream;
  return merge(
    box({ at: [0, 0, -9], size: [12.97, h, 18], color, top: false }),
    panel(0, 0, 0.08, 11.62, 5.6, iron),
    panel(1.9, 1.2, 0.16, 6.8, 3.84, glass),
    panel(0, 5.7, 0.25, 12.9, 0.74, trim),
    repeat(floors, (i) => [
      repeat(3, (j) => panel(4 * (j - 1), 7 + i * 4.9, 0.1, 2.68, 3.64, glass)),
      panel(0, 6.57 + i * 4.9, 0.13, 12.7, 0.42, trim),
    ]),
    panel(0, h - 0.64, 0.11, 12.96, 0.66, trim),
    guild ? [
      pediment(12.95, 6.6, slate, 17.9).translate([0, h, -9]),
      pediment(12.98, 8.4, gold, 1.3).translate([0, h, 0]),
      pediment(10.88, 6.64, color, 0.29).translate([0, h + 0.31, 0.74]),
      lancet(0, h + 0.85, 0.95, 2.3, 3.53, iron),
      sides.map((s) => panel(s * 5.82, 6, 0.15, 0.66, h - 6, gold)),
    ] : [
      saddle(12.98, 18.5, 5, color).translate([0, h, -9]),
      block(-2, 6.1, 0.88, 6.87, h - 8, 2.12, trim),
      repeat(floors - 1, (i) => panel(-2, 7 + 4.9 * i, 2.03, 5.79, 3.68, glass)),
      box({ at: [4, h + 1.4, -11], size: [1.63, 5.84, 1.76], color: brick }),
      hippedDormer(-1.5, h + 0.42, -0.75, 2.15, zinc),
    ],
  );
}

function houses() {
  const tones = [stone, brick, wine, cream, ochre, brick, stone, wine, brick, cream];
  return merge(
    tones.map((color, i) => house(color, 3 + (i * 5 % 3), false).translate([(i - 4.5) * 13, 0, i % 3])),
    sides.map((s) => repeat(4, (i) => repeat(3, (j) =>
      panel(4.5 * (i - 1.5), 1.4 + j * 6.7, 65.1, 2.67, 4.58, glass)))
      .rotateY(s * Math.PI / 2).translate([0, 0, -9])),
  ).scale(1.36);
}

function townHall() {
  const tower = merge(
    block(0, 0, 0, 9, 37, 9, cream),
    repeat(4, (i) => merge(
      [0.6, 8, 16, 24, 31].map((y) => lancet(0, y, 4.58, 3.51, 5.21, iron)),
      block(4.04, 36, 4.04, 1.52, 10.1, 1.52, stone),
      box({ size: [1.71, 6.2, 1.71], at: [4.04, 46, 4.04], topScale: 0, color: cream }),
    ).rotateY(i * Math.PI / 2)),
    lathe([[5.16, 36.88], [4.22, 48], [5, 49], [3.51, 60], [4.18, 61], [3.13, 71], [0.37, 92], [0, 96]],
      { sides: 8, color: (i, j) => j === 6 ? gold : j % 2 || i % 2 ? cream : slate }),
  );
  return merge(
    block(0, 0, 0, 68, 20, 14, cream),
    saddle(68, 14, 13, stone).translate([0, 20, 0]),
    repeat(17, (i) => {
      const x = (i - 8) * 3.9;
      return [
        [0.1, 7.15, 13.45].map((y) => lancet(x, y, 7.12, 2.64, 5.45, iron)),
        hippedDormer(x, 21, 6.58, 1.83, limestone),
      ];
    }),
    [6.2, 12.8, 19.2].map((y) => panel(0, y, 7.2, 68, 0.51, stone)),
    sides.map((s) => lathe([[2.15, 0], [2.15, 32], [2.68, 32.8], [0, 40]],
      { at: [34 * s, 0, 7.1], sides: 6, color: (_, j) => j === 1 ? stone : cream })),
    tower.translate([4.5, 0, 4.14]),
  );
}

function grandPlace() {
  return merge(
    townHall(),
    sides.map((s) => [stone, wine].map((color, i) =>
      house(color, 3 + i, true).translate([s * (43.04 + i * 13), 0, 6 + i]))),
    block(0, 0, 32, 73, 0.36, 27, gold),
    block(0, 0.36, 32, 71, 0.09, 25, "farm.hedge"),
    repeat(5, (i) => merge(
      panel(0, -4.5, 0, 9, 9, i % 2 ? "port.ship" : "farm.wheat").map(([x, y]) => [x, 0.53, -y]),
      panel(0, -2.4, 0, 4.8, 4.8, cream).map(([x, y]) => [x, 0.61, -y]),
    ).rotateY(Math.PI / 4).translate([(i - 2) * 13.6, 0, 32])),
  ).scale(1.5);
}

// Continuous horizontal glazing and brick piers replace the laboratory's
// individual windows. The narrower pair of wings leaves two open courts.
function laboratory(width) {
  const count = Math.round(width / 5);
  return merge(
    repeat(4, (i) => [
      panel(0, i * 4.65 + 0.39, 0.08, width, 3.27, glass),
      panel(0, i * 4.65 + 2.71, 0.16, width, 0.29, "trim"),
      panel(0, i * 4.65 + 3.69, 0.11, width, 0.92, iron),
    ]),
    repeat(count + 1, (i) => panel((i / count - 0.5) * (width - 1.53), 0, 0.25, 1.53, 18.6, brick)),
  );
}

function buildingU() {
  const wing = (width, length) => merge(
    box({ size: [width, 18.63, length], color: brick, top: false }),
    block(0, 18.63, 0, width + 0.6, 0.69, length + 0.6, limestone),
    panel(0, 0, 0, width - 0.61, length - 0.65, slate)
      .map(([x, y]) => [x, 19.42, length / 2 - y]),
    sides.map((s) => laboratory(length).rotateY(s * Math.PI / 2).translate([s * width / 2, 0, 0])),
    panel(0, 1, length / 2 + 0.1, width - 3, 16.4, glass),
    [4.5, 9.2, 13.9].map((y) => panel(0, y, length / 2 + 0.17, width - 2, 1.37, slate)),
  ).translate([0, 0, length / 2]);
  return merge(
    block(0, 0, -7.5, 140, 18.67, 15, brick),
    block(0, 18.67, -7.5, 141, 0.76, 15.6, limestone),
    laboratory(67),
    sides.map((s) => [
      wing(14, 64).translate([s * 63, 0, 0]),
      wing(12, 44).translate([s * 40, 0, 0]),
      block(s * 51, 19.43, -7.5, 34, 3.38, 12, glass),
      block(s * 51, 22.81, -7.5, 34.3, 0.43, 12.22, "trim"),
      block(s * 27, 0, 0.44, 5.85, 6.32, 1.04, "port.navy"),
      lettering("U", 0.5).translate([s * 27, 1.02, 1.04]),
      block(s * 16.8, 0, 34, 25, 0.22, 53, "farm.grass"),
      [14, 54].map((z) => tree(24 * s, 0.22, z, 10.1)),
    ]),
    box({ size: [4, 3.2, 4], at: [0, 0, 15], color: slate, topScale: 0 }),
  ).scale(1.34);
}

function janson() {
  // Reverse the detailed model's axis so the saddle and copper wall face
  // the flight lanes. The former Maison des étudiants sits behind the hall.
  return merge(
    auditorium(16, 6).rotateY(Math.PI),
    block(0, 0, -32, 64, 6.14, 13, brick),
    saddle(64, 13, 5, cream).translate([0, 6.14, -32]),
    sides.map((s) => repeat(4, (i) => panel((i - 1.5) * 2.94, 1.63, 32.07, 2.55, 3.62, glass))
      .rotateY(s * Math.PI / 2).translate([0, 0, -32])),
    sides.map((s) => [
      panel(s * 24, 1.63, -25.42, 13.77, 3.62, glass),
      repeat(5, (i) => panel(s * 24 + 2.47 * (i - 2), 1.63, -25.36, 0.22, 3.62, cream)),
      tree(24.4 * s, 0, 16, 11),
    ]),
  ).scale(1.9);
}

function faculty(width, height, count) {
  return merge(
    box({ size: [width, height, 12], color: brick, top: false }),
    saddle(width, 12, height * 0.52, brick).translate([0, height, 0]),
    sides.map((s) => merge(
      repeat(3, (i) => panel((i - 1) * 3.51, 1.2, width / 2 + 0.11, 2.26, height - 2.43, iron)),
      panel(0, height * 0.46, width / 2 + 0.18, 12, 0.57, cream),
      lancet(0, height + 0.27, width / 2 + 0.11, 2.3, height * 0.26, iron),
    ).rotateY(s * Math.PI / 2)),
    repeat(count, (i) => {
      const x = ((i + 0.5) / count - 0.5) * width;
      return [
        panel(x, 1.12, 6.06, 2.53, height - 2.41, iron),
        panel(x, 1.12, 6.14, 0.21, height - 2.41, cream),
        panel(x - 1.61, 0, 6.22, 0.46, height, cream),
        i % 2 === 0 && hippedDormer(x, height + 0.16, 5.98, 1.9, cream),
      ];
    }),
    [0.41, height * 0.46, height - 0.48].map((y) => panel(0, y, 6.31, width, 0.57, cream)),
    sides.map((s) => [
      pediment(8.67, height * 0.57, cream, 1).translate([s * (width / 2 - 4.3), height, 6]),
      lancet(s * (width / 2 - 4.3), height + 0.28, 6.58, 2.16, height * 0.24, iron),
    ]),
  );
}

function buildingA() {
  const tower = merge(
    block(0, 0, 0, 8.52, 29, 8.52, brick),
    block(0, 29, 0, 9.18, 7.72, 9.18, stone),
    saddle(9.2, 9.2, 5, brick).rotateY(Math.PI / 2).translate([0, 36.72, 0]),
    clock(3.41, slate, iron, gold).translate([0, 33, 4.67]),
    repeat(4, (i) => merge(
      block(4.14, 0, 4.14, 0.98, 38.3, 0.98, cream),
      [6, 13, 22].map((y) => sides.map((s) => lancet(s * 1.8, y, 4.34, 1.16, 3.3, iron))),
    ).rotateY(i * Math.PI / 2)),
    lathe([[2.39, 38], [2.12, 43.2], [2.36, 43.6], [2.36, 45.7], [3.04, 46], [1.6, 47.15], [0, 50.8]],
      { sides: 8, color: (_, j) => [slate, zinc, iron, zinc, slate, slate][j] }),
    block(0, 49.4, 0, 0.35, 2.61, 0.35, iron),
  );
  return merge(
    faculty(64, 16.4, 15),
    tower.translate([36.24, 0, 1.8]),
    sides.map((s) => [
      faculty(34.84, 9.5, 9).translate([s * 59.42, 0, -s * 16.5]),
      block(37 * s, 0, -s * 7.14, 10.03, 9, 15, brick),
      block(s * 14, 0, 22, 22, 0.21, 26, "farm.grass"),
    ]),
  ).scale(1.28);
}

export function build({ kind = DEFAULTS.kind } = {}) {
  switch (kind) {
    case "flagey": return flagey();
    case "pond": return ponds();
    case "atomium": return atomium({ sphereSides: 7, pipeSides: 4 }).scale(1.34);
    case "grand-place": return grandPlace();
    case "houses": return houses();
    case "u": return buildingU();
    case "janson": return janson();
    case "a": return buildingA();
    default: throw new Error(`brussels-landmark: unknown kind ${kind}`);
  }
}
