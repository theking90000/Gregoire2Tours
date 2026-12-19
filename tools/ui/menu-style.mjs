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

  // The settings (C17 T6, T7; C32), opened by the title's round button: a
  // panel of rows, a label in a column on the left, its control on the
  // right; « Musique » and « Effets » are sliders of six notches (C32 T3),
  // « Graphismes » a selector (C32 T4).
  settings: {
    row: { height: 56, wideHeight: 44, size: 26 }, // landscape: tighter rows (three of them)
    wideTitle: 0.8, // the title's size in landscape (× title.size)
    labelGap: 14, // between the labels' column and the controls
    // The controls' track (C17's switch): night blue, a white knob that
    // slides; every control has one, at one width, so that the rows line up.
    track: {
      height: 40,
      inset: 4, // the knob's gap to the track's edge
      off: { top: "#5B6894", bottom: "#323D6B", border: "#C9D3F0" },
      knob: { top: "#FFFFFF", bottom: "#E6ECF8", outline: "#24124F", shadow: { offset: 1.5, blur: 3, opacity: 0.25 } },
      slide: { duration: 0.16, ease: "cubic-out" }, // the knob, to its notch
    },
    // A slider (C32 decision 6, choice 12): the track lit with the square
    // buttons' green from its left end to the knob (level 5: all of it, the
    // switch on; level 0: none, the switch off), a dot at each notch.
    slider: {
      steps: 6, // 0 (off) to 5 (gain 1)
      // A dot at each notch, along the track's middle: light on the green, pale on the night blue.
      notch: { size: 6, on: { color: "#FFFFFF", opacity: 0.6 }, off: { color: "#C9D3F0", opacity: 0.45 } },
      held: { grow: 1.15 }, // the knob under a finger grows (it does not sink: it follows the finger)
    },
    // The quality's selector « ‹ Auto › » (C32 decision 5, choice 13): the
    // track holding the value, a white knob at each end with a dark arrow
    // (the « play » icon, turned for « back »).
    selector: {
      values: ["Auto", "Haut", "Moyen", "Bas"],
      size: 22, // the value's letters (shrinks to fit between the arrows)
      arrow: { size: 0.5, color: "#1B1A45", opacity: 0.85 }, // × the knob's size; the square buttons' icon colour
      shift: 16, // on a change, the value leaves and the next one comes from this far (the track's slide)
    },
  },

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

  // The shop (C15, the « Hangar »; validated with the gallery's mock-up,
  // T2): over the hangar's scene, the balance at the top right, the title,
  // the livery looked at (its name in the titles' look, its tier under it),
  // a strip of cards scrolled sideways, « Retour » and the action. Colours
  // are the charter's wherever it has them.
  shop: {
    title: "Hangar",
    // The title in the top bar, left, beside the balance (× title.size;
    // C33 T5: the craft has the room under it).
    barTitle: 0.6,
    // A livery's card: the panel's look; the one looked at grows, a yellow edge.
    card: {
      width: 112, height: 128, wideHeight: 112, gap: 12, radius: 18, padding: 12,
      selected: { grow: 1.08, border: 4, color: "#FFE45C" },
    },
    swatch: { size: 18, gap: 6, outline: 2 }, // main colour, accent, body: three dots
    name: { size: 22 },
    // Under a card's name: « Équipée » (the buttons' green), « Possédée » (the
    // labels' blue) or its price, dimmed to `poor` when short of coins.
    status: { size: 22, owned: "Possédée", equipped: "Équipée", equippedColor: "#7BE35A", poor: 0.45 },
    // The livery looked at, under the plane: its name in the titles' look, its tier under it.
    detail: { size: 40, tier: 20, gap: 10 },
    tiers: { free: "#BFD4F5", common: "#BFD4F5", fine: "#D9C2FF", rare: "#FFE45C" },
    // The action beside « Retour »: the price to buy (green), greyed (the
    // settings' track) with what is missing over it when short of coins.
    action: { width: 220, height: 64, size: 28, missing: "Il manque " },
    // Buying asks first (decision 8): « yes » is the price itself.
    confirm: { title: "Acheter ?", after: "Solde après : ", no: "Annuler", button: 52, width: 320 },
    loading: { text: "Chargement…", unavailable: "Indisponible", size: 20, height: 36, padding: 16 },
    // C33 T5: the craft chosen like a carousel, around it: its name in the
    // titles' look over it, a chip with a padlock and its price while it is
    // not bought, a dot per craft (its own full), a round blue arrow each
    // side of the craft. A livery of a craft not bought is locked: a
    // padlock on its card, « Avec l'appareil » on the one that comes with
    // it; the action names what it buys.
    crafts: {
      name: 36, gap: 8,
      dot: { size: 10, gap: 10, off: 0.4 },
      arrow: 56,
      chip: { size: 20, height: 32, padding: 12, gap: 6 },
      lock: { body: "#FFE45C", shackle: "#FFE45C", outline: "#24124F" },
      included: "Avec l'appareil",
      buy: "Acheter l'appareil",
    },
  },

  // The missions (C31; validated with the gallery's mock-up, T3 and T3b):
  // the screen opened by the title's « Missions », the banner in flight,
  // the end's lines, the pause's panel. Colours are the charter's wherever
  // it has them: the score's star and « ×N » (UI_STYLE.score), the
  // settings' track (a bar's empty part), the buttons' green (its full
  // part, « Fait ! »).
  missions: {
    title: "Missions",
    panel: { width: 340, wideWidth: 330, gap: 14 }, // the two panels; gap: between them (portrait)
    // The missions' panel: « Série 4 » and the multiplier « ★ ×4 » on its first line.
    header: { size: 24, multiplier: 30, star: 28, height: 40 },
    // A mission: a star (lit once it is done), its text (two lines at most),
    // a bar and its count under it.
    row: { height: 76, wideHeight: 58, text: 19, wideText: 17, lineHeight: 1.15, star: 26, gap: 10 },
    bar: { height: 12, count: 16, gap: 8 }, // the count after the bar: « 45 / 70 », « Fait ! »
    done: "Fait !",
    // Under the missions: what the series gives.
    hint: { size: 17, next: "Les trois finies : ×", capped: "Les trois finies : +", coins: " pièces" },
    // The daily challenge's panel, then « Retour » and « Jouer le défi » under it.
    challenge: {
      title: "Défi du jour", text: 19, date: 17, reward: 24,
      once: "Une fois par jour", won: "Réussi ! Revenez demain",
      action: "Jouer le défi", width: 220, height: 64, size: 24,
    },
    // In flight (decision 7): a discreet pill at the top, under the HUD's
    // pills (portrait) or after the pause button (landscape, at most `wide`
    // of the width), shown `show` s, dropping from `slide` above; the game
    // goes on.
    banner: { title: "Mission accomplie !", heading: 15, size: 19, height: 56, padding: 14, star: 26, show: 2.0, slide: 60, wide: 0.4 },
    // The pause (decision 15, validated): in portrait the title under the
    // HUD's pills, the row, the panel under them (it hides the plane); in
    // landscape the panel on the right under the HUD, at most `wideWidth` of
    // the width, the title and the row in what is left. `gap`: under the HUD,
    // between the title, the row and the panel; in the panel its `padding`,
    // the `header` (« Série N », « ★ ×N »), a `rowHeight` per mission (its
    // text, `barGap`, its bar), the `split` before the challenge. Short of
    // room (a small screen, landscape) all of them shrink together, to `least`
    // at most.
    pause: { gap: 24, wideWidth: 0.44, width: 340, padding: 20, header: 46, headSize: 20, rowHeight: 64, barGap: 10, text: 16, split: 22, least: 0.6 },
    // The end of the game: the missions done in it, the series ended.
    over: {
      one: "Mission accomplie", more: "Missions accomplies", line: 18, lineHeight: 1.45,
      challenge: "Défi du jour réussi : +",
      series: "Série terminée : ×", seriesCoins: "Série terminée : +", coins: " pièces !",
      ribbon: { height: 34, padding: 22, size: 21, top: "#7BE35A", bottom: "#2E9E2A", delay: 0.35 },
    },
  },

  // The celebrations (C37; validated with the gallery's mock-up, T1 and T2):
  // the end of the game's moments one after the other, in flight, back on
  // the title. Lengths in points, text sizes in em, times in seconds.
  // Three shapes come back:
  // - a swell `{ amount, rise, duration }`: the scale grows by `amount` over
  //   the first `rise` of `duration` (quad-out), then comes back with
  //   back-out (a small rebound under 1) — « it inflates and comes back »;
  // - a pop `{ from, ease, duration }`: it lands from `from` times its size
  //   (as the record's ribbon, the countdown's digits);
  // - a burst: anim::BurstSettings' members (`lifeJitter` is life_jitter),
  //   a flat ring on the screen, `gravity` along y (down), in points.
  // The score's gold is its own; the rest is the charter's (the title's
  // gradient, the star, « ×N »'s yellow).
  celebration: {
    // A record: the end's score in a paler, brighter gradient than the
    // titles' (which are already yellow), the HUD's white score in « ×N »'s
    // yellow; `fade`: how long it takes to turn.
    gold: { top: "#FFFBE6", bottom: "#FFB300", text: "#FFD43B", fade: 0.2 },
    // Sparks: small pointed stars, white to the star's yellow, fading as they
    // die; never more than `most` at once on the screen (decision 9).
    sparks: {
      top: "#FFFFFF",
      bottom: "#FFE45C",
      inner: 0.32, // a sharp star (UI_STYLE.score.star.inner is 0.5)
      most: 64,
      land: { count: 14, speed: 320, drag: 6, lifetime: 0.6, size: 13, jitter: 0.5, gravity: 140, lifeJitter: 0.3 }, // around the score as it lands
      star: { count: 6, speed: 170, drag: 7, lifetime: 0.4, size: 9, jitter: 0.4, gravity: 0, lifeJitter: 0.2 }, // around a star lighting up
      chip: { count: 10, speed: 220, drag: 7, lifetime: 0.5, size: 10, jitter: 0.5, gravity: 80, lifeJitter: 0.3 }, // the « ×N » landing, the title's badge
    },
    // The end of the game (decision 3): the score counts, the coins join the
    // total, the record, the missions' stars, the challenge's reward, the
    // series' « ×N »; one after the other, each starting `gap` s after the
    // previous one has held the stage `hold` s (its animation may go on), all
    // of it within `budget` s of the score's first count (the waits shrink if
    // they must: everything at once is rare). A touch: all of it lands at once.
    // `solo`: when one moment is played alone (the gallery's ?celebrate=), it
    // starts then.
    over: {
      budget: 3.0,
      solo: 0.5,
      // The score counts from 0, fast then slower and slower; a « tic » each
      // `ticks`-th of the way, rising by `rise` semitones in all.
      tally: { delay: 0.3, duration: 0.9, ease: "quart-out", ticks: 16, rise: 12 },
      land: { amount: 0.28, rise: 0.3, duration: 0.4 }, // the score at the end of its count (a swell)
      // A sheen sweeps the digits as it lands (`width` digits wide, lighting
      // them up to `strength` of white), then every `every` s once golden.
      sheen: { duration: 0.5, width: 1.6, strength: 0.85, every: 2.4 },
      // The game's coins fly from the card to the balance at the top right
      // (MENU_STYLE.topBar's coin pill): `flying` coins, one each `stagger` s,
      // each `flight` s along an arc `arc` high; the balance counts as they land.
      coins: { gap: 0.08, hold: 0.2, flying: 6, stagger: 0.05, flight: 0.32, size: 24, arc: 60, ease: "quad-in", arrive: { amount: 0.25, rise: 0.3, duration: 0.2 } },
      // The record: the score turns gold, the ribbon strikes (MENU_STYLE.over.record.badge.pop) and the card shakes.
      record: { gap: 0.06, hold: 0.28, shake: { amplitude: 5, frequency: 22, duration: 0.3 } },
      // The missions done in the game: their stars light one after the other, each landing from small.
      stars: { gap: 0.08, step: 0.13, pop: { from: 0.2, ease: "back-out", duration: 0.3 }, rise: 2 },
      // The challenge's « +250 » jumps, then flies to the balance.
      reward: { gap: 0.06, hold: 0.25, swell: { amount: 0.45, rise: 0.35, duration: 0.25 }, fly: { delay: 0.18, duration: 0.36, ease: "quad-in", arc: 50 } },
      // The series: the green ribbon strikes (as the record's), then its « ×N »
      // flies to the chip by the score (or « +500 » to the balance at the cap),
      // growing by `grow` half-way; the chip swells and shows the new number.
      series: {
        gap: 0.08,
        fly: { delay: 0.15, duration: 0.42, ease: "cubic-in-out", arc: 70, size: 34, grow: 0.35 },
        land: { amount: 0.5, rise: 0.3, duration: 0.35 },
      },
      // The chip « ★ ×4 » at the card's top right, when a series ends in the game.
      chip: { size: 20, star: 18, height: 30, padding: 10 },
    },
    // In flight (decision 2): nothing in the middle of the screen, nothing stops.
    flight: {
      // The banner's star (or the challenge's coin) lands from small once the banner is down.
      star: { delay: 0.18, pop: { from: 0.2, ease: "back-out", duration: 0.35 } },
      // The daily challenge's goal reached: the same banner, its own heading and our coin.
      challenge: { title: "Défi du jour réussi !", color: "#7BE35A" },
      // The record passed (once a game): the score swells and turns gold for
      // the rest of the game, « Record ! » shows under the coins' pill.
      record: {
        swell: { amount: 0.35, rise: 0.3, duration: 0.45 },
        text: "Record !", size: 20, show: 1.2, fade: 0.25,
        pop: { from: 1.8, ease: "back-out", duration: 0.2 },
      },
    },
    // The title, back from a game that ended a series: the « ×N » on
    // « Missions » jumps and shows the new number (the old one slides up and
    // out, the new one up and in, over `flip`).
    title: { delay: 0.55, swell: { amount: 0.6, rise: 0.3, duration: 0.5 }, flip: { duration: 0.25, ease: "cubic-out" } },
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
