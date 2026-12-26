// The menus of C13 mocked up (C13 T1): the title screen, the pause menu and
// its countdown, the end of the game, the credits; the settings (C17 T6). Drawn like the HUD
// (interface.js, drawHud) in the same batch (ui-batch.js), from the two
// charters: UI_STYLE (tools/ui/style.mjs) for what the HUD already has —
// pills, the blue button's light, text — and MENU_STYLE
// (tools/ui/menu-style.mjs) for what the menus add: the logo and titles,
// the big square buttons, the top bar. `makeKit` holds the bricks that C13
// T2 takes out of hud.cpp; each draw function is a screen class to be.
import { burstDuration, burstSpark } from "../ui/burst.mjs";
import { ease } from "../ui/ease.mjs";
import { MENU_STYLE } from "../ui/menu-style.mjs";
import { UI_STYLE } from "../ui/style.mjs";
import { rgba } from "./ui-batch.js";

const S = UI_STYLE, M = MENU_STYLE;
const DEG = Math.PI / 180;
const clamp01 = (v) => Math.max(0, Math.min(1, v));

/** The layout scale of a screen (decision 6 of C12): short side / reference, clamped. */
export const layoutScale = (w, h) => Math.min(S.scale.max, Math.max(S.scale.min, Math.min(w, h) / S.scale.reference));

/**
 * How present an element is at `now` (s), entering at `enter`, leaving at
 * `leave` (or never): { alpha, dy }. It pops in from `slide` points away
 * (× `side`: 1 from below, -1 from above) with the enter curve, fading in
 * quickly; it is thrown `slide` points away with the leave curve, and fades
 * only if `fade`. The transitions of MENU_STYLE.transition.
 */
export function presence(now, enter, leave = Infinity, { side = 1, slide = M.transition.slide, fade = true } = {}) {
  const T = M.transition, d = slide * side;
  if (now < enter) return { alpha: 0, dy: d };
  if (now >= leave) {
    const l = ease(T.leave.ease, (now - leave) / T.leave.duration);
    return { alpha: fade ? 1 - l : now - leave >= T.leave.duration ? 0 : 1, dy: l * d };
  }
  const u = (now - enter) / T.enter.duration;
  return { alpha: clamp01(u * 3), dy: (1 - ease(T.enter.ease, u)) * d };
}
export const SHOWN = { alpha: 1, dy: 0 };

/** The bricks of a screen of w × h points with its safe area, drawing into `batch`. */
export function makeKit(batch, font, { w, h, safe }, scale = layoutScale(w, h)) {
  const area = { left: safe.left, top: safe.top, right: w - safe.right, bottom: h - safe.bottom };
  const m = S.margin * scale;
  const cap = font.data.metrics.capHeight;
  const c = (hex, opacity = 1) => rgba(hex, opacity);

  const kit = {
    w, h, area, scale, m, cap, wide: w > h, batch,
    scaled: (s) => makeKit(batch, font, { w, h, safe }, s),
    centreX: (area.left + area.right) / 2,
    centreY: (area.top + area.bottom) / 2,

    /** The charter's text style (UI_STYLE.text), faded by `alpha`; `outline`: [em, colour] instead of the charter's. */
    textStyle(color = S.text.color, alpha = 1, outline = null) {
      const t = S.text;
      return {
        color: c(color, alpha),
        outline: outline ? [outline[0], c(outline[1], alpha)] : [t.outline.width, c(t.outline.color, alpha)],
        shadow: [t.shadow.offset[0], t.shadow.offset[1], t.shadow.softness, c(t.shadow.color, t.shadow.opacity * alpha)],
      };
    },
    measure: (text, size, tabular = false) => batch.measure(text, size, tabular),
    /** `size` shrunk until `text` fits in `width` (C12: a text too long shrinks). */
    fit: (text, size, width, tabular = false) => size * Math.min(1, width / batch.measure(text, size, tabular)),
    /**
     * Text whose capitals are centred on cy, aligned on x ("left",
     * "centre", "right"): { color, alpha, tabular, align, outline }.
     * Returns its width.
     */
    line(text, x, cy, size, { color, alpha = 1, tabular = false, align = "left", outline = null } = {}) {
      const width = batch.measure(text, size, tabular);
      if (alpha <= 0.001) return width;
      const left = align === "centre" ? x - width / 2 : align === "right" ? x - width : x;
      batch.text(text, left, cy + (cap * size) / 2, size, { ...kit.textStyle(color, alpha, outline), tabular });
      return width;
    },

    /**
     * A title in the game's look (MENU_STYLE.title): parts [[text, size,
     * gradient?]] on one baseline, starting at x, a dark copy under the
     * letters (the relief), then the letters in their vertical gradient with
     * a thick dark outline. Returns the width.
     */
    title(parts, x, baseline, alpha = 1, tabular = false) {
      const T = M.title;
      const outline = [T.outline.width, c(T.outline.color, alpha)];
      const dark = c(T.outline.color, alpha);
      if (alpha > 0.001)
        for (const pass of ["relief", "letters"]) {
          let pen = x;
          for (const [text, size, gradient = T] of parts) {
            if (pass === "relief") batch.text(text, pen, baseline + T.relief * size, size, { color: dark, outline, tabular });
            else batch.text(text, pen, baseline, size, { color: c(gradient.top, alpha), bottom: c(gradient.bottom, alpha), outline, tabular });
            pen += batch.measure(text, size, tabular);
          }
        }
      return parts.reduce((sum, [text, size]) => sum + batch.measure(text, size, tabular), 0);
    },
    /** A one-part title centred on cx, its capitals centred on cy, tilted (MENU_STYLE.title.tilt). */
    titleCentred(text, cx, cy, size, alpha = 1, { tilt = M.title.tilt, tabular = false } = {}) {
      const width = batch.measure(text, size, tabular);
      batch.rotated(tilt * DEG, cx, cy, () => kit.title([[text, size]], cx - width / 2, cy + (cap * size) / 2, alpha, tabular));
    },

    /** The HUD's pill: radius half its height, the night-blue gradient. */
    pill(x, y, pw, ph, alpha = 1, radius = ph / 2, opacity = S.pill.opacity) {
      const p = S.pill;
      batch.box(x, y, pw, ph, {
        top: c(p.top, opacity * alpha), bottom: c(p.bottom, opacity * alpha), radius,
        border: [p.border.width * scale, c(p.border.color, p.border.opacity * alpha)],
        shadow: [p.shadow.offset * scale, p.shadow.blur * scale, c(p.shadow.color, p.shadow.opacity * alpha)],
      });
    },
    /** A panel: the pill's look, a fixed radius, more opaque. */
    panel(x, y, pw, ph, alpha = 1) {
      kit.pill(x, y, pw, ph, alpha, M.panel.radius * scale, M.panel.opacity);
    },
    /** The veil over the game (C12's pause). */
    veil(alpha = 1) {
      if (alpha > 0.001) batch.box(0, 0, w, h, { top: c(S.resume.dim.color, S.resume.dim.opacity * alpha) });
    },
    /** Our coin's icon (C12), faded. */
    coin(cx, cy, d, alpha = 1) {
      const i = S.coins.icon;
      batch.coin(cx, cy, d, {
        rim: c(i.rim, alpha), disc: c(i.disc, alpha), groove: c(i.groove, alpha), star: c(i.star, alpha),
        outline: [i.outline.width * scale, c(i.outline.color, alpha)],
      });
    },
    /** An icon of the shader: { top, bottom, outline: [width, colour] }, faded. */
    icon(name, cx, cy, size, { top, bottom = top, opacity = 1, outline = null }, alpha = 1, height = size) {
      batch.icon(name, cx, cy, size, height, {
        top: c(top, opacity * alpha), bottom: c(bottom, opacity * alpha),
        outline: outline ? [outline[0], c(outline[1], alpha)] : undefined,
      });
    },
    /**
     * A box lit like the pause button (UI_STYLE.pause: gradient, light edge,
     * sheen, dark outline, shadow) in `colors` ({ top, bottom, border });
     * held, it sinks and loses its shadow. Returns how far it sank.
     */
    litBox(x, y, bw, bh, radius, colors, held, alpha) {
      const pa = S.pause;
      const sink = held ? pa.shadow.offset * scale * M.button.held.sink : 0;
      if (alpha > 0.001)
        batch.box(x, y + sink, bw, bh, {
          top: c(colors.top, alpha), bottom: c(colors.bottom, alpha), radius,
          border: [M.button.border * scale, c(colors.border, alpha)],
          outline: [pa.outline.width * scale, c(pa.outline.color, alpha)],
          shadow: held ? undefined : [pa.shadow.offset * scale, pa.shadow.blur * scale, c(pa.shadow.color, pa.shadow.opacity * alpha)],
          sheen: pa.sheen.opacity * alpha,
        });
      return sink;
    },
    /** The size of a square button, `big` or not. */
    squareSize: (big = false) => (big ? M.button.bigSize : M.button.size) * scale,
    /** How far a square button's label hangs under it. */
    labelHang: (big = false) => (big ? M.button.label.bigSize : M.button.label.size) * scale * cap * 0.6,
    /**
     * A big square button (MENU_STYLE.button), its top-left at (x, y): {
     * color (a name of MENU_STYLE.button.colors), icon, label, big }. The
     * icon is a dark silhouette, the label thick yellow letters across the
     * bottom edge. Returns its rectangle (points) for the touches.
     */
    square(id, x, y, { color, icon, label, big = false }, { held = false, alpha = 1 } = {}) {
      const B = M.button, size = kit.squareSize(big);
      const sink = kit.litBox(x, y, size, size, size * B.radius, B.colors[color], held, alpha);
      if (alpha > 0.001) {
        kit.icon(icon, x + size / 2, y + sink + size * 0.44, size * B.icon.size, { top: B.icon.color, opacity: B.icon.opacity }, alpha);
        const labelSize = kit.fit(label, (big ? B.label.bigSize : B.label.size) * scale, size + B.gap * scale * 0.85);
        kit.line(label, x + size / 2, y + sink + size, labelSize, {
          align: "centre", alpha, color: B.label.color, outline: [M.title.outline.width, M.title.outline.color],
        });
      }
      return { id, x, y, w: size, h: size, alpha };
    },
    /**
     * A row of square buttons centred on cx, their middles on cy: entries
     * as `square` takes them, with an `id`. Returns their rectangles.
     */
    row(cx, cy, entries, look = SHOWN, held = null) {
      const gap = M.button.gap * scale;
      const sizes = entries.map((e) => kit.squareSize(e.big));
      let x = cx - (sizes.reduce((a, b) => a + b, 0) + gap * (entries.length - 1)) / 2;
      return entries.map((e, i) => {
        const rect = kit.square(e.id, x, cy - sizes[i] / 2 + look.dy, e, { held: held === e.id, alpha: look.alpha });
        x += sizes[i] + gap;
        return rect;
      });
    },
    /** The height a row takes, its labels included. */
    rowHeight: (entries) => Math.max(...entries.map((e) => kit.squareSize(e.big) + kit.labelHang(e.big))),
  };
  return kit;
}

/* ------------------------------------------------------------------ the title screen */

/** The logo's size for a width and a height (it shrinks to fit both), and its height at that size. */
function logoFit(kit, size, width, height) {
  const L = M.logo, A = L.accent;
  const widthAt = (s) => Math.max(kit.measure(L.lines[0], s), kit.measure(A.text, s * A.scale) + kit.measure(L.lines[1].slice(A.text.length), s)) + L.shift * s;
  const heightAt = (s) => s * (kit.cap * A.scale + L.lineGap + M.title.relief + 2 * M.title.outline.width);
  const fitted = Math.min(size, size * (width / widthAt(size)), size * (height / heightAt(size)));
  return { size: fitted, height: heightAt(fitted) };
}

/**
 * The logo: « Grégoire » then « 2Tours » shifted right, its « 2 » bigger in
 * another gradient, tilted; its top at `top`, centred on cx.
 */
function drawLogo(kit, cx, top, size, alpha) {
  const L = M.logo, A = L.accent, rest = L.lines[1].slice(A.text.length);
  const first = kit.measure(L.lines[0], size);
  const second = kit.measure(A.text, size * A.scale) + kit.measure(rest, size);
  const base1 = top + kit.cap * size * A.scale * 0.9, base2 = base1 + L.lineGap * size;
  const midY = (base1 - kit.cap * size + base2) / 2;
  kit.batch.rotated(M.title.tilt * DEG, cx, midY, () => {
    kit.title([[L.lines[0], size]], cx - (first + L.shift * size) / 2, base1, alpha);
    kit.title([[A.text, size * A.scale, A], [rest, size]], cx - (second - L.shift * size) / 2, base2, alpha);
  });
  return base2 + (M.title.relief + M.title.outline.width) * size;
}

/** The ribbon under the logo (« C++ Édition »). */
function drawRibbon(kit, cx, top, text, alpha, s) {
  const R = M.logo.ribbon;
  const size = R.size * s, rh = R.height * s, rw = kit.measure(text, size) + 2 * R.padding * s;
  kit.batch.rotated(M.title.tilt * DEG, cx, top + rh / 2, () => {
    kit.icon("ribbon", cx, top + rh / 2, rw, { top: R.top, bottom: R.bottom, outline: [R.outline.width * s, R.outline.color] }, alpha, rh);
    kit.line(text, cx, top + rh / 2, size, { align: "centre", alpha });
  });
  return top + rh;
}

/**
 * The bar along the top (MENU_STYLE.topBar): a round settings button and
 * the best score on the left, the coins on the right (C14 decision 7: the
 * saved record and balance, 0 before any game). The green « + » at the
 * coins' end only with `shop` (the shop of C15). Returns the touchable
 * buttons.
 */
function drawTopBar(kit, { best, coins }, look, held, shop = false) {
  const B = M.topBar, s = kit.scale, a = look.alpha, area = kit.area;
  const bh = B.height * s, y = area.top + kit.m + look.dy, cy = y + bh / 2, pad = B.padding * s, icon = B.icon * s;
  const out = [];
  // Settings: a round blue button, a white gear.
  const x0 = area.left + kit.m, settingsHeld = held === "settings";
  const sink = kit.litBox(x0, y, bh, bh, bh / 2, M.button.colors.blue, settingsHeld, a);
  kit.icon("gear", x0 + bh / 2, cy + sink, icon, { top: "#FFFFFF", outline: [1.5 * s, S.pause.outline.color] }, a);
  out.push({ id: "settings", x: x0, y, w: bh, h: bh, alpha: a });
  // The best score: a trophy, the number; the numbers shrink if both pills do not fit (small phones).
  const bestText = String(best), coinText = String(coins), plus = B.plus.size * s;
  const coinsEnd = shop ? B.gap * s + plus + (bh - plus) / 2 : pad; // after the coins' number
  const fixed = bh + 2 * B.gap * s + 2 * (pad + icon + B.gap * s) + pad + coinsEnd;
  const numbers = (k) => kit.measure(bestText, B.size * s * k, true) + kit.measure(coinText, B.size * s * k, true);
  const size = B.size * s * Math.min(1, (area.right - area.left - 2 * kit.m - fixed) / numbers(1));
  const bestW = pad + icon + B.gap * s + kit.measure(bestText, size, true) + pad;
  const x1 = x0 + bh + B.gap * s;
  const bestY = cy + kit.litBox(x1, y, bestW, bh, bh / 2, M.button.colors.blue, held === "ranking", a);
  kit.icon("trophy", x1 + pad + icon / 2, bestY, icon, { ...B.trophy, outline: [B.trophy.outline.width * s, B.trophy.outline.color] }, a);
  kit.line(bestText, x1 + bestW - pad, bestY, size, { align: "right", alpha: a, tabular: true });
  out.push({ id: "ranking", x: x1, y, w: bestW, h: bh, alpha: a });
  // The coins: our coin, the number (and with the shop, a green « + » square at the end).
  const coinsW = pad + icon + B.gap * s + kit.measure(coinText, size, true) + coinsEnd;
  const x2 = area.right - kit.m - coinsW;
  kit.pill(x2, y, coinsW, bh, a);
  kit.coin(x2 + pad + icon / 2, cy, icon, a);
  kit.line(coinText, x2 + pad + icon + B.gap * s, cy, size, { alpha: a, tabular: true });
  if (shop) {
    const px = x2 + coinsW - (bh - plus) / 2 - plus, py = y + (bh - plus) / 2;
    const plusSink = kit.litBox(px, py, plus, plus, B.plus.radius * s, M.button.colors.green, held === "plus", a);
    kit.icon("plus", px + plus / 2, py + plus / 2 + plusSink, plus * 0.56, { top: "#FFFFFF", outline: [1.5 * s, S.pause.outline.color] }, a);
    out.push({ id: "plus", x: px, y: py, w: plus, h: plus, alpha: a });
  }
  return out;
}

