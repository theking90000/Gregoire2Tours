// Page « Interface » (C12 T1): the HUD mocked up on a view of the game, the
// plane on its lanes over the roofs of the peaks, in the fog. The HUD is
// drawn like the engine will draw it (ui-batch.js: SDF text from the atlases
// of `just font-atlas`, shapes in the shader, one batch per screen), laid
// out from the charter (tools/ui/style.mjs): anchored on the safe area, at a
// scale taken from the screen's short side (decision 6). In the charter's
// font (Titan One, chosen by the user); phone in portrait
// and landscape with a simulated notch; ambiances of the peaks and a very
// pale one, to judge the HUD's readability.
//
// C13 T1: the menus' screens on the same view (menus.js, MENU_STYLE), with
// their transitions played on a timeline: the title screen over the plane
// waiting at its start, the « go » (« Jouer »: the menu leaves, the camera
// glides behind the plane, the plane takes off, the HUD arrives), the pause
// menu and its countdown, the end of the game, the news (C13 T5: CHANGELOG.md
// as the game shows it), the settings (C17 T6, redone by C32 T1: sliders of
// six notches for Musique and Effets, the selector « ‹ Auto › » of
// Graphismes; opened by the title's round button), and the credits (opened
// by the settings' « Crédits », C32 choice 15 b; « Retour » goes back to the
// settings). The buttons of the mock-ups work (held, then
// released on them), like the game's flow.
// C15 T2: the shop (« Hangar », drawShop): the plane of the title wears the
// livery looked at (built in the page, render.js: liveryPlane), the camera
// turns slowly around it; cards scrolled sideways, buying asked first.
// C15 T2b: the shop is a hangar (decision 11): hangar.cimes waits on its
// own summit behind the runway and to its side, out of the title camera's
// sight (checked here, hangarCheck); « Hangar » glides to it, the plane in its
// door, and « Retour » glides back. Framings, camera motions and the two
// hangars to choose from: ?hangar=a|b&shot=right|left|high|orbit
// &sway=fixed|sway|turn; ?view=top: seen from above, the title camera's
// field drawn.
// C31 T3: the missions (« Missions » of the title): their screen
// (drawMissions, ?screen=missions), the banner of a mission done in flight
// (?screen=banner), the end of the game's lines; the cases
// ?missions=start|mid|finished|challenge|capped, the day ?day=2026-12-25
// (its challenge, as the game draws it: progress::challenge_of).
// C37 T1: the celebrations (chantier C37): the end of the game's moments one
// after the other (drawOver, overPlan: the score counting, the coins joining
// the balance, the record, the missions' stars, the challenge's reward, the
// series' « ×N » flying to the score; a touch lands them all), in flight (the
// banner's star, the challenge's banner, the record passed: the HUD's score
// swells and turns gold) and the title's « ×N » changing; each one alone:
// ?celebrate=over|score|coins|record|missions|reward|series|mission|challenge|record-flight|title
// (the cases « Record battu » and « Tout à la fois » unless ?record= or ?missions= say otherwise).
// ?screen=hud|title|flight|go|pause|countdown|over|news|credits|settings|shop|missions|banner
// C47: ?screen=flight&balance=250 or &balance=120. The two
// Hangar levels can be set independently with &afterburner=3&x2=6.
// The shop: ?shop=start|some|rich (what is owned, the balance), &livery=<id>
// (the card looked at), &confirm (« Acheter ? »), &loading (the wait for a
// livery), &devices (C33: the craft's carousel; &craft=<index> the one shown).
// The settings' values: ?music=3&effects=0&quality=medium, and a finger held
// on a control: &held=music (C32 T1; or effects, quality-prev, quality-next,
// credits, back).
import * as THREE from "three";
import { LANES, laneX } from "../assets/lanes.mjs";
import { CIMES } from "../assets/cimes.mjs";
import { FONTS } from "../ui/fonts.mjs";
import { UI_STYLE } from "../ui/style.mjs";
import { liveryPlane, loadCatalog, loadModel, makeScene } from "./render.js";
import { LIVERIES, TIERS } from "../assets/liveries.mjs";
import { CRAFTS } from "../assets/crafts.mjs";
import { resolveLivery } from "../assets/plane-model.mjs";
import { addHeightFog, decor, hash, heightFog } from "./peaks.js";
import { doorway } from "../assets/families/cimes-hangar.mjs";
import { Font, UiBatch, rgba } from "./ui-batch.js";
import { ease } from "../ui/ease.mjs";
import { mix64 } from "../ui/burst.mjs";
import { SOUNDS } from "../audio/sounds.mjs";
import { loadSound } from "./sound-files.js";
import { MENU_STYLE } from "../ui/menu-style.mjs";
import {
  UPGRADE_PRICES, CELEBRATION_STYLE, CREDITS, SHOWN, drawCountdown, drawCredits, drawMissionBanner, drawMissions, drawNews, drawOver, drawPause,
  drawSettings, drawShop, drawSparks, drawTitle, layoutScale, makeKit, MISSIONS_STYLE, mixHex, overPlan, parseChangelog, popOf, presence,
  drawFlightOffers, flightOffers, swellOf, takeSparkCount,
} from "./menus.js";
// The player's changelog, read as it is like the game reads it (C13 T5).
import CHANGELOG_TEXT from "../../CHANGELOG.md?raw";
const NEWS = parseChangelog(CHANGELOG_TEXT);

const $ = (selector) => document.querySelector(selector);
const STATE_KEY = "g2t-interface";
const HANGAR_KEY = "g2t-interface-hangar"; // the hangar's choices (C15 T2b)

/**
 * Screens, in points, with their safe area (the margins of G2T_SAFE_AREA,
 * engine/platform/src/display.cpp, for the phones).
 */
const DEVICES = {
  portrait: { label: "Téléphone portrait", w: 393, h: 852, safe: { top: 59, right: 0, bottom: 34, left: 0 }, phone: true },
  landscape: { label: "Téléphone paysage", w: 852, h: 393, safe: { top: 0, right: 59, bottom: 21, left: 59 }, phone: true },
  small: { label: "Petit téléphone", w: 320, h: 568, safe: { top: 20, right: 0, bottom: 0, left: 0 }, phone: true },
  "small-landscape": { label: "Petit téléphone paysage", w: 568, h: 320, safe: { top: 0, right: 0, bottom: 0, left: 0 }, phone: true },
  mini: { label: "280 × 500", w: 280, h: 500, safe: { top: 20, right: 0, bottom: 0, left: 0 }, phone: true },
  "mini-landscape": { label: "500 × 280", w: 500, h: 280, safe: { top: 0, right: 0, bottom: 0, left: 0 }, phone: true },
  desktop: { label: "Ordinateur", w: 1280, h: 720, safe: { top: 0, right: 0, bottom: 0, left: 0 }, phone: false },
};

/** Ambiances: the peaks' files (assets/world/ambiances/), and a very pale sky to test the readability. */
const AMBIANCES = {
  "cimes-original": "Origine",
  "cimes-morning": "Matin",
  "cimes-golden": "Doré",
  "cimes-overcast": "Couvert",
  pale: "Très pâle (test)",
};
const PALE = {
  light: { sunDirection: [0.55, 1, 0.4], sun: { color: "#FFFFFF", intensity: 0.7 }, skyAmbient: { color: "#FFFFFF", intensity: 0.65 } },
  sky: { horizon: "#F6F8FA", zenith: "#DCE7F0" },
  fog: { start: 350, end: 1200 },
  heightFog: { color: "#F8FAFC" },
};

/**
 * The progression's cases (C14 T3, T4 mock-ups): the saved record and coin
 * balance before the game (the title's top bar), the game's score and
 * coins (the end of the game's card). The card says « Nouveau record ! »
 * when the score beats the record (strictly, and more than 0 points, as
 * progress::record), else the previous record; the very first game
 * (Outcome::first_game) shows `firstAs`: « Premier record ! » (proposed),
 * « Nouveau record ! » or nothing. « Menu » from the end of the game counts
 * the game: the title then shows the new record and balance.
 */
const RECORDS = {
  beaten: { name: "Record battu", score: 48210, coins: 127, best: 18250, balance: 2350 },
  kept: { name: "Record gardé", score: 12480, coins: 41, best: 18250, balance: 2350 },
  first: { name: "Première partie : « Premier record ! »", score: 3120, coins: 14, best: 0, balance: 0, firstGame: true, firstAs: "premier" },
  "first-new": { name: "Première : « Nouveau record ! »", score: 3120, coins: 14, best: 0, balance: 0, firstGame: true, firstAs: "nouveau" },
  "first-none": { name: "Première : rien", score: 3120, coins: 14, best: 0, balance: 0, firstGame: true, firstAs: "rien" },
};

/**
 * The shop's cases (C15 T2): what the player owns and wears, and the
 * balance (the title's coins too). The liveries and their prices are
 * liveries.mjs's, as validated by the user (T1).
 */
const SHOP_CASES = {
  start: { name: "Débutant : 520 pièces", balance: 520, owned: ["aerolis"], equipped: "aerolis" },
  some: { name: "Quelques livrées : 2350", balance: 2350, owned: ["aerolis", "pivoine", "sapinia"], equipped: "sapinia" },
  rich: { name: "Riche : 9800", balance: 9800, owned: ["aerolis", "pivoine", "altivo", "sapinia", "lavandine"], equipped: "lavandine" },
};
/** The shop's cards: each livery's name, tier, price and three colours. */
const SHOP_ENTRIES = LIVERIES.map(({ id, tier, livery }) => {
  const { colors } = resolveLivery(livery);
  return { id, name: livery.text, tier, tierName: TIERS[tier].name, price: TIERS[tier].price, colors: { stripe: colors.stripe, accent: colors.accent, body: colors.body } };
});
/** C33's crafts, the game's (tools/assets/crafts.mjs): the carousel shows them; their liveries stay the airliner's here. */
const CRAFT = CRAFTS.map((craft) => ({ name: craft.name, price: craft.price }));
const shop = {
  bonus: false, bonusIndex: 0, levels: [1, 1, 1, 1, 1], upgraded: -Infinity,
  case: "some", owned: new Set(), equipped: "aerolis", selected: 0, scroll: 0, target: 0,
  confirm: null, devices: true, device: 0, crafts: new Set([0]), // the crafts bought: the airliner
  // The liveries' models (C15 decision 3: loaded on demand): with `simulate`, one not loaded yet takes `wait` s.
  simulate: false, wait: 0.8, loaded: new Set(), loading: null, until: 0, shown: "aerolis", forceLoading: false, unavailable: false,
  turn: { start: 0, base: 0 }, // the camera's slow turn round the plane
};
const indexOf = (id) => Math.max(0, SHOP_ENTRIES.findIndex((e) => e.id === id));

/* ------------------------------------------------------------------ the missions (C31 T3) */

/** assets/progress/missions.json, read at start-up (main) like the game reads it. */
let BOOK = null;

/** progress::describe: {n} the goal (« 1 000 », « 800 m », « 1,5 km », « un » for 1), {e} « e » after that « un », {s} « s » above 1. */
const grouped = (n) => String(n).replace(/\B(?=(\d{3})+(?!\d))/g, " ");
function amount(measure, n) {
  if (measure !== "distance") return grouped(n);
  if (n < 1000) return `${n} m`;
  const rest = n % 1000;
  return `${grouped(Math.floor(n / 1000))}${rest ? `,${String(rest).padStart(3, "0").replace(/0+$/, "")}` : ""} km`;
}
function describe(m) {
  const one = m.goal === 1 && m.count !== "distance";
  return m.text.replaceAll("{n}", one ? "un" : amount(m.count, m.goal)).replaceAll("{e}", one ? "e" : "").replaceAll("{s}", m.goal > 1 ? "s" : "");
}
/** « 45 / 70 », « 1,8 / 3 km »: where a mission is, as the screen shows it. */
function countText(m, value) {
  if (m.count !== "distance") return `${grouped(value)} / ${grouped(m.goal)}`;
  const km = (v) => (v / 1000).toFixed(1).replace(/\.0$/, "").replace(".", ",");
  return m.goal < 1000 ? `${value} / ${m.goal} m` : `${km(value)} / ${km(m.goal)} km`;
}

/** progress::challenge_of: the day's seed (« challeng »), its goal drawn with it. */
function challengeOf(book, day) {
  const seed = mix64(0x6368616c6c656e67n, BigInt(day.year * 10000 + day.month * 100 + day.day));
  const goal = book.challenge.goals[Number(mix64(seed, 1n) % BigInt(book.challenge.goals.length))];
  return { seed, goal, text: describe(goal), reward: book.challenge.reward };
}
const WEEKDAYS = ["Dimanche", "Lundi", "Mardi", "Mercredi", "Jeudi", "Vendredi", "Samedi"];
const MONTHS = ["janvier", "février", "mars", "avril", "mai", "juin", "juillet", "août", "septembre", "octobre", "novembre", "décembre"];
/** « Samedi 19 décembre ». */
const dayText = (d) => `${WEEKDAYS[new Date(d.year, d.month - 1, d.day).getDay()]} ${d.day}${d.day === 1 ? "er" : ""} ${MONTHS[d.month - 1]}`;
/** The day: ?day=2026-12-25 (the game's --day=), else today on this computer's clock. */
const DAY = (() => {
  const asked = /^(\d{4})-(\d{2})-(\d{2})$/.exec(new URLSearchParams(window.location.search).get("day") ?? "");
  const now = new Date();
  return asked ? { year: +asked[1], month: +asked[2], day: +asked[3] } : { year: now.getFullYear(), month: now.getMonth() + 1, day: now.getDate() };
})();

/**
 * The missions' cases: the series shown on the screen and where its
 * missions are (a share of each goal, or done), the daily challenge won
 * or not, and what the last game did (the banner, the end of the game):
 * the missions done in it (slots of `game.series`), the series ended, the
 * challenge won. Past the written series the game draws them; here
 * `sample` takes a written one's missions for the look.
 */
const MISSION_CASES = {
  start: { name: "Débuts : série 1", series: 1, shares: [0.4, 0.4, 1 / 3], done: [false, false, false], won: false,
    game: { series: 1, done: [], seriesDone: false }, pause: { shares: [0.6, 0.5, 1 / 3], done: [false, false, false] } },
  mid: { name: "Série 4 en cours", series: 4, shares: [1, 0.6, 0.73], done: [true, false, false], won: false,
    game: { series: 4, done: [0], seriesDone: false }, pause: { shares: [1, 0.8, 0.75], done: [true, false, false] } },
  finished: { name: "Série 4 finie → ×5", series: 5, shares: [0, 0, 0.1], done: [false, false, false], won: false,
    game: { series: 4, done: [1, 2], seriesDone: true }, pause: { shares: [1, 1, 0.97], done: [true, true, false] } },
  challenge: { name: "Défi du jour réussi", series: 2, shares: [1, 0.5, 0.8], done: [true, false, false], won: true,
    game: { series: 2, done: [0], seriesDone: false, challenge: true },
    pause: { shares: [1, 0.4, 0.85], done: [true, false, false], challenge: 0.6 } },
  // C37: everything at once (the end's whole sequence): the three missions and the challenge in one game, the series ended.
  all: { name: "Tout à la fois (C37)", series: 5, shares: [0, 0, 0.1], done: [false, false, false], won: true,
    game: { series: 4, done: [0, 1, 2], seriesDone: true, challenge: true }, pause: { shares: [1, 1, 0.97], done: [true, true, false], challenge: 1 } },
  capped: { name: "Au plafond (×30)", series: 31, sample: 10, shares: [0.3, 1, 0.55], done: [false, true, false], won: false,
    game: { series: 31, sample: 10, done: [1, 0], seriesDone: false }, pause: { shares: [0.5, 1, 0.6], done: [false, true, false] } },
};
/**
 * The celebrations of C37, each one alone (?celebrate=…, the panel's
 * « Célébrations (C37) »): the screen that shows it, the end's moment
 * (`only`; none: the whole sequence), the screen it comes from.
 */
