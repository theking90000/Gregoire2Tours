/** Timber derrick over the wash. Its thin beam retains the crane's two
 * escapes (a duck or a jump), with the three volumes in the same order. */
import { beam, box, merge, repeat } from "../modeling/index.mjs";
import { collision } from "./cimes-crane.mjs";

export const DEFAULTS = { jib: 60 }; // metres from the post to the tip
export { collision };

function timber(params, coarse) {
  const [mast, arm, ballast] = collision({ ...DEFAULTS, ...params });
  function mill({ min, max }, color) {
    return box({ size: max.map((u, i) => u - min[i]), color, bottom: "canyon.bark",
      at: [(min[0] + max[0]) / 2, min[1], (min[2] + max[2]) / 2] });
  }
  const x = (mast.min[0] + mast.max[0]) / 2;
  const z = (mast.min[2] + mast.max[2]) / 2;
  const tip = -ballast.min[0], y = arm.min[1];
  return merge(
    mill(mast, "canyon.bark"), mill(arm, "canyon.timber"), mill(ballast, "canyon.copper"),
    // Rock footing and fittings enclose the source volumes symmetrically
    // around z = 0, including the offset of the timber post.
    box({ size: [8, y - 6, 12], at: [x, 0, 0], color: "canyon.rust", top: "canyon.ochre" }),
    box({ size: [5, 3.7, 5], at: [tip - 2.5, y - 0.1, z], color: "canyon.vermilion", bottom: "canyon.flint" }),
    !coarse && [
      repeat(Math.round((tip - x) / 8), (i) => box({ size: [2.4, 3.7, 4.6], at: [tip - 7 - i * 8, y - 0.1, z],
        color: "canyon.rope", bottom: "canyon.bark" })),
      [ballast.min[0] + 1, x + 7].map((u) => beam([x, mast.max[1] - 1, z], [u, y + 3, z],
        { width: 0.65, color: "canyon.rope" })),
    ],
  );
}

export const build = (params) => timber(params, false);
export const silhouette = (params) => timber(params, true);
