// The first 100 m of the side tile are the courtyards behind the landmarks.
// One row of pitched roofs and two rows of larger blocks fill the horizon.
import { box, merge, prism, repeat } from "../modeling/index.mjs";
import { tree } from "./farm-meadow.mjs";
import { block, brick, cream, limestone, panel, slate, stone, wine, zinc } from "../belgium/masonry.mjs";

export const DEFAULTS = { phase: 0 };

export function build({ phase = 0 } = {}) {
  const tones = [brick, "port.faded", stone, limestone, wine, cream];
  return merge(
    block(0, 0, 0, 480, 8, 240, "city.lawn"),
    [-1, 1].map((s) => block(s * 240, 6, 0, 1.2, 1.7, 240, limestone)),
    [-1, 1].map((s) => block(0, 6, s * 120, 480, 1.7, 1.2, limestone)),
    block(5, 8, 0, 410, 0.1, 18, limestone),
    block(-110, 8, 0, 21, 0.15, 240, "port.concrete"),
    repeat(4, (i) => tree(-132, 8, (i - 1.5) * 62, 18 + (i * 13 + phase * 7) % 18, "farm.hedge")),
    repeat(8, (i) => {
      const z = (i - 3.5) * 29 + Math.sign(i - 3.5) * 3;
      const h = 22 + (i * 13 + phase * 7) % 31;
      const x = -72;
      return merge(
        block(x, 8, z, 42, h, 28.5, tones[(i + phase) % tones.length]),
        prism([[-14.4, 0], [14.4, 0], [0, 13]], { length: 44, color: i % 3 ? slate : "farm.tile" })
          .rotateY(Math.PI / 2).translate([x, 8 + h, z]),
        block(x - 9, h + 13, z - 6, 4, 8, 5, wine),
        repeat(3, (k) => panel(0, 10 + k * h / 3, 21.3, 22, 3.6, "farm.window")
          .rotateY(-Math.PI / 2).translate([x, 0, z])),
      );
    }),
    repeat(2, (row) => repeat(4, (i) => {
      const x = 25 + row * 137, z = (i - 1.5) * 60;
      const h = 45 + (i * 19 + phase * 23 + row * 31) % 63;
      return merge(
        box({ size: [80, h, 46], at: [x, 8, z], color: tones[(row + i + phase) % tones.length], top: zinc }),
        block(x, 8 + h, z, 69, 7, 34, slate),
        repeat(2, (j) => block(x, 8 + h * (0.38 + 0.36 * j), z, 81, 6, 47, "port.rib")),
      );
    })),
  );
}

// Keep the inner courtyard open while the district is streaming.
export function silhouette({ phase = 0 } = {}) {
  const fronts = [46, 32, 54, 35, 44];
  return merge(
    block(0, 0, 0, 481.2, 8, 241.2, "city.lawn"),
    repeat(5, (i) => block(-72, 8, (i - 2) * 47, 42, fronts[(i + phase) % 5], 44, stone)),
    block(25, 8, 0, 80, 66, 240, "port.distant"),
    block(162, 8, 0, 80, phase ? 108 : 109, 240, zinc),
  );
}
