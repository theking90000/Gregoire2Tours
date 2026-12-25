/**
 * Stacks awaiting pickup along the warehouses. The same ribbed steel boxes,
 * larger and more saturated, also form the playable stacks (port-stack).
 */
import { Mesh, box, merge } from "../modeling/index.mjs";

export const DEFAULTS = {
  // Ground to top, then across the yard. A gap lets the eye catch the shed.
  stacks: [["red", "blue", "sand"], ["sand", "red"], ["blue"]],
};

const PAINT = {
  red: ["port.faded", "port.rust"],
  blue: ["port.salt", "port.rib"],
  sand: ["port.sand", "port.tan"],
  navy: ["port.roof", "port.navy"],
  oxide: ["obstacle", "port.rust"],
};

/** Folds in a steel wall. A crease consists of two inclined faces and a
 * dark recess. Most ribbing is seen edge-on, so use only a few broad folds. */
function wall(width, height, face, paint, shadow, count) {
  const mesh = new Mesh();
  const pitch = (width - 1.2) / count;
  const strip = (a, b, d0, d1, color) =>
    mesh.quad([a, 0, face - d0], [b, 0, face - d1], [b, height, face - d1], [a, height, face - d0], color);
  for (let i = 0; i < count; ++i) {
    const x = -width / 2 + 0.6 + pitch * i;
    const a = x + pitch * 0.63, b = x + pitch * 0.75, c = x + pitch * 0.88;
    strip(x, a, 0, 0, paint);
    strip(a, b, 0, 0.25, paint);
    strip(b, c, 0.25, 0.25, shadow);
    strip(c, x + pitch, 0.25, 0, paint);
  }
  return mesh;
}

/** One box, y = 0 at the base. The yard needs just the two faces towards
 * the runway. A playable container is seen from both sides in a dodge. */
export function container(size, color, full = true) {
  const [w, h, d] = size;
  const [paint, shadow] = PAINT[color];
  const end = wall(w, h, d / 2 - 0.1, paint, shadow, full ? 6 : 4);
  const side = wall(d, h, w / 2 - 0.1, paint, shadow, full ? 8 : 5).rotateY(Math.PI / 2);
  return merge(
    end.rotateY(Math.PI), side,
    full && end, full && side.rotateY(Math.PI),
    // Close the hidden faces of the yard boxes with two simple panels.
    !full && new Mesh()
      .quad([-w / 2, 0, d / 2 - 0.1], [w / 2, 0, d / 2 - 0.1], [w / 2, h, d / 2 - 0.1], [-w / 2, h, d / 2 - 0.1], paint)
      .quad([-w / 2 + 0.1, 0, -d / 2], [-w / 2 + 0.1, 0, d / 2], [-w / 2 + 0.1, h, d / 2], [-w / 2 + 0.1, h, -d / 2], shadow),
    // Corner posts and crossing rails cover the edges of the corrugation.
    [-1, 1].flatMap((sx) => [-1, 1].map((sz) => box({
      size: [0.72, h - 1.06, 0.72], at: [sx * (w / 2 - 0.36), 0.52, sz * (d / 2 - 0.36)], color: paint, top: false,
    }))),
    box({ size: [w, 0.52, d], color: shadow, bottom: shadow }),
    box({ size: [w, 0.54, d], at: [0, h - 0.54, 0], color: paint }),
  );
}

export function build(params) {
  const { stacks } = { ...DEFAULTS, ...params };
  return merge(stacks.map((stack, index) => stack.map((color, level) =>
    container([17, 10, 32], color, false).translate([index % 2 ? -7 : 6, 10 * level, (index - 1) * 35]))));
}
