// The carried Lumeçon effigy. The long tail ends in a loose tuft of horsehair.
import { beam, cylinder, lathe, loft, merge, prism, regularPolygon, repeat } from "../modeling/index.mjs";
import { block, cream, gold, iron, sides, wine } from "./masonry.mjs";

const green = "superjump.dark", red = "coast.red";

function crest(z, height, size) {
  return prism([[-0.18, 0], [0.17, 0], [-0.06, 0.32], [-0.18, 0.34]], { length: 0.07, color: red })
    .rotateY(-Math.PI / 2).scale(size).translate([0, height, z]);
}

function jaw() {
  const section = (z, width, base, height) => ({
    z, points: [[-width, base], [width, base], [width, base + height], [-width, base + height]],
  });
  const upper = loft([
    section(3.91, 0.39, 0.82, 0.31), section(4.44, 0.34, 0.84, 0.22), section(5, 0.31, 0.85, 0.07),
  ], { color: (side) => side === 0 ? red : green, front: green, back: green });
  const lower = loft([
    section(3.91, 0.38, 0.45, 0.22), section(4.92, 0.29, 0.49, 0.06),
  ], { color: (side) => side === 2 ? red : green, front: red, back: green });
  const eye = lathe([[0, -0.07], [0.083, 0], [0.063, 0.06], [0, 0.073]], {
    sides: 7, color: "obstacle.yellow",
  });
  return merge(
    upper, lower,
    block(0, 0.62, 4.12, 0.68, 0.24, 0.17, wine),
    block(0, 0.58, 4.53, 0.36, 0.047, 0.72, wine),
    sides.map((s) => merge(
      repeat(5, (i) => cylinder({
        at: [s * (0.32 - i * 0.014), -0.86, 4.26 + 0.14 * i],
        radius: 0.023, height: 0.13, radiusTop: 0, sides: 4, color: cream,
      }).scale([1, -1, 1])),
      eye.scale(1.28).translate([s * 0.22, 1.15, 4.07]),
      block(s * 0.22, 1.137, 4.165, 0.027, 0.084, 0.018, iron),
      beam([s * 0.16, 1.01, 4.59], [s * 0.18, 0.963, 4.88], { width: 0.077, color: iron, ends: red }),
    )),
  );
}

export function dragon() {
  const ring = regularPolygon(10, 1, Math.PI / 10);
  const section = (z, radius, y = 0.84) => ({ z, points: ring.map(([x, v]) => [x * radius, y + v * radius]) });
  const body = loft([
    section(-4.52, 0.09), section(-0.74, 0.11), section(0.45, 0.47), section(1.51, 0.84),
    section(2.31, 0.84), section(3.61, 0.43), section(3.72, 0.54), section(4.15, 0.39),
  ], { color: (side, band) => band === 5 ? cream : green, front: wine, back: green });
  return merge(
    body, jaw(),
    ...[[0.28, 1.17], [0.6, 1.28], [0.93, 1.4], [1.26, 1.51], [1.6, 1.63],
      [1.94, 1.63], [2.28, 1.63], [2.59, 1.54], [2.93, 1.43], [3.27, 1.31],
      [3.59, 1.22], [3.91, 1.29], [4.14, 1.13]].map(([z, y]) => crest(z, y, z > 3.64 ? 0.67 : 1)),
    sides.map((s) => merge(
      beam([s * 0.37, 1.1, 3.99], [s * 0.49, 1.27, 3.82], { width: 0.13, color: red, ends: red }),
      block(s * 0.67, 1.36, 1.91, 0.52, 0.06, 1.47, "farm.fir")
        .map(([x, y, z]) => [x, y - (s * x - 0.67) * 0.78, z]),
      beam([s * 0.48, 1.31, 1.88], [s * 0.58, 1.46, 1.88], { width: 0.17, color: green }),
      repeat(4, (i) => beam([s * 0.055, 0.81, -4.43], [s * (i + 1) * 0.06, 0.46 + i * 0.11, -5],
        { width: 0.073, color: iron, ends: iron })),
    )),
    ...[red, gold, iron].map((color, i) => cylinder({ radius: 0.125, height: 0.13, color })
      .map(([x, y, z]) => [x, 0.84 - z, -3.64 + i * 0.51 + y])),
  );
}
