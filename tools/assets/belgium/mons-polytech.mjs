// Rue de Houdain. In courtyard coordinates the entrance faces +z. The 18th
// century college is on the left as one enters, the lower wing on the right.
// The forecourt ends at the two oval beds, short of the street.
import { Mesh, beam, box, cylinder, extrude, lathe, merge, repeat } from "../modeling/index.mjs";
import {
  arcade, block, brick, copper, cream, glass, hippedDormer, iron, limestone,
  panel, pediment, sides, slate, stone, windowBay, wine, wood, zinc,
} from "./masonry.mjs";

const ivy = "belgium.ivy", leaves = "belgium.leaves";
const floor = 4.1;

function casement(width, h, color) {
  return merge(
    panel(0, 0, 0.11, width, h, color),
    panel(0, 0.13, 0.15, width - 0.24, h - 0.26, glass),
    panel(0, 0.08, 0.19, 0.092, h - 0.16, cream),
    panel(0, h * 0.65, 0.21, width - 0.18, 0.1, cream),
  );
}

// Leave brick visible in irregular gaps around the ends of the creeper.
function vines(width, bottom, height, count) {
  const mesh = new Mesh();
  const pitch = width / count;
  for (let i = 0; i < count; i++) {
    const x = i * pitch - width / 2;
    const top = bottom + height - (i * 13 % 5) * 0.18;
    const y = bottom + (i * 7 % 4) * 0.29;
    mesh.quad([x, y, 0.042], [x + pitch, y + 0.2, 0.042],
      [x + pitch, top, 0.042], [x, top + 0.33, 0.042], ivy);
    for (let j = 0; j < 3; j++) {
      const u = x + pitch * (j === 1 ? 0.08 : 0.84);
      const v = y + 1.4 + (top - y - 1.4) * (j + (i * 5 % 7) / 7) / 3;
      mesh.quad([u - 0.41, v - 0.61, 0.075], [u, v - 1.21, 0.075],
        [u + 0.33, v - 0.53, 0.075], [u + 0.21, v, 0.075], leaves);
    }
  }
  return mesh;
}

function roof(width, depth, y, color) {
  return merge(
    block(0, y - 0.35, 0, width + 0.54, 0.36, depth + 0.54, stone),
    box({ size: [width + 0.62, 4.65, depth + 0.62], color })
      .map(([x, h, z]) => h === 0 ? [x, y, z] : [x - Math.sign(x) * 4, y + h, z * 0.15]),
  );
}

// Rear and end elevations. The slim stone string courses continue around
// the corners, while only the courtyard windows have fine white muntins.
function outside(count, pitch, levels) {
  return repeat(levels, (j) => merge(
    panel(0, j * floor + 0.36, 0.04, count * pitch, 0.21, stone),
    repeat(count, (i) => {
      const x = (i - (count - 1) / 2) * pitch, y = j * floor + 0.85;
      return [
        panel(x, y, 0.08, 1.64, 2.53, iron),
        panel(x, y + 1.69, 0.12, 1.64, 0.12, limestone),
        panel(x, y, 0.14, 0.1, 2.53, limestone),
      ];
    }),
  ));
}

