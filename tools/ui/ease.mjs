/**
 * The engine's easing curves (engine/anim, g2t/anim/ease.hpp), for the
 * tools: the same formulas and the same names as in the data files
 * ("cubic-out", "back-out"…), so that a duration and a curve tried in the
 * gallery are copied as they are into the game (parse_ease). Only the
 * families the tools use; tests/ease.test.mjs checks the names against the
 * engine's list.
 */

// The "in" curves, from 0 to 1 (ease.cpp); "out" and "in-out" derive from them.
const IN = {
  sine: (t) => 1 - Math.cos((t * Math.PI) / 2),
  quad: (t) => t * t,
  cubic: (t) => t * t * t,
  quart: (t) => t * t * t * t,
  back: (t) => t * t * ((1.70158 + 1) * t - 1.70158), // pulls back by about 10 % before leaving
};

/** Every curve by its engine name: "linear", "sine-in", "sine-out", "sine-in-out"… */
export const EASES = { linear: (t) => t };
for (const [family, curve] of Object.entries(IN)) {
  EASES[`${family}-in`] = curve;
  EASES[`${family}-out`] = (t) => 1 - curve(1 - t);
  EASES[`${family}-in-out`] = (t) => (t < 0.5 ? curve(2 * t) / 2 : 1 - curve(2 - 2 * t) / 2);
}

/** Eased progress of `t` (clamped to [0, 1]) along the curve named `name`. */
export function ease(name, t) {
  const curve = EASES[name];
  if (!curve) throw new Error(`unknown easing curve "${name}"`);
  return curve(Math.min(1, Math.max(0, t)));
}