/** The arrow uses the afterburner badge's colours to distinguish it from the plane. */
const UPGRADE_FACE = { ...S.powerUps.kinds.afterburner, border: S.tutorial.ivory };
const TITLE_BUTTONS = [
  { id: "missions", color: M.button.colors.green, icon: "flag", label: "Missions" },
  { id: "news", color: M.button.colors.violet, icon: "list", label: "Nouveautés" },
  { id: "hangar", color: M.button.colors.blue, icon: "plane", label: "Skins" },
  { id: "upgrade", color: UPGRADE_FACE, icon: "upgrade", label: "Améliorations" },
];

/**
 * « ×N » at the upper right of the title's « Missions » (C31).
 * C37: `change` ({ from, since }) — back from a game that ended a series, it
 * swells and its number changes: « ×from » slides up and out, « ×N » up and in.
 */
function missionsBadge(kit, button, multiplier, held, look, change = null) {
  const s = kit.scale, text = `×${multiplier}`, size = 16 * s, h = 22 * s, T = CB.title;
  const w = Math.max(h, kit.measure(text, size) + 16 * s);
  const sink = held ? S.pause.shadow.offset * s * M.button.held.sink : 0;
  const x = button.x + button.w - w, y = button.y - h * 0.55 + sink;
  const since = change ? change.since - T.delay : Infinity, grow = 1 + swellOf(T.swell, since);
  const cx = x + w / 2, cy = y + h / 2, gw = w * grow, gh = h * grow;
  kit.pill(cx - gw / 2, cy - gh / 2, gw, gh, look.alpha);
  const color = S.score.multiplier.color;
  if (since < 0) kit.line(`×${change.from}`, cx, cy, size, { align: "centre", alpha: look.alpha, color });
  else if (since < T.flip.duration) {
    const u = ease(T.flip.ease, since / T.flip.duration), shift = gh * 0.6;
    kit.line(`×${change.from}`, cx, cy - u * shift, size * grow, { align: "centre", alpha: look.alpha * (1 - u), color });
    kit.line(text, cx, cy + (1 - u) * shift, size * grow, { align: "centre", alpha: look.alpha * u, color });
  } else kit.line(text, cx, cy, size * grow, { align: "centre", alpha: look.alpha, color });
  if (change) drawSparks(kit.batch, s, CB.sparks.chip, 71, cx, cy, since, look.alpha);
  return { x, y: y - sink, w, h };
}

/**
 * The title screen: the top bar, the logo and its ribbon, « Touchez pour
 * jouer » pulsing, the button grid. In portrait a centred column;
 * in landscape a column on the left, the plane on the right (the camera is
 * shifted). `look`: { bar, logo, tap, row } presences; `values`: { best,
 * coins, multiplier (« ×N » on « Missions », C31) };
 * `tap`: an extra scale on « Touchez pour jouer » (its press); `badgeChange`:
 * { from, since } when « ×N » has just changed (C37: missionsBadge).
 */
export function drawTitle(kit, look, held, { values, now, ribbon, tap = 1, badgeChange = null, prepare = false }) {
  const { area, m, scale } = kit;
  const cx = kit.wide ? area.left + (area.right - area.left) * 0.26 : kit.centreX;
  const columnW = kit.wide ? (area.right - area.left) * 0.48 : area.right - area.left - 2 * m;
  const out = drawTopBar(kit, values, look.bar ?? SHOWN, held);

  // The four buttons share one size and one font, fitted to the longest word.
  const row = look.row ?? SHOWN;
  const gap = 10 * scale, width = Math.min(columnW, 430 * scale);
  const w = (width - gap) / 2;
  const h = Math.max(44, (kit.wide ? 46 : 54) * scale);
  const gridY = area.bottom - m - 2 * h - gap;
  const pad = 10 * scale, d = h * 0.5;
  const textWidth = w - d - 3 * pad;
  const em = Math.min(...TITLE_BUTTONS.map(({ label }) => kit.fit(label, M.button.label.size * scale, textWidth)));
  TITLE_BUTTONS.forEach(({ id, color, icon, label }, i) => {
    const x = cx - width / 2 + i % 2 * (w + gap);
    const y = gridY + Math.floor(i / 2) * (h + gap) + row.dy;
    const sink = kit.litBox(x, y, w, h, h * M.button.radius, color, held === id, row.alpha);
    const cy = y + sink + h / 2;
    kit.icon(icon, x + pad + d / 2, cy, d, { top: M.button.icon.color, opacity: M.button.icon.opacity }, row.alpha);
    kit.line(label, x + 2 * pad + d + textWidth / 2, cy, em,
      { align: "centre", alpha: row.alpha, color: M.button.label.color, outline: [M.title.outline.width, M.title.outline.color] });
    const button = { id, x, y, w, h, alpha: row.alpha };
    if (id === "missions" && values.multiplier)
      button.badge = missionsBadge(kit, button, values.multiplier, held === id, row, badgeChange);
    out.push(button);
  });
  const T = M.tapToPlay, tl = look.tap ?? SHOWN;
  const tapSize = kit.fit(T.text, T.size * scale, columnW / (1 + T.pulse.amount)) * (1 + T.pulse.amount * Math.sin((2 * Math.PI * now) / T.pulse.period)) * tap;
  const tapCy = gridY - T.gap * scale - (T.size * scale * kit.cap) / 2;
  if (tl.alpha > 0.001)
    kit.batch.rotated(T.tilt * DEG, cx, tapCy + tl.dy, () =>
      kit.line(T.text, cx, tapCy + tl.dy, tapSize, { align: "centre", alpha: tl.alpha, outline: [M.title.outline.width, M.title.outline.color] }));

  // From the top: the logo, as big as the room between the bar and the plane allows, then the ribbon.
  const L = M.logo, ll = look.logo ?? SHOWN;
  const top = area.top + m + (M.topBar.height + 16) * scale;
  // In a short landscape column, leave more of the height to the logo.
  const available = tapCy - T.size * scale - top;
  const ribbonScale = kit.wide ? Math.max(scale * 0.5, Math.min(scale, available / 120)) : scale;
  const ribbonH = (L.ribbon.height + 12) * ribbonScale;
  const portraitRoom = prepare ? kit.h * 0.445 - top - ribbonH - prepareHeight(kit) - 16 * scale : (area.bottom - area.top) * 0.3;
  const room = kit.wide ? available - ribbonH : portraitRoom;
  const logo = logoFit(kit, (kit.wide ? L.landscapeSize : L.size) * scale, columnW * 0.94, room); // 0.94: the tilt widens it
  const bottom = drawLogo(kit, cx, top + ll.dy, logo.size, ll.alpha);
  const ribbonEnd = drawRibbon(kit, cx, bottom + 10 * ribbonScale, ribbon, ll.alpha, ribbonScale);
  if (prepare) {
    const x = kit.wide ? area.right - m - 95 * scale : cx;
    const y = kit.wide ? area.bottom - m - prepareHeight(kit) + row.dy : ribbonEnd + 14 * scale;
    out.push(prepareButton(kit, x, y, held, kit.wide ? row.alpha : ll.alpha));
  }
  return out;
}

/* ------------------------------------------------------------------ pause, countdown */

const PAUSE_ROW = [
  { id: "resume", color: "green", icon: "play", label: "Reprendre", big: true },
  { id: "replay", color: "blue", icon: "replay", label: "Rejouer" },
  { id: "menu", color: "violet", icon: "home", label: "Menu" },
];

/**
 * The pause menu (C13 decision 7): the veil, the title « Pause », a row of
 * square buttons (« Reprendre » big), above the plane, which stays in sight
 * under the veil.
 */
export function drawPause(kit, look = SHOWN, held = null, veil = look.alpha, missions = null) {
  const { area, scale } = kit, H = area.bottom - area.top, W = area.right - area.left;
  kit.veil(veil);
  if (missions) return drawPauseMissions(kit, look, held, missions);
  const titleCy = area.top + (kit.wide ? kit.m + M.title.size * scale * 0.55 : H * 0.2);
  kit.titleCentred("Pause", kit.centreX, titleCy + look.dy, M.title.size * scale, look.alpha);
  const rowCy = area.top + H * (kit.wide ? 0.48 : 0.4);
  return kit.row(kit.centreX, rowCy, PAUSE_ROW, look, held);
}

/**
 * The pause with the missions (C31, decision 15): the same title and row,
 * raised under the HUD (portrait) or moved to the left (landscape), and a compact
 * panel — « Série N », « ★ ×M », the three missions on one line each, with
 * this game counted in their bars, the daily challenge's goal when the game
 * is the challenge — under the row (portrait) or on the right (landscape).
 * In portrait it hides the plane; in landscape the plane stays in sight
 * under the row. `missions`:
 * drawMissions' frame, `challenge` with { count, share, done } when the game
 * is the daily challenge, else null.
 */
function drawPauseMissions(kit, look, held, missions) {
  const { area, m, scale: s } = kit, H = area.bottom - area.top, W = area.right - area.left, a = look.alpha, Pz = X.pause;
  const titleSize = M.title.size * s;
  const rows = missions.missions.length + (missions.challenge ? 1 : 0), panel = pausePanelHeight(kit, rows, 1);
  // Under the HUD's score and coins, which stay in sight under the veil.
  const hud = area.top + m + (S.score.height + S.gap + S.coins.height) * s;
  // Short of room, every gap and the panel's spacing shrink together (k), never under Pz.least.
  const squeeze = (fixed, spaced, room) => Math.max(Pz.least, Math.min(1, (room - fixed) / spaced));
  if (kit.wide) {
    // The panel on the right under the HUD, the title and the row centred in what is left.
    const w = Math.min(Pz.width * s, W * Pz.wideWidth), px = area.right - m - w;
    const k = squeeze(0, Pz.gap * s + panel, area.bottom - m - hud);
    pausePanel(kit, missions, px + w / 2, hud + Pz.gap * s * k + look.dy, w, k, a);
    const cx = (area.left + px) / 2, titleCy = area.top + m + titleSize * 0.55;
    kit.titleCentred("Pause", cx, titleCy + look.dy, titleSize, a);
    return kit.row(cx, Math.max(area.top + H * 0.5, titleCy + titleSize * 0.55 + Pz.gap * s + kit.squareSize(true) / 2), PAUSE_ROW, look, held);
  }
  // From the HUD down: a gap, « Pause », a gap, the row and its labels, a gap, the panel.
  const fixed = titleSize * 1.1 + kit.squareSize(true) + kit.labelHang(true);
  const k = squeeze(fixed, 3 * Pz.gap * s + panel, area.bottom - m - hud);
  const gap = Pz.gap * s * k;
  const titleCy = hud + gap + titleSize * 0.55;
  kit.titleCentred("Pause", kit.centreX, titleCy + look.dy, titleSize, a);
  const rowCy = titleCy + titleSize * 0.55 + gap + kit.squareSize(true) / 2;
  const buttons = kit.row(kit.centreX, rowCy, PAUSE_ROW, look, held);
  const top = rowCy + kit.squareSize(true) / 2 + kit.labelHang(true) + gap;
  pausePanel(kit, missions, kit.centreX, top + look.dy, Math.min(Pz.width * s, W - 2 * m), k, a);
  return buttons;
}

/** The pause's panel's height for `rows` rows, `k` squeezing its spacing. */
function pausePanelHeight(kit, rows, k) {
  const s = kit.scale, Pz = X.pause;
  return k * s * (2 * Pz.padding + Pz.header + rows * Pz.rowHeight + (rows > 3 ? Pz.split : 0));
}

/** The pause's compact panel (drawPauseMissions), its top at `top`. */
function pausePanel(kit, missions, cx, top, w, k, a) {
  const s = kit.scale, Pz = X.pause, H = X.header, pad = Pz.padding * s * k, x = cx - w / 2;
  const rows = missions.missions.length + (missions.challenge ? 1 : 0), ph = pausePanelHeight(kit, rows, k);
  kit.panel(x, top, w, ph, a);
  const hy = top + pad + (Pz.header * s * k) / 2 - 3 * s, headSize = Pz.headSize * s;
  kit.line(`Série ${missions.series}`, x + pad, hy, headSize, { alpha: a, color: M.heading.color });
  const mult = `×${missions.multiplier}`, multSize = headSize * 1.2, star = H.star * s * 0.85;
  const mw = kit.measure(mult, multSize);
  kit.line(mult, x + w - pad, hy, multSize, { align: "right", alpha: a, color: S.score.multiplier.color });
  missionStar(kit, x + w - pad - mw - S.score.star.gap * s - star / 2, hy, star, true, a);
  const rowH = Pz.rowHeight * s * k, textSize = Pz.text * s * Math.max(0.85, k), inner = w - 2 * pad;
  const all = missions.challenge ? [...missions.missions, missions.challenge] : missions.missions;
  const countW = Math.max(...all.map((e) => kit.measure(e.done ? X.done : e.count, X.bar.count * s, true)));
  const row = { oneLine: true, barGap: Pz.barGap * k };
  let y = top + pad + Pz.header * s * k;
  missions.missions.forEach((mission) => {
    missionRow(kit, mission, x + pad, y, inner, rowH, textSize, countW, a, row);
    y += rowH;
  });
  if (missions.challenge) {
    // A thin line, then the challenge: our coin, its goal, its bar.
    kit.batch.box(x + pad, y + (Pz.split * s * k) / 2 - s, inner, 2 * s, { top: rgba(M.label.color, 0.35 * a), radius: s });
    y += Pz.split * s * k;
    const c = missions.challenge;
    missionRow(kit, { ...c, text: `${X.challenge.title} : ${c.text}` }, x + pad, y, inner, rowH, textSize, countW, a, { ...row, coin: true });
  }
}

/**
 * The countdown after « Reprendre » (C13 decision 7): 3, 2, 1, « Go ! »,
 * each striking (landing from big with a small bounce) in the titles' look,
 * then fading at the end of its step. `t`: seconds since it began. The veil
 * lifts as it runs.
 */
export function drawCountdown(kit, t) {
  const C = M.countdown, total = 4 * C.step;
  if (t < 0 || t >= total) return [];
  kit.veil(1 - ease("sine-in-out", t / total));
  const k = Math.floor(t / C.step), u = t - k * C.step, go = k === 3;
  const pop = C.pop.from + (1 - C.pop.from) * ease(C.pop.ease, u / C.pop.duration);
  const alpha = clamp01(u / 0.04) * (1 - ease(C.fade.ease, (u - (C.step - C.fade.duration)) / C.fade.duration));
  const size = (go ? C.go.size : C.size) * kit.scale * pop;
  kit.titleCentred(go ? C.go.text : String(3 - k), kit.centreX, kit.centreY, size, alpha, { tabular: !go });
  return [];
}

/* ------------------------------------------------------------------ the end of the game */

/** A distance for the end of the game: metres, kilometres from 10 km on. */
const distanceText = (metres) =>
  metres < 10000 ? `${Math.round(metres)} m` : `${(metres / 1000).toFixed(1).replace(".", ",")} km`;

const OVER_ROW = [
  { id: "replay", color: "green", icon: "replay", label: "Rejouer", big: true },
  { id: "menu", color: "violet", icon: "home", label: "Menu" },
];

/**
 * What the card says of the record (C14 decision 8), from the game's
 * progress::Outcome ({ previousBest, newBest, firstGame }): a badge, the
 * previous record, or nothing. `firstAs` (a mock-up's choice) says what the
 * very first game shows: « premier » (« Premier record ! »), « nouveau »
 * (as any record), « rien ».
 */
function recordNote({ previousBest = 0, newBest = false, firstGame = false, firstAs = "premier" }) {
  const R = M.over.record;
  if (newBest) {
    if (!firstGame) return { badge: R.badge.text };
    return { premier: { badge: R.badge.first }, nouveau: { badge: R.badge.text } }[firstAs] ?? null;
  }
  return previousBest > 0 ? { previous: `${R.previous.text}${previousBest}` } : null;
}

/**
 * The record's line of the card, centred on (cx, cy): the badge striking
 * at `at` (s), or the previous record, small, after a trophy.
 */