const CELEBRATIONS = {
  over: { name: "Fin de partie complète", screen: "over" },
  score: { name: "Score qui compte", screen: "over", only: "score" },
  coins: { name: "Pièces → solde", screen: "over", only: "coins" },
  record: { name: "Nouveau record", screen: "over", only: "record" },
  missions: { name: "Étoiles des missions", screen: "over", only: "missions" },
  reward: { name: "Défi payé : +250", screen: "over", only: "reward" },
  series: { name: "Série : « ×N » qui vole", screen: "over", only: "series" },
  mission: { name: "En vol : mission", screen: "banner" },
  challenge: { name: "En vol : défi du jour", screen: "banner" },
  "record-flight": { name: "En vol : record dépassé", screen: "banner" },
  title: { name: "Titre : « ×N » qui monte", screen: "title", from: "over" },
};
const multiplierOf = (series) => 1 + Math.min(series - 1, (BOOK?.multiplier_cap ?? 30) - 1);
/** A written series' missions: the case's own, or `sample`'s past the written ones. */
const seriesOf = (series, sample) => BOOK.series[(sample ?? series) - 1] ?? BOOK.series[BOOK.series.length - 1];

/**
 * What the pause shows for a case (decision 15): the series of the game
 * paused, this game counted in its bars (`pause.shares`), the daily
 * challenge's goal when the game is the challenge (`pause.challenge`).
 */
function pauseMissions(key) {
  const c = MISSION_CASES[key], g = c.game, p = c.pause;
  if (!BOOK || !p) return null;
  const goal = challengeOf(BOOK, DAY).goal;
  return {
    series: g.series, multiplier: multiplierOf(g.series),
    missions: seriesOf(g.series, g.sample).map((m, i) => ({ text: describe(m), done: p.done[i], share: p.shares[i], count: countText(m, Math.round(m.goal * p.shares[i])) })),
    challenge: p.challenge === undefined ? null
      : { text: describe(goal), done: p.challenge >= 1, share: p.challenge, count: countText(goal, Math.round(goal.goal * p.challenge)) },
  };
}

/** What drawMissions shows for a case. */
function missionsFrame(key) {
  const c = MISSION_CASES[key], challenge = challengeOf(BOOK, DAY);
  return {
    series: c.series, multiplier: multiplierOf(c.series), cap: BOOK.multiplier_cap, coinsPastCap: BOOK.coins_past_cap,
    missions: seriesOf(c.series, c.sample).map((m, i) => ({
      text: describe(m), done: c.done[i], share: c.shares[i], count: countText(m, Math.round(m.goal * c.shares[i])),
    })),
    challenge: { date: dayText(DAY), text: challenge.text, reward: challenge.reward, won: c.won },
  };
}
/** What the end of the game adds (drawMissionsOver) for a case; null before the book is read. */
function missionsOver(key) {
  const g = MISSION_CASES[key]?.game;
  if (!BOOK || !g) return null;
  const missions = seriesOf(g.series, g.sample);
  const capped = g.seriesDone && g.series >= BOOK.multiplier_cap;
  return {
    done: g.done.map((i) => describe(missions[i])), challenge: g.challenge ? BOOK.challenge.reward : 0,
    series: g.seriesDone && !capped ? multiplierOf(g.series + 1) : 0, coins: capped ? BOOK.coins_past_cap : 0,
  };
}

const state = {
  device: "portrait", ambiance: "cimes-original",
  score: 48210, multiplier: 3, coins: 127, safe: true, slots: true,
  ...JSON.parse(localStorage.getItem(STATE_KEY) ?? "{}"),
  roll: false, paused: false, loop: true, tapping: false,
  screen: "title", from: "", t0: 0, scroll: 0, scrolled: false,
  music: 5, effects: 5, quality: 0, // the settings (C32 T1): levels 0 (off) to 5, an index of QUALITIES
  record: "beaten", best: 0, balance: 0, firstGame: false, firstAs: "premier", // the progression's case (C14)
  missionCase: "mid", // the missions' case (C31 T3)
  celebrate: null, overSkip: null, // C37: the celebration shown alone (CELEBRATIONS), a touch that landed the end's
};
// A link to a view: ?device=landscape&ambiance=pale&paused
const query = new URLSearchParams(window.location.search);
if (query.has("safe")) state.safe = query.get("safe") !== "0";
for (const key of ["device", "ambiance", "screen"]) if (query.has(key)) state[key] = query.get(key);
// ?music=3, ?effects=0: a slider's level, 0 (off) to 5 (C32 T1; C17's ?music=0 still mutes).
for (const key of ["music", "effects"])
  if (query.has(key)) state[key] = Math.max(0, Math.min(5, Math.round(Number(query.get(key))) || 0));
// ?quality=auto|high|medium|low: the selector's value (C32 T1).
const QUALITIES = ["auto", "high", "medium", "low"];
if (QUALITIES.includes(query.get("quality"))) state.quality = QUALITIES.indexOf(query.get("quality"));
// ?held=music|effects|quality-prev|quality-next|back: a finger held there, for a still (C32 T1).
const heldAt = query.get("held");
// ?record=beaten|kept|first|first-new|first-none: the progression's case (C14), below.
if (query.get("record") in RECORDS) state.record = query.get("record");
// ?missions=start|mid|finished|challenge|capped: the missions' case (C31 T3).
if (query.get("missions") in MISSION_CASES) state.missionCase = query.get("missions");
// ?celebrate=…: a celebration of C37 (CELEBRATIONS), with its cases unless the address gives them.
if (query.get("celebrate") in CELEBRATIONS) {
  state.celebrate = query.get("celebrate");
  state.screen = CELEBRATIONS[state.celebrate].screen;
  if (!query.has("record")) state.record = "beaten";
  if (!query.has("missions")) state.missionCase = "all";
}
// ?at=1.2: the screen's timeline held at 1.2 s (a still of a transition).
const frozenAt = query.has("at") ? Number(query.get("at")) : null;
if (query.has("paused")) Object.assign(state, { paused: true, screen: query.get("screen") ?? "hud" });
const save = () => {
  const { device, ambiance, safe, slots, screen, loop } = state;
  localStorage.setItem(STATE_KEY, JSON.stringify({ device, ambiance, safe, slots, screen, loop }));
};
// The shop (C15 T2): ?shop=start|some|rich, &livery=<id>, &confirm, &loading, &unavailable (T6), &devices.
if (query.get("shop") in SHOP_CASES) shop.case = query.get("shop");
const anim = { coin: -1, bump: -1 }; // when the last coin, the last multiplier change happened (s)

/* ------------------------------------------------------------------ HUD */

/** A colour of the charter, faded by the HUD's presence (C13: it comes and goes with the menus). */
let hudAlpha = 1;
const c = (hex, opacity = 1) => rgba(hex, opacity * hudAlpha);
/** A short bump from 0 to 1 and back over `duration` seconds after `start`. */
const bump = (now, start, duration) => (start < 0 || now - start > duration ? 0 : Math.sin((Math.PI * (now - start)) / duration));

/**
 * The HUD of a screen of w × h points with its safe area, into `batch`.
 * The anchoring and the scale that T3 will write in the engine. `values`:
 * { score, multiplier, coins }; `look`: its presence (C13: it slides down
 * and fades in at the take-off, out under the end of the game). Returns the
 * pause button's rectangle (points), for the page's touches.
 */
function drawHud(batch, font, { w, h, safe }, now, values = state, look = SHOWN) {
  const S = UI_STYLE;
  hudAlpha = look.alpha;
  const scale = layoutScale(w, h);
  const area = { left: safe.left, top: safe.top + look.dy, right: w - safe.right, bottom: h - safe.bottom };
  const m = S.margin * scale;
  const capHeight = font.data.metrics.capHeight;
  const textStyle = (size, color = S.text.color) => ({
    color: c(color),
    outline: [S.text.outline.width, c(S.text.outline.color)],
    shadow: [S.text.shadow.offset[0], S.text.shadow.offset[1], S.text.shadow.softness, c(S.text.shadow.color, S.text.shadow.opacity)],
  });
  const result = { scale, pause: null };
  if (look.alpha <= 0.001) return result;
  /** Text whose capitals are centred on cy, from x (or ending at x if `right`); returns its width. */
  const line = (text, x, cy, size, options = {}) => {
    const width = batch.measure(text, size, options.tabular);
    batch.text(text, options.right ? x - width : x, cy + (capHeight * size) / 2, size, { ...textStyle(size, options.color), tabular: options.tabular });
    return width;
  };
  const pill = (x, y, pw, ph) =>
    batch.box(x, y, pw, ph, {
      top: c(S.pill.top, S.pill.opacity), bottom: c(S.pill.bottom, S.pill.opacity), radius: ph / 2,
      border: [S.pill.border.width * scale, c(S.pill.border.color, S.pill.border.opacity)],
      shadow: [S.pill.shadow.offset * scale, S.pill.shadow.blur * scale, c(S.pill.shadow.color, S.pill.shadow.opacity)],
    });

  // Score pill, top right: star, « ×N », the score.
  const sc = S.score;
  const scoreText = String(Math.floor(values.score));
  const multText = `×${values.multiplier}`;
  const pulse = 1 + sc.multiplier.bump.amount * bump(now, anim.bump, sc.multiplier.bump.duration);
  // C37: the record passed (`values.recordSince`, s): the score swells (its pill with it) and turns gold for the rest of the game.
  const R = CELEBRATION_STYLE.flight.record, since = values.recordSince ?? -1;
  const scoreSize = sc.size * scale * (1 + swellOf(R.swell, since)), multSize = sc.multiplier.size * scale, starSize = sc.star.size * scale;
  const content = starSize + sc.star.gap * scale + batch.measure(multText, multSize) + sc.multiplier.gap * scale +
    batch.measure(scoreText, scoreSize, sc.tabularDigits);
  const pad = sc.padding * scale, ph = sc.height * scale;
  const pw = Math.max(sc.minWidth * scale, content + 2 * pad);
  const px = area.right - m - pw, py = area.top + m, cy = py + ph / 2;
  pill(px, py, pw, ph);
  const starX = px + pad + starSize / 2;
  batch.star(starX, cy, starSize * pulse, {
    top: c(sc.star.top), bottom: c(sc.star.bottom), inner: sc.star.inner, outline: [sc.star.outline.width * scale, c(sc.star.outline.color)],
  });
  line(multText, starX + starSize / 2 + sc.star.gap * scale, cy, multSize * pulse, { color: sc.multiplier.color });
  const scoreColor = since >= 0 ? mixHex(S.text.color, CELEBRATION_STYLE.gold.text, since / CELEBRATION_STYLE.gold.fade) : S.text.color;
  const scoreWidth = line(scoreText, px + pw - pad, cy, scoreSize, { right: true, tabular: sc.tabularDigits, color: scoreColor });

  // Coin pill under it, right-aligned: the coin's icon, the count.
  const co = S.coins;
  const coinText = String(values.coins);
  const pop = 1 + co.bump.amount * bump(now, anim.coin, co.bump.duration);
  const iconSize = co.icon.size * scale, coinSize = co.size * scale;
  const cpad = co.padding * scale, ch = co.height * scale;
  const cw = Math.max(co.minWidth * scale, iconSize + co.gap * scale + batch.measure(coinText, coinSize, true) + 2 * cpad);
  const cx = area.right - m - cw, cyTop = py + ph + S.gap * scale, ccy = cyTop + ch / 2;
  pill(cx, cyTop, cw, ch);
  batch.coin(cx + cpad + co.icon.offset * scale + iconSize / 2, ccy, iconSize * pop, {
    rim: c(co.icon.rim), disc: c(co.icon.disc), groove: c(co.icon.groove), star: c(co.icon.star),
    outline: [co.icon.outline.width * scale, c(co.icon.outline.color)],
  });
  line(coinText, cx + cw - cpad, ccy, coinSize * pop, { right: true, tabular: true });
  // C37: « Record ! » for a moment under the coins' pill, sparks around the score.
  if (since >= 0 && since < R.show + R.fade) {
    const size = R.size * scale * popOf(R.pop, since), alpha = 1 - Math.max(0, since - R.show) / R.fade;
    hudAlpha = look.alpha * alpha;
    line(R.text, area.right - m, cyTop + ch + S.gap * scale + (capHeight * R.size * scale) / 2, size, { right: true, color: CELEBRATION_STYLE.gold.text });
    hudAlpha = look.alpha;
    drawSparks(batch, scale, CELEBRATION_STYLE.sparks.chip, 29, px + pw - pad - scoreWidth / 2, cy, since, look.alpha);
  }

  // Pause button, top left: bright blue square, light edge, sheen, two bars.
  const pa = S.pause;
  const bs = pa.size * scale, bx = area.left + m, by = area.top + m;
  batch.box(bx, by, bs, bs, {
    top: c(pa.top), bottom: c(pa.bottom), radius: pa.radius * scale,
    border: [pa.border.width * scale, c(pa.border.color)],
    outline: [pa.outline.width * scale, c(pa.outline.color)],
    shadow: [pa.shadow.offset * scale, pa.shadow.blur * scale, c(pa.shadow.color, pa.shadow.opacity)],
    sheen: pa.sheen.opacity,
  });
  const bw = pa.bars.width * scale, bh = pa.bars.height * scale, gap = pa.bars.gap * scale;
  for (const side of [-1, 1])
    batch.box(bx + bs / 2 + side * (gap / 2 + bw / 2) - bw / 2, by + bs / 2 - bh / 2, bw, bh, {
      top: c(pa.bars.color), radius: pa.bars.radius * scale,
      outline: [pa.bars.outline.width * scale, c(pa.bars.outline.color, pa.bars.outline.opacity)],
    });

  // The power-ups' place (C25), under the pause button: faint outlines only.
  if (state.slots && !flight) {
    const pu = S.powerUps, size = pu.size * scale;
    for (let i = 0; i < pu.slots; i++)
      batch.box(bx + (bs - size) / 2, by + bs + S.gap * scale * 1.5 + i * (size + pu.gap * scale), size, size, {
        top: c("#000000", 0), radius: size / 2,
        border: [pu.outline.width * scale, c(pu.outline.color, pu.outline.opacity)],
      });
  }

  // The simple pause of C12 (replaced by the pause menu of C13): the game
  // dims, « Touchez pour reprendre » pulses.
  if (state.paused && state.screen === "hud") {
    const re = S.resume;
    batch.box(0, 0, w, h, { top: c(re.dim.color, re.dim.opacity) });
    const size = re.size * scale * (1 + re.pulse.amount * Math.sin((2 * Math.PI * now) / re.pulse.period));
    const width = batch.measure(re.text, size);
    const fit = Math.min(1, (area.right - area.left - 2 * m) / width);
    line(re.text, (area.left + area.right) / 2 - (width * fit) / 2, (area.top + area.bottom) / 2, size * fit);
  }
  hudAlpha = 1;
  result.pause = { x: bx, y: by, w: bs, h: bs };
  return result;
}

/* ------------------------------------------------------------------ the game's view */

/**
 * The start of a game (C13 decisions 2, 3, 5), as the mock-up plays it. Not
 * charter values: T3 and T4 write them as settings of the rules
 * (`TakingOff`) and of the cameras.
 */
