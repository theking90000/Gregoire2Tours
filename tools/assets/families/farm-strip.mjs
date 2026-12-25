/** Grass strip at the shared takeoff elevation, with chalk markings. */
import { box, merge } from "../modeling/index.mjs";
import { CIMES, fromFloor } from "../cimes.mjs";
import { deck, DEFAULTS as runway } from "./cimes-runway.mjs";

export const DEFAULTS = { tarmac: "farm.grass", trim: "farm.pasture", paint: "trim" };

export function build(params) {
  const { width, length } = CIMES.runway;
  const top = fromFloor(CIMES.runway.top);
  return merge(
    deck({ ...runway, ...DEFAULTS, ...params }, top, width, length),
    box({ size: [width, top - runway.deck, length], color: "farm.earth", top: false }),
  );
}