function drawRecord(kit, note, cx, cy, width, t, at, a) {
  const R = M.over.record, s = kit.scale;
  if (note.badge) {
    const B = R.badge, u = (t - at) / B.pop.duration;
    if (u < 0) return;
    const pop = B.pop.from + (1 - B.pop.from) * ease(B.pop.ease, u);
    const size = kit.fit(note.badge, B.size * s, width - 2 * B.padding * s) * pop;
    const bh = B.height * s * pop, bw = kit.measure(note.badge, size) + 2 * B.padding * s * pop;
    const alpha = a * clamp01(u * 4);
    kit.batch.rotated(B.tilt * DEG, cx, cy, () => {
      kit.icon("ribbon", cx, cy, bw, { top: B.top, bottom: B.bottom, outline: [B.outline.width * s, B.outline.color] }, alpha, bh);
      kit.line(note.badge, cx, cy, size, { align: "centre", alpha });
    });
  } else {
    const P = R.previous, T = M.topBar.trophy, icon = P.icon * s, gap = 6 * s;
    const size = kit.fit(note.previous, P.size * s, width - icon - gap, true);
    const left = cx - (icon + gap + kit.measure(note.previous, size, true)) / 2;
    kit.icon("trophy", left + icon / 2, cy, icon, { ...T, outline: [T.outline.width * s, T.outline.color] }, a);
    kit.line(note.previous, left + icon + gap, cy, size, { alpha: a, color: M.label.color, tabular: true });
  }
}

/**
 * The end of the game (C13 decision 8): the veil, the title, a narrow card
 * with the score counting up to its value, the record under it (C14: a
 * badge striking, or the previous record), the distance and the coins, the
 * row « Rejouer » (big) and « Menu ». Portrait: stacked; landscape: the
 * card and the row side by side, above the plane. C37: the balance at the
 * top right, and the celebrations one after the other (overPlan): the
 * score counts fast then slowly, lands with a swell, a sheen and sparks;
 * the game's coins fly to the balance; a record turns the score gold, its
 * ribbon strikes and the card shakes; the missions' stars light one by one;
 * the challenge's reward jumps and flies to the balance; the series' « ×N »
 * flies to the chip by the score.
 * `t`: seconds since the screen began; `values`: { score, distance, coins,
 * balance (before the game) }, the record's (recordNote), `missions`
 * (drawMissionsOver), `only` (one moment alone), `skip` (when a touch made
 * everything land).
 */
export function drawOver(kit, t, values, look = SHOWN, held = null) {
  const { score, distance, coins } = values, note = recordNote(values);
  // Fit the score, controls and mission summary in 664 × 320 or 320 × 640
  // reference points, reserving 44 physical points for the new action.
  const prepare = !values.missions?.challenge;
  const width = kit.area.right - kit.area.left, height = kit.area.bottom - kit.area.top;
  const fit = kit.wide ? Math.min(width / 664, (height - (prepare ? 44 : 0)) / 320)
    : (height - (prepare ? 44 : 0)) / 640;
  if (fit < kit.scale) kit = kit.scaled(fit);
  const { area, scale } = kit, H = area.bottom - area.top, a = look.alpha;
  const O = M.over, P = M.panel, C = CB.over;
  const plan = overPlan(values), at = plan.time(t, values.skip ?? null);
  const since = (time) => (time === null ? -1 : at - time);
  kit.veil(a);
  // C37: in landscape the title keeps clear of the balance at the top right (as wide on its left).
  const bankW = 2 * M.topBar.padding * scale + M.topBar.icon * scale + M.topBar.gap * scale + kit.measure("00000", M.topBar.size * scale, true);
  const titleRoom = area.right - area.left - (kit.wide ? 2 * (bankW + 2 * kit.m) : 4 * kit.m);
  const titleSize = kit.fit("Partie terminée", M.title.size * scale, titleRoom);
  const titleCy = area.top + (kit.wide ? kit.m + titleSize * 0.55 : H * 0.14);
  kit.titleCentred("Partie terminée", kit.centreX, titleCy + look.dy, titleSize, a);

  const roll = ease(C.tally.ease, since(plan.tally) / C.tally.duration);
  const pad = P.padding * scale, gap = 8 * scale;
  const labelSize = M.label.size * scale, scoreSize = O.score.size * scale, statH = O.stat.height * scale;
  const slotH = note ? M.over.record.slot * scale : 0;
  const cardW = P.width * scale, cardH = pad + labelSize + gap + scoreSize * 0.8 + gap * 2 + slotH + statH + pad;
  const rowW = OVER_ROW.reduce((sum, e) => sum + kit.squareSize(e.big), 0) + M.button.gap * scale;
  // C31: the missions done in the game, under the card (portrait) or under the buttons (landscape).
  let missionsH = missionsOverHeight(kit, values.missions), missionsK = 1;
  let cardX, cardY, rowCx, rowCy, missionsX, missionsY, missionsW;
  if (kit.wide) {
    const between = 36 * scale, total = cardW + between + Math.max(rowW, missionsH ? cardW : 0);
    cardX = kit.centreX - total / 2;
    cardY = Math.max(area.top + H * 0.47 - cardH / 2, titleCy + titleSize * 0.75); // under the title (C14: the record's line makes it taller)
    rowCx = cardX + cardW + between + Math.max(rowW, missionsH ? cardW : 0) / 2;
    rowCy = missionsH ? cardY + kit.squareSize(true) / 2 : cardY + cardH / 2;
    [missionsX, missionsW] = [rowCx, cardW];
    missionsY = rowCy + kit.squareSize(true) / 2 + kit.labelHang(true) + 12 * scale;
    // Too tall for the screen (C31 decision 18, as the game does): the panel shrinks, to 70 % at most.
    const over = missionsY + missionsH - (area.bottom - kit.m * 0.5);
    if (missionsH && over > 0) {
      missionsK = Math.max(0.7, (missionsH - over) / missionsH);
      missionsH = missionsOverHeight(kit, values.missions, missionsK);
    }
  } else {
    // Too tall (C31 decision 18): the card goes up under the title, then the missions' panel shrinks (70 % at most).
    const extra = prepare ? prepareHeight(kit) + 18 * scale : 0;
    const need = (k) => cardH + (missionsH ? missionsOverHeight(kit, values.missions, k) + 12 * scale : 0) + 24 * scale + kit.squareSize(true) + kit.labelHang(true) + extra;
    const room = area.bottom - kit.m * 0.5 - (titleCy + titleSize * 0.9);
    const up = Math.min(Math.max(0, need(1) - room), titleSize * 0.15);
    if (missionsH && need(1) - up > room) {
      missionsK = Math.max(0.7, 1 - (need(1) - up - room) / missionsH);
      missionsH = missionsOverHeight(kit, values.missions, missionsK);
    }
    cardX = kit.centreX - cardW / 2;
    cardY = titleCy + titleSize * 0.9 - up;
    rowCx = kit.centreX;
    [missionsX, missionsY, missionsW] = [kit.centreX, cardY + cardH + 12 * scale, cardW];
    rowCy = cardY + cardH + (missionsH ? missionsH + 12 * scale : 0) + 24 * scale + kit.squareSize(true) / 2;
  }
  cardY += look.dy;
  // C37: the record shakes the card as its ribbon strikes.
  const Sh = C.record.shake, shook = since(plan.record);
  if (shook >= 0 && shook < Sh.duration) cardX += Sh.amplitude * scale * Math.sin(2 * Math.PI * Sh.frequency * shook) * (1 - shook / Sh.duration) ** 2;

  // C37: the balance, at the top right; the game's coins, the challenge's reward and the series' coins (at the
  // cap) join it as they land.
  const Co = C.coins, arrivals = [];
  for (let i = 0; i < Co.flying && plan.coins !== null; i++) arrivals.push([plan.coins + i * Co.stagger + Co.flight, coins / Co.flying]);
  const m = values.missions;
  const rewardLands = plan.reward === null ? null : plan.reward + C.reward.fly.delay + C.reward.fly.duration;
  if (rewardLands !== null) arrivals.push([rewardLands, m.challenge]);
  const seriesLands = plan.series === null ? null : plan.series + C.series.fly.delay + C.series.fly.duration;
  if (seriesLands !== null && m.coins) arrivals.push([seriesLands, m.coins]);
  const landed = arrivals.filter(([time]) => at >= time);
  const balance = (values.balance ?? 0) + Math.round(landed.reduce((sum, [, n]) => sum + n, 0));
  const lastLanded = landed.length ? Math.max(...landed.map(([time]) => time)) : null;
  const bank = balancePill(kit, balance, a, look.dy, swellOf(Co.arrive, since(lastLanded)));

  const drawn = missionsH ? drawMissionsOver(kit, values.missions, missionsX, missionsY + look.dy, missionsW, plan, at, a, missionsK) : null;
  kit.panel(cardX, cardY, cardW, cardH, a);
  let y = cardY + pad;
  kit.line("Score", cardX + cardW / 2, y + labelSize * 0.4, labelSize, { align: "centre", alpha: a, color: M.label.color });
  // C37: the chip « ★ ×N » when the game ended a series; the new number once its « ×N » has landed.
  let chip = null;
  if (m?.series) {
    const text = `×${at >= seriesLands ? m.series : m.series - 1}`, Ch = C.chip;
    const w = Ch.padding * scale * 2 + Ch.star * scale + S.score.star.gap * scale + kit.measure(`×${m.series}`, Ch.size * scale);
    chip = drawChip(kit, cardX + cardW - pad * 0.6 - w, cardY + pad * 0.5, text, swellOf(C.series.land, since(seriesLands)), a);
  }
  y += labelSize + gap;
  // The score: counting, then landing with a swell and a sheen; golden once it is a record.
  const shown = String(Math.round(score * roll)), scoreCy = y + scoreSize * kit.cap * 0.4;
  const golden = note?.badge ? clamp01(since(plan.record) / CB.gold.fade) : 0;
  const sheenSince = golden > 0 && since(plan.record) > 0 ? (at - plan.record) % C.sheen.every : since(plan.land);
  drawScore(kit, shown, cardX + cardW / 2, scoreCy, scoreSize * (1 + swellOf(C.land, since(plan.land))), a,
    sheenAt(golden > 0 ? sheenSince : since(plan.land), shown.length), golden);
  y += scoreSize * 0.8 + gap * 2;
  if (note) {
    drawRecord(kit, note, cardX + cardW / 2, y + slotH / 2 - gap / 2, cardW - 2 * pad, at, plan.record ?? -Infinity, a);
    y += slotH;
  }
  // Distance and coins: two pills side by side.
  const statSize = O.stat.size * scale, icon = S.coins.icon.size * scale * 0.9, spad = S.coins.padding * scale;
  const pillW = (cardW - 2 * pad - gap) / 2, left = cardX + pad, right = left + pillW + gap;
  kit.pill(left, y, pillW, statH, a);
  kit.line(distanceText(distance * roll), left + pillW / 2, y + statH / 2, kit.fit(distanceText(distance), statSize, pillW - 2 * spad, true),
    { align: "centre", alpha: a, tabular: true });
  kit.pill(right, y, pillW, statH, a);
  const coinW = icon + S.coins.gap * scale + kit.measure(`+${coins}`, statSize, true);
  const cardCoin = { x: right + pillW / 2 - coinW / 2 + icon / 2, y: y + statH / 2 };
  kit.coin(cardCoin.x, cardCoin.y, icon, a);
  kit.line(`+${Math.round(coins * roll)}`, right + pillW / 2 + coinW / 2, y + statH / 2, statSize, { align: "right", alpha: a, tabular: true });
  const buttons = kit.row(rowCx, rowCy, OVER_ROW, look, held);
  if (prepare) {
    const top = kit.wide ? cardY + cardH + 14 * scale
      : rowCy + kit.squareSize(true) / 2 + kit.labelHang(true) + 18 * scale + look.dy;
    buttons.push(prepareButton(kit, cardX + cardW / 2, top, held, a));
  }

  // Over everything: the sparks, the coins and the numbers flying.
  drawSparks(kit.batch, scale, CB.sparks.land, 37, cardX + cardW / 2, scoreCy, since(plan.land), a);
  for (let i = 0; i < Co.flying && plan.coins !== null; i++) {
    const u = (at - plan.coins - i * Co.stagger) / Co.flight;
    if (u < 0 || u >= 1) continue;
    const p = arcPoint(cardCoin, bank.coin, ease(Co.ease, u), Co.arc * scale);
    kit.coin(p.x, p.y, Co.size * scale, a);
  }
  if (drawn?.reward && rewardLands !== null) {
    const F = C.reward.fly, u = (at - plan.reward - F.delay) / F.duration;
    if (u >= 0 && u < 1) {
      const p = arcPoint(drawn.reward, bank.coin, ease(F.ease, u), F.arc * scale);
      kit.line(`+${m.challenge}`, p.x, p.y, M.missions.over.line * scale * 1.3, { align: "centre", alpha: a, tabular: true, color: S.score.multiplier.color });
    }
  }
  if (drawn?.ribbon && seriesLands !== null) {
    const F = C.series.fly, u = (at - plan.series - F.delay) / F.duration;
    const to = m.series ? chip?.star ?? bank.coin : bank.coin;
    if (u >= 0 && u < 1) {
      const p = arcPoint(drawn.ribbon, to, ease(F.ease, u), F.arc * scale);
      const text = m.series ? `×${m.series}` : `+${m.coins}`;
      kit.line(text, p.x, p.y, F.size * scale * (1 + F.grow * Math.sin(Math.PI * u)), {
        align: "centre", alpha: a, color: S.score.multiplier.color, outline: [M.title.outline.width, M.title.outline.color],
      });
    }
    if (chip) drawSparks(kit.batch, scale, CB.sparks.chip, 41, chip.star.x, chip.star.y, at - seriesLands, a);
  }
  return buttons;
}

/* ------------------------------------------------------------------ the credits */

/**
 * The credits' lines (C13 decision 9): [kind, text], kind "heading",
 * "body" or "label". The font's credit as the guide writes it; the model's,
 * web/index.html's; the music's provenance as assets-src/audio/README.md
 * gives it, the effects made by tools/audio (C17 T6); the libraries the game
 * links (cmake/Dependencies.cmake, doctest left out: tests only). The
 * version comes from the last git tag (C13 T5).
 */
export const CREDITS = (version) => [
  ["body", "Grégoire2Tours"],
  ["label", `Version ${version}`],
  ["heading", "Police"],
  ["body", "Titan One"],
  ["label", "Rodrigo Fuenzalida"],
  ["label", "SIL Open Font License 1.1"],
  ["body", "Fixel (écran de chargement web)"],
  ["label", "MacPaw · SIL Open Font License 1.1"],
  ["heading", "Modèles 3D"],
  ["body", "« boeing 767 » par 1883"],
  ["label", "CC-BY 4.0 (modifié)"],
  ["heading", "Musiques"],
  ["body", "Menu · Backbeat · Jet-Chase"],
  ["label", "Mashups d'extraits de musiques"],
  ["label", "de Bad Piggies (Rovio)"],
  ["label", "et de Subway Surfers (SYBO)"],
  ["heading", "Effets sonores"],
  ["body", "Fabriqués pour le jeu"],
  ["heading", "Bibliothèques"],
  ["body", "sokol"],
  ["label", "Andre Weissflog · zlib"],
  ["body", "cgltf"],
  ["label", "Johannes Kuhlmann · MIT"],
  ["body", "meshoptimizer"],
  ["label", "Arseny Kapoulkine · MIT"],
  ["body", "stb"],
  ["label", "Sean Barrett · domaine public"],
  ["body", "yyjson"],
  ["label", "YaoYuan · MIT"],
];

/**
 * The credits' lines in a panel centred on cx, its top at `top`, at most
 * `room` points high: they scroll by `scroll` points when they do not fit,
 * fading at an edge with more beyond. Returns the panel's place and the
 * scroll's range.
 */
function drawLines(kit, lines, cx, top, panelW, room, scroll, a) {
  const { scale } = kit, P = M.panel, pad = P.padding * scale;
  const heights = lines.map(([kind], i) => {
    const s = (kind === "heading" ? M.heading.size : kind === "label" ? M.label.size : M.body.size) * scale;
    return s * M.body.lineHeight + (kind === "heading" && i > 0 ? M.heading.gap * scale : 0);
  });
  const total = heights.reduce((x, y) => x + y, 0);
  const listH = Math.max(0, Math.min(total, room - 2 * pad));
  const range = Math.max(0, total - listH);
  scroll = Math.min(range, Math.max(0, scroll));
  const px = cx - panelW / 2, py = top;
  kit.panel(px, py, panelW, listH + 2 * pad, a);
  const fade = M.credits.fade * scale, listTop = py + pad, listBottom = listTop + listH;
  let y = listTop - scroll;
  lines.forEach(([kind, text], i) => {
    const s = (kind === "heading" ? M.heading.size : kind === "label" ? M.label.size : M.body.size) * scale;
    const cy = y + heights[i] - (s * M.body.lineHeight) / 2;
    y += heights[i];
    const shown = clamp01((cy - listTop) / Math.max(Math.min(fade, scroll), 1e-3)) *
      clamp01((listBottom - cy) / Math.max(Math.min(fade, range - scroll), 1e-3));
    if (shown <= 0) return;
    const color = kind === "heading" ? M.heading.color : kind === "label" ? M.label.color : undefined;
    kit.line(text, cx, cy, kit.fit(text, s, panelW - 2 * pad), { align: "centre", alpha: a * shown, color });
  });
  return { px, py, listH, pad, range };
}