const GO = {
  idle: 1.0, // the title shown before the mock-up's finger taps the screen (s)
  press: 0.12, // the finger down: everything starts when it lifts
  // The user's requests (2026-12-13): almost at the cruising speed from the first order; the power is in the
  // speed forwards (a peak at more than twice the cruising speed), the climb long enough to be seen without
  // jumps, the nose along the path. The game's view::TakeoffLook and rules::RulesSettings::takeoff_time.
  takeoff: 1.2, // the take-off phase (decisions 2, 15): the player flies when it ends
  start: 0.9, // the share of `speed` the plane starts at
  peak: 2.2, // up to this share (330 m/s) at a steady rate in `boost` s, then braking back to `speed` at the end
  boost: 0.35, // (259.875 m from where the plane waits to the flight's start)
  liftOff: 0.15, // the wheels leave the runway, about 27 m from where it waited
  // From the lift-off up to the riding height, at the take-off's end: a cubic Bézier (anim::CubicBezier, as CSS's),
  // off at about 1.8 times its mean pace, arriving along a long flat handle (the top rounded off, 2026-12-13).
  climb: { duration: 1.05, bezier: [0.25, 0.45, 0.45, 1.0] },
  // The nose follows the path's slope (about 37° at most); on the runway it comes up to it from `from` s. The
  // mean slope over the last `smoothing` s (a little late), brought to level over the last `level` s
  // (`levelEase`): it never dips under the horizon (it dived at the top: the user, 2026-12-13). From just
  // after the peak, slowly at first: the nose comes down at an even pace that slows to the end (C13 T4: it
  // still dived, falling at 100°/s 0.2 s before the end).
  pitch: { from: 0, ease: "sine-out", smoothing: 0.15, level: 0.9, levelEase: "sine-in" },
  speed: 150, // m/s once rolled: FlightSettings::start_speed
  topSpeed: 275, // FlightSettings::top_speed: the camera's field of view widens towards it
  // Presentation → race camera from the lift of the finger (the take-off's start): in place at 0.5 s, after the
  // speed peak, about a third up the climb, on the race camera that follows it (C13 T4: view::TitleCameraSettings).
  // lag: the race camera follows the plane's height that late (s); hold: and stays up at the flight's
  // height by this share of the plane's drop to the runway (portrait, landscape: the flatter picture
  // must keep the plane in it), so that the plane climbs in the picture.
  // fov: degrees added at the top speed (RunnerCameraSettings::speed_fov), with the speed peak.
  camera: { duration: 0.5, ease: "sine-in-out", lag: 0.05, hold: [0.3, 0.1], fov: 8 },
  hud: 0.15, // the HUD drops in this long after the release: at the lift-off
  pauseIdle: 0.8, // the pause menu shown before the finger presses « Reprendre »
  flight: 1.8, // flight shown after « Go ! » before the loop
};
const RIBBON = "C++ Édition"; // the ribbon under the logo, asked by the user (a fixed text)

/**
 * The runway of the peaks (C13 T3, model runway.cimes, CIMES.runway): a deck
 * on a tower of its own under the middle lane, its top far under the flight
 * floor (decision 14), so that the plane climbs long and clearly to its
 * riding height; short (180 m): the plane only rolls about 40 m on it before
 * it lifts off. `from`, `to`, `start`: z in the mock-up's world.
 */
const RUNWAY = (({ top, length, width, start, clearing }, from) =>
  ({ top, from, to: from + length, width, start: from + start, clearing }))(CIMES.runway, -1020);
const WHEELS = 8; // the plane's centre over its wheels (riding at 18 m: wheels about 10 m up)

/**
 * The shop's hangar (C15 T2b, decision 11): hangar.cimes on a summit of its
 * own, its deck at the runway's height, `side` metres left of the runway's
 * axis (+x, seen from behind the plane) and `back` metres behind the plane
 * waiting at its start (140 m behind the runway's end), its door turned
 * towards the runway (-x). Out of the title camera's sight on every screen,
 * all along its swing and the departure's glide (hangarCheck): the camera
 * looks back past the plane, so the hangar hides beside it, not straight
 * behind. Its two variants (a: vault, b: saw-tooth roof) to choose from.
 */
const HANGAR = { side: 220, back: 180, yaw: -Math.PI / 2, variants: { a: "Voûte", b: "Toit en sheds" } };
// The glide between the title's camera and the hangar's, both ways (the user, 2026-12-16, in place of the cut;
// the game's HangarCameraSettings): seconds, the arc's rise at its middle (m), when the shop arrives and the
// title comes back (shares of the glide: ShopTuning::enter, TitleTuning::after_shop).
const HANGAR_GLIDE = { duration: 1.2, ease: "sine-in-out", arc: 14, shop: 0.6, title: 0.7 };
const HANGAR_CLEARING = 60; // no decor tower nearer its deck (m)
const PLANE_LENGTH = 48; // plane.airliner's size (models.mjs)
/** The hangar's place: its centre, its door's x (the door faces -x, the inside is +x). */
function hangarPlace(variant = scene3.variant) {
  const x = laneX(LANES, 1) + HANGAR.side, z = RUNWAY.start - HANGAR.back;
  const door = doorway(variant === "b" ? { roof: "sheds", wall: 24 } : {});
  return { x, z, y: -CIMES.cut, door: x - door.z, floor: -CIMES.cut + door.y };
}

/**
 * The shop's framings (T2b; validated on 2026-12-16: `right`, the others kept
 * to compare): the plane `inside` metres under the roof, tail first (parked,
 * pushed back out of the hangar, its nose out); the camera `angle` degrees
 * round it from its nose
 * (negative: from its left, the hangar on the picture's right), `distance`
 * and `up` [portrait, landscape], aiming `ahead` metres towards the door and
 * `lift` over the plane's centre. « orbit »: T2's camera, on the runway.
 */
const SHOTS = {
  right: { name: "Hangar à droite, queue dedans", inside: 12, angle: 38, distance: [80, 64], up: [5, 4], ahead: 2, lift: 2 },
  left: { name: "Hangar à gauche, à moitié dedans", inside: 22, angle: -44, distance: [80, 64], up: [3, 2], ahead: 2, lift: 2 },
  high: { name: "Plus haut, de trois quarts", inside: 16, angle: 28, distance: [92, 74], up: [26, 20], ahead: 4, lift: 0 },
  orbit: { name: "T2 : sur la piste, tour complet" },
};
/** How the shop's camera moves (T2b, to choose): degrees either side, over a period (s). */
const SWAYS = {
  fixed: { name: "Fixe", amount: 0, period: 1 },
  sway: { name: "Légère oscillation (±4°)", amount: 4, period: 14 },
  turn: { name: "Rotation limitée (±20°)", amount: 20, period: 30 },
};
const scene3 = { variant: "a", shot: "right", sway: "sway", top: false, alternate: false, flip: 0 };

const renderer = new THREE.WebGLRenderer({ canvas: $("#view"), antialias: true });
renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
renderer.autoClear = false;
const scene = makeScene();
scene.fog = new THREE.Fog(0xdde8f0, 450, 1400);
const camera = new THREE.PerspectiveCamera(50, 1, 1, 6000);
// T2b's view from above: the title camera's field drawn (to a few hundred metres), the hangar beside it.
const topCamera = new THREE.PerspectiveCamera(20, 1, 10, 12000);
topCamera.up.set(0, 0, 1); // the run towards the top of the picture
const titleCamera = new THREE.PerspectiveCamera();
const titleField = new THREE.CameraHelper(titleCamera);
titleField.material.fog = false;
titleField.visible = false;
const world = new THREE.Group();
scene.add(world);
scene.add(titleField);
const [ambient, sun] = scene.children.filter((o) => o.isLight);
let models = {}; // silhouette → object
let variantsOf = {}; // id → silhouettes
let plane = null; // the plane, its centre's height over its origin in userData.centre
let coins = []; // the coins down the middle lane
let mast = null; // in the short HUD scene only, out of the way on the longer flight
let hangars = {}; // the shop's hangar, variant → object (T2b)

function place(id, at, { seed = 0, yaw = 0, variant } = {}) {
  const names = variantsOf[id] ?? [];
  const model = models[variant ?? names[Math.floor(hash(seed, 17) * names.length)]];
  if (!model) return null;
  const object = model.clone();
  object.position.set(...at);
  object.rotation.y = yaw;
  world.add(object);
  return object;
}

/**
 * A short stretch of the peaks: the runway where the game
 * starts, then roofs on the left, a tower on the right, coins ahead of the
 * plane, the decor.
 */
function layoutWorld() {
  world.clear();
  const occupied = [[[100, 760]], [[RUNWAY.from - 40, RUNWAY.to + 40], [640, 720]], [[380, 460]]];
  // Roofs on the left lane, sections end to end.
  const roof = variantsOf["tower.roof"]?.[0];
  if (roof) {
    const depth = new THREE.Box3().setFromObject(models[roof]).getSize(new THREE.Vector3()).z;
    for (let z = 100; z < 760; z += depth) place(null, [laneX(LANES, 0), -CIMES.cut, z + depth / 2], { variant: roof });
  }
  const tower = place("tower.obstacle", [laneX(LANES, 2), -CIMES.cut, 0], { seed: 3 });
  if (tower) tower.position.z = 380 + new THREE.Box3().setFromObject(tower).getSize(new THREE.Vector3()).z / 2;
  mast = place("obstacle.mast", [laneX(LANES, 1), -CIMES.cut, 680], { seed: 1 });
  // No decor tower round the runway: it stands alone on its summit, in the open, so that the title's
  // camera sees it and the climb shows (T3: the same clearing in the game's world).
  const clearing = (x, z) => z > RUNWAY.from - RUNWAY.clearing && z < RUNWAY.to + RUNWAY.clearing && Math.abs(x) < 2.5 * RUNWAY.clearing;
  // Nor round the shop's hangar (T2b): its deck (130 × 78 m, turned) and HANGAR_CLEARING metres more.
  const { x: hx, z: hz } = hangarPlace("a");
  const nearHangar = (x, z) => Math.abs(x - hx) < 65 + HANGAR_CLEARING && Math.abs(z - hz) < 39 + HANGAR_CLEARING;
  decor(occupied, RUNWAY.from - 300, 2400, (id, at, options) => {
    if (clearing(at[0], at[2]) || nearHangar(at[0], at[2])) return;
    const object = place(id, at, options);
    if (object) Object.assign(object.userData, { decor: true, startZ: at[2] });
  });

  // The runway: from the fog up, centred on its length, as the game will place it.
  place("runway.cimes", [laneX(LANES, 1), -CIMES.cut, (RUNWAY.from + RUNWAY.to) / 2]);
  // The shop's hangar (T2b), both variants; the one chosen is shown.
  hangars = {};
  for (const variant of Object.keys(HANGAR.variants)) {
    const { x, y, z } = hangarPlace(variant);
    hangars[variant] = place("hangar.cimes", [x, y, z], { variant: `hangar.cimes.${variant}`, yaw: HANGAR.yaw });
  }

  // Coins down the middle lane, at the plane's height, turning as a wave (C11).
  const coin = models[variantsOf["pickup.coin"]?.[0]];
  coins = [];
  if (coin) {
    const box = new THREE.Box3().setFromObject(coin);
    for (let z = 80; z <= 560; z += 40) {
      const object = place(null, [laneX(LANES, 1), LANES.groundHeight - (box.min.y + box.max.y) / 2, z], { variant: variantsOf["pickup.coin"][0] });
      object.userData.baseY = object.position.y;
      object.rotation.y = z * 0.02;
      coins.push(object);
    }
  }
  // The plane, in the middle lane; posed at each frame (pose), in the livery it wears (wear).
  plane = new THREE.Group();
  world.add(plane);
  wear(shop.equipped);
  const box = new THREE.Box3().setFromObject(plane);
  plane.userData.centre = (box.min.y + box.max.y) / 2;
  world.traverse((object) => object.isMesh && !object.userData.clear && addHeightFog(object.material));
}

/** Each livery's plane (C15), built once in the page, as the shop asks for it. */
const liveryPlanes = new Map();
/** The plane wears livery `id` (liveries.mjs). */
function wear(id) {
  if (plane.userData.livery === id) return;
  if (!liveryPlanes.has(id)) {
    const mesh = liveryPlane(LIVERIES[indexOf(id)].livery);
    mesh.userData.clear = true; // the plane stays clear of the height fog, even low on its runway
    liveryPlanes.set(id, mesh);
  }
  plane.clear();
  plane.add(liveryPlanes.get(id));
  plane.userData.livery = id;
}

/** A vertical gradient for the sky: zenith at the top, horizon low, the sea of mist under it. */
function skyTexture(zenith, horizon, mist) {
  const canvas = Object.assign(document.createElement("canvas"), { width: 2, height: 256 });
  const g = canvas.getContext("2d");
  const gradient = g.createLinearGradient(0, 0, 0, 256);
  gradient.addColorStop(0, zenith);
  gradient.addColorStop(0.55, horizon);
  gradient.addColorStop(1, mist);
  g.fillStyle = gradient;
  g.fillRect(0, 0, 2, 256);
  const texture = new THREE.CanvasTexture(canvas);
  texture.colorSpace = THREE.SRGBColorSpace;
  return texture;
}

async function applyAmbiance(name) {
  const a = name === "pale" ? PALE : await (await fetch(`/assets/world/ambiances/${name}.json`, { cache: "no-store" })).json();
  scene.background?.dispose?.();
  scene.background = skyTexture(a.sky.zenith, a.sky.horizon, a.heightFog.color);
  scene.fog.color.set(a.heightFog.color);
  scene.fog.near = a.fog.start;
  scene.fog.far = a.fog.end;
  sun.color.set(a.light.sun.color);
  sun.intensity = Math.PI * a.light.sun.intensity;
  sun.position.set(...a.light.sunDirection);
  ambient.color.set(a.light.skyAmbient.color);
  ambient.intensity = Math.PI * Math.max(0.35, a.light.skyAmbient.intensity);
  heightFog.amount.value = 1;
}

/**
 * The plane during the take-off, `u` seconds after the release (before:
 * waiting on the runway): already almost at GO.speed, it reaches it,
 * noses up, lifts off at GO.liftOff, climbs to its riding height, levels
 * off. { x, z, y (its centre), pitch (radians, nose up) }.
 */
function takeoff(u) {
  const v = GO.speed, k = Math.max(0, u), P = GO.pitch, C = GO.climb;
  const parked = RUNWAY.top + WHEELS;
  const drop = LANES.groundHeight - parked;
  const curve = (w) => bezier(C.bezier, Math.min(1, Math.max(0, w)));
  const climb = curve((k - GO.liftOff) / C.duration);
  // The path's slope at `at`: the climb's rise over the speed forwards.
  const slope = (at) => {
    const w = (at - GO.liftOff) / C.duration, h = 1e-3;
    if (w >= 1) return 0;
    const a = Math.min(Math.max(w, 0), 1 - h);
    return Math.atan2((drop * (curve(a + h) - curve(a))) / (h * C.duration), v * rolled(at).share);
  };
  const nose = (at) => (at < GO.liftOff ? ease(P.ease, (at - P.from) / (GO.liftOff - P.from)) * slope(GO.liftOff) : slope(at));
  let mean = 0;
  for (let i = 0; i < 5; i++) mean += nose(k - (P.smoothing * i) / 4) / 5;
  const flat = ease(P.levelEase, (k - (GO.takeoff - P.level)) / P.level);
  const { distance, share } = rolled(k);
  return {
    x: laneX(LANES, 1), z: RUNWAY.start + v * distance, y: parked + drop * climb,
    pitch: mean * (1 - flat), speed: u > 0 ? share : 0,
  };
}

/** A CSS cubic Bézier [x1, y1, x2, y2] at progress `t` (anim::CubicBezier): x solved by bisection. */
function bezier([x1, y1, x2, y2], t) {
  const at = (a, b, s) => 3 * a * s * (1 - s) ** 2 + 3 * b * s * s * (1 - s) + s ** 3;
  let lo = 0, hi = 1;
  for (let i = 0; i < 30; i++) {
    const mid = (lo + hi) / 2;
    if (at(x1, x2, mid) < t) lo = mid;
    else hi = mid;
  }
  return at(y1, y2, (lo + hi) / 2);
}

/**
 * How far the plane has gone at `k` s into the take-off (in seconds at GO.speed) and its speed (a share of
 * GO.speed): up from GO.start to GO.peak at a steady rate, then braking quadratically back to 1 at the end;
 * at GO.speed afterwards (view::TakeoffLook's).
 */
function rolled(k) {
  const L = GO.takeoff, b = GO.boost, s = GO.start, p = GO.peak, t = Math.min(k, L);
  if (t < b) return { distance: s * t + ((p - s) * t * t) / (2 * b), share: s + ((p - s) * t) / b };
  const span = L - b, w = 1 - (t - b) / span;
  const distance = ((s + p) / 2) * b + span * (1 - w + ((p - 1) * (1 - w ** 3)) / 3) + Math.max(0, k - L);
  return { distance, share: k < L ? 1 + (p - 1) * w * w : 1 };
}
const DEG = Math.PI / 180;

