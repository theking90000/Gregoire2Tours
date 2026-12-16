/**
 * The menus' charter (C13 T1): what the screens of C13 add to the HUD's
 * charter (UI_STYLE, style.mjs) — the top bar, the game's logo, the big
 * square buttons, the titles, panels, the countdown, the end-of-game
 * summary, the credits, the transitions. The gallery's page « Interface »
 * (?screen=title…) draws its mock-ups from it; the game reads a copy,
 * kMenuStyle (game/view/include/g2t/view/menu_style.hpp, C13 T2): change
 * this file first, then the header. Plain data, no functions.
 *
 * The look, asked by the user on 2026-12-13 (a mobile runner's title
 * screen, « with less slop »): few elements, each big and clean, lit the
 * same way (a sheen at the top, a shadow below); bright square buttons with
 * a simple dark icon and a thick yellow label overflowing their bottom;
 * yellow-to-orange titles with a thick dark outline, a little tilted.
 *
 * Same units as UI_STYLE: lengths in points of the reference screen × the
 * layout scale, text sizes in em, colours "#RRGGBB" with an opacity, times
 * in seconds, angles in degrees. Easing curves are named as in the engine's
 * data files (g2t/anim/ease.hpp, parse_ease; the tools' copy is ease.mjs).
 *
 * Not written here, the HUD's: pills (UI_STYLE.pill), the text's outline
 * and shadow (UI_STYLE.text), the veil (UI_STYLE.resume.dim), the coin's
 * icon (UI_STYLE.coins.icon), the blue button (UI_STYLE.pause).
 *
 * A separate object, not part of UI_STYLE, with its own copy in the game:
 * tools/ui/tests/style-cpp.test.mjs compares UI_STYLE with kUiStyle and
 * MENU_STYLE with kMenuStyle, member for member (a curve's name is an
 * anim::Ease there: "back-out" is Ease::BackOut).
 */