/**
 * The credits (C32 choice 15 b: opened by the settings' « Crédits », on
 * every screen; « Retour » goes back to the settings): the title, a panel
 * whose lines scroll by `scroll` points when they do not fit (fading at an
 * edge with more beyond), « Retour » (a square button). Portrait: a
 * centred column; landscape: a column on the left, the plane on the right.
 * Returns the buttons and the scroll's range.
 */
export function drawCredits(kit, lines, scroll, look = SHOWN, held = null) {
  const { area, m, scale } = kit, a = look.alpha, P = M.panel;
  const cx = kit.wide ? area.left + (area.right - area.left) * 0.3 : kit.centreX;
  const back = { id: "back", color: "blue", icon: "back", label: "Retour" };
  const size = kit.squareSize(), hang = kit.labelHang();
  const titleSize = M.title.size * scale, titleCy = area.top + m + titleSize * 0.55;
  kit.titleCentred("Crédits", cx, titleCy + look.dy, titleSize, a);

  const panelW = Math.min(P.width * scale * (kit.wide ? 1.05 : 1.1), area.right - area.left - 2 * m);
  const top = titleCy + titleSize * 0.75;
  // Landscape: « Retour » beside the panel's bottom; portrait: under it.
  const bottomLimit = kit.wide ? area.bottom - m : area.bottom - m - hang - size - 16 * scale;
  const { px, py, listH, pad, range } = drawLines(kit, lines, cx, top + look.dy, panelW, bottomLimit - top, scroll, a);
  const bx = kit.wide ? px + panelW + M.button.gap * scale : cx - size / 2;
  const by = kit.wide ? py + listH + 2 * pad - size - hang : py + listH + 2 * pad + 16 * scale;
  const button = kit.square("back", bx, by, back, { held: held === "back", alpha: a });
  return { buttons: [button], range };
}

/* ------------------------------------------------------------------ the settings (C17 T6, C32 T1) */

/**
 * The settings' layout that is not a charter value: the game's
 * view::SettingsTuning (settings_screen.hpp). C32 T1 widens the panels
 * (C17: 1.1 and 1.05) to leave the controls room beside the labels; T3
 * copies these.
 */
const SETTINGS_LAYOUT = {
  width: 1.2, // the panels: × the charter's panel width, upright
  wideWidth: 1.15, // and wide
  labelShare: 0.45, // the labels' column: at most this share of the panel's inside (they shrink)
  buttonBelow: 16, // « Crédits » and « Retour » under the panel (C32 choice 15 b)
};

/** The settings' rows, top to bottom (C32 decision 11): two sliders, then the quality's selector. */
const SETTINGS_ROWS = [
  { id: "music", label: "Musique", kind: "slider" },
  { id: "effects", label: "Effets", kind: "slider" },
  { id: "quality", label: "Graphismes", kind: "selector" },
];

/**
 * A slider (MENU_STYLE.settings.slider) on the controls' track, its top-left at
 * (x, y), `tw` wide: night blue, lit green from its left end to the knob,
 * a dot at each notch, the white knob at `level` (0 to steps - 1, between
 * two while it slides or follows a finger). Held: the knob grows. Returns
 * the knob's centre at the first and last notches (a touch picks the
 * nearest notch between them).
 */
function drawSlider(kit, x, y, tw, level, held, a) {
  const W = M.settings.track, D = M.settings.slider, s = kit.scale, on = M.button.colors.green;
  const th = W.height * s, inset = W.inset * s, d = th - 2 * inset, last = D.steps - 1;
  const x0 = x + inset + d / 2, x1 = x + tw - inset - d / 2;
  const kx = x0 + (clamp01(level / last)) * (x1 - x0);
  kit.litBox(x, y, tw, th, th / 2, W.off, false, a);
  // The green, from the left end to past the knob: it fades in over the first notch, none at 0.
  const lit = clamp01(level) * a;
  if (lit > 0.001)
    kit.batch.box(x, y, kx + d / 2 + inset - x, th, {
      top: rgba(on.top, lit), bottom: rgba(on.bottom, lit), radius: th / 2,
      border: [M.button.border * s, rgba(on.border, lit)], sheen: S.pause.sheen.opacity * lit,
    });
  const n = D.notch.size * s;
  for (let i = 0; i <= last; i++) {
    const cx = x0 + (i / last) * (x1 - x0), dot = i <= level ? D.notch.on : D.notch.off;
    kit.batch.box(cx - n / 2, y + th / 2 - n / 2, n, n, { top: rgba(dot.color, dot.opacity * a), radius: n / 2 });
  }
  drawKnob(kit, kx, y + th / 2, d * (held ? D.held.grow : 1), a);
  return { x0, x1 };
}

/** The switch's white knob (MENU_STYLE.settings.track.knob), centred on (cx, cy), `d` across. */
function drawKnob(kit, cx, cy, d, a) {
  const K = M.settings.track.knob, s = kit.scale;
  if (a > 0.001)
    kit.batch.box(cx - d / 2, cy - d / 2, d, d, {
      top: rgba(K.top, a), bottom: rgba(K.bottom, a), radius: d / 2,
      outline: [S.pause.outline.width * s, rgba(K.outline, a)],
      shadow: [K.shadow.offset * s, K.shadow.blur * s, rgba("#000000", K.shadow.opacity * a)],
    });
}

/**
 * The quality's selector (M.settings.selector) in the switch's track,
 * its top-left at (x, y), `tw` wide: a white knob at each end with a dark
 * arrow, the value between them. `quality`: { value (an index of
 * selector.values), previous, change (0 → 1 since the last change), dir
 * (1 forward, -1 back) }: the previous value leaves towards -dir, the new
 * one comes from dir. `held`: "prev" or "next", that knob sinks. Returns
 * the arrows' rectangles.
 */
function drawSelector(kit, x, y, tw, quality, held, a) {
  const W = M.settings.track, C = M.settings.selector, s = kit.scale;
  const th = W.height * s, inset = W.inset * s, d = th - 2 * inset, cy = y + th / 2;
  kit.litBox(x, y, tw, th, th / 2, W.off, false, a);
  const arrows = {};
  for (const [side, dir] of [["prev", -1], ["next", 1]]) {
    const kx = dir < 0 ? x + inset + d / 2 : x + tw - inset - d / 2;
    const sink = held === side ? S.pause.shadow.offset * s * M.button.held.sink : 0;
    drawKnob(kit, kx, cy + sink, d, a);
    // The play icon points right: turned half a turn for « back ».
    if (a > 0.001)
      kit.batch.rotated(dir < 0 ? Math.PI : 0, kx, cy + sink, () =>
        kit.icon("play", kx, cy + sink, d * C.arrow.size, { top: C.arrow.color, opacity: C.arrow.opacity }, a));
    arrows[side] = { x: kx - th / 2, y, w: th, h: th };
  }
  // The value, between the knobs; on a change the old one slides out, the new one in.
  const room = tw - 2 * (inset + d) - 2 * inset, mid = x + tw / 2, shift = C.shift * s;
  const u = clamp01(quality.change ?? 1), k = ease(W.slide.ease, u), dir = quality.dir ?? 1;
  const shown = [[quality.value, (1 - k) * shift * dir, k]];
  if (u < 1 && quality.previous !== undefined) shown.push([quality.previous, -k * shift * dir, 1 - k]);
  for (const [index, dx, alpha] of shown) {
    const text = C.values[index];
    kit.line(text, mid + dx, cy, kit.fit(text, C.size * s, room), { align: "centre", alpha: a * alpha });
  }
  return arrows;
}

/** The settings' buttons under the panel (C32 choice 15 b): the credits open their own screen. */
const SETTINGS_BUTTONS = [
  { id: "credits", color: "violet", icon: "list", label: "Crédits" },
  { id: "back", color: "blue", icon: "back", label: "Retour" },
];

/**
 * The settings (C17 T6, C32 T1), opened by the title's round button: the
 * title, a panel of three rows, « Musique » and « Effets » with a slider
 * of six notches each (0 off to 5; a touch or a drag on the track picks
 * the nearest notch), « Graphismes » with the selector « ‹ Auto › » (a
 * touch on the row or the right arrow goes forward, the left arrow back);
 * the labels in a column on the left, the controls lined up on the right;
 * under the panel a row of two square buttons, « Crédits » (their own
 * screen, drawCredits: C32 choice 15 b, on every screen) and « Retour ».
 * `values`: { music, effects } the sliders' knobs (0 to 5, between while
 * sliding), { quality } as drawSelector takes it. `held`: a row's id (a
 * finger on a slider), "quality-prev", "quality-next", "credits" or
 * "back". Portrait: a centred column; landscape: a column on the left, the
 * plane on the right, tighter rows and a smaller title. Returns the
 * buttons (sliders with their notches' span, the arrows, the selector's
 * row, « Crédits », « Retour »).
 */
export function drawSettings(kit, values, look = SHOWN, held = null) {
  const { area, m, scale } = kit, a = look.alpha, P = M.panel, L = M.settings;
  const cx = kit.wide ? area.left + (area.right - area.left) * 0.3 : kit.centreX;
  const titleSize = M.title.size * scale * (kit.wide ? L.wideTitle : 1), titleCy = area.top + m + titleSize * 0.55;
  kit.titleCentred("Réglages", cx, titleCy + look.dy, titleSize, a);

  const panelW = Math.min(P.width * scale * (kit.wide ? SETTINGS_LAYOUT.wideWidth : SETTINGS_LAYOUT.width), area.right - area.left - 2 * m);
  const pad = P.padding * scale, rowH = (kit.wide ? L.row.wideHeight : L.row.height) * scale;
  const px = cx - panelW / 2, py = titleCy + titleSize * 0.75 + look.dy;
  const panelH = 2 * pad + SETTINGS_ROWS.length * rowH;
  kit.panel(px, py, panelW, panelH, a);
  // The labels' column: as wide as the longest label, at most a share of the panel's inside (it shrinks).
  const inner = panelW - 2 * pad, gap = L.labelGap * scale;
  const labelW = Math.min(inner * SETTINGS_LAYOUT.labelShare, Math.max(...SETTINGS_ROWS.map((r) => kit.measure(r.label, L.row.size * scale))));
  const tx = px + pad + labelW + gap, tw = px + panelW - pad - tx, th = L.track.height * scale;
  const out = [];
  SETTINGS_ROWS.forEach((row, i) => {
    const y = py + pad + i * rowH, ty = y + (rowH - th) / 2;
    kit.line(row.label, px + pad, y + rowH / 2, kit.fit(row.label, L.row.size * scale, labelW), { alpha: a });
    if (row.kind === "slider") {
      const span = drawSlider(kit, tx, ty, tw, values[row.id], held === row.id, a);
      // The track and a little around it, the row's whole height: the label is not part of it.
      out.push({ id: row.id, x: tx - gap / 2, y, w: px + panelW - tx + gap / 2, h: rowH, alpha: a, slider: { ...span, steps: L.slider.steps } });
    } else {
      const side = held === "quality-prev" ? "prev" : held === "quality-next" || held === "quality" ? "next" : null;
      const arrows = drawSelector(kit, tx, ty, tw, values.quality, side, a);
      // The arrows first: a touch elsewhere on the row goes forward.
      out.push({ id: "quality-prev", ...arrows.prev, alpha: a }, { id: "quality-next", ...arrows.next, alpha: a });
      out.push({ id: "quality", x: px, y, w: panelW, h: rowH, alpha: a });
    }
  });

  // « Crédits » and « Retour » in a row under the panel, on every screen.
  const size = kit.squareSize();
  const rowCy = py + panelH + SETTINGS_LAYOUT.buttonBelow * scale + size / 2 - look.dy;
  out.push(...kit.row(cx, rowCy, SETTINGS_BUTTONS, look, held));
  return { buttons: out, range: 0 };
}

/* ------------------------------------------------------------------ the news (C13 T5) */

/**
 * CHANGELOG.md's lines as the game's parser reads them
 * (game/view/src/changelog.cpp): [kind, text, date, upcoming], kind
 * "section", "version", "item" or "text"; a line that is not a heading or
 * an item continues the last item or paragraph.
 */
export function parseChangelog(markdown) {
  const lines = [];
  let upcoming = false, open = null;
  for (const raw of markdown.split("\n")) {
    const line = raw.replace(/\r$/, "").trim();
    if (!line || line.startsWith("# ")) open = null;
    else if (line.startsWith("## ")) {
      const heading = line.slice(3).trim(), dated = heading.match(/^(.*?)\s*\(([0-9/]+)\)$/);
      upcoming = !dated && heading === "À venir";
      lines.push(dated ? ["version", dated[1], dated[2], false] : ["section", heading, "", upcoming]);
      open = null;
    } else if (line.startsWith("- ") || line.startsWith("* ")) lines.push((open = ["item", line.slice(2).trim(), "", upcoming]));
    else if (open) open[1] += ` ${line}`;
    else lines.push((open = ["text", line, "", upcoming]));
  }
  return lines;
}

/** `text` cut at its spaces into lines of at most `width` points at `size`. */
function wrapText(kit, text, size, width) {
  const out = [];
  let current = "";
  for (const word of text.split(" ")) {
    const tried = current ? `${current} ${word}` : word;
    if (current && kit.measure(tried, size) > width) {
      out.push(current);
      current = word;
    } else current = tried;
  }
  if (current) out.push(current);
  return out;
}

/**
 * The news: the title, « Version x », a panel of the changelog wrapped
 * (sections and versions as headings, the date under a version, items with
 * a yellow bullet, « À venir » in light blue), scrolled by `scroll` points
 * and fading at an edge with more beyond, « Retour ». The panel's text is
 * flat (no outline nor shadow), as in the game, to fit the batch.
 */
export function drawNews(kit, version, lines, scroll, look = SHOWN, held = null) {
  const { area, m, scale, batch } = kit, a = look.alpha, P = M.panel, N = M.news;
  const cx = kit.wide ? area.left + (area.right - area.left) * 0.3 : kit.centreX;
  const back = { id: "back", color: "blue", icon: "back", label: "Retour" };
  const size = kit.squareSize(), hang = kit.labelHang();
  const titleSize = M.title.size * scale, titleCy = area.top + m + titleSize * 0.55;
  kit.titleCentred("Nouveautés", cx, titleCy + look.dy, titleSize, a);
  const versionCy = titleCy + titleSize * 0.75;
  if (version) kit.line(`Version ${version}`, cx, versionCy + look.dy, M.label.size * scale, { align: "centre", alpha: a, color: M.label.color });

  const panelW = Math.min(N.width * scale, area.right - area.left - 2 * m);
  const pad = P.padding * scale, inner = panelW - 2 * pad;
  const bullet = N.bullet.size * scale, indent = bullet + N.bullet.gap * scale;
  // The rows: [text, size, colour, x offset, bullet?, gap before].
  const rows = [];
  for (const [kind, text, date, upcoming] of lines) {
    const heading = kind === "section" || kind === "version";
    const s = (heading ? N.text.heading : N.text.body) * scale;
    const color = kind === "section" && upcoming ? N.upcoming : heading ? M.heading.color : upcoming && kind === "item" ? M.label.color : S.text.color;
    const x = kind === "item" ? indent : 0;
    wrapText(kit, text, s, inner - x).forEach((part, i) =>
      rows.push([part, s, color, x, kind === "item" && i === 0, i === 0 ? (heading && rows.length ? N.text.headingGap * scale : kind === "item" ? N.itemGap * scale : 0) : 0]));
    if (kind === "version" && date) rows.push([date, N.text.date * scale, M.label.color, 0, false, 0]);
  }
  const heights = rows.map(([, s, , , , gap]) => s * N.text.lineHeight + gap);
  const total = heights.reduce((x, y) => x + y, 0);
  const top = versionCy + M.label.size * scale * 1.2;
  const bottomLimit = kit.wide ? area.bottom - m : area.bottom - m - hang - size - 16 * scale;
  // At most 560 points high (NewsTuning::max_list): the lines in sight fit the batch.
  const listH = Math.max(0, Math.min(total, bottomLimit - top - 2 * pad, 560 * scale));
  const range = Math.max(0, total - listH);
  scroll = Math.min(range, Math.max(0, scroll));
  const px = cx - panelW / 2, py = top + look.dy;
  kit.panel(px, py, panelW, listH + 2 * pad, a);
  const fade = M.credits.fade * scale, listTop = py + pad, listBottom = listTop + listH;
  let y = listTop - scroll;
  rows.forEach(([text, s, color, x, dot, gap], i) => {
    const cy = y + gap + (s * N.text.lineHeight) / 2;
    y += heights[i];
    if (cy < listTop - s || cy > listBottom + s) return; // only the rows in sight
    const shown = clamp01((cy - listTop) / Math.max(Math.min(fade, scroll), 1e-3)) *
      clamp01((listBottom - cy) / Math.max(Math.min(fade, range - scroll), 1e-3));
    if (shown <= 0) return;
    const alpha = a * shown;
    if (dot) batch.box(px + pad, cy - bullet / 2, bullet, bullet, { top: rgba(N.bullet.color, alpha), radius: bullet / 2 });
    batch.text(text, px + pad + x, cy + (kit.cap * s) / 2, s, { color: rgba(color, alpha) });
  });
  const bx = kit.wide ? px + panelW + M.button.gap * scale : cx - size / 2;
  const by = kit.wide ? py + listH + 2 * pad - size - hang : py + listH + 2 * pad + 16 * scale;
  const button = kit.square("back", bx, by, back, { held: held === "back", alpha: a });
  return { buttons: [button], range };
}