/** The plane in flight at z, on its riding height. */
const flying = (z) => ({ x: laneX(LANES, 1), z, y: LANES.groundHeight, pitch: 0 });

/*
 * Cameras as rigs around the plane: seen from `angle` (radians about the
 * vertical, 0 in front of it, π behind), `distance` away along the ground,
 * `up` over its centre, looking at `look` (an offset from its centre), the
 * picture shifted right by `shift` (a share of its width). A glide between
 * two rigs turns around the plane instead of crossing it.
 */

/**
 * The camera of the title screen (C13 decision 5): in front of the plane, a
 * three-quarter view, swinging very slowly from side to side (now: the
 * page's clock, so it never jumps). In landscape the plane sits right of
 * the menu's column.
 */
function presentationRig(aspect, now) {
  const portrait = aspect < 1;
  return {
    angle: (35 + 18 * Math.sin((2 * Math.PI * now) / 40)) * DEG,
    distance: portrait ? 92 : 78, up: portrait ? 10 : 9,
    look: [0, 2, -4], fov: portrait ? 64 : 50, shift: portrait ? 0 : 0.2,
  };
}

/**
 * Behind the plane and a little above, as the game's camera (cimes.js);
 * wider in portrait. `lag`: how far the camera's height is under the
 * plane's (it follows a climb late, so the climb shows).
 */
function raceRig(aspect, lag = 0) {
  const portrait = aspect < 1;
  // Looking over the plane, which sits low on the screen as in the game.
  return {
    angle: Math.PI, distance: portrait ? 170 : 120, up: (portrait ? 40 : 30) - lag,
    look: [0, (portrait ? 36 : 18) - lag, 160], fov: portrait ? 64 : 50, shift: 0,
  };
}

/**
 * The shop's camera (C15 decision 7): the title's presentation, turning
 * slowly all round the plane (from where the title's swing was); in
 * portrait the plane raised between the title and the cards (`at`: where
 * its centre goes, a share of the screen's height, drawShop's).
 */
const SHOP_TURN = 10 * DEG; // per second
const shopAngle = (now) => shop.turn.base + SHOP_TURN * (now - shop.turn.start);
function shopRig(aspect, now, at, grow = 1) {
  const rig = presentationRig(aspect, now);
  // Closer than the title's: the livery is what the screen shows.
  return { ...rig, distance: rig.distance * 0.8, angle: shopAngle(now), rise: at ? (0.5 - at) * grow : 0 };
}

/**
 * The plane in the hangar's door (T2b), tail first, `inside` metres under
 * the roof (SHOTS), on the deck: heading -x, its nose out towards the runway
 * (the user, 2026-12-16: parked like a real airliner).
 */
function hangarPose(shot = SHOTS[scene3.shot]) {
  const h = hangarPlace();
  return { x: h.door + shot.inside - PLANE_LENGTH / 2, z: h.z, y: h.floor + WHEELS, pitch: 0, yaw: -Math.PI / 2 };
}

/**
 * The shop's camera in the hangar (T2b): a framing of SHOTS, still, swaying
 * a little or turning within limits (SWAYS); in landscape the plane right of
 * the menu's column, in portrait raised between the title and the cards
 * (`at`, drawShop's), like T2's.
 */
function hangarRig(aspect, now, at) {
  const shot = SHOTS[scene3.shot], sway = SWAYS[scene3.sway], portrait = aspect < 1, k = portrait ? 0 : 1;
  const swing = sway.amount * Math.sin((2 * Math.PI * now) / sway.period);
  // Heading -x: the rig's angle 0 (in front of the nose) is -π/2 about the vertical; `ahead` aims towards the door (+x).
  return {
    angle: -Math.PI / 2 + (shot.angle + swing) * DEG, distance: shot.distance[k], up: shot.up[k],
    look: [shot.ahead, shot.lift, 0], fov: portrait ? 64 : 50, shift: portrait ? 0 : 0.2, rise: at ? 0.5 - at : 0,
  };
}

/**
 * Is the hangar ever in the title camera's sight (T2b)? Its whole box, the
 * tower too, against the camera's field (fog and the rest of the scene
 * left out: a safe answer), on every screen of DEVICES, all along the
 * swing (40 s) and the departure's glide (from ten points of the swing).
 * Returns the first sighting, or null; `shift` moves the box first.
 */
function hangarSeen(shift = [0, 0, 0]) {
  const object = hangars[scene3.variant];
  if (!object) return "pas chargé";
  const box = new THREE.Box3().setFromObject(object).translate(new THREE.Vector3(...shift));
  const field = new THREE.Frustum(), m = new THREE.Matrix4();
  const inSight = () => {
    camera.updateMatrixWorld();
    return field.setFromProjectionMatrix(m.multiplyMatrices(camera.projectionMatrix, camera.matrixWorldInverse)).intersectsBox(box);
  };
  for (const device of Object.values(DEVICES)) {
    const aspect = device.w / device.h;
    for (let i = 0; i < 200; i++) {
      setCamera(takeoff(-1), aspect, presentationRig(aspect, i * 0.2));
      if (inSight()) return `${device.label}, au titre`;
    }
    for (let k = 0; k < 10; k++)
      for (let i = 0; i <= 25; i++) {
        const u = (i / 25) * GO.camera.duration;
        setCamera(takeoff(u), aspect, presentationRig(aspect, k * 4), raceRig(aspect), ease(GO.camera.ease, u / GO.camera.duration));
        if (inSight()) return `${device.label}, au départ`;
      }
  }
  return null;
}

/** The check's report for the panel: hidden or not, and by how much it could move and stay hidden. */
function hangarReport() {
  const seen = hangarSeen();
  if (seen) return `Attention : le hangar se voit depuis le titre (${seen}).`;
  const margin = (axis, sign) => {
    let d = 0;
    while (d < 300 && !hangarSeen(axis === "x" ? [sign * (d + 10), 0, 0] : [0, 0, sign * (d + 10)])) d += 10;
    return d;
  };
  return `Placement : ${HANGAR.side} m à gauche de l'axe de la piste, ${HANGAR.back} m derrière l'avion du titre ` +
    `(${HANGAR.back - RUNWAY.start + RUNWAY.from} m derrière le bout de la piste), porte tournée vers la piste. ` +
    `Hors champ depuis le titre sur les ${Object.keys(DEVICES).length} écrans, sur toute l'oscillation et le glissement ` +
    `du départ (boîte entière, tour comprise, sans compter le brouillard). Il le resterait ${margin("x", -1)} m plus près ` +
    `de l'axe, ou ${margin("z", -1)} m plus loin derrière.`;
}

/** Puts the camera on a rig around the plane at `at`, or between two (`blend` from 0, a, to 1, b). */
function setCamera(at, aspect, a, b = a, blend = 0) {
  const mix = (x, y) => x + (y - x) * blend;
  const angle = mix(a.angle, b.angle), distance = mix(a.distance, b.distance);
  camera.fov = mix(a.fov, b.fov);
  camera.aspect = aspect;
  camera.position.set(at.x + distance * Math.sin(angle), at.y + mix(a.up, b.up), at.z + distance * Math.cos(angle));
  // The aim leaves the plane late (blend⁴): the plane stays in sight while the camera turns. Its tilt goes
  // from one rig's to the other's at an even pace (C13 T4: aiming at the plane from the rising eye looked
  // down far steeper than either, a plunging view).
  const aim = (x, y) => x + (y - x) * blend ** 4;
  const eye = (r) => [r.distance * Math.sin(r.angle), r.up, r.distance * Math.cos(r.angle)];
  const tiltOf = (r) => { const e = eye(r), d = r.look.map((v, i) => v - e[i]); return Math.atan2(d[1], Math.hypot(d[0], d[2])); };
  const toward = [0, 1, 2].map((i) => aim(a.look[i], b.look[i]) - (camera.position.getComponent(i) - [at.x, at.y, at.z][i]));
  const turn = Math.atan2(toward[0], toward[2]), tilt = mix(tiltOf(a), tiltOf(b));
  camera.lookAt(camera.position.x + Math.cos(tilt) * Math.sin(turn), camera.position.y + Math.sin(tilt), camera.position.z + Math.cos(tilt) * Math.cos(turn));
  // `rise`: the picture moved down by this share of its height, the plane up (the shop, C15).
  const shift = mix(a.shift, b.shift), rise = mix(a.rise ?? 0, b.rise ?? 0);
  if (shift || rise) camera.setViewOffset(1000 * aspect, 1000, -shift * 1000 * aspect, rise * 1000, 1000 * aspect, 1000);
  else camera.clearViewOffset();
  camera.updateProjectionMatrix();
}

/**
 * The camera `glide.share` (0 to 1, eased) of the way from another camera
 * (`glide.rig` around `glide.pose`) to the view's own (the game's
 * glide_camera, C15): the eye on a line risen HANGAR_GLIDE.arc at its middle,
 * the aim gliding from one line of sight to the other, the lens mixed.
 */
function setGlide(aspect, view) {
  const g = view.glide, other = g.rig(aspect), [a, b = a, blend = 0] = view.rig(aspect);
  const end = (pose, ...rig) => {
    setCamera(pose, aspect, ...rig);
    const eye = camera.position.clone(), d = eye.distanceTo(new THREE.Vector3(pose.x, pose.y, pose.z));
    return { eye, aim: eye.clone().addScaledVector(camera.getWorldDirection(new THREE.Vector3()), d), fov: camera.fov };
  };
  const from = end(g.pose, other), to = end(view.pose, a, b, blend), s = g.share;
  if (s >= 1) return; // the view's own, as set
  camera.position.copy(from.eye).lerp(to.eye, s);
  camera.position.y += HANGAR_GLIDE.arc * Math.sin(Math.PI * s);
  camera.fov = from.fov + (to.fov - from.fov) * s;
  camera.lookAt(from.aim.lerp(to.aim, s));
  const shift = (other.shift ?? 0) + ((a.shift ?? 0) - (other.shift ?? 0)) * s;
  const rise = (other.rise ?? 0) + ((a.rise ?? 0) - (other.rise ?? 0)) * s;
  if (shift || rise) camera.setViewOffset(1000 * aspect, 1000, -shift * 1000 * aspect, rise * 1000, 1000 * aspect, 1000);
  else camera.clearViewOffset();
  camera.updateProjectionMatrix();
}

/* ------------------------------------------------------------------ the screens' flow (C13) */

