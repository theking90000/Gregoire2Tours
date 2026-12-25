/** Compacted dirt airstrip with chalk bars and the shared runway lights. */
import { box, merge } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { deck, DEFAULTS as runway } from "./cimes-runway.mjs";

export const DEFAULTS = { tarmac: "canyon.dirt", trim: "canyon.silt", paint: "obstacle.white" };

export function build(params) {
  const { width, length } = CIMES.runway;
  const top = fromFloor(CIMES.runway.top);
  return merge(
    deck({ ...runway, ...DEFAULTS, ...params }, top, width, length),
    box({ size: [width, top - runway.deck, length], color: "canyon.clay", top: false }),
  );
}
