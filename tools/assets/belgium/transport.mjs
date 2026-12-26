// The silver and bronze tram and the yellow-nosed local train share a
// longitudinal axis (+z), a rail height (y = 0) and a few roof fittings.
import { beam, box, loft, merge, repeat } from "../modeling/index.mjs";
import { block, glass, iron, panel, sides, slate, zinc } from "./masonry.mjs";

const silver = "chrome", porcelain = "chrome.light", red = "coast.red", yellow = "obstacle.yellow";
const bronze = "scaffold.plank";

function pantograph() {
  const end = [0, 0.62, -0.84];
  return merge(
    beam([0, 0, 0], end, { width: 0.11, color: iron }),
    sides.map((s) => beam(end, [0.42 * s, 1.24, 0], { width: 0.07, color: iron })),
    block(0, 1.2, 0, 1.7, 0.09, 0.24, iron),
  );
}

// A broad windscreen, rounded shoulders and a projecting skirt. The glazed
// band follows the rake of the nose instead of hovering in front of it.
function cab(tram) {
  const w = tram ? 1.16 : 1.4;
  const sill = tram ? 0.25 : 0.82;
  const lip = tram ? 0.63 : 1.28;
  const waist = tram ? 1.08 : 1.82;
  const crown = tram ? 3.14 : 4.12;
  const shell = tram ? silver : porcelain, paint = tram ? bronze : yellow;
  const skin = loft([
    { z: 0, points: [[-w, sill], [w, sill], [w, lip], [w, waist], [w, crown - 0.36],
      [w - 0.3, crown], [0.3 - w, crown], [-w, crown - 0.36], [-w, waist], [-w, lip]] },
    { z: 0.86, points: [[-w + 0.12, sill], [w - 0.12, sill], [w - 0.03, lip],
      [w - 0.02, waist], [w - 0.12, crown - 0.4], [w - 0.36, crown - 0.11],
      [0.36 - w, crown - 0.11], [0.12 - w, crown - 0.4], [0.02 - w, waist], [0.03 - w, lip]] },
    { z: 1.32, points: [[-w + 0.38, sill + 0.05], [w - 0.38, sill + 0.05],
      [w - 0.27, lip], [w - 0.27, waist], [w - 0.36, crown - 0.49],
      [w - 0.59, crown - 0.28], [0.59 - w, crown - 0.28], [0.36 - w, crown - 0.49],
      [0.27 - w, waist], [0.27 - w, lip]] },
  ], {
    color: (side) => [iron, shell, paint, iron, paint, zinc, paint, iron, paint, shell][side],
    front: paint,
  }).map(([x, y, z]) => [x, y, z - Math.max(0, y - waist) * (z / 1.32) * (tram ? 0.12 : 0.34)]);
  const screen = merge(
    panel(0, waist, 0.01, 2 * w - 0.78, crown - waist - 0.5, iron),
    panel(0, waist + 0.1, 0.02, 2 * w - 0.91, crown - waist - 1.02, glass),
    panel(0, crown - 0.74, 0.03, w * 0.8, 0.085, "chaser.amber"),
    beam([-0.42, waist, 0.038], [0.25, waist + 0.54, 0.038], { width: 0.04, color: iron }),
  ).map(([x, y, z]) => [x, y, 1.32 + z - (y - waist) * (tram ? 0.12 : 0.34)]);
  return merge(
    skin, screen,
    sides.map((s) => [
      block(s * (w - 0.45), lip + 0.025, 1.325, 0.29, 0.19, 0.04, slate),
      panel(s * (w - 0.45), lip + 0.06, 1.355, 0.2, 0.115, "hangar.lamp"),
    ]),
    panel(0, sill + 0.11, 1.337, 2 * w - 0.86, lip - sill - 0.17, silver),
    !tram && [block(0, 0.37, 1.16, 1.86, 0.55, 0.3, zinc), block(0, 0.56, 1.41, 0.55, 0.49, 0.4, iron)],
  );
}

function tramBody(length) {
  const strip = merge(
    panel(0, 0.96, 1.172, length, 1.69, iron),
    panel(0, 2.65, 1.173, length, 0.19, bronze),
    panel(0, 1.09, 1.184, length - 0.24, 1.33, glass),
    sides.map((s) => panel(s * 1.56, 1, 1.195, 0.09, 1.6, iron)),
    panel(0, 0.28, 1.21, 1.45, 2.34, iron),
    sides.map((s) => panel(s * 0.35, 0.38, 1.22, 0.58, 2.06, glass)),
  );
  return merge(
    box({ at: [0, 0.25, 0], size: [2.32, 2.55, length], color: silver, top: false, bottom: iron }),
    box({ at: [0, 2.8, 0], size: [2.32, 0.34, length], color: silver })
      .map(([x, y, z]) => [x * (y > 3 ? 0.74 : 1), y, z]),
    block(0, 3.14, 0, 1.52, 0.29, length * 0.56, zinc),
    block(0, 0, 0, 1.91, 0.32, 2.32, iron),
    strip.rotateY(Math.PI / 2), strip.rotateY(-Math.PI / 2),
  );
}

export function tram() {
  const car = tramBody(5.5);
  const nose = cab(true).translate([0, 0, 14.75]);
  return merge(
    repeat(5, (i) => car.translate([0, 0, (i - 2) * 6])),
    repeat(4, (i) => {
      const z = (i - 1.5) * 6;
      return [block(0, 0.35, z, 2, 2.6, 0.5, iron), block(0, 0.32, z, 2.09, 2.69, 0.14, zinc)];
    }),
    nose, nose.rotateY(Math.PI),
    pantograph().translate([0, 3.4, 6]),
  );
}

function carriage() {
  const windows = merge(
    [-7.3, 7.3].map((x) => [
      panel(x, 0.85, 1.42, 1.76, 2.78, red),
      sides.map((s) => panel(x + s * 0.39, 1.84, 1.44, 0.6, 1.5, iron)),
      panel(x, 0.86, 1.45, 0.04, 2.72, slate),
    ]),
    [-9.2, -5, -3, -1, 1, 3, 5, 9.2].map((x) => [
      panel(x, 1.92, 1.416, 1.79, 1.31, iron), panel(x, 2.04, 1.426, 1.58, 1.11, glass),
    ]),
  );
  return merge(
    block(0, 0.22, 0, 2.42, 0.61, 20.86, iron),
    [-7, 7].map((z) => block(0, 0, z, 2.55, 0.73, 3.16, slate)),
    box({ at: [0, 0.91, 0], size: [2.8, 2.85, 21], color: porcelain, top: false }),
    block(0, 0.55, 0, 2.81, 0.36, 21, "port.navy"),
    box({ at: [0, 3.76, 0], size: [2.8, 0.36, 21], color: zinc })
      .map(([x, y, z]) => [x * (y > 4 ? 0.79 : 1), y, z]),
    block(0, 4.12, 0, 1.7, 0.28, 6, silver),
    windows.rotateY(Math.PI / 2), windows.rotateY(-Math.PI / 2),
  );
}

export function train() {
  const car = carriage();
  const head = merge(car.translate([0, 0, 21.7]), cab(false).translate([0, 0, 32.2]),
    block(0, 0.89, 10.85, 2.35, 2.86, 0.7, slate));
  return merge(car, head, head.rotateY(Math.PI), pantograph().translate([0, 4.39, 1]));
}