const SCREENS = {
  hud: "HUD (C12)", title: "Titre", flight: "Vol (C47)", go: "Départ « go »", pause: "Pause",
  countdown: "Reprise : 3-2-1", over: "Fin de partie", news: "Nouveautés", credits: "Crédits",
  settings: "Réglages (C32)", shop: "Hangar (C43)", missions: "Missions (C31)", banner: "Mission en vol (C31)",
};
/** The screen each one comes from when picked in the panel (the transition shown). */
const DEFAULT_FROM = { go: "title", countdown: "pause", credits: "settings", shop: "title", missions: "title" };
const VERSION = "0.16.0"; // an example: the game's comes from the last git tag (cmake/Version.cmake)
const NOTES = {
  hud: "Le HUD de C12. Son bouton pause ouvre le menu pause de C13 ; « Pause simple (C12) » montre l'ancienne pause.",
  title: "Toucher n'importe où hors des boutons lance la partie (Espace ou Entrée aussi). Le bouton rond de la barre du " +
    "haut (roue dentée) ouvre les réglages (C17 T6). Barre du haut (C14) : le record (coupe) et les pièces gardés sur " +
    "l'appareil, 0 avant toute partie (cas « Progression » ci-dessous) ; pas de « + » (C15, décision 6). « Skins » " +
    "(avion) ouvre les appareils et « Améliorations » (flèche) ouvre directement les bonus. " +
    "La coupe montre seulement la place du classement. " +
    "« Missions » (vert, drapeau, C31) ouvre l'écran des missions, « ×N » sur son coin. L'avion attend au début de la piste (runway.cimes : 180 × 60 m sur sa tour, 100 m sous le plancher de vol, " +
    "sans décor autour). Caméra de présentation de trois quarts avant, qui oscille lentement ; en paysage, l'avion à droite " +
    "du menu.",
  flight: "Pendant huit secondes de vol ordinaire, un toucher active le bonus immédiatement. " +
    "Les durées suivent les améliorations du Hangar. Un achat exclut ce vol du classement public. Le record personnel reste possible.",
  go: "Le doigt touche (0,12 s, « Touchez pour jouer » grossit) puis se lève : tout part en 0,18 s (cubic-in, jeté hors " +
    "de l'écran) ; l'avion part à 135 m/s, pousse jusqu'à 330 m/s en 0,35 s puis freine jusqu'à 150 m/s à la fin, " +
    "lève le nez sur la piste, quitte le sol à 0,15 s (après ~27 m), monte de 110 m en 1,05 s (Bézier : franc, puis " +
    "un haut arrondi), le nez suivant la pente de sa trajectoire et revenant à plat en douceur : 1,2 s en tout. La caméra " +
    "passe de la présentation à la course en 0,5 s dès le lever du doigt (sine-in-out, en tournant autour de l'avion), puis suit la montée " +
    "avec 0,05 s de retard et s'élargit avec la vitesse, un peu au-dessus : l'avion monte dans l'image. Le HUD tombe du haut au décollage (0,25 s, " +
    "back-out). Après « Rejouer » (pause, fin de partie), on repart de la piste sans le titre, le monde suivant " +
    "apparaît sous le voile.",
  pause: "Voile, titre « Pause », rangée de boutons carrés (« Reprendre » en grand) au-dessus de l'avion, qui reste " +
    "visible ; arrivée en 0,3 s (back-out). Espace ou Entrée = « Reprendre » ; Échap ou P aussi. Avec les missions " +
    "(C31, décision 15, maquette à valider) : le titre sous les pilules du HUD, la rangée, puis un panneau compact : " +
    "« Série N », « ★ ×N », les trois missions (une ligne chacune, la partie en cours comptée dans leurs barres) et, " +
    "si la partie est le défi du jour, son objectif et sa barre (cas « Défi du jour réussi »). En portrait le panneau " +
    "cache l'avion ; en paysage il est à droite sous le HUD, le titre et la rangée à gauche. Cas : " +
    "?missions=start|mid|finished|challenge|capped.",
  countdown: "« Reprendre » tenu puis relâché : le menu part (0,18 s, le voile reste), puis 3, 2, 1, « Go ! » (0,375 s " +
    "chacun, 1,5 s en tout ; chaque chiffre frappe : il arrive de ×2,2 en 0,16 s avec un petit rebond, back-out, et " +
    "s'efface en 0,1 s) ; le voile se lève pendant le décompte ; la partie repart au « Go ! ».",
  over: "Après l'animation du crash (C18) : le HUD s'efface, le titre et la carte arrivent, le score et les pièces défilent " +
    "depuis 0 (0,9 s, cubic-out) puis le score pulse. Sous le score (C14) : record battu, le ruban « Nouveau record ! » " +
    "frappe quand le score s'arrête (de ×2 en 0,2 s, back-out, avec la pulsation) ; sinon « Record : … » en petit, dès " +
    "l'arrivée de la carte ; première partie : voir les cas « Progression ». « Menu » compte la partie : le titre montre " +
    "alors le nouveau record et les pièces. En paysage, la carte et les boutons côte à côte au-dessus de " +
    "l'avion. Espace ou Entrée = « Rejouer ».",
  news: "« Nouveautés » (rangée du bas du titre) : CHANGELOG.md tel quel, lu comme le jeu le lit — versions en titres, " +
    "date dessous, « À venir » en bleu clair, puces jaunes, texte replié à la largeur du panneau, sans contour (lot de 1024 " +
    "quads). La liste défile seule ici, puis à la molette ou au doigt, s'effaçant sur ses bords. Version d'exemple 0.16.0 " +
    "(le jeu prend le dernier tag git). Échap, Espace ou Entrée = « Retour ».",
  settings: "Réglages (C32 T1, d'après C17 T6), ouverts par le bouton rond du titre (roue dentée) : un panneau à trois " +
    "lignes, libellés à gauche, réglages alignés à droite. « Musique » et « Effets » : un curseur à 6 crans (0 = coupé, " +
    "5 = le volume d'aujourd'hui) dans la piste de l'ancien interrupteur : bleu nuit, éclairée en vert de son bout gauche " +
    "jusqu'au bouton (5 = l'interrupteur allumé, 0 = l'interrupteur éteint, sans aucun vert) ; toucher la piste ou y " +
    "glisser le doigt choisit le cran le plus proche (le bouton grossit sous le doigt, puis glisse au cran en 0,16 s). " +
    "« Graphismes » : le sélecteur « ‹ Auto › » (Auto, Haut, Moyen, Bas) dans la même piste, une flèche blanche à chaque " +
    "bout ; toucher la ligne ou la flèche de droite avance, celle de gauche recule. Sous le panneau, « Crédits » (leur " +
    "propre écran, choix 15 b de C32, sur tous les écrans) et « Retour ». En paysage, la colonne à gauche, l'avion à " +
    "droite, lignes plus serrées. Adresse : ?screen=settings&music=3&effects=0&quality=medium&held=music. " +
    "Échap, Espace ou Entrée = « Retour ».",
  shop: "Bonus (C43) — Tab pour changer d’onglet, haut et bas pour choisir, Entrée pour améliorer, Échap pour annuler. " +
    "Essai direct avec ?screen=shop&tab=bonus&shop=rich. " +
    "La boutique dans son hangar (C15 T2b, décision 11) : « Hangar » du titre fait glisser la caméra (1,2 s, en arc) vers le hangar, qui " +
    "attend sur son propre sommet à la hauteur de la piste, derrière elle et sur le côté (invisible depuis le titre : voir " +
    "le contrôle sous « Hangar (C15 T2b) ») ; l'avion y est garé la queue dedans, nez dehors, porte ouverte, et porte la livrée regardée ; " +
    "« Retour » glisse de même vers le titre. Hangar (voûte ou sheds), cadrage et mouvement de caméra à choisir ; " +
    "« Titre ↔ Hangar » ou « Alterner » pour juger le glissement ; « Vue de dessus » montre le placement et le champ de " +
    "la caméra du titre. Cadrage « T2 » : l'ancienne boutique sur la piste, pour comparer. " +
    "Maquette de T2 : en haut à droite le solde ; " +
    "en portrait l'avion entre le titre et le nom de la livrée, en paysage à droite avec son nom dessous. Les cartes " +
    "défilent au doigt (glisser), à la molette ou aux flèches ; toucher une carte la regarde, et une livrée possédée est " +
    "portée aussitôt (décision 9). En bas : « Retour » et le prix (vert) ; trop cher, il est grisé et « Il manque N » " +
    "le surmonte. Toucher le prix : « Acheter ? » sous un voile, « Annuler » ou le prix pour confirmer (décision 8) ; " +
    "achetée, la livrée est portée. « Chargement simulé » : une livrée pas encore chargée montre « Chargement… » et " +
    "l'avion garde la précédente ; une livrée qui n'a pas pu être lue montre « Indisponible » (&unavailable), " +
    "l'avion garde la précédente et elle reste en vente. « Appareils (C33) » : l'appareil en carrousel (C33 T5) : son nom en haut de sa place, son prix et un cadenas tant qu'il n'est pas acheté, un point par appareil, une flèche de chaque côté ; « Hangar » est petit, dans la barre du haut. Un appareil pas acheté : ses cartes verrouillées (« Avec l'appareil » sur la première), le bouton nomme l'appareil (dans le jeu chacun montre ses propres livrées ; ici celles de l'avion de ligne). " +
    "Flèches = cartes, Entrée = acheter ou confirmer, Échap = annuler ou « Retour ». " +
    "Adresse : ?screen=shop&shop=start|some|rich&livery=obsidia&confirm&loading&unavailable&devices=0|1&craft=2&hangar=a|b" +
    "&shot=right|left|high|orbit&sway=fixed|sway|turn&view=top.",
  missions: "Missions (C31 T3, maquette à valider) : « Missions » du titre (à gauche de « Hangar », avec « ×N » sur son coin) ouvre " +
    "l'écran. En haut, « Série N » et le multiplicateur « ★ ×N » ; les trois missions, chacune avec son étoile (allumée " +
    "quand elle est faite), son texte, sa barre et « 45 / 70 » (ou « Fait ! ») ; dessous, ce que donne la série (« Les " +
    "trois finies : ×5 », ou des pièces au plafond ×30). Puis le défi du jour : le jour, l'objectif (tiré comme dans le " +
    "jeu, ?day=2026-12-25 pour un autre jour), 250 pièces, « Une fois par jour » ou « Réussi ! Revenez demain ». En bas, " +
    "« Retour » et « Jouer le défi » (lance le monde du jour). En paysage : les missions à gauche, le défi et les boutons à " +
    "droite. Cas : ?missions=start|mid|finished|challenge|capped. Échap = « Retour », Espace ou Entrée = « Jouer le défi ».",
  banner: "Mission accomplie en vol (C31, décision 7) : un bandeau discret en haut, sous les pilules du HUD en portrait, " +
    "après le bouton pause en paysage ; il descend (0,3 s, back-out), reste 2 s, remonte (0,18 s) ; le jeu continue. Deux missions " +
    "au même pas : l'une après l'autre. L'écran de fin les rappelle (« Fin de partie » : sous la carte en portrait, sous " +
    "les boutons en paysage), avec « Série terminée : ×5 ! » sur un ruban vert qui frappe après le score (cas « Série 4 " +
    "finie → ×5 »), « Défi du jour réussi : +250 » (cas « Défi du jour réussi »).",
  credits: "Les crédits, ouverts par « Crédits » des réglages (C32, choix 15 b) ; « Retour » revient aux réglages. Les " +
    "réglages partent, les crédits arrivent ; en paysage, à gauche, l'avion à droite. La liste défile si elle ne tient " +
    "pas (seule, puis à la molette ou au doigt), s'effaçant sur ses bords. Version d'exemple 0.16.0 (CMake la donnera). " +
    "Échap, Espace ou Entrée = « Retour ».",
};
/** C37: what the celebrations show (maquette T1, réglages dans CELEBRATION_STYLE de menus.js). */
const CELEBRATION_NOTE = "Célébrations (C37, maquette à valider) : en fin de partie, l'une après l'autre en 3 s au plus — " +
  "le score compte de 0, vite puis de plus en plus lentement (un « tic » qui monte), gonfle à l'arrivée, un reflet le " +
  "balaie, quelques étincelles ; les pièces de la partie volent vers le solde en haut à droite, qui compte ; record " +
  "battu : le score passe au doré, le ruban frappe, la carte tremble ; les étoiles des missions s'allument une à une ; " +
  "le « +250 » du défi saute puis vole vers le solde ; la série finie : le ruban vert frappe, son « ×5 » vole jusqu'à " +
  "la pastille « ★ ×4 » du score, qui gonfle et passe à « ×5 ». Toucher l'écran hors des boutons : tout se pose d'un " +
  "coup. En vol : l'étoile du bandeau (ou la pièce du défi) arrive avec un rebond ; record dépassé : le score du HUD " +
  "gonfle et reste doré, « Record ! » sous les pièces 1,2 s. Titre, au retour d'une partie qui a fini une série : la " +
  "pastille « ×N » de « Missions » saute et change de chiffre. « Rejouer la célébration » la relance ; ?at= fige un instant.";
const clock = () => performance.now() / 1000;
// The settings' controls in motion (C32 T1): a slider's knob slides from
// `from` (a level, between two after a drag) to its level since `at`; a
// finger on it (`dragged`) holds it where the finger is; the quality's
// value slides in since `at`, the previous one out.
const slid = { music: { from: 0, at: -Infinity }, effects: { from: 0, at: -Infinity } };
const dragged = { id: null, level: 0, moved: false };
const changed = { quality: { previous: undefined, at: -Infinity, dir: 1 } };
const SLIDE = MENU_STYLE.settings.track.slide;
/** A slider's knob at `now` (0 to 5, between two while it slides or is dragged). */
function level(id, now) {
  if (dragged.id === id && dragged.moved) return dragged.level;
  const u = ease(SLIDE.ease, Math.min(1, (now - slid[id].at) / SLIDE.duration));
  return slid[id].from + (state[id] - slid[id].from) * u;
}
/** A slider set to `value`, its knob sliding from where it is. */
function setLevel(id, value, now = clock()) {
  slid[id] = { from: level(id, now), at: now };
  state[id] = value;
}
/** The quality's value one step forward (1) or back (-1), sliding. */
function stepQuality(dir) {
  changed.quality = { previous: state.quality, at: clock(), dir };
  state.quality = (state.quality + dir + QUALITIES.length) % QUALITIES.length;
}
/** What drawSettings shows at `now`. */
const settingsValues = (now) => ({
  music: level("music", now), effects: level("effects", now),
  quality: { value: state.quality, previous: changed.quality.previous, dir: changed.quality.dir, change: (now - changed.quality.at) / SLIDE.duration },
});
let taken = 0; // coins taken since the screen began (the flight after « Go ! »)

// C47: a gallery flight has its own wallet and clock. The Hangar and the
// profile examples never see its purchases.
let flight = null;
function buyInFlight(id) {
  const t = frozenAt ?? clock() - state.t0;
  const offer = flight.offers.find((o) => id === "offer:" + o.kind);
  if (!offer || t >= flight.until || offer.at !== undefined || flight.balance < offer.price) return;
  offer.at = t;
  flight.balance -= offer.price;
  if (offer.kind === "timesTwo") anim.bump = clock();
}

/** Preview the active gauges, point multiplier and climb without running the game's simulation. */
function flightView(view, t, held, running) {
  const [double, jet] = flight.offers;
  const age = t - (jet.at ?? Infinity);
  const rise = ease("sine-in-out", age / 1.3) - ease("sine-in-out", (age - jet.duration) / 1.1);
  const distance = (time) => GO.speed * (time + 2 * Math.max(0, Math.min(jet.duration, time - (jet.at ?? Infinity))));
  const z = flight.startZ + distance(t);
  view.pose = flying(z);
  view.pose.y += (260 - LANES.groundHeight) * rise;
  const extra = double.at === undefined ? 0 : distance(Math.min(t, double.at + double.duration)) - distance(double.at);
  const multiplier = double.at !== undefined && t < double.at + double.duration ? 2 : 1;
  const score = (z - flight.scoreOrigin + extra) * 0.1;
  const collected = Math.max(0, Math.floor(z / 40) - 1);
  if (collected > taken) anim.coin = clock();
  taken = collected;
  view.hud = { values: { score, multiplier, coins: collected }, look: () => SHOWN };
  if (running) view.draw = (kit) => drawFlightOffers(kit, flight, t, held);
}

/** Starts a screen, coming from another (`from`), `skip` seconds into its timeline. */
function start(screen, from = DEFAULT_FROM[screen] ?? "", skip = 0) {
  if (screen === "flight" && from !== "countdown") {
    const challenge = from === "missions" || (!from && state.missionCase === "challenge");
    const tutorial = state.firstGame && (!from || from === "title");
    // Continue the takeoff at its actual position. A direct preview starts in the coin lane.
    const startZ = from ? takeoff(GO.takeoff).z : 0;
    flight = { balance: from === "over" ? finalBalance() : state.balance,
      offers: flightOffers(shop.levels), until: challenge || tutorial ? 0 : 8,
      startZ, scoreOrigin: from ? RUNWAY.start : 0, firstFrame: true };
  } else if (screen === "pause" && flight && from === "flight") flight.pausedAt = frozenAt ?? clock() - state.t0;
  else if (screen !== "flight" && !(["pause", "countdown"].includes(screen) && flight?.pausedAt !== undefined)) flight = null;
  Object.assign(state, { screen, from, t0: clock() - skip, scroll: 0, scrolled: false, held: null, tapping: false, overSkip: null });
  taken = 0;
  if (screen === "shop") {
    // The camera turns on from where the title's swing is; the card looked at: the livery worn.
    shop.turn = { start: clock(), base: presentationRig(1, clock()).angle };
    Object.assign(shop, { bonus: false, bonusIndex: Math.max(0, shop.levels.findIndex((level) => level < 6)), confirm: shop.confirmAsked ? { at: -10 } : null });
    lookAt(shop.asked ?? indexOf(shop.equipped), true);
    shop.asked = undefined;
  }
  if (screen !== "hud") setPaused(false);
  save();
  for (const b of $("#screens").children) b.classList.toggle("on", b.dataset.value === screen);
  $("#notes").textContent = (state.celebrate ? `${CELEBRATION_NOTE} ` : "") + (NOTES[screen] ?? "");
}

/**
 * What a touch of the mock-ups does — a button released on it, or « play »
 * for a tap anywhere else on the title screen: the flow that C13 T2 writes
 * as a state machine. The buttons of C14, C15, C17 do nothing yet.
 */
function act(id) {
  const s = state.screen;
  if (s === "flight" && id?.startsWith("offer:")) return buyInFlight(id);
  if (s === "title" && id === "play") start("go", "title", GO.idle + GO.press);
  else if (s === "title" && id === "news") start("news", "title");
  else if (s === "title" && id === "settings") start("settings", "title");
  else if (s === "title" && (id === "hangar" || id === "upgrade")) {
    start("shop", "title");
    shop.bonus = id === "upgrade";
  }
  else if (s === "title" && id === "missions") start("missions", "title");
  else if (s === "missions" && id === "back") start("title", "missions");
  else if (s === "missions" && id === "challenge") start("go", "missions", GO.idle + GO.press);
  else if (s === "shop") shopAct(id);
  else if (s === "settings" && id === "credits") start("credits", "settings");
  else if (s === "credits" && id === "back") start("settings", "credits");
  else if ((s === "news" || s === "settings") && id === "back") start("title", s);
  else if (s === "settings" && (id === "quality" || id === "quality-next")) stepQuality(1);
  else if (s === "settings" && id === "quality-prev") stepQuality(-1);
  else if (s === "pause" && id === "resume") start("countdown", "pause", GO.pauseIdle + GO.press);
  else if ((s === "pause" || s === "over") && id === "replay") start("go", s, GO.press);
  else if ((s === "pause" || s === "over") && id === "menu") {
    if (s === "over") countGame();
    start("title", s);
  }
  else if (["hud", "go", "countdown", "flight"].includes(s) && id === "pause") start("pause", s);
}

/* ------------------------------------------------------------------ the celebrations' sounds (C37 T2) */

/**
 * The sounds a screen asks for (`view.cues`: { at, sound, pitch } on its
 * time, or on `view.cueTime`, the end's own once a touch landed it), played
 * as their time passes, at the game's planned volume (SOUNDS' `volume`),
 * once the page has been touched (the browsers' rule). « Sons » of the
 * panel turns them off; a still (?at=) plays nothing.
 */
