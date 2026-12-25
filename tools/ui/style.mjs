/**
 * The interface charter (C12, decisions 1, 2, 5, 6): every colour, size,
 * radius and margin of the HUD, in one place. The gallery's page
 * « Interface » (tools/gallery/interface.html) draws its mock-up from it;
 * the game's HUD (C12 T2 to T4) transcribes it, and the menus of C13 reuse
 * it (docs/GUIDE-INTERFACE.md, C12 T5). Plain data, no functions.
 *
 * Units:
 * - lengths are in points of the reference screen: the layout scale is
 *   (short side of the screen in points) / scale.reference, clamped to
 *   [scale.min, scale.max] (decision 6), the same in portrait and in
 *   landscape; a length L is drawn L × scale points;
 * - text sizes are em sizes (the font's em, in points before the scale);
 *   the text's outline and shadow are in em, so they follow the size;
 * - colours are sRGB codes "#RRGGBB" (as in the ambiances, C16), with an
 *   opacity in [0, 1] where it is not 1, blended as they are, like the
 *   debug lines (AGENT.md §7; decision 12, settled in T2).
 *
 * The game's copy is kUiStyle (game/view/include/g2t/view/ui_style.hpp),
 * the same tree in snake_case: tools/ui/tests/style-cpp.test.mjs fails as
 * soon as the two differ.
 */
import { PALETTE } from "../assets/modeling/palette.mjs";

export const UI_STYLE = {
  // The font, an id of tools/ui/fonts.mjs: Titan One, chosen by the user on 2026-12-12.
  font: "titan-one",

  scale: { reference: 390, min: 0.85, max: 1.6 },
  // From the edges of the safe area (C21) to the HUD.
  margin: 12,
  // Between two stacked elements (score pill, coin pill).
  gap: 8,

  // The text of every element: white, a dark outline, a soft shadow below.
  text: {
    color: "#FFFFFF",
    outline: { color: "#0E1A36", width: 0.1 }, // em
    shadow: { color: "#06102A", opacity: 0.45, offset: [0, 0.06], softness: 0.04 }, // em
  },

  // The dark pills of the score and the coins (top right).
  pill: {
    top: "#243F78", // a vertical gradient, lighter at the top: the pill's volume
    bottom: "#0E1B3A",
    opacity: 0.72,
    border: { color: "#0A1530", opacity: 0.6, width: 1.5 },
    shadow: { color: "#000000", opacity: 0.18, offset: 2, blur: 4 },
  },

  // The score, its multiplier and the multiplier's star, in one pill.
  score: {
    height: 52, // the pill; its radius is half its height
    padding: 16, // inside the pill, left and right
    minWidth: 156,
    size: 36, // the digits' em size
    tabularDigits: true, // every digit as wide as the widest: the score does not shake as it rolls
    multiplier: {
      size: 24,
      color: "#FFD43B",
      gap: 10, // « ×N », then the gap to the score
      bump: { amount: 0.25, duration: 0.3 }, // when it changes, the star and « ×N » grow and shrink back (s)
    },
    star: {
      size: 24, // its outer diameter
      inner: 0.5, // the depth of its hollows (0.5: a classic star, lower: fatter)
      top: "#FFE45C",
      bottom: "#F5A40E",
      outline: { color: "#7A3F00", width: 2 },
      gap: 4, // between the star and « ×N »
    },
  },

  // The coin counter under the score: the coin's icon then the count.
  coins: {
    height: 42,
    padding: 12,
    minWidth: 104,
    size: 28,
    gap: 8, // between the icon and the count
    bump: { amount: 0.3, duration: 0.25 }, // at each coin taken, the icon and the count jump (s)
    // The coin's icon (decision 2): the colours of our coin's model (C11).
    icon: {
      size: 30,
      rim: PALETTE["coin.rim"].hex,
      disc: PALETTE.coin.hex,
      groove: PALETTE["coin.bowlshade"].hex,
      star: PALETTE["coin.emblem"].hex,
      outline: { color: "#6E3A05", width: 2 },
      offset: -2, // along x from the padding: a hair left, the coin looks centred in the pill's round end
    },
  },

  // The pause button (top left): bright blue square, light edge, a sheen.
  pause: {
    size: 52,
    radius: 14,
    top: "#47AEFF",
    bottom: "#1F6FE5",
    border: { color: "#E3F3FF", width: 3 },
    sheen: { color: "#FFFFFF", opacity: 0.28 }, // the upper half, lighter
    outline: { color: "#0E1A36", width: 1.5 }, // a dark line around the light edge: readable on a pale sky
    shadow: { color: "#000000", opacity: 0.22, offset: 3, blur: 4 },
    bars: {
      width: 7,
      height: 22,
      gap: 7,
      radius: 2.5,
      color: "#FFFFFF",
      outline: { color: "#0E1A36", opacity: 0.5, width: 1 }, // the bars stand out from the light edge
    },
  },

  // The power-ups' gauges (C25), under the pause button: one round badge per
  // power-up acting, with a simple symbol; the badge is a clock that empties
  // clockwise from noon as its time runs out (its colours the part left, dark
  // the part spent); it blinks its last seconds.
  powerUps: {
    slots: 5, // the five may act at once (C25, decision 10)
    size: 44,
    gap: 8,
    outline: { color: "#FFFFFF", opacity: 0.25, width: 1.5 }, // an empty slot (the mock-up's)
    face: {
      border: { color: "#FFFFFF", width: 2.5 },
      outline: { color: "#0E1A36", width: 1.5 },
      shadow: { color: "#000000", opacity: 0.22, offset: 2, blur: 3 },
      spent: { color: "#0E1A36", opacity: 0.55 }, // the part of the clock spent
    },
    symbol: { size: 22, color: "#FFFFFF", outline: { color: "#0E1A36", width: 1.5 } },
    blink: { last: 2, period: 0.3, low: 0.3 }, // the last seconds: down to `low` opacity
    // The models' colours (tools/assets/modeling/palette.mjs: light, base).
    kinds: {
      afterburner: { top: "#FFB14D", bottom: "#FF7A1A" },
      magnet: { top: "#FF6B6E", bottom: "#F0263A" },
      timesTwo: { top: "#B87DFF", bottom: "#8C3BF0" },
      superJump: { top: "#8EF56B", bottom: "#2FCC4A" },
      shield: { top: "#71B2FF", bottom: "#2C74F0" },
    },
  },

  // First flight (C42). Ivory and sunlight on plum outlines over the
  // scenery. The caption holds still while the arrow cues a swipe.
  tutorial: {
    ivory: "#FFF7DC", ink: "#340E25", sun: "#FFE565", amber: "#FFB336",
    // Centre of the gesture in the safe area, then the two lines (em)
    // and their centre-to-centre distance in points.
    portrait: 0.34, landscape: 0.38, size: 32, inputSize: 21, leading: 32,
    gap: 14, arrow: 68, stroke: 3.5, relief: 2.5,
    travel: 18, finger: 38, enter: 0.18, period: 1.35,
  },

  // The simple pause (decision 9): the game dims, a pulsing line.
  resume: {
    dim: { color: "#081226", opacity: 0.45 },
    text: "Touchez pour reprendre",
    size: 30,
    pulse: { amount: 0.05, period: 1.2 }, // ± scale, seconds
  },
};