export const MENU_STYLE = {
  // The game's titles (the logo, « Pause », « Partie terminée », « Crédits »):
  // a vertical gradient, a thick dark outline, a block of the same dark
  // under it (the relief), tilted.
  title: {
    top: "#FFE45C",
    bottom: "#FF8A1F",
    outline: { color: "#24124F", width: 0.13 }, // em, near the atlas's limit (0.16)
    relief: 0.08, // em: the dark copy under the letters, down
    tilt: -4, // degrees, the right side higher
    size: 56, // screen titles
  },

  // The logo of the title screen: « Grégoire » then « 2Tours », the second
  // line shifted right, its « 2 » bigger and in another gradient.
  logo: {
    lines: ["Grégoire", "2Tours"],
    size: 76, // shrinks to fit the safe area's width
    landscapeSize: 58,
    shift: 0.35, // em: the second line to the right
    lineGap: 0.86, // em between the two baselines
    accent: { text: "2", scale: 1.18, top: "#9BE8FF", bottom: "#2E8CFF" },
    // A ribbon under it: « C++ Édition » (asked by the user).
    ribbon: { height: 30, padding: 26, size: 20, top: "#47AEFF", bottom: "#1F6FE5", outline: { color: "#24124F", width: 2 } },
  },

  // The bar along the top of the title screen, like the HUD's pills: the
  // settings (a round button), the best score (C14: the saved record), the
  // coins (the saved balance); the « + » at their end comes with the shop (C15).
  topBar: {
    height: 44, // the pills; the round button is as tall
    padding: 12,
    gap: 8,
    size: 24, // the numbers
    icon: 28, // the trophy, the coin, the gear
    trophy: { top: "#FFE45C", bottom: "#F5A40E", outline: { color: "#7A3F00", width: 2 } },
    plus: { size: 32, radius: 9 }, // the green square at the coins' end
  },

  // The square buttons: one colour each, light edge, sheen, dark outline,
  // shadow (the pause button's light, UI_STYLE.pause); an icon in a dark
  // silhouette; the label in thick yellow letters across the bottom edge.
  button: {
    size: 88, // a button of the bottom row, the pause menu
    bigSize: 112, // the screen's main action (« Reprendre », « Rejouer »)
    radius: 0.25, // × its size
    border: 3,
    gap: 30, // between two buttons of a row: room for their labels
    icon: { size: 0.5, color: "#1B1A45", opacity: 0.85 }, // × the button's size
    label: { size: 22, bigSize: 26, color: "#FFE45C" }, // centred on the bottom edge
    held: { sink: 0.6 }, // held: sinks by this share of its shadow's offset, loses the shadow (C12)
    colors: {
      green: { top: "#7BE35A", bottom: "#2E9E2A", border: "#E9FFE0" },
      violet: { top: "#B98AFF", bottom: "#6A3BD6", border: "#F1E8FF" },
      blue: { top: "#47AEFF", bottom: "#1F6FE5", border: "#E3F3FF" }, // the pause button's
    },
  },

  // « Touchez pour jouer »: anywhere but on a button starts the game.
  tapToPlay: { text: "Touchez pour jouer", size: 30, tilt: -3, pulse: { amount: 0.06, period: 1.1 }, gap: 26 },

  // Panels (the end's score, the credits): the pill's look, a fixed radius, more opaque.
  panel: { width: 300, radius: 24, padding: 18, opacity: 0.86 },

  // Secondary text: labels (« Score »), credits.
  label: { size: 20, color: "#BFD4F5" }, // a pale blue, never under ~18 (guide)
  body: { size: 20, lineHeight: 1.3 }, // lines of the credits (× size)
  heading: { size: 24, gap: 14, color: "#FFE45C" }, // the credits' sections; gap above

  // 3, 2, 1, « Go ! » after « Reprendre » (C13 decision 7): ≈ 1.5 s in all;
  // each one strikes (lands from big with a small bounce) then fades.
  countdown: {
    size: 140,
    step: 0.375, // each of 3, 2, 1 and « Go ! » (s)
    pop: { from: 2.2, ease: "back-out", duration: 0.16 },
    fade: { duration: 0.1, ease: "quad-in" },
    go: { text: "Go !", size: 116 }, // in the title's gradient
  },

  // The end of the game (C13 decision 8).
  over: {
    score: { size: 56 }, // the final score, tabular digits
    // The score and the coins roll from 0 once the panel has arrived (s).
    roll: { delay: 0.15, duration: 0.9, ease: "cubic-out" },
    stat: { size: 24, height: 40 }, // distance and coins, in a pill each
    // The record under the score (C14 decision 8, choices 13, 14). Beaten:
    // a ribbon « Nouveau record ! » striking when the score lands (the end
    // of its roll, with its pulse), like the countdown's digits. Not beaten:
    // « Record : 18250 » small, a trophy before it, there as the card
    // arrives. The very first game: « Premier record ! » on the same ribbon.
    // No record yet and none beaten (a first game of 0 points): nothing, the
    // card keeps its size.
    record: {
      slot: 44, // the card's room under the score, for the badge or the previous record
      badge: {
        text: "Nouveau record !",
        first: "Premier record !", // the very first game (Outcome::first_game)
        height: 34,
        padding: 22, // each side of the text, inside the cut ends
        size: 22, // white letters, the charter's outline
        top: "#FF7A9C", // a hot pink-red: none of the buttons' colours, a celebration
        bottom: "#E0245E",
        outline: { color: "#24124F", width: 2 },
        tilt: -4, // degrees, as the titles
        pop: { from: 2, ease: "back-out", duration: 0.2 }, // it lands from twice its size
      },
      previous: { text: "Record : ", size: 20, icon: 22 }, // in the labels' pale blue; the top bar's trophy
    },
  },

  // The credits (C13 decision 9): lines scroll inside the panel when they do
  // not fit, fading out over this height at an edge with more lines beyond.
  credits: { fade: 24 },

  // The settings (C17 T6, T7), opened by the title's round button: two rows,
  // « Musique » and « Effets », each with a switch on its right (touched
  // anywhere on the row), the credits' panel under them.
  settings: {
    row: { height: 56, wideHeight: 48, size: 26 }, // landscape: tighter rows
    wideTitle: 0.8, // the title's size in landscape (× title.size)
    gap: 16, // between the switches' panel and the credits'
    // A switch: a lit track (the square buttons' green when on, a night
    // blue when off, blended while the knob slides) and a white knob.
    toggle: {
      width: 76,
      height: 40,
      inset: 4, // the knob's gap to the track's edge
      off: { top: "#5B6894", bottom: "#323D6B", border: "#C9D3F0" },
      knob: { top: "#FFFFFF", bottom: "#E6ECF8", outline: "#24124F", shadow: { offset: 1.5, blur: 3, opacity: 0.25 } },
      slide: { duration: 0.16, ease: "cubic-out" }, // the knob, when touched
    },
  },

  // (C32 T1: the sliders and the quality's selector that replace the
  // switches are in SETTINGS_C32 below until the game draws them.)

  // « Nouveautés » (C13 T5, asked by the user): CHANGELOG.md in the credits'
  // panel. Versions are headings (MENU_STYLE.heading), their dates labels,
  // their lines body text after a dot; « À venir » and its lines in a pale
  // blue, not yet in the game. Text in the panel is drawn without outline
  // nor shadow (one quad a letter: the batch holds 1024).
  news: {
    upcoming: "#9BE8FF", // « À venir »'s heading (the logo's « 2 »)
    // Its own sizes, smaller than the credits' (asked by the user, 2026-12-13:
    // under the guide's ~18 for this screen only): lines, versions, dates;
    // the line height a little looser to stay airy; gap above a heading.
    text: { body: 16, heading: 20, date: 14, lineHeight: 1.4, headingGap: 12 },
    bullet: { size: 6, gap: 8, color: "#FFE45C" }, // a dot before each line, then its text
    itemGap: 6, // between two lines of a list
    width: 340, // the panel, wider than the credits' (long lines)
  },

  // Coming: popping in with a small bounce; leaving: thrown off quickly,
  // speeding up (C13 decision 11, sped up at the user's request).
  transition: {
    enter: { duration: 0.3, ease: "back-out" },
    leave: { duration: 0.18, ease: "cubic-in" },
    slide: 40, // a panel or a row comes from this far
    hud: { duration: 0.25, ease: "back-out" }, // the HUD drops from above at the take-off
  },
};

