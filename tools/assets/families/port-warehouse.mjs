/** Gabled transit sheds. Their loading doors face the grid (+x). */
import { box, merge, prism, repeat } from "../modeling/index.mjs";

export const DEFAULTS = {
  bays: 2, // neighbouring sheds on a shared apron
  height: 28,
  paint: "facade",
};

function door(x, z, width) {
  return merge(
    box({ size: [1, 18, width + 2], at: [x, 0, z], color: "port.navy" }),
    box({ size: [0.4, 16, width], at: [x + 0.5, 0, z], color: "port.roof" }),
    repeat(4, (i) => box({ size: [0.35, 0.42, width], at: [x + 0.7, i * 4, z], color: "port.navy" })),
    [-1, 1].map((s) => box({ size: [1, 3.2, 1.1], at: [x + 1.6, 0, z + s * (width / 2 + 2)], color: "obstacle.amber" })),
  );
}

export function build(params) {
  const { bays, height, paint } = { ...DEFAULTS, ...params };
  const b = 108 / bays / 2;
  const w = 62;
  return repeat(bays, (i) => {
    const h = height - (i % 2) * 3, peak = h + b * 0.36;
    const shed = merge(
      prism([[-b + 0.6, 0], [b - 0.6, 0], [b - 0.6, h], [0, peak], [-b + 0.6, h]],
        { length: w, color: paint, ends: paint }),
      prism([[-b, h - 0.4], [0, peak - 0.4], [b, h - 0.4], [b, h + 1.1], [0, peak + 1.1], [-b, h + 1.1]],
        { length: w + 3, color: "port.roof" }),
      box({ size: [b * 0.6, 3, 0.6], at: [0, h - 2, w / 2], color: "glazing.dark" }),
      // Clerestory band along the exposed flank.
      box({ size: [2 * b - 0.8, 4, w - 5], at: [0, h - 6, 0], color: "glazing.dark" }),
      repeat(6, (j) => box({ size: [2 * b - 0.6, h, 1], at: [0, 0, (j - 2.5) * 11], color: "port.edge", top: false })),
    ).rotateY(Math.PI / 2);
    return merge(shed, door(w / 2, 0, b * 0.78)).translate([0, 0, (2 * i + 1 - bays) * b]);
  });
}
