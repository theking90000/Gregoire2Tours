import { beam, box, cylinder, extrude, lathe, merge, prism, repeat, tube } from "../modeling/index.mjs";
import {
  block, brick, cream, gold, iron, limestone, panel, sides, stone, windowBay,
  windowCross, wine, wood, zinc,
} from "./masonry.mjs";

// A clipped corner at the junction of Klauwaerts and Géo Bernier. Alternate
// projecting bays and narrow windows on either side of the upper step gable.
export function corner() {
  const shape = [[-10, -10], [-10, 10], [6, 10], [10, 6], [10, -10]];
  const facade = merge(
    block(-5.22, 4.22, 10.04, 5.84, 18.07, 0.89, brick),
    repeat(5, (i) => {
      const y = 4.12 + i * 3.64;
      return [
        block(-2, y, 10, 16.08, 0.32, 1.16, cream),
        windowBay(4.62, 2.4, cream).translate([-5.22, y + 0.69, 10.485]),
        sides.map((s) => panel(s * 0.95 - 5.22, y + 0.8, 10.54, 0.16, 2.16, cream)),
        panel(-5.22, y + 2.29, 10.57, 4.33, 0.14, cream),
        [0.11, 3.65].map((x) => windowBay(1.91, 2.41, cream).translate([x, y + 0.68, 10])),
        repeat(5, (j) => windowBay(1.94, 2.4, stone).rotateY(Math.PI).translate([j * 3.84 - 7.68, y + 0.68, -10])),
      ];
    }),
    repeat(4, (i) => windowBay(3.21, 3.2, limestone, iron).translate([i * 3.93 - 7.94, 0.18, 10])),
  );
  return merge(
    extrude(shape, { height: 22.33, color: brick, top: zinc }),
    extrude(shape, { height: 0.46, at: [0, 3.61, 0], color: limestone, bottom: zinc }).scale([1.06, 1, 1.06]),
    facade, facade.scale([-1, 1, 1]).rotateY(Math.PI / 2),
    // Central windows on the chamfer and the stepped parapet above them.
    merge(
      repeat(5, (i) => merge(windowBay(3.66, 2.45, cream), windowCross(3.66, 2.45, cream))
        .translate([0, 4.8 + i * 3.64, 0])),
      windowBay(1.71, 1.05, cream).translate([0, 23.07, 0.06]),
      windowBay(3.25, 3.45, stone, wood, "round").translate([0, 0.01, 0]),
      repeat(4, (i) => block(0, 22.57 + i * 0.98, -0.46, 5.62 - i * 1.29, 0.98, 1.03, brick)),
    ).rotateY(Math.PI / 4).translate([8, 0, 8]),
    extrude(shape, { height: 0.48, at: [0, 22.33, 0], color: cream, bottom: stone }).scale([1.07, 1, 1.07]),
    extrude(shape, { height: 2.82, at: [0, 22.81, 0], color: stone }).scale([0.85, 1, 0.85]),
    extrude(shape, { height: 0.31, at: [0, 25.63, 0], color: zinc, bottom: zinc }).scale([0.88, 1, 0.88]),
    block(-4.3, 25.94, -4.64, 3.44, 1.74, 3.77, brick),
  );
}

function cone() {
  return merge(
    repeat(5, (i) => beam([(i - 2) * 0.091, 0, 0.04], [(i - 2) * 0.14, 0.35 - Math.abs(i - 2) * 0.06, 0.04],
      { width: 0.084, color: i % 2 ? "farm.wheat" : gold, ends: gold })),
    prism([[-0.26, 0.11], [0.26, 0.11], [0, -0.38]], { length: 0.19, color: cream }),
  );
}