/* ------------------------------------------------------------------ the shop (C15 T2) */

/**
 * The shop's look and layout (C15 T2, validated): in the charter since T5
 * (MENU_STYLE.shop, copied in the game's kMenuStyle.shop), the craft's
 * carousel with it since C33 T5.
 */
export const SHOP_STYLE = M.shop;

/** The coins' pill at the top right, as on the title's bar (drawTopBar): the balance. Returns its rectangle. */
function balancePill(kit, coins, a, dy, pop = 0, withTabs = false) {
  const B = M.topBar, s = kit.scale, area = kit.area;
  const bh = B.height * s, pad = B.padding * s, icon = B.icon * s, text = String(coins);
  const room = area.right - (kit.wide ? kit.centreX : area.left) - 3 * kit.m;
  const textRoom = Math.max(1, room * 0.49 - 2 * pad - icon - B.gap * s);
  const size = withTabs ? kit.fit(text, B.size * s, textRoom, true) : B.size * s;
  const w = pad + icon + B.gap * s + kit.measure(text, size, true) + pad;
  const x = area.right - kit.m - w, y = area.top + kit.m + dy, cy = y + bh / 2;
  kit.pill(x, y, w, bh, a);
  kit.coin(x + pad + icon / 2, cy, icon * (1 + pop), a);
  kit.line(text, x + pad + icon + B.gap * s, cy, size * (1 + pop * 0.5), { alpha: a, tabular: true });
  return { x, y, w, h: bh, coin: { x: x + pad + icon / 2, y: cy } };
}

/**
 * A wide button lit like the square ones, centred content: our coin (if
 * `coin`) then `text`, in white with the charter's outline. Returns its
 * rectangle for the touches.
 */
function wideButton(kit, id, x, y, bw, bh, colors, { text, coin = false, size, alpha = 1 }, held, a) {
  const sink = kit.litBox(x, y, bw, bh, bh * 0.3, colors, held === id, a);
  const icon = size * 1.1, gap = 8 * kit.scale;
  const width = (coin ? icon + gap : 0) + kit.measure(text, size, true);
  const left = x + bw / 2 - width / 2, cy = y + sink + bh / 2;
  if (coin) kit.coin(left + icon / 2, cy, icon, a * alpha);
  kit.line(text, left + (coin ? icon + gap : 0), cy, size, { alpha: a * alpha, tabular: true });
  return { id, x, y, w: bw, h: bh, alpha: a };
}

/** Three dots: a livery's main colour, accent and body, centred on (cx, cy). */
function swatches(kit, colors, cx, cy, a) {
  const W = SHOP_STYLE.swatch, s = kit.scale, d = W.size * s, gap = W.gap * s;
  [colors.stripe, colors.accent, colors.body].forEach((color, i) => {
    const x = cx + (i - 1) * (d + gap);
    kit.batch.box(x - d / 2, cy - d / 2, d, d, { top: rgba(color, a), radius: d / 2, outline: [W.outline * s, rgba(S.pause.outline.color, a)] });
  });
}

/** A padlock `size` tall centred on (cx, cy): a ring, then the body (C33 T5, ShopScreen::padlock). */
function padlock(kit, cx, cy, size, a) {
  const L = SHOP_STYLE.crafts.lock, s = kit.scale, outline = [Math.max(1, 1.5 * s), rgba(L.outline, a)];
  const rw = size * 0.52, rh = size * 0.62, bw = size * 0.78, bh = size * 0.58;
  kit.batch.box(cx - rw / 2, cy - size / 2, rw, rh, { radius: rw / 2, border: [size * 0.13, rgba(L.shackle, a)], outline });
  kit.batch.box(cx - bw / 2, cy + size / 2 - bh, bw, bh, { top: rgba(L.body, a), radius: size * 0.12, outline });
}

/**
 * C33 T5: the craft like a carousel (ShopScreen::draw_crafts): its name in
 * the titles' look at the top of its room, a chip (padlock, coin, price)
 * beside it while it is not bought, a dot per craft. `crafts`: [{ name,
 * price, owned }]. Returns the room's new top.
 */
function drawCrafts(kit, crafts, chosen, room, top, a) {
  const D = SHOP_STYLE.crafts, s = kit.scale, craft = crafts[chosen], cx = (room.left + room.right) / 2;
  const chipH = D.chip.height * s, chipSize = D.chip.size * s, text = String(craft.price);
  const chipW = craft.owned ? 0 : 2 * D.chip.padding * s + chipH * 0.55 + 2 * D.chip.gap * s + chipSize * 1.05 + kit.measure(text, chipSize, true);
  const beside = craft.owned ? 0 : chipW + D.gap * s * 1.5;
  const size = kit.fit(craft.name, D.name * s, room.right - room.left - beside);
  const nameW = kit.measure(craft.name, size), group = nameW + beside, nameH = size * kit.cap;
  const nameCy = top + nameH / 2;
  kit.titleCentred(craft.name, cx - group / 2 + nameW / 2, nameCy, size, a, { tilt: 0 });
  if (!craft.owned) {
    const x0 = cx + group / 2 - chipW, lock = chipH * 0.55;
    kit.pill(x0, nameCy - chipH / 2, chipW, chipH, a);
    let x = x0 + D.chip.padding * s;
    padlock(kit, x + lock / 2, nameCy, lock, a);
    x += lock + D.chip.gap * s;
    kit.coin(x + (chipSize * 1.05) / 2, nameCy, chipSize * 1.05, a);
    x += chipSize * 1.05 + D.chip.gap * s;
    kit.line(text, x, nameCy, chipSize, { alpha: a, tabular: true });
  }
  const dot = D.dot.size * s, gap = D.dot.gap * s, dotsCy = top + Math.max(nameH, chipH) + D.gap * s + dot / 2;
  const left = cx - (crafts.length * dot + (crafts.length - 1) * gap) / 2;
  crafts.forEach((_, i) => kit.batch.box(left + i * (dot + gap), dotsCy - dot / 2, dot, dot, {
    top: rgba(S.text.color, a * (i === chosen ? 1 : D.dot.off)), radius: dot / 2,
    outline: [Math.max(1, 1.5 * s), rgba(S.pause.outline.color, a * (i === chosen ? 1 : D.dot.off))],
  }));
  return dotsCy + dot / 2 + D.gap * s;
}

/** The carousel's arrows on the room's sides, half-way down; dimmed past the ends. Returns their buttons. */
function drawArrows(kit, crafts, chosen, room, a, held) {
  const D = SHOP_STYLE.crafts, s = kit.scale, d = D.arrow * s, cy = (room.top + room.bottom) / 2, out = [];
  for (const [id, dir] of [["craft-prev", -1], ["craft-next", 1]]) {
    const there = dir < 0 ? chosen > 0 : chosen + 1 < crafts.length, al = a * (there ? 1 : 0.35);
    const x = dir < 0 ? room.left : room.right - d;
    const sink = kit.litBox(x, cy - d / 2, d, d, d / 2, M.button.colors.blue, there && held === id, al);
    if (al > 0.001)
      kit.batch.rotated(dir < 0 ? Math.PI : 0, x + d / 2, cy + sink, () =>
        kit.icon("play", x + d / 2, cy + sink, d * M.button.icon.size, { top: M.button.icon.color, opacity: M.button.icon.opacity }, al));
    if (there) out.push({ id, x, y: cy - d / 2, w: d, h: d, alpha: a });
  }
  return out;
}

// C45: retain the C43 prices pending review.
export const UPGRADE_PRICES = [0, 150, 300, 550, 1000, 1500];
const BONUSES = [
  ["afterburner", "Postcombustion", "Survolez les obstacles à pleine vitesse.", 12],
  ["magnet", "Aimant", "Attirez les pièces des trois couloirs.", 20],
  ["timesTwo", "Score ×2", "Doublez les points gagnés en vol.", 20],
  ["superJump", "Super-saut", "Sautez plus haut pour atteindre les toits.", 20],
  ["shield", "Bouclier", "Absorbez un seul choc avant la fin.", 30],
];

function bonusDuration(index, level) {
  const [kind, , , base] = BONUSES[index];
  return base + (level - 1) * (kind === "afterburner" ? 2 : level);
}

// C47: the Hangar sets the duration, never the one-flight price.
const DEPARTURE = [
  { kind: "timesTwo", name: "Score ×2", price: 50 },
  { kind: "afterburner", name: "Jetpack", price: 150 },
];

export function departure(levels, selected, balance) {
  const offers = DEPARTURE.map(({ kind, name, price }) => {
    const index = BONUSES.findIndex(([key]) => key === kind);
    return { kind, name, price, selected: selected.has(kind), duration: bonusDuration(index, levels[index]) };
  });
  const total = offers.reduce((sum, offer) => sum + (offer.selected ? offer.price : 0), 0);
  return { offers, total, balance, remaining: balance - total };
}

const PREPARE = "Préparer le vol";
const prepareHeight = (kit) => Math.max(44, M.topBar.height * kit.scale);
function prepareButton(kit, cx, y, held, a) {
  const { scale: s } = kit;
  return wideButton(kit, "prepare", cx - 95 * s, y, 190 * s, prepareHeight(kit), M.button.colors.blue,
    { text: PREPARE, size: 19 * s }, held, a);
}

function departureOffer(kit, offer, x, y, w, h, held, a) {
  const { kind, name, price, selected, duration } = offer;
  const { scale: s, batch } = kit, id = "offer:" + kind;
  const sink = kit.litBox(x, y, w, h, 16 * s, selected ? M.button.colors.green : M.button.colors.blue, held === id, a);
  const cy = y + h / 2 + sink, face = 46 * s, left = x + face + 20 * s, mark = x + w - 24 * s;
  bonusFace(kit, kind, x + 12 * s + face / 2, cy, face, a);
  const coin = M.label.size * s, right = mark - 26 * s;
  kit.coin(right - coin / 2, cy, coin, a);
  const priceW = kit.line(String(price), right - coin - 4 * s, cy, coin, { alpha: a, align: "right", tabular: true });
  const size = kit.fit(name, M.button.label.size * s, right - coin - priceW - 12 * s - left);
  kit.line(name, left, cy - 11 * s, size, { alpha: a, color: M.button.label.color });
  kit.line(duration + " s", left, cy + 12 * s, 18 * s, { alpha: a, tabular: true });
  kit.pill(mark - 13 * s, cy - 13 * s, 26 * s, 26 * s, a);
  if (selected) {
    const stroke = { top: rgba(S.text.color, a), radius: 2 * s };
    batch.rotated(-Math.PI / 4, mark, cy, () => {
      batch.box(mark - 8 * s, cy - 6 * s, 4 * s, 10 * s, stroke);
      batch.box(mark - 8 * s, cy, 17 * s, 4 * s, stroke);
    });
  } else kit.icon("plus", mark, cy, 15 * s, { top: S.text.color }, a);
  return { id, x, y, w, h, alpha: a };
}

/** One ordinary flight. In landscape the receipt and actions sit beside the offers. */
export function drawPrepare(kit, { offers, total, balance, remaining }, look, held) {
  const { area, scale: s, wide, m } = kit, a = look.alpha;
  const width = Math.min(374 * s, (area.right - area.left - 2 * m - (wide ? m : 0)) / (wide ? 2 : 1));
  const gap = 12 * s, offset = wide ? (width + m) / 2 : 0;
  const left = kit.centreX - offset, right = kit.centreX + offset;
  const offerH = 72 * s, listH = 100 * s + 2 * offerH + gap;
  const buttonH = Math.max(44, 54 * s), receiptH = 174 * s + gap + buttonH;
  const top = kit.centreY + look.dy - (wide ? listH : listH + gap + receiptH) / 2;
  const summary = wide ? kit.centreY + look.dy - receiptH / 2 : top + listH + gap;
  const centre = { align: "centre", alpha: a };
  kit.veil(a);
  kit.titleCentred(PREPARE, left, top + 18 * s, kit.fit(PREPARE, M.title.size * s, width - gap), a);
  const subtitle = "Pour ce vol uniquement";
  kit.line(subtitle, left, top + 73 * s, kit.fit(subtitle, M.label.size * s, width - 2 * gap), centre);
  const buttons = offers.map((offer, i) => departureOffer(kit, offer, left - width / 2,
    top + 100 * s + i * (offerH + gap), width, offerH, held, a));

  const x = right - width / 2, poor = remaining < 0;
  kit.panel(x, summary, width, 174 * s, a);
  const amount = (label, value, y, color = S.text.color) => {
    const cy = summary + y * s, size = M.label.size * s, pad = M.panel.padding * s;
    const textW = kit.line(label, x + pad, cy, size, { color, alpha: a });
    const number = String(value), room = width - 2 * pad - textW - size - gap;
    kit.line(number, x + width - pad - size - 5 * s, cy, kit.fit(number, size, room, true),
      { color, alpha: a, tabular: true, align: "right" });
    kit.coin(x + width - pad - size / 2, cy, size, a);
  };
  amount("Solde", balance, 25);
  amount("Total", total, 56);
  amount(poor ? "Il manque" : "Après achat", Math.abs(remaining), 87,
    poor ? M.button.label.color : SHOP_STYLE.status.equippedColor);
  const warning = total ? "Hors classement public" : "Départ gratuit";
  kit.line(warning, right, summary + 122 * s, kit.fit(warning, M.label.size * s, width - 2 * gap),
    { ...centre, color: M.button.label.color });
  const record = total ? "Record personnel conservé" : "Classement avec un compte";
  kit.line(record, right, summary + 149 * s, kit.fit(record, 18 * s, width - 2 * gap), { ...centre, color: M.label.color });

  const y = summary + receiptH - buttonH, cancelW = (width - gap) * 0.34;
  buttons.push(wideButton(kit, "cancel", x, y, cancelW, buttonH, M.button.colors.violet,
    { text: "Annuler", size: kit.fit("Annuler", M.label.size * s, cancelW - gap) }, held, a));
  const label = total ? "Décoller · " + total + " pièces" : "Décoller gratuitement", w = width - cancelW - gap;
  const action = wideButton(kit, "depart", x + cancelW + gap, y, w, buttonH,
    poor ? M.settings.track.off : M.button.colors.green,
    { text: label, size: kit.fit(label, M.label.size * s, w - 1.5 * gap, true) }, held, a);
  if (!poor) buttons.push(action);
  return buttons;
}

function shopTabs(kit, bonus, pill, a, held) {
  const { scale: s, m } = kit;
  const left = kit.wide ? kit.centreX + m : kit.area.left + m;
  const gap = 6 * s, h = pill.h, w = Math.min(228 * s, pill.x - left - m);
  const x = kit.wide ? pill.x - w - m : left;
  return ["Appareils", "Bonus"].map((text, i) => {
    const id = i ? "tab-bonus" : "tab-craft", active = bonus === !!i;
    const bw = (w - gap) * (i ? 0.41 : 0.59), bx = i ? x + w - bw : x;
    const size = kit.fit(text, M.label.size * s, Math.max(0, bw - 14 * s));
    const sink = kit.litBox(bx, pill.y, bw, h, h * 0.3,
      active ? M.button.colors.blue : M.settings.track.off, held === id, a);
    kit.line(text, bx + bw / 2, pill.y + h / 2 + sink, size, { alpha: a, align: "centre",
      color: active ? M.button.label.color : S.text.color, outline: [M.title.outline.width, M.title.outline.color] });
    return { id, x: bx, y: pill.y, w: bw, h, alpha: a };
  });
}

