/**
 * The menus' charter (C13 T1): what the screens of C13 add to the HUD's
 * charter (UI_STYLE, style.mjs) — panels, wide buttons, the game's name,
 * the countdown, the end-of-game summary, the credits, the transitions.
 * The gallery's page « Interface » (?screen=title…) draws its mock-ups from
 * it; C13 T2 copies it into the game. Plain data, no functions.
 *
 * Same units as UI_STYLE: lengths in points of the reference screen × the
 * layout scale, text sizes in em, colours "#RRGGBB" with an opacity, times
 * in seconds. Easing curves are named as in the engine's data files
 * (g2t/anim/ease.hpp, parse_ease; the tools' copy is ease.mjs).
 *
 * Colours not written here are the HUD's: panels take the pill's gradient
 * and border (UI_STYLE.pill), buttons the pause button's look
 * (UI_STYLE.pause: blue gradient, light edge, sheen, dark outline, shadow),
 * text UI_STYLE.text, the veil UI_STYLE.resume.dim, the accent the
 * multiplier's yellow (UI_STYLE.score.multiplier.color).
 *
 * A separate object, not part of UI_STYLE: tools/ui/tests/style-cpp.test.mjs
 * compares UI_STYLE with the game's kUiStyle member for member, and the game
 * has no copy of these values yet (C13 T2 adds one, then its own check).
 */
export const MENU_STYLE = {
  // A panel (pause, end of game, credits): the pill's look with a fixed radius.
  panel: {
    width: 320, // at most; narrower if the safe area is
    radius: 26,
    padding: 20, // inside, all around
    opacity: 0.84, // over the pill's 0.72: text on a panel must read over any sky
    title: { size: 36 }, // « Pause », « Partie terminée », « Crédits »
  },

  // Buttons: the pause button's look (UI_STYLE.pause), with text.
  button: {
    // The screen's main action (« Jouer », « Reprendre », « Rejouer »).
    primary: { width: 224, height: 66, radius: 18, size: 34 },
    // The others (« Crédits », « Menu », « Retour »): still over 44 to touch.
    secondary: { width: 168, height: 50, radius: 15, size: 24 },
    gap: 12, // between two buttons, and between a panel's text and its buttons
    // Held: sinks by this share of its shadow's offset, and loses its shadow (C12).
    held: { sink: 0.6 },
  },

  // The game's name on the title screen, in the charter's font.
  logo: {
    text: "Grégoire2Tours",
    size: 64, // shrinks to fit the safe area's width
    accent: "2", // drawn in the accent colour (UI_STYLE.score.multiplier.color)
    top: 28, // from the safe area's top, under the margin
  },

  // Secondary text: labels (« Score », « Distance »), credits.
  label: { size: 20, color: "#BFD4F5" }, // a pale blue, never under ~18 (guide)
  body: { size: 20, lineHeight: 1.3 }, // lines of the credits (× size)
  heading: { size: 24, gap: 14 }, // the credits' sections, in the accent colour; gap above

  // 3, 2, 1, « Go ! » after « Reprendre » (C13 decision 7): ≈ 1.5 s in all.
  countdown: {
    size: 132,
    step: 0.375, // each of 3, 2, 1 and « Go ! » (s)
    pop: { from: 1.7, ease: "back-out", duration: 0.25 }, // each number lands from that scale
    fade: { duration: 0.12, ease: "quad-in" }, // and fades at the end of its step
    go: { text: "Go !", size: 104 }, // in the accent colour
  },

  // The end of the game (C13 decision 8).
  over: {
    score: { size: 56 }, // the final score, tabular digits
    // The score and the coins roll from 0 once the panel has arrived (s).
    roll: { delay: 0.2, duration: 1.0, ease: "cubic-out" },
    stat: { size: 26, height: 44 }, // distance and coins, in a pill each
  },

  // The credits (C13 decision 9): lines scroll inside the panel when they do
  // not fit, fading out over this height at its top and bottom edges.
  credits: { fade: 24, version: { size: 20 } },

  // Panels, buttons, the title and the HUD come and go sliding and fading
  // (C13 decision 11).
  transition: {
    duration: 0.25,
    slide: 28, // panels and buttons come up from this far below; the HUD comes down from above
    enter: "cubic-out",
    leave: "cubic-in",
  },
};