export function chipStand() {
  const enamel = "farm.fir";
  return merge(
    block(0, 0, 0, 5.2, 0.18, 2.91, iron),
    block(0, 0.79, 0, 5.05, 1.87, 2.7, cream),
    block(0, 0.18, 0, 5.22, 0.69, 2.79, enamel),
    windowBay(4.71, 1.29, iron, "hangar.lamp").translate([0, 1.01, 1.35]),
    panel(0, 1.19, 1.4, 2.92, 0.96, wood),
    panel(0, 1.57, 1.42, 2.88, 0.07, cream),
    repeat(4, (i) => block(i * 0.41 - 0.81, 1.62, 1.42, 0.25, 0.27, 0.06, i % 2 ? zinc : gold)),
    block(0, 0.98, 1.52, 4.87, 0.11, 0.63, zinc),
    sides.map((s) => [
      block(s * 1.47, 1, 1.45, 0.11, 1.41, 0.16, iron),
      block(s * 2.47, 0.16, 1.34, 0.13, 2.54, 0.13, iron),
      beam([s * 2.23, 1.53, 1.41], [s * 2.23, 2.29, 2.31], { width: 0.067, color: iron }),
      windowBay(1.79, 1.21, enamel).rotateY(s * Math.PI / 2).translate([s * 2.525, 1.02, 0.21]),
    ]),
    repeat(4, (i) => block(i * 0.21 + 0.41, 1.08, 1.58, 0.14, 0.27, 0.15, i % 2 ? brick : gold)),
    windowBay(1.23, 2.14, iron, enamel).rotateY(Math.PI).translate([-1, 0.16, -1.38]),
    box({ size: [5.66, 0.51, 3.29], topScale: 0.87, at: [0, 2.48, 0], color: enamel, bottom: cream }),
    prism([[-1.42, 2.5], [-2.49, 2.29], [-2.49, 2.17], [-1.42, 2.37]],
      { length: 5.35, color: limestone }).rotateY(Math.PI / 2),
    prism([[-1.38, 0], [1.38, 0], [1.38, 0.7], [1.13, 0.94], [-1.13, 0.94], [-1.38, 0.7]],
      { length: 0.17, color: enamel }).translate([0, 2.94, 1.17]),
    cone().translate([0, 3.43, 1.34]),
    sides.map((s) => repeat(3, (i) => panel(s * 0.78, 3.22 + 0.16 * i, 1.29, i === 1 ? 0.81 : 0.55, 0.067, gold))),
    cylinder({ at: [-1.47, 2.97, -0.52], radius: 0.31, height: 0.69, color: zinc }),
    cylinder({ at: [-1.47, 3.65, -0.52], radius: 0.4, height: 0.14, color: iron }),
  );
}

function table() {
  return merge(
    cylinder({ radius: 0.49, at: [0, 0.69, 0], height: 0.09, color: cream, bottom: wood }),
    cylinder({ radius: 0.078, height: 0.69, sides: 5, color: iron }),
    cylinder({ radius: 0.28, height: 0.05, color: iron }),
    sides.map((s) => [
      block(s * 0.72, 0.41, 0, 0.42, 0.09, 0.51, wood),
      block(s * 0.91, 0.49, 0, 0.086, 0.38, 0.47, "port.tan"),
      sides.map((z) => block(s * 0.72, 0, 0.19 * z, 0.33, 0.41, 0.067, iron)),
    ]),
  );
}