// The HUD's five faces, without their countdown.
function bonusFace(kit, kind, x, y, d, a) {
  const { batch, scale: s } = kit, colors = S.powerUps.kinds[kind], size = d / 2;
  const ink = S.powerUps.symbol, outline = [ink.outline.width * s, ink.outline.color];
  batch.box(x - d / 2, y - d / 2, d, d, { top: rgba(colors.top, a), bottom: rgba(colors.bottom, a),
    radius: d / 2, border: [2 * s, rgba(S.powerUps.face.border.color, a)] });
  const symbol = (icon, factor = 1) => kit.icon(icon, x, y, size * factor, { top: ink.color, outline }, a);
  if (kind === "afterburner") symbol("flame");
  if (kind === "magnet") symbol("magnet", 1.15);
  if (kind === "timesTwo") kit.line("×2", x, y, size * 0.95, { alpha: a, align: "centre" });
  if (kind === "superJump") batch.rotated(Math.PI / 2, x, y, () => symbol("back"));
  if (kind === "shield") batch.star(x, y, size * 1.1, { top: rgba(ink.color, a), bottom: rgba(ink.color, a),
    inner: S.score.star.inner, outline: [outline[0], rgba(outline[1], a)] });
}

function bonusGauges(kit, shop, x, cy, width, height, level, selected, a) {
  const s = kit.scale, gap = 3 * s, step = (width + gap) / 6;
  for (let j = 0; j < 6; ++j) {
    const bx = x + j * step, y = cy - height / 2;
    progressBar(kit, bx, y, step - gap, height, j < level ? 1 : 0, a);
    if (selected && j === level)
      kit.batch.box(bx, y, step - gap, height, { top: rgba(M.button.label.color, 0), radius: height / 2,
        border: [1.8 * s, rgba(M.button.label.color, a)] });
    if (selected && j + 1 === level && shop.now - shop.upgraded < 0.45) {
      const glow = (1 - clamp01((shop.now - shop.upgraded) / 0.45)) ** 2;
      kit.batch.box(bx, y, step - gap, height, { top: rgba(S.text.color, glow * 0.8 * a),
        bottom: rgba(M.button.label.color, glow * a), radius: height / 2 });
    }
  }
}

function drawBonuses(kit, shop, pill, out, look, held) {
  const { scale: s, m, area, wide, batch } = kit, a = look.alpha;
  const yellow = M.button.label.color, green = SHOP_STYLE.status.equippedColor;
  const W = area.right - area.left, gap = X.panel.gap * s;
  const width = wide ? Math.min(X.panel.wideWidth * s, W / 2 - 1.5 * m) : Math.min(X.panel.width * s, W - 2 * m);
  const offset = wide ? (width + m) / 2 : 0, listX = kit.centreX - offset, detailX = kit.centreX + offset;
  const top = pill.y + pill.h + gap, bottom = area.bottom - m + look.dy;
  const size = kit.squareSize(), buttonGap = Math.min(M.button.gap * s, width * 0.09);
  const buttonY = bottom - kit.labelHang() - size / 2;
  const aw = Math.min(X.challenge.width * s, width - buttonGap - size), ah = X.challenge.height * s;
  const left = detailX - (size + buttonGap + aw) / 2;
  const room = buttonY - size / 2 - gap - top;
  const detailH = wide ? Math.min(154 * s, room) : Math.min(96 * s, room * 0.22);
  const first = wide ? area.top + m + look.dy : top, available = wide ? bottom - first : room - detailH - gap;
  const titleRoom = Math.min(72 * s, available - 304 * s), titleH = titleRoom >= 46 * s ? titleRoom : 0;
  const listH = Math.min(available - titleH, (X.row.height * 5 + 16) * s);
  const listY = first + (available - listH + titleH) / 2;
  if (titleH) kit.titleCentred("Bonus", listX, listY - titleH * 0.56, titleH * 0.72, a);
  kit.panel(listX - width / 2, listY, width, listH, a);

  const pad = 8 * s, row = (listH - 2 * pad) / 5, face = Math.min(44 * s, row * 0.72);
  const rowX = listX - width / 2 + pad, end = listX + width / 2 - 2 * pad;
  const gaugeX = rowX + face + X.row.gap * s + pad, gaugeH = Math.min(X.bar.height * s, row * 0.22);
  const chosen = shop.bonusIndex;
  BONUSES.forEach(([kind, name], i) => {
    const level = shop.levels[i], price = UPGRADE_PRICES[level], active = i === chosen;
    const id = "bonus:" + i, y = listY + pad + i * row, cy = y + row / 2, rowH = row - 2 * s;
    if (active || held === id) batch.box(rowX, y + s, width - 2 * pad, rowH, {
      top: rgba(M.button.colors.blue.top, a * 0.28), bottom: rgba(M.button.colors.blue.bottom, a * 0.18), radius: 16 * s });
    bonusFace(kit, kind, rowX + pad + face / 2, cy, face, a);
    const gaugeY = cy + Math.min(14 * s, row * 0.21);
    bonusGauges(kit, shop, gaugeX, gaugeY, end - 74 * s - gaugeX, gaugeH, level, active, a);
    const nameY = cy - Math.min(12 * s, rowH * 0.19), em = Math.min(X.row.text * s, rowH * 0.36);
    const timeW = kit.line(bonusDuration(i, level) + " s", end, nameY, em,
      { alpha: a, align: "right", color: M.label.color, tabular: true });
    kit.line(name, gaugeX, nameY, kit.fit(name, em, end - timeW - 8 * s - gaugeX),
      { alpha: a, color: active ? yellow : S.text.color });
    const amount = Math.min(em, X.bar.count * s), coin = amount * 1.12;
    if (price) kit.coin(end - coin / 2, gaugeY, coin, a);
    kit.line(price ? String(price) : "MAX", end - (price ? coin + 4 * s : 0), gaugeY, amount,
      { alpha: a, align: "right", tabular: !!price, color: price ? S.text.color : green });
    out.push({ id, x: rowX, y: y + s, w: width - 2 * pad, h: rowH, alpha: a });
  });

  const [, name, desc] = BONUSES[chosen], level = shop.levels[chosen], price = UPGRADE_PRICES[level];
  const duration = bonusDuration(chosen, level), poor = shop.balance < price;
  const next = price ? bonusDuration(chosen, level + 1) : duration;
  const change = price ? `${duration} s  à  ${next} s   (+${next - duration} s)` : `${duration} s`;
  const detailY = wide ? top + (room - detailH) / 2 : listY + listH + gap;
  kit.panel(detailX - width / 2, detailY, width, detailH, a);
  const text = (value, fraction, em, color) => kit.line(value, detailX, detailY + detailH * fraction,
    kit.fit(value, Math.min(em * s, detailH * 0.24), width - 24 * s), { alpha: a, color, align: "centre" });
  const head = wide ? 0.26 : 0, step = (1 - head) / (poor ? 3 : 2);
  if (wide) text(name, 0.18, X.header.size, yellow);
  text(desc, head + step * 0.58, 17, S.text.color);
  text(change, head + step * 1.45, 24, green);
  if (poor) text(SHOP_STYLE.action.missing + (price - shop.balance) + " pièces", head + step * 2.41, 17, yellow);
  out.push(kit.square("back", left, buttonY - size / 2, { color: "blue", icon: "back", label: "Retour" }, { held: held === "back", alpha: a }));
  const label = price ? "Améliorer " + price : "Niveau max.";
  const action = wideButton(kit, "buy", left + size + buttonGap, buttonY - ah / 2, aw, ah,
    !price || poor ? M.settings.track.off : M.button.colors.green,
    { text: label, coin: !!price, size: kit.fit(label, 22 * s, aw - (price ? 46 : 14) * s, true) }, held, a);
  if (price && !poor) out.push(action);
  const offer = { name: name + " · Niveau " + (level + 1), price, change };
  return { buttons: shop.confirm ? drawConfirm(kit, shop, offer, shop.confirm, held) : out, plane: shop.plane };
}

/**
 * The shop (C15 decisions 6 to 9; C33 T5 for the craft), opened by the
 * title's « Hangar »: two tabs and the balance in the top bar (the tabs
 * beside the balance in landscape), the craft like a carousel (drawCrafts,
 * drawArrows) in its room, the plane of the title wearing the livery
 * looked at (the page's 3D; this returns where it should sit), the
 * livery's name and tier, a strip of cards (the looked-at one grows; a
 * craft's three all shown, still), « Retour » and the action: the price to
 * buy, greyed with how many coins are missing, or « Équipée »; a craft not
 * bought first, its name in the action, its cards locked. A touch on an
 * owned card wears it at once (decision 9). Buying asks first (decision
 * 8): a veil, a card « Acheter ? » with the balance after, « Annuler » and
 * « Acheter ». Portrait: a column, the craft between its name and the
 * livery's; landscape: the livery's column on the left, the craft on the
 * right.
 *
 * `shop`: { entries: [{ id, name, tier, price, colors }], owned (Set),
 * equipped, selected (index), balance, scroll (the card in the middle, a
 * float index), crafts (null or [{ name, price, owned }]), craft (index),
 * loading (bool), unavailable (bool), confirm (null or a presence) }.
 * Returns { buttons, strip, plane: the room's centre as a share of the
 * screen's height (portrait) or null, room }.
 */
export function drawShop(kit, shop, look = SHOWN, held = null) {
  const { area, m, scale: s, batch } = kit, a = look.alpha, St = SHOP_STYLE, C = St.card, dy = look.dy;
  const W = area.right - area.left;
  const entry = shop.entries[shop.selected];
  const crafts = shop.crafts && shop.crafts.length > 1 ? shop.crafts : null;
  const locked = crafts ? !crafts[shop.craft].owned : false;
  const owned = !locked && shop.owned.has(entry.id);
  const cost = locked ? crafts[shop.craft].price : entry.price, poor = !owned && shop.balance < cost;
  const pill = balancePill(kit, shop.balance, a, dy, 0, true);
  const out = shopTabs(kit, shop.bonus, pill, a, held);
  if (shop.bonus) return drawBonuses(kit, shop, pill, out, look, held);
  const cx = kit.wide ? area.left + W * 0.27 : kit.centreX;
  const columnW = kit.wide ? W * 0.5 : W - 2 * m;

  // From the bottom: « Retour » and the action, side by side.
  const size = kit.squareSize(), hang = kit.labelHang(), A = St.action;
  const rowCy = area.bottom - m - hang - size / 2 + dy;
  const aw = Math.min(A.width * s, columnW - size - M.button.gap * s), ah = A.height * s;
  const rowLeft = cx - (size + M.button.gap * s + aw) / 2;
  out.push(kit.square("back", rowLeft, rowCy - size / 2, { color: "blue", icon: "back", label: "Retour" }, { held: held === "back", alpha: a }));
  const ax = rowLeft + size + M.button.gap * s, ay = rowCy - ah / 2, actionSize = A.size * s;
  const missingSize = M.label.size * s, missingCy = ay - missingSize * 0.9;
  if (owned) {
    kit.pill(ax, ay, aw, ah, a, ah * 0.3);
    kit.line(St.status.equipped, ax + aw / 2, ay + ah / 2, actionSize, { align: "centre", alpha: a, color: St.status.equippedColor });
  } else if (locked) {
    // A craft not bought: « Acheter l'appareil » over the action, its name over the price in it.
    const colors = poor ? M.settings.track.off : M.button.colors.green, dim = poor ? St.status.poor : 1;
    const sink = kit.litBox(ax, ay, aw, ah, ah * 0.3, colors, !poor && held === "buy", a);
    const name = crafts[shop.craft].name, small = kit.fit(name, actionSize * 0.62, aw - 24 * s);
    kit.line(name, ax + aw / 2, ay + sink + ah * 0.3, small, { align: "centre", alpha: a * dim });
    const number = actionSize * 0.82, icon = number * 1.1, text = String(cost);
    const tw = icon + 8 * s + kit.measure(text, number, true), left = ax + aw / 2 - tw / 2, py = ay + sink + ah * 0.68;
    kit.coin(left + icon / 2, py, icon, a * dim);
    kit.line(text, left + icon + 8 * s, py, number, { alpha: a * dim, tabular: true });
    if (!poor) {
      kit.line(St.crafts.buy, ax + aw / 2, missingCy, missingSize, { align: "centre", alpha: a, color: M.label.color });
      out.push({ id: "buy", x: ax, y: ay, w: aw, h: ah, alpha: a });
    }
  } else if (poor) {
    wideButton(kit, "buy", ax, ay, aw, ah, M.settings.track.off, { text: String(cost), coin: true, size: actionSize, alpha: St.status.poor }, null, a);
  } else out.push(wideButton(kit, "buy", ax, ay, aw, ah, M.button.colors.green, { text: String(cost), coin: true, size: actionSize }, held, a));
  // What is missing, over the greyed price (a slot kept, so nothing moves).
  if (poor) {
    const text = `${A.missing}${cost - shop.balance}`, icon = missingSize * 1.05;
    const w = kit.measure(text, missingSize, true) + 6 * s + icon;
    kit.line(text, ax + aw / 2 - w / 2, missingCy, missingSize, { alpha: a, color: M.label.color, tabular: true });
    kit.coin(ax + aw / 2 + w / 2 - icon / 2, missingCy, icon, a);
  }

  // The strip of cards over it: the card looked at in the middle, the
  // others fading at the edges; all of them still when they fit (≥ 0.75).
  let ch = (kit.wide ? C.wideHeight : C.height) * s, cw = C.width * s, step = cw + C.gap * s;
  const n = shop.entries.length, fit = columnW / ((n - 1) * step + cw * C.selected.grow), fixed = fit >= 0.75;
  if (fixed) [ch, cw, step] = [ch, cw, step].map((v) => v * Math.min(1, fit));
  const scroll = fixed ? (n - 1) / 2 : shop.scroll;
  const stripCy = missingCy - missingSize * 0.9 - 6 * s - (ch * C.selected.grow) / 2;
  const P = S.pill, pad = C.padding * s, nameSize = St.name.size * s, statusSize = St.status.size * s;
  shop.entries.forEach((e, i) => {
    const centre = cx + (i - scroll) * step, d = Math.abs(centre - cx);
    const f = fixed ? 1 : clamp01((columnW / 2 - d) / (cw / 2)); // gone when half out of the strip
    if (f <= 0.01) return;
    const k = i === shop.selected ? C.selected.grow : 1, w = cw * k, h = ch * k, x = centre - w / 2, y = stripCy - h / 2, al = a * f;
    batch.box(x, y, w, h, {
      top: rgba(P.top, M.panel.opacity * al), bottom: rgba(P.bottom, M.panel.opacity * al), radius: C.radius * s,
      border: i === shop.selected ? [C.selected.border * s, rgba(C.selected.color, al)] : [P.border.width * s, rgba(P.border.color, P.border.opacity * al)],
      shadow: [P.shadow.offset * s, P.shadow.blur * s, rgba(P.shadow.color, P.shadow.opacity * al)],
    });
    swatches(kit, e.colors, centre, y + pad * k + (St.swatch.size * s) / 2, al);
    kit.line(e.name, centre, y + h / 2 + 2 * s, kit.fit(e.name, nameSize, w - 2 * pad), { align: "centre", alpha: al });
    const sy = y + h - pad - (statusSize * kit.cap) / 2;
    const word = (text, color) => kit.line(text, centre, sy, kit.fit(text, statusSize * 0.85, w - pad), { align: "centre", alpha: al, color });
    if (locked && e.price === 0) word(St.crafts.included, M.label.color);
    else if (locked) padlock(kit, centre, sy, statusSize * 0.95, al);
    else if (e.id === shop.equipped) word(St.status.equipped, St.status.equippedColor);
    else if (shop.owned.has(e.id)) word(St.status.owned, M.label.color);
    else {
      const icon = statusSize, text = String(e.price), tw = icon + 5 * s + kit.measure(text, statusSize, true);
      const dim = shop.balance < e.price ? St.status.poor : 1;
      kit.coin(centre - tw / 2 + icon / 2, sy, icon, al * dim);
      kit.line(text, centre + tw / 2, sy, statusSize, { align: "right", alpha: al * dim, tabular: true });
    }
    out.push({ id: `card:${i}`, x, y, w, h, alpha: f > 0.5 ? a : 0 });
  });
  const strip = { x: cx - columnW / 2, y: stripCy - ch / 2, w: columnW, h: ch, step, fixed };

  // The livery looked at, over the strip: its name and tier (shrunk under the top in landscape).
  const D = St.detail, tierSize = D.tier * s;
  let detailSize = kit.fit(entry.name, D.size * s, columnW);
  const tierCy = strip.y - (ch * (C.selected.grow - 1)) / 2 - D.gap * s - tierSize * 0.6;
  let nameCy = tierCy - tierSize * 0.7 - D.gap * s - detailSize * kit.cap * 0.5;
  const ceiling = area.top + m + dy;
  if (kit.wide && nameCy - (detailSize * kit.cap) / 2 < ceiling) {
    const fitted = Math.max(D.size * s * 0.75, detailSize - (ceiling - (nameCy - (detailSize * kit.cap) / 2)) / kit.cap);
    nameCy += ((detailSize - fitted) * kit.cap) / 2;
    detailSize = fitted;
  }
  kit.titleCentred(entry.name, cx, nameCy, detailSize, a, { tilt: 0 });
  kit.line(entry.tierName, cx, tierCy, tierSize, { align: "centre", alpha: a, color: St.tiers[entry.tier] });

  // The craft's room: between the top bar and the livery's name (portrait), right of the column (landscape).
  const room = {
    left: kit.wide ? cx + columnW / 2 + m : area.left + m, right: area.right - m,
    top: pill.y + pill.h + St.crafts.gap * s * 2, bottom: kit.wide ? area.bottom - m + dy : nameCy - detailSize * kit.cap - St.crafts.gap * s,
  };
  if (crafts) {
    room.top = drawCrafts(kit, crafts, shop.craft, room, room.top, a);
    out.push(...drawArrows(kit, crafts, shop.craft, room, a, held));
  }
  const plane = kit.wide ? null : (room.top + room.bottom) / 2 / kit.h;
  // Its model could not be read (C15 T6): « Indisponible », still; the plane keeps the livery before.
  if (shop.loading || shop.unavailable) {
    const L = St.loading, text = shop.unavailable ? L.unavailable : L.text;
    const lh = L.height * s, ls = L.size * s, lw = kit.measure(text, ls) + 2 * L.padding * s;
    const lx = (room.left + room.right) / 2, ly = room.bottom - lh - 6 * s;
    const pulse = shop.unavailable ? 1 : 0.65 + 0.35 * Math.sin((2 * Math.PI * shop.now) / 0.9);
    kit.pill(lx - lw / 2, ly, lw, lh, a);
    kit.line(text, lx, ly + lh / 2, ls, { align: "centre", alpha: a * pulse, color: M.label.color });
  }

  // Buying asks first (decision 8): the rest is under the veil, only its two buttons answer.
  const what = locked ? { ...shop.entries[0], name: crafts[shop.craft].name, price: cost } : entry;
  if (shop.confirm) return { buttons: drawConfirm(kit, shop, what, shop.confirm, held), strip, plane, room };
  return { buttons: out, strip, plane, room };
}