const cueing = { on: true, context: null, buffers: new Map(), t0: null, skip: null, clock: 0 };
function soundBuffer(id) {
  const sound = SOUNDS.find((s) => s.id === id);
  if (!sound) return null;
  if (!cueing.buffers.has(id)) cueing.buffers.set(id, loadSound(sound).then((r) => ({ sound, buffer: r.buffer })).catch(() => null));
  return cueing.buffers.get(id);
}
function playSound(id, pitch = 1) {
  if (!cueing.on || !cueing.context) return;
  soundBuffer(id)?.then((loaded) => {
    if (!loaded) return;
    const ctx = cueing.context, source = ctx.createBufferSource(), gain = ctx.createGain();
    source.buffer = loaded.buffer;
    source.playbackRate.value = pitch;
    gain.gain.value = loaded.sound.volume;
    source.connect(gain).connect(ctx.destination);
    source.start();
  });
}
/** Plays the cues whose time came since the last image (none on a new start, nor across a touch's leap). */
function playCues(view, now) {
  const time = view.cueTime ?? now - state.t0;
  if (cueing.t0 !== state.t0 || cueing.skip !== state.overSkip || frozenAt !== null) {
    Object.assign(cueing, { t0: state.t0, skip: state.overSkip, clock: time });
    return;
  }
  for (const cue of view.cues ?? []) if (cue.at > cueing.clock && cue.at <= time) playSound(cue.sound, cue.pitch);
  cueing.clock = time;
}
// The first touch of the page opens its sound (and the sounds of the celebrations are read).
window.addEventListener("pointerdown", () => {
  cueing.context ??= new AudioContext();
  if (cueing.context.state === "suspended") cueing.context.resume();
  for (const id of ["sfx.tally", "sfx.coin", "sfx.record", "sfx.mission", "sfx.reward", "sfx.series"]) soundBuffer(id);
}, { capture: true });

/* ------------------------------------------------------------------ the shop (C15 T2) */

/** A shop's case (SHOP_CASES): owned, worn, the balance; the card looked at: the worn one. */
function applyShopCase(key) {
  const c = SHOP_CASES[key];
  Object.assign(shop, { case: key, owned: new Set(c.owned), equipped: c.equipped, confirm: null, loading: null });
  shop.loaded = new Set([c.equipped]);
  shop.levels.fill(1);
  shop.upgraded = -Infinity;
  state.balance = c.balance;
  lookAt(indexOf(c.equipped), true);
}

/** The card `i` looked at (decision 7); an owned livery is worn at once (decision 9). `jump`: no slide. */
function lookAt(i, jump = false) {
  shop.selected = Math.max(0, Math.min(SHOP_ENTRIES.length - 1, i));
  shop.target = shop.selected;
  if (jump) shop.scroll = shop.target;
  const { id } = SHOP_ENTRIES[shop.selected];
  if (shop.owned.has(id)) shop.equipped = id;
  if (!shop.simulate || shop.loaded.has(id)) Object.assign(shop, { shown: id, loading: null });
  else Object.assign(shop, { loading: id, until: clock() + shop.wait });
}

/** What the shop's touches do (decisions 8, 9). */
function shopAct(id) {
  if (!shop.confirm && (id === "tab-bonus" || id === "tab-craft")) {
    shop.bonus = id === "tab-bonus";
    return;
  }
  if (shop.bonus && (id !== "back" || shop.confirm)) {
    const i = shop.bonusIndex, price = UPGRADE_PRICES[shop.levels[i]];
    if (shop.confirm) {
      if (id === "confirm-yes" && state.balance >= price) {
        state.balance -= price;
        shop.levels[i]++;
        shop.upgraded = clock();
      }
      if (id === "confirm-yes" || id === "confirm-no") shop.confirm = null;
    } else if (id.startsWith("bonus:")) {
      shop.bonusIndex = Number(id.slice(6));
      shop.upgraded = -Infinity;
    } else if (id === "buy" && state.balance >= price) shop.confirm = { at: clock() };
    return;
  }
  const entry = SHOP_ENTRIES[shop.selected];
  const locked = shop.devices && !shop.crafts.has(shop.device);
  const price = locked ? CRAFT[shop.device].price : entry.price;
  if (shop.confirm) {
    if (id === "confirm-yes" && locked) {
      state.balance -= price;
      shop.crafts.add(shop.device); // the craft first, with its first livery
    } else if (id === "confirm-yes") {
      state.balance -= entry.price;
      shop.owned.add(entry.id);
      shop.equipped = entry.id; // bought, worn (a choice to validate)
    }
    if (id === "confirm-yes" || id === "confirm-no") shop.confirm = null;
    return;
  }
  if (id === "back") {
    shop.exit = { angle: shopAngle(clock()), at: lastShop?.plane ?? null };
    start("title", "shop");
  } else if (id.startsWith("card:")) lookAt(Number(id.slice(5)));
  else if (id === "craft-prev" || id === "craft-next") shop.device = Math.max(0, Math.min(CRAFT.length - 1, shop.device + (id === "craft-next" ? 1 : -1)));
  else if (id === "buy" && (locked || !shop.owned.has(entry.id)) && state.balance >= price) shop.confirm = { at: clock() };
}

/** The livery the plane wears now: in the shop the one looked at, once loaded (else the one before); elsewhere the one worn. */
function shownLivery(now) {
  if (shop.loading && now >= shop.until && !shop.forceLoading) {
    shop.loaded.add(shop.loading);
    Object.assign(shop, { shown: shop.loading, loading: null });
  }
  return state.screen === "shop" ? shop.shown : shop.equipped;
}

/** What drawShop shows at `now`. */
const shopFrame = (now, kit) => ({
  entries: SHOP_ENTRIES, owned: shop.owned, equipped: shop.equipped, selected: shop.selected, balance: state.balance,
  scroll: shop.scroll, now,
  bonus: shop.bonus, bonusIndex: shop.bonusIndex, levels: shop.levels, upgraded: shop.upgraded, plane: lastShop?.plane,
  crafts: shop.devices ? CRAFT.map((craft, i) => ({ ...craft, owned: shop.crafts.has(i) })) : null, craft: shop.device,
  loading: !shop.unavailable && (shop.forceLoading || shop.loading !== null),
  unavailable: shop.unavailable,
  confirm: shop.confirm ? presence(now, shop.confirm.at, Infinity, { slide: MENU_STYLE.transition.slide * kit.scale }) : null,
});
let lastShop = null; // the shop's last layout: the strip (for a drag), where the plane sits

/** The end of the game's numbers, from the panel's values: the distance from the score at its multiplier; the record's outcome (progress::Outcome). */
const overValues = () => {
  const score = Math.round(state.score);
  return {
    score, distance: state.score / (0.1 * Math.max(1, state.multiplier)), coins: state.coins,
    previousBest: state.best, newBest: score > state.best && score > 0, firstGame: state.firstGame, firstAs: state.firstAs,
    missions: missionsOver(state.missionCase), // C31
    // C37: the balance before the game, the moment shown alone, the touch that landed everything.
    balance: state.balance, only: state.screen === "over" ? CELEBRATIONS[state.celebrate]?.only ?? null : null, skip: state.overSkip,
  };
};

/** A progression's case (RECORDS) into the state and the panel's values. */
function applyRecord(key) {
  const { score, coins, best, balance, firstGame = false, firstAs = "premier" } = RECORDS[key];
  Object.assign(state, { record: key, score, coins, best, balance, firstGame, firstAs });
  for (const id of ["score", "coins"]) if ($(`#${id}`)) $(`#${id}`).value = state[id];
}

// Use the full balance shown once the end-of-game celebrations have landed.
function finalBalance() {
  const m = missionsOver(state.missionCase);
  return state.balance + state.coins + (m?.challenge ?? 0) + (m?.coins ?? 0);
}

/** The game at the end counted, as progress::record does: the record kept if beaten, the coins added. */
function countGame() {
  const o = overValues();
  if (o.newBest) state.best = o.score;
  Object.assign(state, { balance: finalBalance(), firstGame: false });
}

/**
 * The current screen at `now`: the plane's pose, the camera's rigs (one,
 * or two and a blend), the HUD (values, presence at a scale) or none, the
 * menus' drawing (kit → touchable buttons), and when its timeline ends.
 */
function compose(now) {
  const t = now - state.t0, s = state.screen, from = state.from;
  const leave = MENU_STYLE.transition.leave.duration;
  const held = heldAt ?? (state.held && (state.heldOver || state.held === dragged.id) ? state.held : null);
  // Presences in points of this screen: `slide` in reference points; a leave without `fade` is thrown off.
  const look = (kit, enter, leaveAt, side = 1, slide = MENU_STYLE.transition.slide, fade = true) =>
    presence(t, enter, leaveAt, { side, slide: slide * kit.scale, fade });
  const leaving = (kit, at, side = 1, slide, fade) => look(kit, -10, at, side, slide, fade);
  const entering = (kit, at, side = 1, slide) => look(kit, at, Infinity, side, slide);
  // The HUD drops in from above (MENU_STYLE.transition.hud).
  const hudFrom = (at) => (scale) => {
    const H = MENU_STYLE.transition.hud, u = (t - at) / H.duration;
    return u < 0 ? { alpha: 0, dy: 0 } : { alpha: Math.min(1, u * 3), dy: -(1 - ease(H.ease, u)) * 70 * scale };
  };
  const titleOptions = (tap = 1) => ({
    values: { best: state.best, coins: state.balance, multiplier: BOOK ? multiplierOf(MISSION_CASES[state.missionCase].series) : 0 },
    now, ribbon: RIBBON, tap,
  });
  const view = {
    pose: flying(0),
    rig: (aspect) => [raceRig(aspect)],
    hud: { values: state, look: () => SHOWN },
    draw: () => [],
    end: Infinity,
  };
  // A menu leaving as the screen begins (the transition from `from`).
  const previous = (kit) => {
    if (from === "pause") drawPause(kit, leaving(kit, 0), null, undefined, pauseMissions(state.missionCase));
    else if (from === "over") drawOver(kit, 99, overValues(), leaving(kit, 0));
    else if (from === "credits") drawCredits(kit, CREDITS(VERSION), 0, leaving(kit, 0));
    else if (from === "news") drawNews(kit, VERSION, NEWS, 0, leaving(kit, 0));
    else if (from === "settings") drawSettings(kit, settingsValues(now), leaving(kit, 0));
    else if (from === "missions") drawMissions(kit, missionsFrame(state.missionCase), leaving(kit, 0));
    // From the shop: its menu leaves as the camera starts gliding back.
    else if (from === "shop") drawShop(kit, shopFrame(now, kit), leaving(kit, 0));
  };

  view.livery = shownLivery(now);
  if (s === "title" || s === "credits" || s === "news" || s === "settings" || s === "missions") {
    view.pose = takeoff(-1);
    view.rig = (aspect) => [presentationRig(aspect, now)];
    // Back from the shop: the camera glides from its turn to the title's swing.
    if (s === "title" && from === "shop" && shop.exit && scene3.shot === "orbit")
      view.rig = (aspect) => [{ ...presentationRig(aspect, now), angle: shop.exit.angle, rise: shop.exit.at ? 0.5 - shop.exit.at : 0 },
        presentationRig(aspect, now), ease("sine-in-out", t / 0.6)];
    // Back from the hangar: the camera glides back to the title's, which arrives near the end.
    const fromHangar = s === "title" && from === "shop" && scene3.shot !== "orbit";
    if (fromHangar)
      view.glide = { pose: hangarPose(), rig: (aspect) => hangarRig(aspect, now, lastShop?.plane),
        share: ease(HANGAR_GLIDE.ease, Math.min(1, t / HANGAR_GLIDE.duration)) };
    view.hud = null;
    // C37: back from a game that ended a series, the « ×N » of « Missions » jumps to its new number.
    const g = MISSION_CASES[state.missionCase].game;
    const badgeChange = s === "title" && from === "over" && BOOK && g.seriesDone && g.series < BOOK.multiplier_cap
      ? { from: multiplierOf(g.series), since: t } : null;
    if (badgeChange) view.cues = [{ at: CELEBRATION_STYLE.title.delay, sound: "sfx.mission", pitch: 1 }];
    if (s === "title")
      view.draw = (kit) => {
        previous(kit);
        const late = fromHangar ? HANGAR_GLIDE.title * HANGAR_GLIDE.duration : 0;
        const looks = { bar: entering(kit, late, -1), logo: entering(kit, late + 0.05, -1, 80), tap: entering(kit, late + 0.15), row: entering(kit, late + 0.1, 1, 80) };
        return drawTitle(kit, looks, held, { ...titleOptions(state.tapping ? 1.12 : 1), badgeChange });
      };
    else
      view.draw = (kit) => {
        // From the title, it leaves; between the settings and the credits, the other screen does.
        if (from === "settings" || from === "credits") previous(kit);
        else drawTitle(kit, { bar: leaving(kit, 0, -1), logo: leaving(kit, 0, -1), tap: leaving(kit, 0), row: leaving(kit, 0) }, null, titleOptions());
        if (!state.scrolled) state.scroll = Math.max(0, (t - 1.5) * 22); // slowly, until the end
        if (s === "missions") return drawMissions(kit, missionsFrame(state.missionCase), entering(kit, 0.1), held);
        const credits = s === "news"
          ? drawNews(kit, VERSION, NEWS, state.scroll, entering(kit, 0.1), held)
          : s === "settings"
            ? drawSettings(kit, settingsValues(now), entering(kit, 0.1), held)
            : drawCredits(kit, CREDITS(VERSION), state.scroll, entering(kit, 0.1), held);
        state.scroll = Math.min(credits.range, Math.max(0, state.scroll));
        return credits.buttons;
      };
  } else if (s === "shop" && scene3.shot === "orbit") {
    // T2's shop, kept to compare: on the runway, the camera turning all round the plane.
    view.pose = takeoff(-1);
    view.hud = null;
    // The plane rises to its place as the shop arrives.
    view.rig = (aspect) => [shopRig(aspect, now, lastShop?.plane, ease("sine-in-out", Math.min(1, t / 0.5)))];
    view.draw = (kit) => {
      drawTitle(kit, { bar: leaving(kit, 0, -1), logo: leaving(kit, 0, -1), tap: leaving(kit, 0), row: leaving(kit, 0) }, null, titleOptions());
      lastShop = drawShop(kit, shopFrame(now, kit), entering(kit, 0.1), held);
      return lastShop.buttons;
    };
  } else if (s === "shop") {
    // The hangar (T2b, decision 11 as the user changed it on 2026-12-16): the camera glides there from the
    // title's, the plane already in its door, tail in; the title's menu leaves at once, the shop's arrives
    // near the end.
    view.pose = hangarPose();
    view.hud = null;
    view.rig = (aspect) => [hangarRig(aspect, now, lastShop?.plane)];
    if (from === "title")
      view.glide = { pose: takeoff(-1), rig: (aspect) => presentationRig(aspect, now),
        share: ease(HANGAR_GLIDE.ease, Math.min(1, t / HANGAR_GLIDE.duration)) };
    view.draw = (kit) => {
      if (from === "title")
        drawTitle(kit, { bar: leaving(kit, 0, -1), logo: leaving(kit, 0, -1), tap: leaving(kit, 0), row: leaving(kit, 0) }, null, titleOptions());
      lastShop = drawShop(kit, shopFrame(now, kit), entering(kit, from === "title" ? HANGAR_GLIDE.shop * HANGAR_GLIDE.duration : 0), held);
      return lastShop.buttons;
    };
  } else if (s === "go") {
    // From the title: the finger's tap, the release; after « Rejouer »: the menu leaves first.
    // From the title or the missions' « Jouer le défi » (C31): the menu thrown off as the finger lifts.
    const menu = from === "title" || from === "missions";
    const release = menu ? GO.idle + GO.press : GO.press + leave;
    const u = t - release;
    view.pose = takeoff(u);
    // The race camera's height: half-way between the plane's (a little late) and the flight's, so
    // the plane rolls low on the screen and climbs into its place.
    // Never under the plane (C13 T4: on a wide screen the lag put it there, and the plane sank into place).
    const late = takeoff(u - GO.camera.lag).y;
    const lag = (aspect) => Math.min(0, view.pose.y - (late + GO.camera.hold[aspect < 1 ? 0 : 1] * (LANES.groundHeight - late)));
    // The field of view widens with the speed peak, as in flight (speed_fov).
    const widen = Math.min(1, Math.max(0, ((view.pose.speed - 1) * GO.speed) / (GO.topSpeed - GO.speed)));
    const race = (aspect) => {
      const rig = raceRig(aspect, lag(aspect));
      return { ...rig, fov: rig.fov + GO.camera.fov * widen };
    };
    view.rig = menu
      ? (aspect) => [presentationRig(aspect, now), race(aspect), ease(GO.camera.ease, u / GO.camera.duration)]
      : (aspect) => [race(aspect)];
    const score = Math.max(0, view.pose.z - RUNWAY.start) * 0.1;
    view.hud = { values: { score, multiplier: 1, coins: 0 }, look: hudFrom(release + GO.hud) };
    view.draw = (kit) => {
      if (from === "title") {
        // Thrown off the screen, speeding up: no soft fade.
        const out = { bar: leaving(kit, release, -1, 140, false), logo: leaving(kit, release, -1, 520, false),
          tap: leaving(kit, release, 1, 420, false), row: leaving(kit, release, 1, 260, false) };
        drawTitle(kit, out, null, titleOptions(t >= GO.idle && t < release ? 1.12 : 1));
      } else if (from === "missions") {
        drawMissions(kit, missionsFrame(state.missionCase), leaving(kit, release, 1, 420, false), t >= GO.idle && t < release ? "challenge" : null);
      } else if (from === "pause") drawPause(kit, leaving(kit, GO.press), t < GO.press ? "replay" : null, undefined, pauseMissions(state.missionCase));
      else drawOver(kit, 99, overValues(), leaving(kit, GO.press), t < GO.press ? "replay" : null);
      return [];
    };
    view.end = release + GO.takeoff;
  } else if (s === "flight") {
    flightView(view, Math.max(0, t), held, true);
  } else if (s === "banner") {
    // C31: in flight, a mission done at 0.8 s, then a second one at the same step: shown one after the other.
    // C37: or the daily challenge's goal reached (?celebrate=challenge), or the record passed at 1 s (record-flight).
    view.pose = flying(GO.speed * t);
    const F = CELEBRATION_STYLE.flight, rate = 0.1 * state.multiplier * GO.speed;
    const recordFlight = state.celebrate === "record-flight", challenge = state.celebrate === "challenge";
    const passed = recordFlight && state.best > 0 ? 1.0 : null; // when the score passes the record (s)
    const score = recordFlight ? Math.max(0, state.best - rate * passed) + rate * t : state.score + rate * t;
    view.hud = {
      values: { score, multiplier: state.multiplier, coins: state.coins, recordSince: passed === null ? null : t - passed },
      look: () => SHOWN,
    };
    const g = MISSION_CASES[state.missionCase].game, list = BOOK ? missionsOver(state.missionCase).done : [];
    const texts = recordFlight ? [] : challenge ? (BOOK ? [challengeOf(BOOK, DAY).text] : [])
      : list.length ? list : BOOK ? [describe(seriesOf(g.series, g.sample)[0])] : [];
    const B = MISSIONS_STYLE.banner, each = B.show + MENU_STYLE.transition.leave.duration + 0.15;
    view.cues = texts.map((_, i) => ({ at: 0.8 + i * each + F.star.delay, sound: "sfx.mission", pitch: 1 }));
    if (passed !== null) view.cues.push({ at: passed, sound: "sfx.record", pitch: 1 });
    view.draw = (kit) => {
      texts.forEach((text, i) => drawMissionBanner(kit, text, t - 0.8 - i * each, challenge));
      return [];
    };
    view.end = recordFlight ? passed + 2.5 : 0.8 + texts.length * each + 1.0;
  } else if (s === "pause") {
    if (flight) flightView(view, flight.pausedAt, held, false);
    view.draw = (kit) => drawPause(kit, entering(kit, 0), held, undefined, pauseMissions(state.missionCase));
  } else if (s === "countdown") {
    const release = GO.pauseIdle + GO.press, count = release + leave, go = count + 4 * MENU_STYLE.countdown.step;
    view.pose = flying(t > go ? GO.speed * (t - go) : 0);
    if (flight) flightView(view, flight.pausedAt, held, false);
    else {
      const takenNow = coins.filter((coin) => view.pose.z > 0 && coin.position.z <= view.pose.z).length;
      if (takenNow > taken) anim.coin = now;
      taken = takenNow;
      view.hud = {
        values: { score: state.score + 0.1 * state.multiplier * view.pose.z, multiplier: state.multiplier, coins: state.coins + taken },
        look: () => SHOWN,
      };
    }
    view.draw = (kit) => {
      // The menu leaves under a veil that stays, then the countdown lifts it.
      if (t < count) drawPause(kit, leaving(kit, release), t >= GO.pauseIdle && t < release ? "resume" : null, 1, pauseMissions(state.missionCase));
      drawCountdown(kit, t - count);
      return [];
    };
    view.end = flight ? go : go + GO.flight;
  } else if (s === "over") {
    view.hud = { values: state, look: (scale) => presence(t, -10, 0, { side: -1, slide: 70 * scale }) };
    // C37: the celebrations' sounds, on the end's own time (a touch lands everything, and skips their sounds).
    const values = overValues(), plan = overPlan(values);
    view.cues = plan.cues;
    view.cueTime = plan.time(t, values.skip);
    view.draw = (kit) => drawOver(kit, t, values, entering(kit, 0), held);
  }
  return view;
}

