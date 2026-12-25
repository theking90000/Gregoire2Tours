/** Naval airstrip on a pier. Shared runway markings, distinct steel structure. */
import { beam, box, cylinder, merge, repeat } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { deck, DEFAULTS as runway } from "./cimes-runway.mjs";

export const DEFAULTS = {
  tarmac: "port.roof",
  trim: "port.edge",
  paint: "trim",
};

export function build(params) {
  const { width, length } = CIMES.runway;
  const top = fromFloor(CIMES.runway.top);
  return merge(
    deck({ ...runway, ...DEFAULTS, ...params }, top, width, length),
    // Ribbed steel fenders and braced piles anchored down to the cut.
    [-1, 1].map((s) => {
      const x = s * (width / 2 - 4);
      return [
        box({ size: [5, 5, length - 3], at: [x, top - 8, 0], color: "port.ship", top: false }),
        repeat(7, (i) => {
          const z = (i - 3) * 27;
          return merge(
            cylinder({ radius: 3.6, height: top - 8, at: [x, 0, z], color: "port.navy", top: false }),
            box({ size: [3, 10, 7], at: [x + 2 * s, top - 13, z], color: "port.steel" }),
            i < 6 && beam([x, top - 8, z], [x, top - 30, z + 27], { width: 2, color: "port.girder" }),
          );
        }),
      ];
    }),
  );
}