/** The purchase's question over a veil: « Acheter ? », the livery, the balance after; « Annuler » and the price (green) to confirm. */
function drawConfirm(kit, shop, entry, look, held) {
  const { scale: s } = kit, a = look.alpha, St = SHOP_STYLE, F = St.confirm, P = M.panel;
  kit.veil(a);
  const pad = P.padding * s, bh = F.button * s, gap = 12 * s, nameSize = 30 * s, labelSize = M.label.size * s;
  const pw = Math.min(F.width * s, kit.area.right - kit.area.left - 2 * kit.m);
  const ph = pad + nameSize + gap + St.swatch.size * s + gap + labelSize + gap * 1.5 + bh + pad;
  const px = kit.centreX - pw / 2, py = kit.centreY - ph / 2 + look.dy;
  const titleSize = M.title.size * s * 0.85;
  kit.titleCentred(F.title, kit.centreX, py - titleSize * 0.6, titleSize, a);
  kit.panel(px, py, pw, ph, a);
  let y = py + pad + nameSize * 0.45;
  kit.line(entry.name, kit.centreX, y, kit.fit(entry.name, nameSize, pw - 2 * pad), { align: "centre", alpha: a });
  y += nameSize * 0.55 + gap + (St.swatch.size * s) / 2;
  if (entry.change) kit.line(entry.change, kit.centreX, y, kit.fit(entry.change, labelSize, pw - 2 * pad),
    { alpha: a, color: St.status.equippedColor, align: "centre" });
  else swatches(kit, entry.colors, kit.centreX, y, a);
  y += (St.swatch.size * s) / 2 + gap + labelSize / 2;
  const after = `${F.after}${shop.balance - entry.price}`, icon = labelSize * 1.05;
  const aw = kit.measure(after, labelSize, true) + 6 * s + icon;
  kit.line(after, kit.centreX - aw / 2, y, labelSize, { alpha: a, color: M.label.color, tabular: true });
  kit.coin(kit.centreX + aw / 2 - icon / 2, y, icon, a);
  y += labelSize / 2 + gap * 1.5;
  const half = (pw - 2 * pad - gap) / 2, size = St.action.size * s * 0.85;
  return [
    wideButton(kit, "confirm-no", px + pad, y, half, bh, M.button.colors.violet, { text: F.no, size: kit.fit(F.no, size, half - 16 * s) }, held, a),
    wideButton(kit, "confirm-yes", px + pad + half + gap, y, half, bh, M.button.colors.green, { text: String(entry.price), coin: true, size }, held, a),
  ];
}

/* ------------------------------------------------------------------ the missions (C31 T3) */

/**
 * The missions' look and layout (C31): the charter's (MENU_STYLE.missions,
 * the game's kMenuStyle.missions), validated with this mock-up (T3, T3b).
 */
export const MISSIONS_STYLE = M.missions;
const X = MISSIONS_STYLE;

/** The score's star (UI_STYLE.score.star), lit or dim (a mission not done yet). */
function missionStar(kit, cx, cy, size, lit, a) {
  const st = S.score.star, off = M.settings.track.off;
  kit.batch.star(cx, cy, size, {
    top: rgba(lit ? st.top : off.top, a), bottom: rgba(lit ? st.bottom : off.bottom, a), inner: st.inner,
    outline: [st.outline.width * kit.scale, rgba(lit ? st.outline.color : S.pause.outline.color, a)],
  });
}

/** A bar `share` full (0 to 1): the settings' track, lit green up to its share. */
function progressBar(kit, x, y, w, h, share, a) {
  const off = M.settings.track.off, on = M.button.colors.green, s = kit.scale;
  kit.batch.box(x, y, w, h, { top: rgba(off.top, a), bottom: rgba(off.bottom, a), radius: h / 2, border: [1.5 * s, rgba(off.border, 0.6 * a)] });
  const lit = Math.max(h, w * clamp01(share));
  if (share > 0)
    kit.batch.box(x, y, lit, h, { top: rgba(on.top, a), bottom: rgba(on.bottom, a), radius: h / 2, sheen: S.pause.sheen.opacity * a });
}

/**
 * A mission's row, its top-left at (x, y), `w` × `h`: the star, the text
 * (wrapped on two lines at most, shrunk if it still does not fit), the bar
 * and its count (`countW`: the counts' column, the same for the three
 * bars). `mission`: { text, count (« 45 / 70 »), share, done }. `oneLine`:
 * the text on one line, shrunk to fit (the pause); `coin`: our coin
 * instead of the star (the daily challenge); `barGap`: between the text and
 * the bar.
 */
function missionRow(kit, mission, x, y, w, h, textSize, countW, a, { oneLine = false, coin = false, barGap = X.bar.gap } = {}) {
  const R = X.row, B = X.bar, s = kit.scale, star = R.star * s * (oneLine ? 0.85 : 1), gap = R.gap * s;
  if (coin) kit.coin(x + star / 2, y + h / 2, star, a);
  else missionStar(kit, x + star / 2, y + h / 2, star, mission.done, a);
  const left = x + star + gap, width = w - star - gap;
  let size = textSize, lines = oneLine ? [mission.text] : wrapText(kit, mission.text, size, width);
  while (lines.length > 2 && size > textSize * 0.7) lines = wrapText(kit, mission.text, (size *= 0.92), width);
  const lineH = size * R.lineHeight, barH = B.height * s;
  const block = lines.length * lineH + barGap * s + barH, top = y + (h - block) / 2;
  lines.slice(0, 2).forEach((text, i) => kit.line(text, left, top + lineH * (i + 0.5), kit.fit(text, size, width), { alpha: a }));
  const barY = top + lines.length * lineH + barGap * s, countSize = B.count * s;
  const count = mission.done ? X.done : mission.count;
  progressBar(kit, left, barY, width - countW - gap, barH, mission.done ? 1 : mission.share, a);
  kit.line(count, left + width, barY + barH / 2, countSize, { align: "right", alpha: a, tabular: true, color: mission.done ? M.button.colors.green.top : M.label.color });
}

/**
 * The missions' panel centred on cx, its top at `top`, `w` wide: « Série
 * N » and « ★ ×M », the three missions, what the series gives. `k`
 * squeezes its rows (a small screen). Returns its height.
 */
function missionsPanel(kit, frame, cx, top, w, k, a) {
  const { scale: s } = kit, P = M.panel, H = X.header, pad = P.padding * s;
  // Squeezed, the rows' text shrinks with them (never under 80 %).
  const rowH = (kit.wide ? X.row.wideHeight : X.row.height) * s * k, textSize = (kit.wide ? X.row.wideText : X.row.text) * s * Math.max(0.8, k);
  const headerH = H.height * s * Math.min(1, k * 1.1), hintSize = X.hint.size * s;
  const ph = pad + headerH + 3 * rowH + hintSize * 1.6 + pad * 0.6, x = cx - w / 2;
  kit.panel(x, top, w, ph, a);
  const hy = top + pad + headerH / 2 - 4 * s;
  kit.line(`Série ${frame.series}`, x + pad, hy, H.size * s, { alpha: a, color: M.heading.color });
  const mult = `×${frame.multiplier}`, multSize = H.multiplier * s, star = H.star * s;
  const mw = kit.measure(mult, multSize);
  kit.line(mult, x + w - pad, hy, multSize, { align: "right", alpha: a, color: S.score.multiplier.color });
  missionStar(kit, x + w - pad - mw - S.score.star.gap * s - star / 2, hy, star, true, a);
  const countW = Math.max(...frame.missions.map((mission) => kit.measure(mission.done ? X.done : mission.count, X.bar.count * s, true)));
  frame.missions.forEach((mission, i) => missionRow(kit, mission, x + pad, top + pad + headerH + i * rowH, w - 2 * pad, rowH, textSize, countW, a));
  const hint = frame.multiplier >= frame.cap ? `${X.hint.capped}${frame.coinsPastCap}${X.hint.coins}` : `${X.hint.next}${frame.multiplier + 1}`;
  kit.line(hint, cx, top + pad + headerH + 3 * rowH + hintSize * 0.7, kit.fit(hint, hintSize, w - 2 * pad), { align: "centre", alpha: a, color: M.label.color });
  return ph;
}

/**
 * The daily challenge's panel centred on cx, its top at `top`: « Défi du
 * jour » and the day, the goal, the reward, « Une fois par jour » or
 * « Réussi ! Revenez demain ». Returns its height.
 */
function challengePanel(kit, challenge, cx, top, w, a) {
  const { scale: s } = kit, P = M.panel, C = X.challenge, pad = P.padding * s;
  const titleSize = X.header.size * s, dateSize = C.date * s, textSize = C.text * s, rewardSize = C.reward * s;
  const inner = w - 2 * pad, lines = wrapText(kit, challenge.text, textSize, inner).slice(0, 2);
  const lineH = textSize * X.row.lineHeight;
  const ph = pad + titleSize * 1.1 + dateSize * 1.3 + 6 * s + lines.length * lineH + 10 * s + rewardSize * 1.3 + pad * 0.7, x = cx - w / 2;
  kit.panel(x, top, w, ph, a);
  let y = top + pad + titleSize * 0.45;
  kit.line(C.title, x + pad, y, titleSize, { alpha: a, color: M.heading.color });
  y += titleSize * 0.65 + dateSize * 0.75;
  kit.line(challenge.date, x + pad, y, kit.fit(challenge.date, dateSize, inner), { alpha: a, color: M.label.color });
  y += dateSize * 0.55 + 6 * s;
  lines.forEach((text, i) => kit.line(text, x + pad, y + lineH * (i + 0.5), kit.fit(text, textSize, inner), { alpha: a }));
  y += lines.length * lineH + 10 * s + (rewardSize * 1.3) / 2;
  // The reward on the right: our coin, « 250 »; the state on the left.
  const reward = String(challenge.reward), icon = rewardSize * 1.05, rw = kit.measure(reward, rewardSize, true);
  kit.line(reward, x + w - pad, y, rewardSize, { align: "right", alpha: a * (challenge.won ? 0.5 : 1), tabular: true });
  kit.coin(x + w - pad - rw - 6 * s - icon / 2, y, icon, a * (challenge.won ? 0.5 : 1));
  const state = challenge.won ? C.won : C.once;
  kit.line(state, x + pad, y, kit.fit(state, X.hint.size * s, inner - rw - icon - 20 * s), {
    alpha: a, color: challenge.won ? M.button.colors.green.top : M.label.color,
  });
  return ph;
}

/**
 * The missions' screen (C31, opened by the title's « Missions »): the
 * title, the panel of the series (« Série N », « ★ ×M », three missions with
 * their bars, what the series gives), the daily challenge's panel, then
 * « Retour » and « Jouer le défi ». Portrait: a column, squeezed on a small
 * screen; landscape: the missions on the left, the challenge and the
 * buttons on the right. `frame`: { series, multiplier, cap, coinsPastCap,
 * missions: [{ text, count, share, done }], challenge: { date, text,
 * reward, won } }. Returns the buttons.
 */
export function drawMissions(kit, frame, look = SHOWN, held = null) {
  const { area, m, scale: s } = kit, a = look.alpha, dy = look.dy, P = M.panel, C = X.challenge;
  const W = area.right - area.left;
  const size = kit.squareSize(), hang = kit.labelHang(), gap = M.button.gap * s;
  const aw = C.width * s, ah = C.height * s;
  const row = (cx, cy) => {
    const left = cx - (size + gap + aw) / 2;
    const back = kit.square("back", left, cy - size / 2, { color: "blue", icon: "back", label: "Retour" }, { held: held === "back", alpha: a });
    const play = wideButton(kit, "challenge", left + size + gap, cy - ah / 2, aw, ah, M.button.colors.green, { text: C.action, size: kit.fit(C.action, C.size * s, aw - 20 * s) }, held, a);
    return [back, play];
  };
  if (kit.wide) {
    const colW = Math.min(X.panel.wideWidth * s, W / 2 - 1.5 * m);
    const leftCx = area.left + W * 0.27, rightCx = area.left + W * 0.73;
    const titleSize = M.title.size * s * M.settings.wideTitle, titleCy = area.top + m + titleSize * 0.55;
    kit.titleCentred(X.title, leftCx, titleCy + dy, titleSize, a);
    const top = titleCy + titleSize * 0.75 + dy;
    const k = Math.min(1, (area.bottom - m - top - 80 * s) / (3 * X.row.wideHeight * s));
    missionsPanel(kit, frame, leftCx, top, colW, k, a);
    const ch = challengePanel(kit, frame.challenge, rightCx, top, colW, a);
    return row(rightCx, Math.min(top + ch + P.padding * s + size / 2, area.bottom - m - hang - size / 2 + dy));
  }
  const titleSize = M.title.size * s, titleCy = area.top + m + titleSize * 0.55;
  kit.titleCentred(X.title, kit.centreX, titleCy + dy, titleSize, a);
  const top = titleCy + titleSize * 0.75 + dy;
  const rowCy = area.bottom - m - hang - size / 2 + dy;
  const w = Math.min(X.panel.width * s, W - 2 * m);
  // The rows squeezed (never under 70 %) when both panels do not fit above the buttons.
  const room = rowCy - size / 2 - 12 * s - top - X.panel.gap * s;
  const fixed = 2 * P.padding * s + X.header.height * s + 1.6 * X.hint.size * s + 175 * s; // the challenge's ≈ 175
  const k = Math.max(0.7, Math.min(1, (room - fixed) / (3 * X.row.height * s)));
  const mh = missionsPanel(kit, frame, kit.centreX, top, w, k, a);
  challengePanel(kit, frame.challenge, kit.centreX, top + mh + X.panel.gap * s, w, a);
  return row(kit.centreX, rowCy);
}