/* ------------------------------------------------------------------ screens */

let fonts = {}; // id → Font
let frames = []; // { font, device, x, y, k, el, batch, hit, buttons }

/** Lays the screens out in the window, as large as they fit. */
function layoutFrames() {
  const ids = [UI_STYLE.font];
  const device = DEVICES[state.device];
  const wide = window.innerWidth >= 900 && !$("#panel").classList.contains("closed");
  const left = wide ? 350 : 10, top = device.phone ? 50 : 40, gapX = 30, gapY = 60;
  const W = window.innerWidth - left - 10, H = window.innerHeight - top - 14;
  let best = null;
  for (let cols = 1; cols <= ids.length; cols++) {
    const rows = Math.ceil(ids.length / cols);
    const k = Math.min((W - gapX * (cols - 1)) / (cols * device.w), (H - gapY * (rows - 1)) / (rows * device.h));
    if (!best || k > best.k) best = { cols, rows, k };
  }
  const { cols, k } = best;
  const used = cols * device.w * k + gapX * (cols - 1);
  $("#frames").replaceChildren();
  frames = ids.map((id, i) => {
    const x = left + (W - used) / 2 + (i % cols) * (device.w * k + gapX);
    const y = top + Math.floor(i / cols) * (device.h * k + gapY);
    const el = document.createElement("div");
    el.className = `device ${device.phone ? "phone" : "screen"}`;
    Object.assign(el.style, { left: `${x}px`, top: `${y}px`, width: `${device.w * k}px`, height: `${device.h * k}px` });
    const label = Object.assign(document.createElement("div"), { className: "label", textContent: FONTS.find((f) => f.id === id).name });
    const s = device.safe;
    const safeBox = Object.assign(document.createElement("div"), { className: "safe" });
    Object.assign(safeBox.style, { left: `${s.left * k}px`, top: `${s.top * k}px`, right: `${s.right * k}px`, bottom: `${s.bottom * k}px` });
    el.append(label, safeBox);
    if (device.phone && (s.top > 30 || s.left > 30)) {
      // The island of a recent phone, in its safe margin.
      const notch = Object.assign(document.createElement("div"), { className: "notch" });
      const [nw, nh] = s.top > 30 ? [124, 36] : [36, 124];
      const nx = s.top > 30 ? (device.w - nw) / 2 : 11, ny = s.top > 30 ? 11 : (device.h - nh) / 2;
      Object.assign(notch.style, { left: `${nx * k}px`, top: `${ny * k}px`, width: `${nw * k}px`, height: `${nh * k}px` });
      el.append(notch);
    }
    const frame = { font: id, device, x, y, k, el, batch: new UiBatch(), hit: null, buttons: [] };
    // Touches as the engine's ui::Buttons take them: a press on a button
    // holds it; released on it, it acts; dragged off and released, nothing.
    const at = (event) => {
      const r = el.getBoundingClientRect(), border = device.phone ? 9 : 0;
      return { x: (event.clientX - r.left - border) / k, y: (event.clientY - r.top - border) / k };
    };
    const inside = (p, b) => p.x >= b.x && p.x <= b.x + b.w && p.y >= b.y && p.y <= b.y + b.h;
    const hit = (p) => frame.buttons.find((b) => inside(p, b) || (b.badge && inside(p, b.badge)));
    // A slider's level under the finger (C32 decision 6): 0 to 5, between two; rounded, the nearest notch.
    const along = (button, p) => {
      const { x0, x1, steps } = button.slider;
      return Math.max(0, Math.min(1, (p.x - x0) / (x1 - x0))) * (steps - 1);
    };
    let press = null; // a swipe starting on a flight offer must not buy it
    let drag = null; // scrolling the credits
    let slide = null; // sliding the shop's cards sideways (C15)
    el.addEventListener("pointerdown", (event) => {
      if (state.screen === "flight" && !event.isPrimary) return;
      if (state.paused && state.screen === "hud") return setPaused(false);
      const p = at(event), button = hit(p);
      el.setPointerCapture(event.pointerId);
      if (button) Object.assign(state, { held: button.id, heldOver: true });
      if (button?.id.startsWith("offer:")) press = p;
      if (button?.slider) {
        // A touch picks the nearest notch at once; a drag then holds the knob under the finger.
        Object.assign(dragged, { id: button.id, button, moved: false, level: along(button, p) });
        setLevel(button.id, Math.round(dragged.level));
      }
      else if (["credits", "news"].includes(state.screen)) drag = { y: p.y, scroll: state.scroll };
      else if (state.screen === "title" && !button) state.tapping = true; // anywhere but on a button: play (on the lift)
      // C37 (decision 3): a touch on the end of the game lands all its celebrations at once.
      else if (state.screen === "over" && state.overSkip === null && frozenAt === null) state.overSkip = clock() - state.t0;
      // On the shop's strip, a finger may slide the cards (C15 decision 7).
      const r = lastShop?.strip;
      if (state.screen === "shop" && !shop.bonus && !shop.confirm && r && p.x >= r.x && p.x <= r.x + r.w && p.y >= r.y && p.y <= r.y + r.h)
        slide = { x: p.x, from: shop.scroll, moved: false };
    });
    el.addEventListener("pointermove", (event) => {
      if (state.screen === "flight" && !event.isPrimary) return;
      const p = at(event);
      if (press && Math.hypot(p.x - press.x, p.y - press.y) > 8) state.held = null;
      if (state.held) state.heldOver = hit(p)?.id === state.held;
      if (dragged.id) {
        Object.assign(dragged, { moved: true, level: along(dragged.button, p) });
        state[dragged.id] = Math.round(dragged.level);
      }
      if (drag) Object.assign(state, { scroll: drag.scroll - (p.y - drag.y), scrolled: true });
      if (slide && !shop.bonus && lastShop.strip && (slide.moved || Math.abs(p.x - slide.x) > 8)) {
        // A slide, not a touch: the card under the finger is not looked at.
        Object.assign(slide, { moved: true });
        state.held = null;
        shop.scroll = shop.target = Math.max(0, Math.min(SHOP_ENTRIES.length - 1, slide.from - (p.x - slide.x) / lastShop.strip.step));
      }
    });
    const up = (event, cancelled) => {
      if (state.screen === "flight" && !event.isPrimary) return;
      const p = at(event);
      if (press && Math.hypot(p.x - press.x, p.y - press.y) > 8) cancelled = true;
      press = null;
      const id = state.held, over = !cancelled && hit(p)?.id === id, tapped = state.tapping && !cancelled;
      Object.assign(state, { held: null, tapping: false });
      drag = null;
      if (slide?.moved) {
        slide = null;
        shop.target = Math.round(shop.scroll); // a card in the middle
        return;
      }
      slide = null;
      if (dragged.id) {
        // Let go: the knob slides from the finger to the nearest notch.
        const id = dragged.id, from = level(id, clock());
        dragged.id = null;
        slid[id] = { from, at: clock() };
        return;
      }
      if (id && over) act(id);
      else if (tapped) act("play");
    };
    el.addEventListener("pointerup", (event) => up(event, false));
    el.addEventListener("pointercancel", (event) => up(event, true));
    el.addEventListener("wheel", (event) => {
      if (state.screen === "shop" && lastShop) {
        event.preventDefault();
        const delta = Math.abs(event.deltaX) > Math.abs(event.deltaY) ? event.deltaX : event.deltaY;
        if (shop.confirm) return;
        if (shop.bonus) return shopAct("bonus:" + Math.max(0, Math.min(4, shop.bonusIndex + Math.sign(delta))));
        if (!lastShop.strip) return;
        shop.target = Math.max(0, Math.min(SHOP_ENTRIES.length - 1, shop.target + delta / k / lastShop.strip.step));
        return;
      }
      if (!["credits", "news"].includes(state.screen)) return;
      event.preventDefault();
      Object.assign(state, { scroll: state.scroll + event.deltaY / k, scrolled: true });
    }, { passive: false });
    $("#frames").append(el);
    return frame;
  });
  document.body.classList.toggle("hide-safe", !state.safe);
}

function setPaused(paused) {
  state.paused = paused;
  $("#pause").classList.toggle("on", paused);
}

/* ------------------------------------------------------------------ panel */

function choices(container, entries, key, onChange, store = state) {
  const el = $(container);
  el.replaceChildren();
  for (const [value, label] of entries) {
    const button = Object.assign(document.createElement("button"), { type: "button", textContent: label });
    button.classList.toggle("on", store[key] === value);
    button.addEventListener("click", () => {
      store[key] = value;
      save();
      for (const b of el.children) b.classList.toggle("on", b === button);
      onChange?.(value);
    });
    el.append(button);
  }
}

