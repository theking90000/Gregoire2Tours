/** Timber barns, grain bins and the farmhouse beside the flight strip. */
import { beam, box, cylinder, merge, prism, repeat } from "../modeling/index.mjs";
import { tree } from "./farm-meadow.mjs";

export const DEFAULTS = { side: 1 }; // farmyard on either side of the barn

export function cottage(roof = "farm.tile") {
  return merge(
    box({ size: [26, 14, 21], color: "facade", top: false }),
    prism([[-14, 13], [14, 13], [0, 24]], { length: 23, color: roof, ends: "facade" }),
    box({ size: [4, 8, 22], color: "farm.wood" }),
    box({ size: [27, 5, 5], at: [0, 5, 0], color: "farm.window" }),
  );
}

export function barnDoors(width, height, depth) {
  const x = width / 2;
  const timber = { width: width / 17, color: "trim" };
  return merge(
    box({ size: [width, height, depth + 0.4], color: "farm.door" }),
    box({ size: [width + 1, 1.35, depth + 0.8], at: [0, height, 0], color: "trim" }),
    [-1, 1].map((s) => [
      box({ size: [1.2, height, depth + 0.8], at: [s * x, 0, 0], color: "trim" }),
      [-1, 1].map((face) => beam([s * x, 0.6, face * (depth / 2 + 0.42)],
        [-s * x, height - 0.3, face * (depth / 2 + 0.42)], timber)),
    ]),
  );
}

function barn() {
  const roof = [[-22, 16], [-13, 28], [0, 33], [13, 28], [22, 16]];
  return merge(
    box({ size: [41, 17, 49], color: "farm.barn", top: false }),
    prism(roof, { length: 51, color: "farm.tile", ends: "farm.barn" }),
    barnDoors(20, 13, 49),
    box({ size: [5, 6, 51.3], at: [0, 20, 0], color: "farm.window" }),
    repeat(3, (i) => box({ size: [41.3, 5, 5], at: [0, 6, (i - 1) * 13], color: "farm.window" })),
    [-1, 1].map((s) => [
      box({ size: [1, 1, 51], at: [22 * s, 16, 0], color: "trim" }),
      repeat(4, (i) => beam([...roof[i], 25.5 * s], [...roof[i + 1], 25.5 * s], { color: "trim", width: 1.1 })),
    ]),
  );
}

export function bin() {
  return merge(
    cylinder({ radius: 11, height: 39, sides: 10, color: "metal", top: false }),
    cylinder({ radius: 11.6, radiusTop: 1.6, height: 8, at: [0, 39, 0], color: "trim" }),
    [4, 30, 38].map((y) => cylinder({ radius: 11.3, height: 1, sides: 10, at: [0, y, 0], color: "farm.window" })),
  );
}

export function build(params) {
  const { side } = { ...DEFAULTS, ...params };
  return merge(
    barn().rotateY(-0.3).translate([-12, 0, 0]),
    bin().translate([22, 0, 14]),
    cottage().rotateY(0.35).translate([10, 0, 56]),
    tree(-26, 0, 48, 26), tree(32, 0, -16, 19, "farm.hedge"),
    tree(31, 0, 36, 24),
  ).scale([side, 1, 1]);
}
