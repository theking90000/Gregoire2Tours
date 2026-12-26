// Original carpet for the summer flower festival. One shallow bed, with
// raised petals that read from above without modelling individual flowers.
import { Mesh, box, cylinder, merge, repeat } from "../modeling/index.mjs";
import { cream, gold, sides, wine } from "./masonry.mjs";

const leaves = "farm.hedge", red = "coast.red", pink = "facade.rose";

function petal(length, width, color, raised = true) {
  const a = [0, 0, 0], b = [-width, 0, length * 0.62], c = [0, 0, length];
  const d = [width, 0, length * 0.62], tip = [0, 0.09, length * 0.54];
  if (!raised) return new Mesh().quad(a, b, c, d, color);
  return new Mesh()
    .triangle(b, tip, a, color).triangle(c, tip, b, color)
    .triangle(d, tip, c, color).triangle(a, tip, d, color);
}

function rosette(count, radius, outer, inner) {
  const width = radius * 0.56 * Math.tan(Math.PI / count);
  return merge(
    repeat(count, (i) => merge(
      petal(radius, width, outer),
      petal(radius * 0.73, width * 0.66, i % 2 ? gold : inner).translate([0, 0.06, 0]),
    ).rotateY(i * 2 * Math.PI / count)),
    cylinder({ radius: radius * 0.22, height: 0.19, sides: count, color: wine }),
    cylinder({ radius: radius * 0.12, height: 0.08, sides: count, color: gold, at: [0, 0.19, 0] }),
  );
}

export function flowerCarpet() {
  return merge(
    box({ size: [70, 0.11, 24], color: leaves }),
    box({ size: [69.2, 0.05, 23.2], at: [0, 0.11, 0], color: wine }),
    box({ size: [65.5, 0.04, 19.5], at: [0, 0.16, 0], color: gold }),
    box({ size: [64.9, 0.04, 18.9], at: [0, 0.2, 0], color: leaves }),
    sides.map((s) => merge(
      repeat(23, (i) => petal(2.6, 0.77, i % 2 ? red : gold, false)
        .rotateY(Math.PI / 2).translate([(i - 11) * 2.96 - 1.3, 0.18, s * 10.64])),
      repeat(7, (i) => petal(2.42, 0.73, i % 2 ? gold : red, false)
        .translate([33.65 * s, 0.18, 2.71 * (i - 3) - 1.21])),
      rosette(8, 6.52, pink, red).translate([s * 14.1, 0.24, 0]),
      rosette(8, 5.16, red, cream).translate([s * 26.77, 0.24, 0]),
      sides.map((t) => repeat(3, (i) => merge(
        repeat(4, (j) => petal(2.07, 0.84, gold).rotateY(j * Math.PI / 2)),
        petal(1.68, 0.83, wine, false).translate([0, 0.12, -0.84]),
      ).translate([(8.44 + 10.83 * i) * s, 0.24, 6.84 * t]))),
    )),
    rosette(14, 8.86, red, cream).translate([0, 0.24, 0]),
  );
}
