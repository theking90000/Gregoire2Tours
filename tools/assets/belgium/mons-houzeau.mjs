// Pierre Houzeau de Lehaie, boulevard Dolez. The garden elevation looks
// west (+z). North is to the left, towards the restaurant and the entrance.
import { Mesh, cylinder, extrude, merge, repeat } from "../modeling/index.mjs";
import { block, brick, cream, glass, iron, limestone, panel, sides, slate, wine, zinc } from "./masonry.mjs";

const bays = 12, pitch = 3.2;
const width = bays * pitch;
const base = 3.8, storey = 2.8, floors = 12;
const roof = base + floors * storey;
const pale = "chrome.light", blue = "cimes.glass";

// The party walls and slab edges follow the slight bow of the footprint
// in discrete steps. The masonry closes the sides of each balcony.
function projection(i) {
  return 17.45 - 0.06 * (i - 5.5) ** 2;
}

function loggia(i) {
  const x = (i - 5.5) * pitch, z = projection(i);
  const a = x - pitch / 2, b = x + pitch / 2;
  const mesh = new Mesh();
  const strip = (y, d, h, color) =>
    mesh.quad([a, y, d], [b, y, d], [b, y + h, d], [a, y + h, d], color);
  for (let j = 0; j < floors; j++) {
    const y = base + storey * j;
    const pane = (i + 3 * j) % 7 === 0 ? "facade.blue" : "port.salt";
    const u = x - 0.77;
    mesh.quad([u - 0.71, y, z - 1.24], [u + 0.71, y, z - 1.24],
      [u + 0.71, y + 2.4, z - 1.24], [u - 0.71, y + 2.4, z - 1.24], pane);
    mesh.quad([a, y + 0.16, z], [b, y + 0.16, z], [b, y + 0.16, z - 1.35], [a, y + 0.16, z - 1.35], zinc)
      .quad([a, y, z], [a, y, z - 1.35], [b, y, z - 1.35], [b, y, z], slate);
    strip(y, z, 0.18, pale);
    strip(y + 0.18, z - 0.08, 0.71, "chrome");
    strip(y + 0.89, z - 0.08, 0.19, pale);
  }
  return merge(mesh, block(x, base, (z + 6.62) / 2, pitch, roof - base, z - 9.22, "glazing.dark"),
    block(x, roof - 0.39, z - 0.55, pitch, 0.43, 1.38, pale));
}

function sideWindow() {
  return merge(
    block(0, base, 0, 3.45, roof - base, 0.34, iron),
    repeat(floors, (i) => [
      panel(0, base + i * storey, 0.19, 2.93, 2.2, glass),
      panel(0, base + i * storey + 2.2, 0.21, 2.93, 0.46, blue),
    ]),
  );
}

function pavilion() {
  // Half-round study room, low parapet and small round vent on the roof.
  const bow = Array.from({ length: 13 }, (_, i) =>
    [8.33 * Math.cos(i * Math.PI / 12), 4.65 * Math.sin(i * Math.PI / 12)]);
  return merge(
    extrude(bow, { height: 2.26, color: glass, top: zinc }),
    extrude(bow, { at: [0, 2.17, 0], height: 0.44, color: pale }).scale([1.04, 1, 1.04]),
    bow.map(([x, z]) => block(x, 0, z, 0.14, 2.25, 0.14, iron)),
    cylinder({ at: [2, 2.5, 1.9], radius: 0.85, height: 0.86, color: slate, top: pale }),
  ).translate([0, roof, 10.22]);
}

function tower() {
  const end = sideWindow();
  return merge(
    block(0, 0, 10.61, width - 0.4, base, 5.4, glass),
    repeat(bays, (i) => [
      panel((i - 5.5) * pitch, 0.06, 13.35, 2.71, 2.85, iron),
      panel((i - 5.5) * pitch, 0.06, 13.39, 0.12, 2.85, blue),
    ]),
    block(0, base, 8.3, width, roof - base, 0.91, "cimes.graphite"),
    repeat(floors, (i) => panel(0, base + i * storey, 0, width, 0.32, zinc)
      .rotateY(Math.PI).translate([0, 0, 7.79])),
    repeat(bays, loggia),
    repeat(bays + 1, (i) => {
      const x = pitch * (i - bays / 2);
      const z = Math.max(projection(i), projection(i - 1)) + 0.23;
      return [
        block(x, 0, z - 0.5, 0.36, base, 0.83, limestone),
        block(x, base, (z + 8.06) / 2, 0.28, roof - base + 0.16, z - 8.06, wine),
      ];
    }),
    sides.map((s) => end.rotateY(s * Math.PI / 2).translate([s * (width / 2 + 0.14), 0, 9.06])),
    block(0, roof, 11.03, width + 0.25, 0.19, 6.54, limestone),
    pavilion(),
  );
}

