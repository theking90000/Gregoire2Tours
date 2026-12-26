// Brick corner buildings. Vertical bays read as walls, horizontal amber
// edges as a roof one can ride. Each end faces a possible approach.
import { box, merge, repeat } from "../modeling/index.mjs";
import { CIMES } from "../cimes.mjs";
import { block, brick, cream, glass, iron, limestone, slate, stone } from "../belgium/masonry.mjs";

export const DEFAULTS = { width: 36.88, depth: 36.88, height: 110, wall: brick, terrace: false };

export function build(params) {
  const { width, depth, height, wall, terrace } = { ...DEFAULTS, ...params };
  const top = CIMES.cut + height;
  const floors = Math.floor(height / 10) - 1;
  const bays = Math.max(3, Math.floor(depth / 9));
  const windows = (columns, length, offset) => merge(
    repeat(columns, (i) => {
      const x = ((i + 0.5) / columns - 0.5) * (length - 4);
      return [
        block(x, CIMES.cut + 5, offset - 0.7, 5.2, height - 11, 0.6, glass),
        block(x, CIMES.cut + 5, offset - 0.35, 0.6, height - 11, 0.35, iron),
      ];
    }),
    repeat(floors, (j) => block(0, CIMES.cut + (j + 1) * 10, offset - 0.52, length - 1.3, 3, 0.9, wall)),
  );
  const ends = windows(4, width, depth / 2);
  const sides = windows(bays, depth, width / 2);
  return merge(
    box({ size: [width - 1.5, top - 4, depth - 1.5], color: wall, top: false }),
    block(0, CIMES.cut, 0, width - 0.3, 6, depth - 0.3, limestone),
    [0, Math.PI].map((angle) => [ends.rotateY(angle), sides.rotateY(angle + Math.PI / 2)]),
    block(0, top - 5, 0, width - 0.5, 2, depth - 0.5, cream),
    box({ size: [width, 3, depth], at: [0, top - 3, 0], color: slate, top: terrace ? "cimes.ride" : stone }),
    terrace && [-1, 1].map((s) => block(s * (width / 2 - 1), top, 0, 2, 0.18, depth, "obstacle.amber")),
    !terrace && [
      block(0, CIMES.cut + 15, 0, width, 2.8, depth, cream),
      block(0, top - 21, 0, width, 2.8, depth, stone),
      [-1, 1].map((s) => block(s * (width / 2 - 3), CIMES.cut + 6, 0, 1.5, height - 11, depth, cream)),
    ],
  );
}
