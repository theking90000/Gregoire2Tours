/**
 * The dodge sign (C08, decision 11): an obstacle shows how to get past it.
 * A big arrow on a dark plate, facing the plane: down on what one ducks
 * under (the helicopter's module `H`, the crane's jib `G`, the skybridge
 * `P`), up on what one jumps (the helicopter's load `h`). One shape and one
 * colour everywhere (palette role "dodge"), flat faces, no texture; sized by
 * the caller to read a second ahead at 275 m/s (an arrow 8 m tall or more).
 *
 *   dodgeSign({ direction: "down", height: 9, at: [0, 2, 4.5] })  // on a face at z = 4.5
 *
 * `at` is the centre of the plate's bottom edge, on the face it hangs on;
 * the plate stands out `depth` towards +z (`side: "front"`), -z ("back"), or
 * is a free-standing board with an arrow on both faces ("both").
 */
import { merge } from "./mesh.mjs";
import { box, prism } from "./shapes.mjs";

const RELIEF = 0.15; // the arrow over its plate

/** The arrow's outline, [x, y] in a width × height frame, its tip at the bottom. */
function downArrow(width, height) {
  const head = width / 2, shaft = width * 0.22, neck = height * 0.5;
  return [[0, 0], [head, neck], [shaft, neck], [shaft, height], [-shaft, height], [-shaft, neck], [-head, neck]];
}

export function dodgeSign({ direction = "down", height, width = height * 0.8, at = [0, 0, 0], side = "front", depth = 0.4, plate = "cimes.graphite" }) {
  if (direction !== "down" && direction !== "up") throw new Error(`dodgeSign: direction "down" or "up", got "${direction}"`);
  if (!["front", "back", "both"].includes(side)) throw new Error(`dodgeSign: side "front", "back" or "both", got "${side}"`);
  const margin = Math.min(width, height) * 0.1;
  const h = height - 2 * margin, w = Math.min(width - 2 * margin, h * 0.9);
  const outline = downArrow(w, h).map(([x, y]) => [x, direction === "down" ? y : h - y]);
  const [x, y, z] = at;
  // The plate, its back on the face (or centred on it when free-standing).
  const plateZ = side === "front" ? z + depth / 2 : side === "back" ? z - depth / 2 : z;
  const arrow = (s) => prism(outline, { length: RELIEF, at: [x, y + margin, plateZ + s * (depth + RELIEF) / 2], color: "dodge" });
  return merge(
    box({ size: [width, height, depth], at: [x, y, plateZ], color: plate, top: plate, bottom: plate }),
    side !== "back" && arrow(1),
    side !== "front" && arrow(-1),
  );
}