function setupPanel() {
  choices("#devices", Object.entries(DEVICES).map(([id, d]) => [id, d.label]), "device", layoutFrames);
  for (const button of document.querySelectorAll("[data-balance]")) {
    button.addEventListener("click", () => {
      state.balance = Number(button.dataset.balance);
      start("flight");
    });
  }
  choices("#ambiances", Object.entries(AMBIANCES), "ambiance", (name) => applyAmbiance(name));
  for (const key of ["score", "multiplier", "coins"]) {
    const input = $(`#${key}`);
    input.value = state[key];
    input.addEventListener("input", () => (state[key] = Math.max(Number(input.min), Math.floor(Number(input.value) || 0))));
  }
  $("#coin").addEventListener("click", () => {
    $("#coins").value = ++state.coins;
    anim.coin = performance.now() / 1000;
  });
  $("#bump").addEventListener("click", () => {
    $("#multiplier").value = state.multiplier = Math.min(99, state.multiplier + 1);
    anim.bump = performance.now() / 1000;
  });
  $("#roll").addEventListener("click", () => $("#roll").classList.toggle("on", (state.roll = !state.roll)));
  $("#pause").addEventListener("click", () => {
    if (state.screen !== "hud") start("hud", "");
    setPaused(!state.paused);
  });
  choices("#screens", Object.entries(SCREENS), "screen", (screen) => {
    state.celebrate = null;
    for (const b of $("#celebrations").children) b.classList.remove("on");
    start(screen);
  });
  for (const b of $("#screens").children) b.dataset.value = Object.keys(SCREENS).find((id) => SCREENS[id] === b.textContent);
  $("#replay").addEventListener("click", () => start(state.screen, state.screen === "flight" ? "" : state.from));
  choices("#records", Object.entries(RECORDS).map(([key, r]) => [key, r.name]), "record", (key) => {
    applyRecord(key);
    start(state.screen, state.from);
  });
  // C37: a celebration alone, with the cases that show it all (« Record battu », « Tout à la fois »).
  const celebrate = (key) => {
    const c = CELEBRATIONS[key];
    applyRecord("beaten");
    state.missionCase = "all";
    for (const b of $("#records").children) b.classList.toggle("on", b.textContent === RECORDS.beaten.name);
    for (const b of $("#missionCases").children) b.classList.toggle("on", b.textContent === MISSION_CASES.all.name);
    start(c.screen, c.from ?? DEFAULT_FROM[c.screen] ?? "");
  };
  choices("#celebrations", Object.entries(CELEBRATIONS).map(([key, c]) => [key, c.name]), "celebrate", celebrate);
  $("#celebrationSounds").checked = cueing.on;
  $("#celebrationSounds").addEventListener("change", (e) => (cueing.on = e.target.checked));
  $("#celebrateAgain").addEventListener("click", () => {
    const c = CELEBRATIONS[state.celebrate];
    start(c?.screen ?? state.screen, c ? c.from ?? DEFAULT_FROM[c.screen] ?? "" : state.from);
  });
  choices("#missionCases", Object.entries(MISSION_CASES).map(([key, c]) => [key, c.name]), "missionCase", () => {
    save();
    start(state.screen, state.from);
  });
  choices("#shops", Object.entries(SHOP_CASES).map(([key, c]) => [key, c.name]), "shopCase", (key) => {
    applyShopCase(key);
    if (state.screen !== "shop") start("shop", "title");
  });
  for (const b of $("#shops").children) b.classList.toggle("on", b.textContent === SHOP_CASES[shop.case].name);
  $("#craft").checked = shop.devices;
  $("#craft").addEventListener("change", (e) => (shop.devices = e.target.checked));
  $("#simulate").checked = shop.simulate;
  $("#simulate").addEventListener("change", (e) => {
    shop.simulate = e.target.checked;
    shop.loaded = new Set([shop.equipped]);
  });
  $("#ask").addEventListener("click", () => {
    if (state.screen !== "shop") start("shop", "title");
    if (shop.bonus) return shopAct("buy");
    const entry = SHOP_ENTRIES[shop.selected];
    if (shop.owned.has(entry.id) || state.balance < entry.price) {
      // A card that can be bought, to show the question.
      const i = SHOP_ENTRIES.findIndex((e) => !shop.owned.has(e.id) && state.balance >= e.price);
      if (i < 0) return;
      lookAt(i);
    }
    shop.confirm = { at: clock() };
  });
  // The hangar (T2b): its variant, the framing, the camera's motion; the cut both ways; the view from above.
  const saveHangar = () => localStorage.setItem(HANGAR_KEY, JSON.stringify({ variant: scene3.variant, shot: scene3.shot, sway: scene3.sway }));
  choices("#hangars", Object.entries(HANGAR.variants).map(([v, name]) => [v, `${v} : ${name}`]), "variant", () => {
    saveHangar();
    $("#hangarInfo").textContent = hangarReport();
  }, scene3);
  choices("#shots", Object.entries(SHOTS).map(([id, shot]) => [id, shot.name]), "shot", () => {
    saveHangar();
    if (state.screen === "shop") start("shop", "title");
  }, scene3);
  choices("#sways", Object.entries(SWAYS).map(([id, sway]) => [id, sway.name]), "sway", saveHangar, scene3);
  $("#cut").addEventListener("click", () => {
    if (state.screen === "shop") act("back");
    else if (state.screen === "title") act("hangar");
    else start("shop", "title");
  });
  $("#alternate").checked = scene3.alternate;
  $("#alternate").addEventListener("change", (e) => {
    scene3.alternate = e.target.checked;
    scene3.flip = clock() + 2.5;
    if (scene3.alternate && !["title", "shop"].includes(state.screen)) start("title");
  });
  $("#top").checked = scene3.top;
  $("#top").addEventListener("change", (e) => (scene3.top = e.target.checked));
  $("#loop").checked = state.loop;
  $("#loop").addEventListener("change", (e) => {
    state.loop = e.target.checked;
    save();
  });
  $("#safe").checked = state.safe;
  $("#safe").addEventListener("change", (e) => {
    state.safe = e.target.checked;
    save();
    layoutFrames();
  });
  $("#slots").checked = state.slots;
  $("#slots").addEventListener("change", (e) => {
    state.slots = e.target.checked;
    save();
  });
  $("#toggle").addEventListener("click", () => {
    const panel = $("#panel");
    panel.classList.toggle("closed");
    $("#toggle").textContent = panel.classList.contains("closed") ? "Réglages" : "Réduire";
    layoutFrames();
  });
  // The keys of C13 (decision 10): Space or Enter the screen's main
  // button, Escape back (or pause in flight), P pause in flight.
  window.addEventListener("keydown", (e) => {
    if (e.target.tagName === "INPUT") return;
    const s = state.screen;
    if (s === "hud" && state.paused) return setPaused(false);
    if (s === "shop") {
      // Arrows: the next card; Enter: buy, or confirm; Escape: cancel, or back.
      if (e.key === "Tab") {
        if (!e.repeat && !shop.confirm) shopAct(shop.bonus ? "tab-craft" : "tab-bonus");
      } else if (shop.bonus && ["ArrowUp", "ArrowDown"].includes(e.key)) {
        if (!shop.confirm) shopAct("bonus:" + Math.max(0, Math.min(4, shop.bonusIndex + (e.key === "ArrowDown" ? 1 : -1))));
      } else if (e.key === "ArrowRight" || e.key === "ArrowLeft") {
        if (!shop.confirm && !shop.bonus) lookAt(shop.selected + (e.key === "ArrowRight" ? 1 : -1));
      } else if (e.key === " " || e.key === "Enter") {
        if (!e.repeat) shopAct(shop.confirm ? "confirm-yes" : "buy");
      }
      else if (e.key === "Escape") shopAct(shop.confirm ? "confirm-no" : "back");
      else return;
      e.preventDefault();
      return;
    }

    const main = { title: "play", pause: "resume", over: "replay", credits: "back", news: "back", settings: "back", missions: "challenge" }[s];
    const inFlight = ["hud", "go", "countdown", "flight", "banner"].includes(s) ? "pause" : undefined;
    if (e.key === " " || e.key === "Enter") {
      e.preventDefault();
      if (main) act(main);
    } else if (e.key === "Escape") act({ credits: "back", news: "back", settings: "back", missions: "back", pause: "resume", over: "menu" }[s] ?? inFlight);
    else if (e.key === "p" || e.key === "P") act(s === "pause" ? "resume" : inFlight);
  });
  window.addEventListener("resize", layoutFrames);
}

/* ------------------------------------------------------------------ frame */

let last = performance.now() / 1000;
function frame() {
  const now = performance.now() / 1000, dt = Math.min(0.1, now - last);
  last = now;
  if (state.roll && !state.paused) {
    // About the game's pace: ~200 m/s × the multiplier, a point a metre.
    state.score += 200 * state.multiplier * dt;
    $("#score").value = Math.floor(state.score);
  }
  // The shop's strip glides to its card (cubic-out-like damping), unless a finger slides it.
  shop.scroll += (shop.target - shop.scroll) * (1 - Math.exp(-dt * 12));
  const W = window.innerWidth, H = window.innerHeight;
  renderer.setSize(W, H, false);
  renderer.setScissorTest(false);
  renderer.setClearColor(0xc9d3db, 1);
  renderer.clear();
  renderer.setScissorTest(true);
  const info = [];
  // The screen's timeline: at its end, again (« En boucle ») or on with the flight.
  if (frozenAt !== null) state.t0 = now - frozenAt;
  else if (now - state.t0 > compose(now).end) {
    if (state.screen === "go") start("flight", state.from);
    else if (state.screen === "countdown" && flight) start("flight", "countdown", flight.pausedAt);
    else if (state.loop) start(state.screen, state.from);
    else start("hud", "");
  }
  // Titre ↔ Hangar every 2.5 s, to judge the glide (T2b).
  if (scene3.alternate && frozenAt === null && now >= scene3.flip && ["title", "shop"].includes(state.screen)) {
    act(state.screen === "shop" ? "back" : "hangar");
    scene3.flip = now + 2.5;
  }
  for (const [variant, object] of Object.entries(hangars)) if (object) object.visible = variant === scene3.variant;
  // Start at the first controlled frame, after loading and the entire takeoff.
  if (state.screen === "flight" && flight.firstFrame && frozenAt === null) {
    state.t0 = now;
    flight.firstFrame = false;
  }
  const view = compose(now);
  playCues(view, now);
  if (plane) {
    wear(view.livery);
    // Gliding between the runway and the hangar, one plane only here (the game draws both): where the
    // camera is nearer.
    const pose = view.glide && view.glide.share < 0.5 ? view.glide.pose : view.pose;
    plane.position.set(pose.x, pose.y - plane.userData.centre, pose.z);
    // The model looks towards +z: nose up is a negative turn about x; then its heading (the hangar's door, T2b).
    plane.rotation.set(-pose.pitch, pose.yaw ?? 0, 0, "YXZ");
  }
  // Recycle the short gallery stretch ahead of the camera for the longer preview.
  if (mast) mast.visible = !flight;
  for (const building of world.children) {
    if (!building.userData.decor) continue;
    const z = building.userData.startZ;
    building.position.z = z + (flight && z > 0 ? 2400 * Math.max(0, Math.ceil((view.pose.z - 300 - z) / 2400)) : 0);
  }
  coins.forEach((coin, i) => {
    const z = 80 + 40 * i;
    coin.position.z = z + (flight ? 40 * coins.length * Math.max(0, Math.floor((view.pose.z - z) / (40 * coins.length)) + 1) : 0);
    coin.position.y = coin.userData.baseY + (flight ? view.pose.y - LANES.groundHeight : 0);
    coin.visible = flight !== null || coin.position.z > view.pose.z;
  });
  for (const f of frames) {
    const w = f.device.w * f.k, h = f.device.h * f.k, y = H - f.y - h;
    renderer.setViewport(f.x, y, w, h);
    renderer.setScissor(f.x, y, w, h);
    const aspect = f.device.w / f.device.h;
    const [a, b = a, blend = 0] = view.rig(aspect);
    setCamera(view.pose, aspect, a, b, blend);
    if (view.glide) setGlide(aspect, view);
    if (scene3.top) renderTop(aspect, now);
    else renderer.render(scene, camera);
    const font = fonts[f.font];
    f.batch.begin(f.device.w, f.device.h, font);
    const kit = makeKit(f.batch, font, f.device);
    f.hit = view.hud ? drawHud(f.batch, font, f.device, now, view.hud.values, view.hud.look(kit.scale)) : { scale: kit.scale, pause: null };
    const buttons = scene3.top ? [] : view.draw(kit) ?? []; // the view from above (T2b): the scene alone
    if (f.hit.pause && ["hud", "go", "countdown", "flight", "banner"].includes(state.screen)) buttons.push({ id: "pause", ...f.hit.pause, alpha: hudAlphaOf(view, kit) });
    f.buttons = buttons.filter((button) => button.alpha > 0.5);
    f.batch.end();
    renderer.render(f.batch.scene, f.batch.camera);
    if (!info.length) {
      const s = f.device.safe;
      info.push(`${f.device.label} : ${f.device.w} × ${f.device.h} points, zone sûre haut ${s.top}, droite ${s.right}, ` +
        `bas ${s.bottom}, gauche ${s.left} ; échelle de l'interface ${f.hit.scale.toFixed(2)} ` +
        `(petit côté / ${UI_STYLE.scale.reference}, entre ${UI_STYLE.scale.min} et ${UI_STYLE.scale.max}) ; ` +
        `${f.batch.count} quads, un seul appel de dessin par écran ; ${takeSparkCount()} étincelles (C37 : au plus ` +
        `${CELEBRATION_STYLE.sparks.most}).`);
    }
  }
  $("#info").textContent = info.join("\n");
  requestAnimationFrame(frame);
}

/**
 * T2b's view from above: the runway, the plane, the hangar, and the title
 * camera's field as it is now (its first 500 m), without the distance fog.
 */
function renderTop(aspect, now) {
  setCamera(takeoff(-1), aspect, presentationRig(aspect, now));
  titleCamera.copy(camera);
  titleCamera.far = 500;
  titleCamera.updateProjectionMatrix();
  titleCamera.updateMatrixWorld();
  titleField.update();
  const h = hangarPlace(), cx = (laneX(LANES, 1) + h.x) / 2, cz = (RUNWAY.start + h.z) / 2 + 80;
  const height = 300 / Math.tan(10 * DEG) / Math.min(1, aspect);
  topCamera.aspect = aspect;
  topCamera.position.set(cx, height, cz);
  topCamera.lookAt(cx, -100, cz);
  topCamera.updateProjectionMatrix();
  const { near, far } = scene.fog;
  Object.assign(scene.fog, { near: 1e5, far: 2e5 });
  const decor = world.children.filter((object) => object.userData.decor);
  for (const object of decor) object.visible = false;
  titleField.visible = true;
  renderer.render(scene, topCamera);
  titleField.visible = false;
  for (const object of decor) object.visible = true;
  Object.assign(scene.fog, { near, far });
}

/** The HUD's presence on a screen (its pause button is touchable once it is there). */
const hudAlphaOf = (view, kit) => (view.hud ? view.hud.look(kit.scale).alpha : 0);

const IDS = ["tower.obstacle", "tower.roof", "tower.decor", "tower.skyline", "obstacle.mast", "pickup.coin", "runway.cimes", "hangar.cimes"];

async function main() {
  applyRecord(state.record);
  applyShopCase(shop.case);
  // C45: show the next offer for an existing profile without buying earlier levels.
  for (const [key, index] of [["afterburner", 0], ["x2", 2]])
    if (query.has(key)) shop.levels[index] = Math.max(1, Math.min(6, Math.round(Number(query.get(key))) || 1));
  if (query.has("shop")) state.balance = SHOP_CASES[shop.case].balance;
  else state.balance = RECORDS[state.record].balance; // the title's case keeps its balance
  if (query.has("balance")) state.balance = Math.max(0, Math.floor(Number(query.get("balance"))) || 0);
  if (query.has("livery")) shop.asked = indexOf(query.get("livery"));
  shop.confirmAsked = query.has("confirm");
  shop.devices = !query.has("devices") || query.get("devices") !== "0";
  if (query.has("craft")) shop.device = Math.max(0, Math.min(CRAFT.length - 1, Number(query.get("craft")) || 0));
  // The hangar (T2b): kept choices, then ?hangar=a|b&shot=…&sway=…&view=top.
  const kept = JSON.parse(localStorage.getItem(HANGAR_KEY) ?? "{}");
  for (const [key, list] of [["variant", HANGAR.variants], ["shot", SHOTS], ["sway", SWAYS]]) {
    const value = query.get(key === "variant" ? "hangar" : key) ?? kept[key];
    if (value in list) scene3[key] = value;
  }
  scene3.top = query.get("view") === "top";
  setupPanel();
  BOOK = await (await fetch("/assets/progress/missions.json", { cache: "no-store" })).json(); // C31
  const catalog = await loadCatalog();
  const entries = catalog.assets.filter((e) => IDS.includes(e.id));
  variantsOf = Object.fromEntries(entries.map((e) => [e.id, e.variants.map((v) => v.silhouette)]));
  const [loaded, fontList] = await Promise.all([
    Promise.all(entries.flatMap((e) => e.variants.map(async (v) => [v.silhouette, (await loadModel(v.file)).object]))),
    Promise.all(FONTS.map(async (f) => [f.id, await Font.load(f.id)])),
  ]);
  models = Object.fromEntries(loaded);
  fonts = Object.fromEntries(fontList);
  if (window.innerWidth < 600) $("#toggle").click();
  layoutWorld();
  $("#hangarInfo").textContent = hangarReport();
  await applyAmbiance(state.ambiance);
  layoutFrames();
  start(state.screen in SCREENS ? state.screen : "title");
  shop.confirmAsked = false;
  if (state.screen === "shop" && query.get("tab") === "bonus") {
    shop.bonus = true;
    if (state.balance < UPGRADE_PRICES[shop.levels[shop.bonusIndex]]) shop.confirm = null;
  }
  // A still of the wait: the plane keeps the livery worn before.
  if (query.has("loading")) Object.assign(shop, { forceLoading: true, shown: SHOP_CASES[shop.case].equipped });
  // A livery whose model could not be read (C15 T6): « Indisponible », the plane in the livery worn.
  if (query.has("unavailable")) Object.assign(shop, { unavailable: true, shown: SHOP_CASES[shop.case].equipped });
  requestAnimationFrame(frame);
}

main().catch((error) => ($("#status").textContent = `La page n'a pas pu démarrer : ${error.message}`));