/**
 * The banner of a mission done in flight (decision 7): « Mission accomplie
 * ! » and its text in a pill with a lit star, at the top under the HUD's
 * pills (portrait) or after the pause button (landscape); it drops in, stays
 * X.banner.show seconds, goes back up. `t`: seconds since it began. C37:
 * its star lands from small once the banner is down, with a few sparks;
 * `challenge`: the daily challenge's goal reached (its own heading, our
 * coin instead of the star).
 */
export function drawMissionBanner(kit, text, t, challenge = false) {
  const B = X.banner, F = CB.flight, { area, m, scale: s } = kit, W = area.right - area.left;
  const look = presence(t, 0, B.show, { side: -1, slide: B.slide * s, fade: true });
  if (look.alpha <= 0.001) return;
  const title = challenge ? F.challenge.title : B.title;
  const pad = B.padding * s, star = B.star * s, size = B.size * s, heading = B.heading * s, bh = B.height * s;
  const most = kit.wide ? W * B.wide : W - 2 * m;
  const textSize = kit.fit(text, size, most - 2 * pad - star - pad * 0.7);
  const bw = Math.min(most, 2 * pad + star + pad * 0.7 + Math.max(kit.measure(text, textSize), kit.measure(title, heading)));
  // Portrait: centred under the score's and the coins' pills; landscape: after the pause button, left of the score.
  const below = (S.score.height + S.gap + S.coins.height + S.gap * 1.5) * s;
  const x = kit.wide ? area.left + m + (S.pause.size + S.gap * 2) * s : kit.centreX - bw / 2;
  const y = area.top + m + (kit.wide ? 0 : below) + look.dy;
  kit.pill(x, y, bw, bh, look.alpha);
  const lit = t - F.star.delay, sx = x + pad + star / 2, sy = y + bh / 2;
  if (challenge) kit.coin(sx, sy, star * popOf(F.star.pop, lit), look.alpha);
  else if (lit < 0) missionStar(kit, sx, sy, star, false, look.alpha);
  else missionStar(kit, sx, sy, star * popOf(F.star.pop, lit), true, look.alpha);
  const left = x + pad + star + pad * 0.7;
  kit.line(title, left, y + bh * 0.3, heading, { alpha: look.alpha, color: challenge ? F.challenge.color : M.heading.color });
  kit.line(text, left, y + bh * 0.66, textSize, { alpha: look.alpha });
  drawSparks(kit.batch, s, CB.sparks.star, 61, sx, sy, lit, look.alpha);
}

/** The height of drawMissionsOver's panel (0: nothing to say). */
export function missionsOverHeight(kit, missions, k = 1) {
  if (!missions) return 0;
  const O = X.over, s = kit.scale * k, lines = missions.done.length + (missions.challenge ? 1 : 0);
  if (!lines && !missions.series && !missions.coins) return 0;
  return 2 * M.panel.padding * s * 0.7 + (missions.done.length ? M.label.size * s * 1.3 : 0) + lines * O.line * s * O.lineHeight +
    (missions.series || missions.coins ? (O.ribbon.height + 10) * s : 0);
}

/**
 * What the end of the game adds for the missions (decision 7), centred on
 * cx, its top at `top`, `w` wide: « Mission(s) accomplie(s) » and each
 * mission done in the game after a star, the daily challenge won, then
 * « Série terminée : ×N ! » on a green ribbon. `missions`: { done: [text],
 * challenge (coins or 0), series (the next multiplier or 0), coins (past
 * the cap) }. C37: `plan` (overPlan) and `at` (the screen's time) light the
 * stars one by one, make the reward jump and the ribbon strike. Returns {
 * height (0: nothing to say), reward, ribbon: where the reward's « +250 »
 * and the ribbon are (their flights start there) }. `k`: its shrinking
 * when the screen is short (C31 decision 18).
 */
export function drawMissionsOver(kit, missions, cx, top, w, plan, at, a, k = 1) {
  const O = X.over, s = kit.scale * k, height = missionsOverHeight(kit, missions, k), out = { height, reward: null, ribbon: null };
  if (!height) return out;
  const pad = M.panel.padding * s, x = cx - w / 2;
  kit.panel(x, top, w, height, a);
  let y = top + pad * 0.7;
  const lineH = O.line * s * O.lineHeight, star = O.line * s * 1.1, size = O.line * s;
  if (missions.done.length) {
    const label = missions.done.length > 1 ? O.more : O.one, ls = M.label.size * s;
    kit.line(label, cx, y + ls * 0.6, ls, { align: "centre", alpha: a, color: M.label.color });
    y += ls * 1.3;
  }
  missions.done.forEach((text, i) => {
    // C37: dim until its turn, then it lands from small, with a few sparks.
    const lit = at - (plan.stars[i] ?? -Infinity), sx = x + pad + star / 2, sy = y + lineH / 2;
    if (lit < 0) missionStar(kit, sx, sy, star, false, a);
    else missionStar(kit, sx, sy, star * popOf(CB.over.stars.pop, lit), true, a);
    drawSparks(kit.batch, s, CB.sparks.star, 53 + i, sx, sy, lit, a);
    kit.line(text, x + pad + star + 8 * s, sy, kit.fit(text, size, w - 2 * pad - star - 8 * s), { alpha: a });
    y += lineH;
  });
  if (missions.challenge) {
    // « Défi du jour réussi : » then « +250 », which jumps (C37) before it flies to the balance.
    const reward = `+${missions.challenge}`, icon = size * 1.1, left = x + pad + star + 8 * s;
    const k = Math.min(1, (w - 2 * pad - star - 8 * s) / kit.measure(`${O.challenge}${missions.challenge}`, size, true));
    kit.coin(x + pad + icon / 2, y + lineH / 2, icon, a);
    const lead = kit.line(O.challenge.slice(0, -1), left, y + lineH / 2, size * k, { alpha: a });
    const rx = left + lead, rw = kit.measure(reward, size * k, true);
    const jump = 1 + swellOf(CB.over.reward.swell, at - (plan.reward ?? -Infinity));
    kit.line(reward, rx + rw / 2, y + lineH / 2, size * k * jump, { align: "centre", alpha: a, tabular: true });
    out.reward = { x: rx + rw / 2, y: y + lineH / 2 };
    y += lineH;
  }
  if (missions.series || missions.coins) {
    const R = O.ribbon, u = (at - (plan.series ?? -Infinity)) / M.over.record.badge.pop.duration;
    const cy = y + 5 * s + (R.height * s) / 2;
    out.ribbon = { x: cx, y: cy };
    if (u >= 0) {
      const text = missions.series ? `${O.series}${missions.series} !` : `${O.seriesCoins}${missions.coins}${O.coins}`;
      const pop = M.over.record.badge.pop.from + (1 - M.over.record.badge.pop.from) * ease(M.over.record.badge.pop.ease, u);
      const ts = kit.fit(text, R.size * s, w - 2 * R.padding * s) * pop, bh = R.height * s * pop;
      const bw = kit.measure(text, ts) + 2 * R.padding * s * pop, alpha = a * clamp01(u * 4);
      kit.batch.rotated(M.over.record.badge.tilt * DEG, cx, cy, () => {
        kit.icon("ribbon", cx, cy, bw, { top: R.top, bottom: R.bottom, outline: [M.over.record.badge.outline.width * s, M.over.record.badge.outline.color] }, alpha, bh);
        kit.line(text, cx, cy, ts, { align: "centre", alpha });
      });
    }
  }
  return out;
}

/* ------------------------------------------------------------------ the celebrations (C37) */

/**
 * The celebrations' charter (C37 T1, validated; MENU_STYLE.celebration
 * since T3, copied in the game's kMenuStyle.celebration).
 */
export const CELEBRATION_STYLE = M.celebration;
const CB = CELEBRATION_STYLE;

/** The extra scale of a swell `since` s after it began (0 outside it; a little under 0 as it rebounds). */
export function swellOf({ amount, rise, duration }, since) {
  if (!(since >= 0) || since >= duration) return 0;
  const u = since / duration;
  return u < rise ? amount * ease("quad-out", u / rise) : amount * (1 - ease("back-out", (u - rise) / (1 - rise)));
}

/** The scale of a pop `since` s after it began: 0 before, landing from `from` to 1. */
export const popOf = ({ from, ease: curve, duration }, since) => (since < 0 ? 0 : from + (1 - from) * ease(curve, since / duration));

/** "#RRGGBB" between two colours. */
export function mixHex(a, b, t) {
  const p = (hex, i) => parseInt(hex.slice(1 + 2 * i, 3 + 2 * i), 16);
  return `#${[0, 1, 2].map((i) => Math.round(p(a, i) + (p(b, i) - p(a, i)) * clamp01(t)).toString(16).padStart(2, "0")).join("")}`;
}

/** A point along an arc from `from` to `to` (quadratic, its middle raised by `arc`), at `u` (0 to 1). */
function arcPoint(from, to, u, arc) {
  const mx = (from.x + to.x) / 2, my = Math.min(from.y, to.y) - arc;
  const v = 1 - u;
  return { x: v * v * from.x + 2 * v * u * mx + u * u * to.x, y: v * v * from.y + 2 * v * u * my + u * u * to.y };
}

let sparksDrawn = 0;
/** How many sparks were drawn since the last call (the gallery shows it against the budget). */
export function takeSparkCount() {
  const n = sparksDrawn;
  sparksDrawn = 0;
  return n;
}

/**
 * A burst of sparks (CELEBRATION_STYLE.sparks) centred on (cx, cy), `since`
 * s old, into `batch` at the layout `scale`; at most `sparks.most` drawn in
 * an image (takeSparkCount).
 */
export function drawSparks(batch, scale, burst, seed, cx, cy, since, a = 1) {
  const P = CB.sparks;
  if (!(since >= 0) || since >= burstDuration(burst)) return;
  for (let i = 0; i < burst.count && sparksDrawn < P.most; i++) {
    const p = burstSpark(burst, seed, i, since);
    if (!p) continue;
    sparksDrawn++;
    const alpha = a * (1 - p.life * p.life);
    batch.star(cx + p.x * scale, cy + p.y * scale, p.size * scale, {
      top: rgba(P.top, alpha), bottom: rgba(P.bottom, alpha), inner: P.inner, outline: [0, rgba(P.top, 0)],
    });
  }
}

/** The time `u` (0 to 1) at which the curve `name` reaches `share` (by halves: the curves only rise). */
function reaching(name, share) {
  let lo = 0, hi = 1;
  for (let i = 0; i < 30; i++) {
    const mid = (lo + hi) / 2;
    if (ease(name, mid) < share) lo = mid;
    else hi = mid;
  }
  return hi;
}

/**
 * The end of the game's celebrations, planned (decision 3): when each
 * moment starts, in seconds of the screen, from the values drawOver gets
 * (score, coins, the record's, `missions`; `only`: one moment alone — score,
 * coins, record, missions, reward, series — the others already landed).
 * Returns { tally, land, coins, record, stars: [], reward, series (each a
 * time, -Infinity: already landed, null: none), end, cues: [{ at, sound,
 * pitch }], time(t, skip) }: `time` is the screen's time as the drawing
 * reads it once a touch at `skip` made everything land.
 */
export function overPlan(values) {
  const O = CB.over, m = values.missions, only = values.only ?? null, note = recordNote(values);
  const steps = [];
  if (values.coins > 0) {
    const length = (O.coins.flying - 1) * O.coins.stagger + O.coins.flight;
    steps.push({ key: "coins", gap: O.coins.gap, hold: O.coins.hold, length: length + O.coins.arrive.duration });
  }
  if (note?.badge) steps.push({ key: "record", gap: O.record.gap, hold: O.record.hold, length: Math.max(O.record.hold, M.over.record.badge.pop.duration) });
  (m?.done ?? []).forEach((_, i) => steps.push({ key: "missions", index: i, gap: i ? 0 : O.stars.gap, hold: O.stars.step, length: O.stars.pop.duration }));
  if (m?.challenge) steps.push({ key: "reward", gap: O.reward.gap, hold: O.reward.hold, length: O.reward.fly.delay + O.reward.fly.duration + O.coins.arrive.duration });
  if (m && (m.series || m.coins)) {
    const length = O.series.fly.delay + O.series.fly.duration + O.series.land.duration;
    steps.push({ key: "series", gap: O.series.gap, hold: length, length });
  }
  // One after the other from the score's landing; squeezed to end within the budget.
  const tally = only && only !== "score" ? -Infinity : O.tally.delay;
  const land = tally + O.tally.duration;
  const chosen = only ? steps.filter((st) => st.key === only) : steps;
  let clock = 0;
  const raw = chosen.map((st) => {
    clock += st.gap;
    const at = clock;
    clock += st.hold;
    return at;
  });
  const from = only && only !== "score" ? O.solo : land;
  const last = chosen.at(-1);
  const limit = (only && only !== "score" ? O.solo : O.tally.delay) + O.budget;
  const squeeze = last && raw.at(-1) > 0 && from + raw.at(-1) + last.length > limit ? Math.max(0, (limit - from - last.length) / raw.at(-1)) : 1;
  for (const st of steps) st.at = -Infinity;
  chosen.forEach((st, i) => (st.at = from + raw[i] * squeeze));
  const at = (key) => steps.find((st) => st.key === key)?.at ?? null;
  const plan = {
    tally, land, coins: at("coins"), record: at("record"), reward: at("reward"), series: at("series"),
    stars: steps.filter((st) => st.key === "missions").map((st) => st.at),
    end: Math.max(land + O.land.duration, ...steps.map((st) => st.at + st.length)),
    cues: [],
  };
  plan.time = (t, skip = null) => (skip !== null && t >= skip && skip < plan.end ? t + (plan.end - skip) : t);
  // The sounds (C37 T2): a rising « tic » as the score counts, a coin as each lands, …
  const cue = (time, sound, pitch = 1) => Number.isFinite(time) && plan.cues.push({ at: time, sound, pitch });
  for (let k = 1; k <= O.tally.ticks; k++)
    cue(tally + O.tally.duration * reaching(O.tally.ease, k / O.tally.ticks), "sfx.tally", 2 ** ((O.tally.rise * (k - 1)) / (O.tally.ticks - 1) / 12));
  for (let i = 0; i < O.coins.flying && plan.coins !== null; i++) cue(plan.coins + i * O.coins.stagger + O.coins.flight, "sfx.coin");
  cue(plan.record, "sfx.record");
  plan.stars.forEach((time, i) => cue(time, "sfx.mission", 2 ** ((O.stars.rise * i) / 12)));
  cue(plan.reward, "sfx.reward");
  cue(plan.series, "sfx.series");
  plan.cues.sort((a, b) => a.at - b.at);
  return plan;
}

/**
 * The end's score, its capitals centred on (cx, cy): the title's look, digit
 * by digit so that a sheen can light the digits it passes (`sheen`: where
 * it is, in digits from the left; NaN: none), golden by `gold` (0 to 1).
 */
function drawScore(kit, text, cx, cy, size, a, sheen, gold) {
  const G = CB.gold, T = M.title, H = CB.over.sheen;
  const width = kit.measure(text, size, true);
  const parts = [...text].map((digit, i) => {
    const lit = Number.isNaN(sheen) ? 0 : H.strength * clamp01(1 - Math.abs(i + 0.5 - sheen) / H.width);
    const top = mixHex(mixHex(T.top, G.top, gold), "#FFFFFF", lit), bottom = mixHex(mixHex(T.bottom, G.bottom, gold), "#FFFFFF", lit * 0.7);
    return [digit, size, { top, bottom }];
  });
  kit.title(parts, cx - width / 2, cy + (kit.cap * size) / 2, a, true);
}

/** Where the sheen is at `since` s of its sweep over `digits` digits (NaN: not sweeping). */
function sheenAt(since, digits) {
  const H = CB.over.sheen, u = since / H.duration;
  return u >= 0 && u < 1 ? -H.width + u * (digits + 2 * H.width) : NaN;
}

/** The chip « ★ ×N » at (x, y) (its top-left), `pop` its extra scale; returns its rectangle. */
function drawChip(kit, x, y, text, pop, a) {
  const C = CB.over.chip, s = kit.scale, size = C.size * s * (1 + pop), star = C.star * s * (1 + pop);
  const h = C.height * s, w = C.padding * s * 2 + C.star * s + S.score.star.gap * s + kit.measure(text, C.size * s);
  kit.pill(x, y, w, h, a);
  const cx = x + C.padding * s + (C.star * s) / 2, cy = y + h / 2;
  missionStar(kit, cx, cy, star, true, a);
  kit.line(text, cx + (C.star * s) / 2 + S.score.star.gap * s, cy, size, { alpha: a, color: S.score.multiplier.color });
  return { x, y, w, h, star: { x: cx, y: cy } };
}
