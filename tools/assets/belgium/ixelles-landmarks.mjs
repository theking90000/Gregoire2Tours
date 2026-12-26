import { box, cylinder, merge, prism, repeat } from "../modeling/index.mjs";
import {
  block, brick, cream, glass, iron, lancet, limestone, panel, pediment, saddle, sides, slate,
  stone, windowBay, windowCross, wine, wood, zinc,
} from "./masonry.mjs";

const sand = "port.tan";

function belfry() {
  // The square base changes to an octagonal bell chamber. Only its four
  // cardinal faces carry the paired louvres.
  const face = merge(
    block(3.74, 0, 3.74, 1.77, 29.22, 1.77, sand),
    sides.map((s) => [
      windowBay(1.09, 5.84, stone, glass, "pointed").translate([s * 0.86, 5.32, 4.3]),
      lancet(s * 0.7, 27.01, 4.23, 1.06, 4.6, iron),
      repeat(4, (i) => panel(s * 0.7, 27.4 + 0.9 * i, 4.25, 1.1, 0.16, zinc)),
    ]),
    [15, 21].map((y) => panel(0, y, 4.33, 0.18, 1.6, iron)),
    block(0, 26.43, 4.4, 5.83, 0.19, 0.44, limestone),
  );
  return merge(
    block(0, 0, 0, 8.6, 26.5, 8.6, sand),
    block(0, 0, 0, 9.41, 2.19, 9.41, limestone),
    repeat(4, (i) => face.rotateY(i * Math.PI / 2)),
    cylinder({ at: [0, 26.5, 0], radius: 4.52, height: 7.61, color: sand, top: zinc }),
    cylinder({ at: [0, 34.11, 0], radius: 3.98, height: 3.13, color: sand, top: zinc }),
    repeat(8, (i) => lancet(0, 34.24, 3.71, 0.99, 2, iron).rotateY(i * Math.PI / 4)),
    cylinder({ at: [0, 37.24, 0], radius: 3.69, radiusTop: 0.08, height: 11.6, color: slate }),
    block(0, 48.47, 0, 0.15, 1.39, 0.15, iron),
    block(0, 49.27, 0, 0.77, 0.14, 0.18, iron),
  );
}

export function holyCross() {
  const aisle = merge(
    block(0, 0, 0, 7.6, 11.4, 33, sand),
    block(0, 0, 0, 7.81, 1.77, 33.25, limestone),
    prism([[-4.03, 0], [4.03, 0], [0, 3.78]], { length: 33.33, color: slate, ends: sand })
      .translate([0, 11.4, 0]),
    repeat(5, (i) => [
      windowBay(2.84, 7.51, stone, glass, "pointed").rotateY(Math.PI / 2).translate([3.8, 2.57, i * 6.6 - 13.2]),
      block(3.88, 0, i * 6.6 - 16.14, 1.39, 9.6, 0.71, sand),
      box({ size: [1.39, 1.88, 0.71], at: [3.88, 9.6, i * 6.6 - 16.14], topScale: 0.49, color: stone }),
    ]),
  );
  const naveFace = merge(
    repeat(3, (i) => [
      windowBay(1.26, 6.9, stone, "port.navy", "pointed").translate([(i - 1) * 1.43, 9.71, 0]),
      lancet((i - 1) * 1.31, 19.22, 0.27, 1.06, i === 1 ? 3.87 : 2.61, iron),
    ]),
    block(0, 8.78, 0, 11.7, 0.68, 0.8, limestone),
    repeat(14, (i) => panel((i - 6.5) * 0.82, 8.86, 0.42, 0.62, 0.49, zinc)),
  );
  return merge(
    block(0, 0, 0, 11.76, 18.6, 35, sand),
    prism([[-6.12, 0], [6.12, 0], [0, 7.54]], { length: 35.49, color: slate, ends: sand })
      .translate([0, 18.6, 0]),
    sides.map((s) => [
      naveFace.scale([1, 1, s]).translate([0, 0, 17.5 * s]),
      aisle.scale([s, 1, 1]).translate([s * 9.53, 0, 0]),
      repeat(5, (i) => lancet(-12 + i * 6, 15.18, 5.92, 1.53, 2.82, iron).rotateY(s * Math.PI / 2)),
    ]),
    belfry().translate([10.22, 0, 14.19]),
    windowBay(6.11, 6.57, stone, iron, "round").translate([0, 1.41, 17.5]),
    windowBay(4.93, 5.93, limestone, wood, "round").translate([0, 1.41, 17.7]),
    panel(0, 1.68, 17.8, 0.17, 5.32, iron),
    windowBay(2.81, 3.53, stone, wood, "round").translate([-9.33, 1.41, 16.63]),
    lancet(-9.33, 5.76, 16.56, 1.21, 4.66, iron),
    repeat(7, (i) => block(-3.94, i * 0.23, 18.21 - i * 0.23, 18.82, 0.23, 6.23 - i * 0.46, limestone)),
    block(0, 25.97, 17.54, 0.27, 1.08, 0.26, limestone),
    block(0, 26.48, 17.54, 0.88, 0.23, 0.28, limestone),
  );
}

