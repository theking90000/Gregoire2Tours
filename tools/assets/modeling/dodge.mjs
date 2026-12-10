/**
 * The dodge arrow (C08, decision 11): an obstacle shows how to get past it.
 * A big arrow facing the plane: down on what one ducks under (the
 * helicopter's module `H`, the skybridge `P`), up on what one jumps (the
 * helicopter's load `h`). One shape and one colour everywhere (palette role
 * "dodge"), flat faces, no texture; sized by the caller to read a second
 * ahead at 275 m/s (8 m tall or more).
 *
 * The arrow is part of the model, on its own surface (asked by the user at
 * the C08 pause): no plate behind it. It stands out of the surface in
 * relief and sinks a little into it, so that none of its faces is coplanar
 * with another one (no flicker, near or far). The relief must also clear
 * whatever else stands out of that surface (bands, frames).
 *
 *   dodgeArrow({ direction: "down", height: 9, at: [0, 2, 4.5] })  // on a face at z = 4.5
 *
 * `at` is the middle of the arrow's bottom, on the surface. `side`: the
 * surface faces +z ("front"), -z ("back"), or both faces of a slab `depth`
 * thick centred on `at` get one ("both").
 */
import { merge } from "./mesh.mjs";
import { prism } from "./shapes.mjs";

/** The arrow's outline, [x, y] in a width × height frame, its tip at the bottom. */
function downArrow(width, height) {
  const head = width / 2, shaft = width * 0.22, neck = height * 0.5;
  return [[0, 0], [head, neck], [shaft, neck], [shaft, height], [-shaft, height], [-shaft, neck], [-head, neck]];
}

export function dodgeArrow({ direction = "down", height, width = height * 0.9, at = [0, 0, 0], side = "front", depth = 0, relief = 0.4, sink = 0.1 }) {
  if (direction !== "down" && direction !== "up") throw new Error(`dodgeArrow: direction "down" or "up", got "${direction}"`);
  if (!["front", "back", "both"].includes(side)) throw new Error(`dodgeArrow: side "front", "back" or "both", got "${side}"`);
  if (!(relief > 0 && sink > 0)) throw new Error("dodgeArrow: relief and sink must be > 0 (no face on the surface)");
  const w = Math.min(width, height * 0.9);
  const outline = downArrow(w, height).map(([x, y]) => [x, direction === "down" ? y : height - y]);
  const [x, y, z] = at;
  // One arrow on the surface facing s (+1: +z, -1: -z) at zs: from zs - s·sink to zs + s·relief.
  const arrow = (s, zs) => prism(outline, { length: relief + sink, at: [x, y, zs + s * (relief - sink) / 2], color: "dodge" });
  const half = side === "both" ? depth / 2 : 0;
  return merge(
    side !== "back" && arrow(1, z + half),
    side !== "front" && arrow(-1, z - half),
  );
}
