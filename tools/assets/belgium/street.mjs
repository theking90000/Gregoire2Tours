import { beam, box, cylinder, lathe, merge, repeat } from "../modeling/index.mjs";
import { block, copper, cream, glass, gold, iron, limestone, panel, sides, wine, wood, zinc } from "./masonry.mjs";

const red = "coast.red";

function postbox() {
  const rim = (y, width, color) => block(0, y, 0, width, 0.06, width, color);
  return merge(
    block(0, 0, 0, 0.76, 0.18, 0.76, limestone),
    block(0, 0.18, 0, 0.54, 1.21, 0.54, red),
    rim(0.18, 0.66, wine), rim(0.24, 0.6, red), rim(0.92, 0.56, wine), rim(1.34, 0.66, red),
    box({ at: [0, 1.4, 0], size: [0.59, 0.25, 0.59], topScale: 0.39, color: red }),
    lathe([[0.04, 1.63], [0.09, 1.71], [0.04, 1.77], [0, 1.82]], { color: red, sides: 8 }),
    block(0, 1.18, 0.28, 0.42, 0.045, 0.07, wine),
    panel(0, 1.12, 0.276, 0.36, 0.06, iron), panel(0, 0.99, 0.276, 0.19, 0.087, cream),
    block(0, 0.36, 0.273, 0.39, 0.5, 0.016, wine), panel(0, 0.38, 0.286, 0.35, 0.46, red),
    block(0.12, 0.52, 0.29, 0.04, 0.04, 0.02, gold),
  );
}

function lantern() {
  const lamp = lathe([[0, 0], [0.23, 0.14], [0.35, 0.79], [0.41, 0.8], [0.14, 1.07], [0.04, 1.15], [0, 1.28]], {
    sides: 6, color: (_, j) => j === 1 ? "hangar.lamp" : iron,
  });
  const struts = repeat(6, (i) => beam([0.23, 0.1, 0], [0.35, 0.81, 0], { width: 0.038, color: iron })
    .rotateY((i + 0.5) * Math.PI / 3));
  return merge(
    lathe([[0.3, 0], [0.3, 0.17], [0.22, 0.22], [0.19, 0.94], [0.25, 1], [0.098, 1.26],
      [0.071, 3.42], [0.18, 3.5], [0, 3.66]], { sides: 8, color: iron }),
    merge(lamp, struts).translate([0, 4.02, 0]),
    sides.map((s) => [
      merge(lamp, struts).translate([s * 0.97, 3.4, 0]),
      beam([0, 2.45, 0], [s * 0.97, 3.42, 0], { width: 0.08, color: iron }),
    ]),
    block(0, 3.35, 0, 2.13, 0.1, 0.12, iron),
    block(0, 3.45, 0, 0.14, 0.63, 0.14, iron),
  );
}

export function stop() {
  return merge(
    block(0, 0, 0, 4.92, 0.12, 1.82, limestone),
    block(0, 2.51, 0, 4.45, 0.1, 1.72, iron),
    box({ at: [0, 2.61, 0], size: [4.4, 0.23, 1.68], topScale: 0.69, color: copper }),
    [-2, -0.75, 0.5, 1.75].map((x) => block(x, 0.12, -0.71, 0.085, 2.42, 0.085, iron)),
    block(-2, 0.12, 0.7, 0.085, 2.42, 0.085, iron),
    [-2, 1.75].map((x) => beam([x, 1.72, -0.72], [x, 2.56, 0.64], { width: 0.072, color: iron })),
    block(-0.12, 0.36, -0.714, 3.78, 0.71, 0.052, glass),
    block(-0.12, 1.08, -0.714, 3.78, 0.062, 0.075, iron),
    block(-0.12, 0.51, -0.36, 2.83, 0.08, 0.46, wood),
    sides.map((s) => block(s - 0.12, 0.12, -0.36, 0.092, 0.41, 0.41, iron)),
    block(-2, 0.17, 0, 0.12, 2.35, 1.37, iron),
    sides.map((s) => merge(
      panel(0, 0.34, 0.069, 1.18, 1.9, cream), panel(0, 0.34, 0.078, 1.18, 0.52, copper),
      panel(0, 1.78, 0.079, 0.8, 0.19, red),
      repeat(3, (i) => panel((i - 1) * 0.31, 0.86, 0.077, 0.25, 0.32 + 0.19 * i, gold)),
    ).rotateY(s * Math.PI / 2).translate([-2, 0, 0])),
    block(2.18, 0.12, 0.61, 0.064, 3.18, 0.064, zinc),
    block(2.18, 2.38, 0.64, 0.48, 0.86, 0.095, "trim"),
    panel(2.18, 3.01, 0.695, 0.48, 0.23, red),
    repeat(3, (i) => [
      panel(2.015, 2.88 - i * 0.134, 0.696, 0.12, 0.1, [gold, red, copper][i]),
      panel(2.23, 2.9 - i * 0.134, 0.696, 0.24, 0.04, iron),
    ]),
  );
}

function terrace() {
  const chair = merge(
    block(0, 0.43, 0.7, 0.43, 0.065, 0.43, wood),
    block(0, 0.61, 0.89, 0.44, 0.25, 0.067, wine),
    sides.map((s) => [
      block(s * 0.18, 0, 0.89, 0.043, 0.64, 0.043, iron),
      block(s * 0.18, 0, 0.53, 0.043, 0.44, 0.043, iron),
    ]),
  );
  return merge(
    cylinder({ radius: 0.32, height: 0.11, color: iron }),
    cylinder({ radius: 0.064, height: 2.92, color: wood }),
    cylinder({ at: [0, 0.71, 0], radius: 0.52, height: 0.08, bottom: wood, color: cream }),
    repeat(4, (i) => chair.rotateY(i * Math.PI / 2 + 0.08)),
    lathe([[0, 2.39], [1.73, 2.27], [1.73, 2.46], [0.21, 2.89], [0, 2.94]], {
      sides: 12, color: (i, j) => j === 0 ? wine : i % 2 ? red : cream,
    }),
  );
}

function limeTree() {
  const crown = lathe([[0, 0], [1.91, 0.5], [2.4, 2.28], [1.9, 3.74], [0.8, 4.45], [0, 4.51]], {
    sides: 9, color: (i, j) => j === 0 ? "farm.hedge" : (i + j) % 4 ? "farm.leaves" : "farm.clover",
  });
  return merge(
    box({ size: [2.47, 0.74, 2.47], topScale: 1.09, color: copper, top: wood }),
    block(0, 0.67, 0, 2.78, 0.14, 2.78, iron), block(0, 0.81, 0, 2.47, 0.04, 2.47, wood),
    cylinder({ radius: 0.27, height: 4, radiusTop: 0.16, color: wood }),
    sides.map((s) => beam([0, 2.2, 0], [s * 1.4, 4, s * 0.57], { width: 0.22, color: wood })),
    crown.translate([0.17, 3.41, 0]),
    crown.scale(0.68).translate([-1, 3.18, 0.49]),
  );
}

export const street = [
  { id: "postbox", name: "Borne postale en fonte", build: postbox },
  { id: "lantern", name: "Réverbère à trois lanternes", build: lantern },
  { id: "terrace", name: "Terrasse de brasserie", build: terrace },
  { id: "lime-tree", name: "Tilleul en bac", build: limeTree },
];