function college() {
  const span = 3.34;
  const bay = casement(1.63, 2.54, stone);
  const terminal = merge(
    block(0, 0, -1.25, 6.56, 16.3, 3.7, brick),
    repeat(4, (i) => [
      block(0, i * floor + 0.41, 0.49, 6.62, 0.26, 0.46, stone),
      sides.map((s) => bay.translate([s * 1.53, i * floor + 0.91, 0.6])),
    ]),
  );
  return merge(
    block(0, 0, -7.52, 43, 16.4, 8.96, wine),
    block(0, 4.1, -1.62, 42.96, 12.26, 3.24, brick),
    arcade(9, span, 4.1, 0.58, 0.84, limestone).translate([0, 0, -0.26]),
    repeat(9, (i) => windowBay(1.81, 3.24, stone, iron, "round").translate([(i - 4) * span, 0.18, -3.04])),
    sides.map((s) => terminal.translate([s * 18.21, 0, 0])),
    repeat(3, (i) => [
      panel(0, (i + 1) * floor + 0.38, 0.03, 30, 0.28, stone),
      repeat(9, (j) => bay.translate([(j - 4) * span, (i + 1) * floor + 0.89, 0])),
    ]),
    vines(29.88, 4.19, 10.96, 9),
    outside(13, 3.25, 4).rotateY(Math.PI).translate([0, 0, -12]),
    sides.map((s) => outside(3, 4.12, 4).rotateY(s * Math.PI / 2).translate([s * 21.5, 0, -5.7])),
    cylinder({ at: [0, 0, -11.94], radius: 2.74, height: 15.94, sides: 10, color: brick, top: slate }),
    roof(43.2, 12.65, 16.4, slate).translate([0, 0, -5.7]),
    repeat(6, (i) => hippedDormer((i - 2.5) * 6.32, 16.67, -0.16, 1.71, zinc)),
    sides.map((s) => block(s * 13, 19.49, -6.31, 1.37, 2.47, 1.58, brick)),
    block(0, 20.25, -5.7, 3, 2.23, 3, stone),
    lathe([[2.06, 22.42], [2.18, 22.83], [1.71, 23.16], [1.71, 25.8],
      [2.18, 26.12], [0.83, 27.35], [0.65, 28.39], [0, 30.37]], {
      sides: 8, at: [0, 0, -5.7], color: copper,
    }),
    repeat(8, (i) => panel(0, 23.41, 1.61, 0.78, 2.07, ivy).rotateY(i * Math.PI / 4).translate([0, 0, -5.7])),
    block(0, 29.82, -5.7, 0.1, 1.39, 0.1, iron),
    block(0, 31.12, -5.7, 1.23, 0.12, 0.16, iron),
  );
}

function entrance() {
  return merge(
    block(0, 0, -5.25, 31.4, 12.3, 10.5, wine),
    vines(31.3, 0.18, 11.74, 9),
    repeat(3, (i) => sides.map((s) => repeat(4, (j) =>
      casement(1.68, 2.64, cream).translate([s * (j + 1) * 3.37, 0.76 + i * floor, 0])))),
    outside(9, 3.4, 3).rotateY(Math.PI).translate([0, 0, -10.5]),
    roof(31.4, 10.5, 12.3, slate).translate([0, 0, -5.25]),
    sides.map((s) => [
      hippedDormer(8.7 * s, 12.62, -0.46, 1.87, zinc),
      block(4.5 * s, 14.41, -4.78, 1.11, 3.07, 1.48, brick),
    ]),
    block(0, 0, 0, 3.62, 15.3, 1.64, brick),
    repeat(4, (i) => block(0, i * 3.8 + 3.66, 0.83, 3.87, 0.31, 0.74, limestone)),
    block(0, 0, 1.26, 3.98, 0.21, 1.94, limestone),
    block(0, 0.21, 1.18, 3.69, 0.21, 1.42, stone),
    windowBay(2.17, 3.26, limestone, wood).translate([0, 0.42, 0.82]),
    panel(0, 2.65, 1.01, 1.83, 0.68, iron), panel(0, 0.42, 1.05, 0.11, 3.19, stone),
    repeat(8, (i) => block(i * 0.41 - 1.435, 3.95, 1.31, 0.14, 0.73, 0.21, limestone)),
    block(0, 4.66, 1.31, 3.21, 0.15, 0.29, stone),
    sides.map((s) => block(s * 1.44, 0.34, 1.12, 0.5, 3.33, 0.57, stone)),
    [4.23, 8.19, 12.27].map((y) => casement(1.97, 2.74, cream).translate([0, y, 0.82])),
    pediment(4.36, 1.34, stone, 2.01).translate([0, 15.35, 0.29]),
  );
}

