/** Terraced earth at the transition to the peaks. The front faces -z. */
import { box, merge, repeat } from "../modeling/index.mjs";

export const DEFAULTS = { width: 480 };

export function build(params) {
  const { width } = { ...DEFAULTS, ...params };
  return merge(
    box({ size: [width, 213, 18], color: "farm.earth" }),
    box({ size: [width, 6, 19], at: [0, 213, 0], color: "farm.pasture" }),
    repeat(14, (i) => {
      const height = 151 + (i * 43) % 52;
      return box({ size: [width / 14, height, 14], at: [width * ((i + 0.5) / 14 - 0.5), 0, -8],
        color: i % 2 ? "farm.wood" : "farm.earth", topScale: 0.69, top: "farm.hedge" });
    }),
  );
}