export function cafe() {
  return merge(
    block(0, 0, -3.73, 8.22, 3.95, 7.46, stone),
    block(0, 3.95, -3.73, 8.48, 0.24, 7.91, cream),
    block(0, 4.19, -3.73, 8.14, 6.99, 7.32, cream),
    block(0, 11.18, -3.73, 8.46, 0.33, 7.91, zinc),
    block(-2.44, 11.51, -5.15, 1.34, 1.68, 1.16, brick),
    repeat(2, (i) => repeat(3, (j) => sides.map((s) =>
      merge(windowBay(1.8, 2.44, stone), windowCross(1.8, 2.44, stone))
        .scale([1, 1, s]).translate([2.62 * (j - 1), 4.68 + i * 3.45, s * 3.66 - 3.73])))),
    windowBay(5.42, 2.57, iron).translate([-0.94, 0.31, 0]),
    windowBay(1.73, 2.85, iron, wood).translate([2.79, 0.02, 0]),
    windowBay(1.26, 2.55, zinc, iron).rotateY(Math.PI).translate([1.56, 0.07, -7.46]),
    sides.map((s) => panel(s * 0.9 - 0.94, 0.45, 0.06, 0.092, 2.27, iron)),
    panel(-0.94, 2.05, 0.07, 5.09, 0.11, iron),
    block(0, 3.17, 0.12, 7.59, 0.57, 0.28, "scaffold.plank"),
    repeat(13, (i) => prism([[-0.03, 3.15], [-1.81, 2.6], [-1.81, 2.28], [-1.71, 2.28], [-1.71, 2.51], [-0.03, 3]],
      { length: 0.58, color: i % 2 ? cream : "port.ship", ends: i === 0 || i === 12 ? wine : false })
      .rotateY(Math.PI / 2).translate([(i - 6) * 0.58, 0, 0])),
    repeat(3, (i) => table().translate([(i - 1) * 2.53, 0, 1.86])),
    block(0, 0, 3.16, 1.48, 0.62, 0.58, wood),
    box({ size: [1.4, 0.55, 0.47], topScale: 0.78, at: [0, 0.62, 3.16], color: "farm.hedge" }),
  );
}

function willow() {
  return merge(
    cylinder({ radius: 0.62, radiusTop: 0.39, height: 6.3, color: wood }),
    lathe([[0, 4.9], [4.23, 6.34], [2.91, 8.29], [0, 8.84]], { sides: 8, color: "farm.leaves" }),
    repeat(8, (i) => lathe([[0, 1.21 + (i % 3)], [1.26, 4.53], [1.57, 6.41], [0, 7.76]],
      { at: [0, 0, 3.15], sides: 5, color: i % 2 ? "farm.clover" : "farm.hedge" }).rotateY(i * Math.PI / 4)),
  );
}

// A short standalone stretch of pond. The jets and the small floating tree
// are deliberately close enough to fit in the same camera view.
export function pond() {
  const shore = [[-22, 4], [-18, 9], [-8, 12], [8, 11], [19, 8], [23, 3], [21, -6], [12, -10],
    [5, -12], [-9, -11], [-19, -9], [-23, -4]];
  return merge(
    extrude(shore, { height: 0.29, color: "farm.hedge", top: "farm.grass" }).scale([1.1, 1, 1.18]),
    extrude(shore, { at: [0, 0.29, 0], height: 0.049, color: "port.sea" }),
    cylinder({ radius: 3.49, at: [-9, 0.32, 1], height: 0.43, color: wood, top: "farm.grass" }),
    willow().translate([-9.27, 0.75, 1.09]),
    cylinder({ at: [8, 0.33, 0], radius: 0.56, radiusTop: 0.12, height: 6.54, color: "water" }),
    repeat(7, (i) =>
      tube([[0, 0.4, 0], [1, 2.66, 0], [2.52, 3.71, 0], [3.71, 2.94, 0], [5.32, 0.33, 0]],
        { radius: 0.14, sides: 4, color: "port.foam", ends: false }).rotateY(i * Math.PI * 2 / 7).translate([8, 0, 0])),
    [1.55, 5.46, 6.84].map((r) => lathe([[r + 0.28, 0.36], [r, 0.36]], {
      sides: 12, at: [8, 0, 0], color: "coast.glint",
    })),
    repeat(4, (i) => panel(0, 0, 0, 3.26 - i * 0.47, 0.24, "water")
      .map(([x, y]) => [x - 3.28 + i * 1.4, 0.37, 6.87 - y - i * 3.17])),
  );
}