/**
 * The settings' new rows (C32 T1 mock-up, drawSettings in
 * tools/gallery/menus.js): « Musique » and « Effets » become sliders of
 * six notches (0 off to 5, the volume of today), « Graphismes » a selector
 * « ‹ Auto › » (Auto, Haut, Moyen, Bas). Apart from MENU_STYLE because the
 * game does not draw them yet: kMenuStyle has no copy, and
 * style-cpp.test.mjs compares MENU_STYLE with it member for member. C32 T3
 * (the sliders) and T4 (the selector) move these into MENU_STYLE.settings,
 * in place of `toggle`'s switch-only parts, and into menu_style.hpp in the
 * same commit.
 *
 * Both controls keep the switch's track (MENU_STYLE.settings.toggle: its
 * height, inset, night blue, white knob, slide), at one width, so that the
 * three rows line up: labels in a column on the left, controls on the
 * right. A slider's track is night blue, lit green from its left end to
 * its knob: level 5 is the switch on, level 0 the switch off (no green at
 * all), and the length of green reads the level. The selector is the same
 * track holding the value, a white knob at each end with a dark arrow.
 */
export const SETTINGS_C32 = {
  labelGap: 14, // between the labels' column and the controls
  wideRow: 44, // a row's height in landscape with three rows (MENU_STYLE.settings.row.wideHeight: 48 for two)
  slider: {
    steps: 6, // 0 (off) to 5 (gain 1)
    // A dot at each notch, along the track's middle: light on the green, pale on the night blue.
    notch: { size: 6, on: { color: "#FFFFFF", opacity: 0.6 }, off: { color: "#C9D3F0", opacity: 0.45 } },
    held: { grow: 1.15 }, // the knob under a finger grows (it does not sink: it follows the finger)
  },
  selector: {
    values: ["Auto", "Haut", "Moyen", "Bas"],
    size: 22, // the value's letters (shrinks to fit between the arrows)
    arrow: { size: 0.5, color: "#1B1A45", opacity: 0.85 }, // × the knob's size; the square buttons' icon colour
    shift: 16, // on a change, the value leaves and the next one comes from this far (the toggle's slide)
  },
};