function schoolWing(bays, centralBlock = false) {
  const width = bays * 3.31;
  const front = merge(
    repeat(bays, (i) => {
      const x = (i - (bays - 1) / 2) * 3.31;
      if (centralBlock && Math.abs(x) < 6) return null;
      return [1.01, 5.8].map((y) => merge(
        windowBay(2.14, 3.39, cream, glass, "round"), windowCross(2.14, 3.39, cream, true),
      ).translate([x, y, 5.51]));
    }),
    repeat(bays + 1, (i) => block(i * 3.31 - width / 2, 0, 5.58, 0.53, 9.57, 0.41, wine)),
  );
  return merge(
    block(0, 0, 0, width + 0.52, 9.58, 11, brick),
    saddle(width + 0.87, 11.42, 2.76, brick).translate([0, 9.58, 0]),
    front,
    repeat(bays, (i) => [1.01, 5.8].map((y) => {
      const x = (i - (bays - 1) / 2) * 3.31;
      return merge(panel(x, y, 5.54, 2.14, 3.39, cream), panel(x, y + 0.2, 5.57, 1.8, 2.99, glass))
        .rotateY(Math.PI);
    })),
    sides.map((s) => [1.01, 5.8].map((y) =>
      windowBay(2.12, 3.22, cream).rotateY(s * Math.PI / 2).translate([s * (width / 2 + 0.27), y, 0]))),
    [0.58, 4.84, 9.38].map((y) => block(0, y, 0, width + 0.67, 0.27, 11.66, cream)),
    sides.map((s) => block(s * (width / 2 - 3.31), 10.77, -0.5, 0.96, 2.48, 1.36, limestone)),
  );
}

export function school() {
  return merge(
    schoolWing(15, true),
    schoolWing(8).rotateY(Math.PI / 2).translate([19.23, 0, -18.24]),
    block(0, 0, 0, 12.21, 14.57, 13.04, wine),
    box({ size: [12.93, 3.67, 13.73], topScale: 0.51, at: [0, 14.57, 0], color: slate }),
    [0.18, 4.79, 9.45, 14.22].map((y) => block(0, y, 0, 12.68, 0.42, 13.63, cream)),
    sides.map((s) => [
      block(s * 5.77, 0, 6.54, 0.77, 14.56, 0.36, stone),
      block(s * 5.77, 14.52, 6.54, 0.57, 1.73, 0.27, cream),
      repeat(3, (i) => [1.2, 5.78, 10.68].map((y) =>
        windowBay(2.24, 3.21, cream, i === 1 && y === 1.2 ? wood : glass, "round")
          .scale([1, 1, s]).translate([(i - 1) * 3.4, y, 6.52 * s]))),
    ]),
    block(0, 0, 6.83, 2.76, 3.34, 0.42, wood),
    windowBay(2.71, 4.28, stone, wood, "round").translate([0, 0.22, 7.04]),
    pediment(3.42, 0.84, cream, 1.35).translate([0, 4.36, 6.61]),
    block(0, 0, 7.03, 3.12, 0.32, 1.79, limestone),
  );
}
