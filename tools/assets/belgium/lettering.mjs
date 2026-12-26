import { merge } from "../modeling/index.mjs";
import { panel } from "./masonry.mjs";

// Condensed enamel capitals on the Grand-Place sign and Janson hall. The strokes use
// a 4 × 8 grid with y up, so the letters survive without a font or texture.
const oval = [[3, 0], [1, 0], [0, 1], [0, 7], [1, 8], [3, 8], [4, 7]];
const bowl = [[0, 0], [0, 8], [3, 8], [4, 7], [4, 5], [3, 4], [0, 4]];
const e = [[[4, 8], [0, 8], [0, 0], [4, 0]], [[0, 4], [3, 4]]];
const capitals = {
  U: [[[0, 8], [0, 1], [1, 0], [3, 0], [4, 1], [4, 8]]],
  J: [[[0, 1], [1, 0], [3, 0], [4, 1], [4, 8], [2, 8]]],
  S: [[[4, 7], [3, 8], [1, 8], [0, 7], [0, 5], [4, 3], [4, 1], [3, 0], [1, 0], [0, 1]]],
  I: [[[2, 8], [2, 0]]],
  G: [[...oval, [4, 6]], [[3, 0], [4, 1], [4, 4], [2, 4]]],
  R: [bowl, [[2, 4], [4, 0]]],
  A: [[[0, 0], [2, 8], [4, 0]], [[0.56, 2.45], [3.44, 2.45]]],
  N: [[[0, 0], [0, 8], [4, 0], [4, 8]]],
  D: [[[0, 0], [0, 8], [2.67, 8], [4, 6.61], [4, 1.39], [2.67, 0], [0, 0]]],
  "’": [[[1, 6.17], [2, 7.16], [2, 8]]],
  P: [bowl],
  L: [[[0, 8], [0, 0], [4, 0]]],
  C: [[...oval, [4, 6]], [[3, 0], [4, 1], [4, 2]]],
  E: e,
  É: [...e, [[1.5, 9.5], [3, 11]]],
  O: [[...oval, [4, 1], [3, 0]]],
  T: [[[0, 8], [4, 8]], [[2, 8], [2, 0]]],
  M: [[[0, 0], [0, 8], [2, 4], [4, 8], [4, 0]]],
  K: [[[0, 0], [0, 8]], [[4, 8], [0, 3]], [[1.12, 4.4], [4, 0]]],
};

export function lettering(text, size = 0.011) {
  const strokes = [];
  let x = 0;
  for (const letter of text) {
    if (letter === " ") {
      x += 3;
      continue;
    }
    for (const path of capitals[letter]) {
      for (let i = 1; i < path.length; i++) {
        const [u, v] = path[i - 1], [a, b] = path[i];
        const angle = Math.atan2(b - v, a - u);
        const c = Math.cos(angle), s = Math.sin(angle);
        strokes.push(panel(0, -0.5, 0, Math.hypot(a - u, b - v) + 0.87, 1.11, "trim")
          .map(([dx, dy]) => [x + (a + u) / 2 + c * dx - s * dy, (b + v) / 2 + s * dx + c * dy, 0]));
      }
    }
    x += letter === "’" ? 3 : 6.6;
  }
  return merge(strokes).translate([1.3 - x / 2, 0, 0]).scale(size);
}
