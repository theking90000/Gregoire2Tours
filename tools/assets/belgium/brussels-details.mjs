import { beam, box, lathe, merge, prism, repeat } from "../modeling/index.mjs";
import { block, cream, glass, gold, iron, panel, sides, stone, wood, zinc } from "./masonry.mjs";
import { lettering } from "./lettering.mjs";

export function streetPlate() {
  const enamel = "port.navy";
  // Keep the older spelling with a double O as on the original plaque.
  return merge(
    block(0, 0, 0, 0.961, 0.63, 0.032, enamel),
    panel(0, 0.017, 0.017, 0.929, 0.596, "trim"),
    panel(0, 0.023, 0.018, 0.917, 0.584, enamel),
    panel(0, 0.311, 0.02, 0.42, 0.007, "trim"),
    lettering("GRAND’ PLACE").translate([0, 0.399, 0.02]),
    lettering("GROOTE MARKT").translate([0, 0.132, 0.02]),
    sides.map((s) => [0.015, 0.615].map((y) => block(s * 0.351, y - 0.007, 0.018, 0.016, 0.014, 0.011, zinc))),
  );
}

// Immediately below the red and green blinds of La Brouette.
export function planter() {
  const chalkboard = merge(
    prism([[-0.32, 0], [0.32, 0], [0.32, 0.86], [0.23, 1], [0, 1.06], [-0.23, 1], [-0.32, 0.86]],
      { length: 0.06, color: wood }),
    panel(0, 0.12, 0.032, 0.56, 0.73, iron),
    panel(0, 0.75, 0.034, 0.26, 0.027, gold),
    repeat(5, (i) => [
      panel(-0.079, 0.22 + 0.1 * i, 0.034, i % 2 ? 0.2 : 0.29, 0.013, cream),
      panel(0.173, 0.22 + 0.1 * i, 0.034, 0.063, 0.013, cream),
    ]),
  ).map(([x, y, z]) => [x, y, z + 0.27 * (1.06 - y)]);
  const flowers = repeat(7, (i) => {
    const x = (i - 3) * 0.26, y = 0.53 + 0.034 * (i % 3);
    return merge(
      lathe([[0, -0.17], [0.226, -0.02], [0.14, 0.099], [0, 0.19]],
        { sides: 6, color: i % 2 ? "farm.leaves" : "farm.hedge", at: [x, y, 0] }),
      sides.map((s) => lathe([[0, 0], [0.086, 0.081], [0, 0.14]], {
        sides: 5, at: [x + 0.04 * s, y + 0.054, s * 0.131],
        color: s * i % 3 === 1 ? cream : "coast.red",
      })),
    );
  });
  return merge(
    box({ size: [1.93, 0.44, 0.57], color: stone, top: wood }),
    block(0, 0.42, 0, 2, 0.06, 0.61, wood),
    sides.map((s) => merge(
      block(0.96 * s, 0, 0, 0.105, 0.57, 0.64, wood),
      [0.12, 0.24, 0.36].map((y) => panel(0, y, 0.29, 1.81, 0.016, wood).scale([1, 1, s])),
    )),
    flowers,
    merge(chalkboard, chalkboard.rotateY(Math.PI)).rotateY(-0.36).translate([1.42, 0, 0.24]),
  );
}

// Gilded barrow on a blue cartouche, the guild's emblem. Can also hang on
// other shop fronts independently of the house.
export function barrow() {
  const plaque = [[-0.64, -0.14], [-0.49, -0.28], [-0.21, -0.24], [0, -0.31], [0.21, -0.24],
    [0.49, -0.28], [0.64, -0.14], [0.64, 0.14], [0.49, 0.28], [0.21, 0.24],
    [0, 0.31], [-0.21, 0.24], [-0.49, 0.28], [-0.64, 0.14]];
  const rod = (a, b) => beam([...a, 0.097], [...b, 0.097], { width: 0.031, color: gold, ends: gold });
  const wheel = lathe([[0.11, -0.013], [0.11, 0.013], [0.085, 0.013], [0.085, -0.013], [0.11, -0.013]],
    { sides: 10, color: gold }).map(([x, y, z]) => [x - 0.38, -z - 0.05, y + 0.107]);
  return merge(
    prism(plaque, { length: 0.12, color: gold }),
    prism(plaque, { length: 0.05, color: glass }).scale([0.88, 0.8, 1]).translate([0, 0, 0.05]),
    wheel,
    repeat(5, (i) => {
      const angle = i * 2 * Math.PI / 5;
      return rod([-0.38, -0.05], [-0.38 + Math.cos(angle) * 0.09, -0.05 + Math.sin(angle) * 0.09]);
    }),
    rod([-0.38, -0.05], [-0.25, 0.14]), rod([-0.25, 0.14], [-0.19, -0.09]),
    sides.map((s) => merge(
      rod([-0.28, 0.049 * s - 0.04], [0.14, 0.049 * s - 0.09]),
      rod([0.14, 0.049 * s - 0.09], [0.47, 0.049 * s + 0.076]),
      rod([0.47, 0.049 * s + 0.076], [0.52, 0.049 * s + 0.076]),
    )),
    repeat(4, (i) => rod([-0.15 + i * 0.095, 0.003 - i * 0.011], [-0.15 + i * 0.095, -0.121 - i * 0.011])),
  ).translate([0, 0.31, 0]);
}