function core() {
  return merge(
    block(1.48, 0, 0, 3.35, 38.41, 16.4, glass),
    block(-1.38, 0, 0, 3.25, 39.16, 5.48, wine),
    block(4.63, 0, 0, 3.26, 43.68, 5.41, brick),
    block(4.63, 43.65, 0, 3.69, 0.3, 5.8, zinc),
    repeat(floors, (i) => block(1.48, base + i * storey, 0, 3.54, 0.31, 15.9, blue)),
    block(17.88, 0, -6.3, 7.26, roof, 4.32, wine),
    sideWindow().rotateY(Math.PI / 2).translate([21.54, 0, -6.18]),
  );
}

function restaurant() {
  return merge(
    block(0, 0, 0, 16.3, 1.29, 22.56, wine),
    block(0, 1.26, 0, 17.3, 0.23, 23.8, limestone),
    block(0, 1.49, 0, 16.98, 3.44, 23.5, glass),
    block(0, 4.93, 0, 17.42, 0.69, 23.98, cream),
    block(0, 5.59, 0, 17.56, 0.12, 24.12, zinc),
    sides.map((s) => [
      repeat(12, (i) => block(s * 8.5, 1.44, i * 2.12 - 11.66, 0.17, 3.58, 0.14, iron)),
      repeat(7, (i) => block((i - 3) * 2.11, 1.44, s * 11.76, 0.14, 3.58, 0.16, iron)),
    ]),
    block(-0.88, 5.71, 0, 1.18, 1.28, 14.43, blue),
    block(1.41, 5.72, 6.74, 3.55, 1.27, 0.95, blue),
  ).rotateY(-0.29).translate([-29.8, 0, 23.53]);
}

// The apartment above the driveway and the three flagpoles mark the
// entrance on boulevard Dolez, set obliquely to the long facades.
function gateway() {
  return merge(
    block(0, 0, -4.46, 10.8, 4.91, 8.92, glass),
    block(0, 4.91, -4.48, 11.28, 0.52, 9.54, cream),
    block(0, 1.1, 0.11, 5.1, 3.34, 0.16, iron),
    sides.map((s) => panel(s * 1.16, 1.24, 0.24, 2.15, 2.61, glass)),
    repeat(6, (i) => block(0, 0.19 * i, 2.51 - i * 0.42, 5.84, 0.19, 0.52, limestone)),
    block(0, 4.03, 1.42, 6.1, 0.49, 3.21, iron),
    [-14.45, -5.77].map((x) => block(x, 0, -4, 0.69, 3.54, 8.06, limestone)),
    block(-10.14, 3.47, -4, 9.67, 0.54, 8.45, limestone),
    block(-10.14, 4, -5.12, 9.59, 4.15, 5.44, brick),
    panel(-9, 4.51, -2.35, 5.66, 2.32, iron),
    block(-10.14, 8.15, -5.12, 9.86, 0.29, 5.85, cream),
    repeat(19, (i) => block(-14.6 + i * 0.5, 3.13, 0.28, 0.095, 1.98, 0.11, pale)),
    block(-10.14, 5.08, 0.28, 9.23, 0.1, 0.13, pale),
    ["farm.wheat", "farm.wheat", "port.navy"].map((color, i) => [
      block(-13.29 + i * 3.05, 4.01, 0, 0.108, 6, 0.108, pale),
      block(-12.72 + i * 3.05, 8.15, 0, 1.11, 1.73, 0.09, color),
    ]),
    panel(-10.03, 8.15, 0.07, 0.37, 1.73, iron),
    panel(-9.29, 8.15, 0.07, 0.37, 1.73, "coast.red"),
  ).rotateY(-0.88).translate([-41.57, 0, 12.35]);
}

export function houzeau() {
  const wing = tower();
  return merge(
    wing, wing.rotateY(Math.PI).translate([2.84, 0, 0]), core(),
    block(-27.9, 0, 10.91, 18.45, 5.07, 8.52, brick),
    block(-27.9, 5.07, 10.91, 18.64, 0.44, 8.67, limestone),
    restaurant(), gateway(),
  );
}