function rightWing() {
  const pavilion = merge(
    block(0, 0, -5.52, 8.12, 12.48, 12.1, brick),
    roof(8.3, 12.22, 12.48, slate).translate([0, 0, -5.52]),
    repeat(3, (j) => sides.map((s) =>
      casement(1.72, 2.43, cream).translate([s * 1.92, 0.83 + j * floor, 0.53]))),
  );
  return merge(
    block(0, 0, -5.5, 27.2, 8.2, 11, wine), vines(27, 0.16, 7.72, 11),
    repeat(2, (i) => repeat(11, (j) =>
      casement(1.35, 2.47, cream).translate([(j - 5) * 2.41, 0.91 + i * floor, 0]))),
    outside(11, 2.41, 2).rotateY(Math.PI).translate([0, 0, -11]),
    roof(27, 11, 8.2, "cimes.glass").translate([0, 0, -5.5]),
    repeat(6, (i) => block((i - 2.5) * 4.17, 11.45, -5.84, 0.8, 2, 1.23, brick)),
    sides.map((s) => [
      pavilion.translate([s * 17.44, 0, 0]),
      outside(3, 3.61, 3).rotateY(s * Math.PI / 2).translate([s * 21.5, 0, -5.52]),
      outside(2, 3.56, 3).rotateY(Math.PI).translate([s * 17.44, 0, -11.57]),
    ]),
  );
}

function founders() {
  const figure = merge(
    block(0, 0, 0, 0.73, 0.83, 0.74, ivy),
    box({ size: [0.78, 1.11, 0.51], at: [0, 0.82, -0.06], topScale: 0.84, color: copper }),
    lathe([[0, 1.83], [0.23, 1.96], [0.25, 2.21], [0, 2.36]], { sides: 6, color: copper }),
    sides.map((s) => [
      beam([0.19 * s, 0.91, 0.07], [0.24 * s, 0.94, 0.61], { width: 0.28, color: copper }),
      beam([0.24 * s, 1, 0.57], [0.29 * s, 0.01, 0.91], { width: 0.23, color: copper }),
      beam([0.31 * s, 1.78, 0], [0.46 * s, 1.12, 0.34], { width: 0.2, color: copper }),
    ]),
  ).map(([x, y, z]) => [x, y, z + Math.max(0, y - 1) * 0.25]);
  return merge(
    cylinder({ radius: 3.69, height: 0.58, sides: 14, color: ivy }),
    box({ size: [3.26, 1.3, 2.64], topScale: 0.83, color: stone }),
    block(0, 1.25, 0, 3.14, 0.25, 2.62, limestone),
    sides.map((s) => figure.rotateY(-s * 0.32).translate([s * 0.6, 1.5, -0.26])),
    block(0, 2.56, 0.63, 1.52, 0.09, 0.76, copper),
  );
}

function court() {
  const lawn = extrude([[-4.8, -6.4], [4.8, -6.4], [4.8, 4.9], [3.3, 6.4], [-3.3, 6.4], [-4.8, 4.9]], {
    height: 0.14, color: limestone, top: "farm.mown",
  });
  return merge(
    block(0, -0.22, 26.5, 55.2, 0.22, 75, "ground"),
    sides.map((s) => [
      lawn.translate([s * 6.92, 0, 12]), lawn.translate([s * 6.92, 0, 28]),
      block(s * 10, 0.93, 41, 11, 0.21, 0.49, stone),
      repeat(15, (i) => block(s * (4.72 + i * 0.75), 0, 41, 0.23, 0.96, 0.29, limestone)),
      cylinder({ radius: 4.29, height: 0.33, sides: 12, color: ivy, top: "farm.grass" })
        .scale([1.37, 1, 1]).translate([s * 8.34, 0, 56.9]),
    ]),
    founders().translate([0, 0, 47.15]),
  );
}

export function polytech() {
  return merge(
    entrance(), court(),
    college().rotateY(Math.PI / 2).translate([-15.5, 0, 21.5]),
    rightWing().rotateY(-Math.PI / 2).translate([15.5, 0, 21.5]),
  );
}
