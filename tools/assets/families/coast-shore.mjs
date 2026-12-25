/** Chalk headlands with a scalloped beach, or an offshore fishing village. */
import { box, cylinder, merge, prism, repeat } from "../modeling/index.mjs";
import { sandstone } from "./canyon-pillar.mjs";
import { lighthouse, yacht } from "./coast-tower.mjs";

export const DEFAULTS = { island: false };

function bluff(width, depth, height) {
  return sandstone(width, depth, [
    [0, 1, 0, "coast.slate"], [height * 0.23, 0.92, 0, "coast.chalk"],
    [height * 0.71, 0.8, -0.07, "trim"], [height * 0.93, 0.7, -0.1, "coast.grass"],
    [height, 0.65, -0.1],
  ], "coast.grass");
}

function village() {
  return merge(
    bluff(205, 132, 28),
    lighthouse("coast.red", true).scale(0.58).translate([29, 28, 4]),
    repeat(7, (i) => {
      const height = 9 + (i * 3) % 7;
      return merge(
        box({ size: [14, height, 12], color: i % 2 ? "trim" : "facade" }),
        prism([[-8, 0], [8, 0], [0, 6]], { length: 14, at: [0, height, 0], color: "farm.tile" }),
        box({ size: [4, 7, 12.5], color: "port.navy" }),
      ).translate([-56 + i * 16, 28, i % 2 ? -17 : 18]);
    }),
    yacht("coast.red").scale([1.2, 0.31, 0.55]).translate([-147, 2, -60]),
  );
}

export function build(params) {
  if (params.island) return village();
  return merge(
    box({ size: [190, 8, 240], color: "coast.sand", topScale: 0.97 }),
    [81, 109, 128, 77, 95].map((h, i) => bluff(161, 80, h).translate([-21 + i * 7, 7, (i - 2) * 40])),
    repeat(6, (i) => {
      const z = (i - 2.5) * 32;
      return merge(
        bluff(29, 32, 13 + (i * 7) % 18).translate([75 + i * 4, 0, z]),
        cylinder({ radius: 11, height: 12, sides: 6, radiusTop: 6, color: "coast.tree",
          at: [-21 + i * 7, [88, 116, 135, 135, 84, 102][i] - 4, z] }),
      );
    }),
  );
}
