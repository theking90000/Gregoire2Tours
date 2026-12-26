import { beam, cylinder, lathe, merge, prism, repeat, tube } from "../modeling/index.mjs";
import { block, cream, gold, iron, limestone, slate, wine, wood, zinc } from "./masonry.mjs";

// The freestanding letters on Place Léopold. All outlines, including the
// counter of the O, have thickness and are readable from either side.
export function sign() {
  const shape = (x, points, color = "trim") => prism(points, { at: [x, 0.19, 0], length: 0.32, color });
  return merge(
    block(0, 0, 0, 7.8, 0.19, 0.84, iron),
    block(-3.51, 0.19, 0, 0.34, 1.52, 0.32, "trim"),
    shape(-2.41, [[0, 0], [-0.73, 0.78], [-0.78, 1.11], [-0.65, 1.41], [-0.32, 1.52],
      [0, 1.34], [0.32, 1.52], [0.65, 1.41], [0.78, 1.11], [0.73, 0.78]], "coast.red"),
    shape(-0.77, [[-0.72, 0], [-0.72, 1.52], [-0.34, 1.52], [0, 0.77], [0.34, 1.52],
      [0.72, 1.52], [0.72, 0], [0.38, 0], [0.38, 0.86], [0.09, 0.25],
      [-0.09, 0.25], [-0.38, 0.86], [-0.38, 0]]),
    lathe([[0.7, -0.16], [0.7, 0.16], [0.37, 0.16], [0.37, -0.16], [0.7, -0.16]],
      { sides: 14, color: "trim" }).map(([x, y, z]) => [x * 0.93 + 0.68, 0.95 - z * 1.09, y]),
    shape(2.03, [[-0.6, 0], [-0.6, 1.52], [-0.27, 1.52], [0.28, 0.61], [0.28, 1.52],
      [0.6, 1.52], [0.6, 0], [0.27, 0], [-0.28, 0.9], [-0.28, 0]]),
    shape(3.21, [[0.45, 1.52], [-0.26, 1.52], [-0.49, 1.29], [-0.49, 0.88], [0.18, 0.52],
      [0.18, 0.32], [-0.46, 0.32], [-0.46, 0], [0.26, 0], [0.51, 0.21], [0.51, 0.69],
      [-0.16, 1.05], [-0.16, 1.2], [0.45, 1.2]]),
  );
}

function horse(color) {
  const profile = [
    [-0.9, 0], [-0.74, 0.52], [-0.5, 0.69], [0.22, 0.69], [0.5, 1.16], [0.54, 1.32],
    [0.65, 1.14], [0.98, 0.92], [0.91, 0.76], [0.62, 0.82], [0.55, 0.39], [0.8, 0.41],
    [0.96, 0.06], [0.83, 0.03], [0.72, 0.26], [0.38, 0.13], [-0.39, 0.26], [-0.69, -0.04],
  ];
  return merge(
    prism(profile, { length: 0.34, color }),
    block(-0.09, 0.55, 0, 0.45, 0.2, 0.46, wine),
    prism([[-0.59, 0.59], [-1.03, 0.57], [-1.23, 0.02], [-0.82, 0.32]], { length: 0.22, color: gold }),
    beam([0.24, 0.71, 0], [0.48, 1.18, 0], { width: 0.38, depth: 0.11, color: gold, ends: gold }),
  );
}

export function carousel() {
  const red = "coast.red";
  return merge(
    lathe([[4.32, 0], [4.32, 0.2], [4.14, 0.21], [4.14, 0.53], [0, 0.53]], {
      sides: 20, color: (_, j) => [iron, cream, red, wood][j],
    }),
    cylinder({ radius: 1.22, height: 3.65, sides: 10, color: wine }),
    lathe([[0, 3.4], [4.15, 3.4], [4.4, 3.55], [4.4, 4.06], [4.52, 4.14], [0.4, 5.34], [0, 5.55]], {
      sides: 20, color: (i, j) => [cream, gold, wine, gold, i % 2 ? red : cream, gold][j],
    }),
    lathe([[0.17, 5.4], [0.08, 5.8], [0.22, 5.98], [0, 6.25]], { sides: 8, color: gold }),
    repeat(10, (i) => merge(
      block(0, 0.53, 3.03, 0.077, 2.88, 0.077, gold),
      horse(i % 2 ? cream : "trunk").translate([0, i % 2 ? 0.87 : 1.11, 3.03]),
      block(0, 0.53, 1.22, 0.15, 2.88, 0.14, gold),
      prism([[-0.84, 0], [0, 0.28], [0.84, 0], [0, -0.18]], { length: 0.13, color: gold }).translate([0, 3.8, 4.36]),
    ).rotateY(i * Math.PI / 5)),
  );
}

// Looking down a body diagonal turns the eight corners of a cube into the
// top, two offset triangles and the lower sphere. The ninth is the centre.
export function atomium({ sphereSides = 14, pipeSides = 7 } = {}) {
  const nodes = [[0, 9.4, 0]];
  for (let level = 0; level < 2; level++) {
    for (let i = 0; i < 3; i++) {
      const a = i * Math.PI * 2 / 3 + level * Math.PI;
      nodes.push([39.3 * Math.sin(a), 37.1 + level * 27.8, 39.3 * Math.cos(a)]);
    }
  }
  nodes.push([0, 92.6, 0]);
  const centre = [0, 51, 0];
  const pipe = (a, b) => tube([a, b], { radius: 1.65, sides: pipeSides, color: "chrome", ends: false });
  const sphere = lathe([[0, -9], [5.4, -7.2], [8.52, -3], [9, 0], [8.52, 3], [5.4, 7.2], [0, 9]], {
    sides: sphereSides, color: (i, j) => [slate, zinc, i % 3 ? iron : slate, "chrome.light", "chrome", "port.salt"][j],
  });
  const strut = merge(
    prism([[38, 30], [40.6, 30], [50, 0], [45.7, 0]], { length: 4.6, color: "chrome" }),
    block(47.8, 0, 0, 6.4, 1.1, 6.6, limestone),
  ).rotateY(-Math.PI / 2);
  return merge(
    sphere.translate(centre),
    nodes.map((p) => [sphere.translate(p), pipe(centre, p)]),
    repeat(3, (i) => [
      pipe(nodes[0], nodes[1 + i]), pipe(nodes[7], nodes[4 + i]),
      pipe(nodes[1 + i], nodes[4 + (i + 1) % 3]), pipe(nodes[1 + i], nodes[4 + (i + 2) % 3]),
      strut.rotateY(i * Math.PI * 2 / 3),
    ]),
    cylinder({ radius: 11, height: 2.86, sides: 16, color: iron, top: zinc }),
    block(0, 101.32, 0, 0.18, 3.9, 0.18, iron),
    [iron, gold, "coast.red"].map((color, i) => block(0.54 + i * 0.92, 103.22, 0, 0.92, 1.87, 0.09, color)),
  );
}
