// The menus of C13 mocked up (C13 T1): the title screen, the pause menu and
// its countdown, the end of the game, the credits. Drawn like the HUD
// (interface.js, drawHud) in the same batch (ui-batch.js), from the two
// charters: UI_STYLE (tools/ui/style.mjs) for what the HUD already has —
// pills, the pause button's look, text — and MENU_STYLE
// (tools/ui/menu-style.mjs) for what the menus add. `makeKit` holds the
// bricks that C13 T2 takes out of hud.cpp (pill, panel, button, text
// styles); each draw function is a screen class of T4 and T5 to be.
import { ease } from "../ui/ease.mjs";
import { MENU_STYLE } from "../ui/menu-style.mjs";
import { UI_STYLE } from "../ui/style.mjs";
import { rgba } from "./ui-batch.js";

const S = UI_STYLE, M = MENU_STYLE;
const ACCENT = S.score.multiplier.color;

/** The layout scale of a screen (decision 6 of C12): short side / reference, clamped. */
export const layoutScale = (w, h) => Math.min(S.scale.max, Math.max(S.scale.min, Math.min(w, h) / S.scale.reference));

/**
 * How present an element is at `now` (s), entering at `enter`, leaving at
 * `leave` (or never): { alpha, dy }, dy the slide in points (× `side`: 1
 * from below, -1 from above). The transitions of MENU_STYLE.transition.
 */
export function presence(now, enter, leave = Infinity, side = 1, scale = 1) {
  const T = M.transition, slide = T.slide * scale * side;
  if (now < enter) return { alpha: 0, dy: slide };
  if (now >= leave) {
    const l = ease(T.leave, (now - leave) / T.duration);
    return { alpha: 1 - l, dy: l * slide };
  }
  const e = ease(T.enter, (now - enter) / T.duration);
  return { alpha: e, dy: (1 - e) * slide };
}
export const SHOWN = { alpha: 1, dy: 0 };

/** The bricks of a screen of w × h points with its safe area, drawing into `batch`. */
export function makeKit(batch, font, { w, h, safe }) {
  const scale = layoutScale(w, h);
  const area = { left: safe.left, top: safe.top, right: w - safe.right, bottom: h - safe.bottom };
  const m = S.margin * scale;
  const capHeight = font.data.metrics.capHeight;
  const c = (hex, opacity = 1) => rgba(hex, opacity);

  const kit = {
    w, h, area, scale, m, wide: w > h,
    centreX: (area.left + area.right) / 2,
    centreY: (area.top + area.bottom) / 2,

    /** The charter's text style, faded by `alpha`. */
    textStyle(color = S.text.color, alpha = 1) {
      const t = S.text;
      return {
        color: c(color, alpha),
        outline: [t.outline.width, c(t.outline.color, alpha)],
        shadow: [t.shadow.offset[0], t.shadow.offset[1], t.shadow.softness, c(t.shadow.color, t.shadow.opacity * alpha)],
      };
    },
    measure: (text, size, tabular = false) => batch.measure(text, size, tabular),
    /** `size` shrunk until `text` fits in `width` (C12: a text too long shrinks). */
    fit: (text, size, width, tabular = false) => size * Math.min(1, width / batch.measure(text, size, tabular)),
    /**
     * Text whose capitals are centred on cy, aligned on x ("left", "centre",
     * "right"): { color, alpha, tabular, align }. Returns its width.
     */
    line(text, x, cy, size, { color, alpha = 1, tabular = false, align = "left" } = {}) {
      if (alpha <= 0.001) return 0;
      const width = batch.measure(text, size, tabular);
      const left = align === "centre" ? x - width / 2 : align === "right" ? x - width : x;
      batch.text(text, left, cy + (capHeight * size) / 2, size, { ...kit.textStyle(color, alpha), tabular });
      return width;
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
    /** A button's size, kind "primary" or "secondary". */
    buttonSize: (kind) => ({ w: M.button[kind].width * scale, h: M.button[kind].height * scale }),
    /**
     * A button: the pause button's look (blue, light edge, sheen, dark
     * outline, shadow), its label centred; held, it sinks and loses its
     * shadow. Returns its rectangle (points) for the touches.
     */
    button(id, x, y, kind, label, { held = false, alpha = 1 } = {}) {
      const b = M.button[kind], pa = S.pause;
      const bw = b.width * scale, bh = b.height * scale;
      const sink = held ? pa.shadow.offset * scale * M.button.held.sink : 0;
      if (alpha > 0.001) {
        batch.box(x, y + sink, bw, bh, {
          top: c(pa.top, alpha), bottom: c(pa.bottom, alpha), radius: b.radius * scale,
          border: [pa.border.width * scale, c(pa.border.color, alpha)],
          outline: [pa.outline.width * scale, c(pa.outline.color, alpha)],
          shadow: held ? undefined : [pa.shadow.offset * scale, pa.shadow.blur * scale, c(pa.shadow.color, pa.shadow.opacity * alpha)],
          sheen: pa.sheen.opacity * alpha,
        });
        const size = kit.fit(label, b.size * scale, bw - 2 * b.radius * scale);
        kit.line(label, x + bw / 2, y + sink + bh / 2, size, { align: "centre", alpha });
      }
      return { id, x, y, w: bw, h: bh, alpha };
    },
    /** Our coin's icon (C12), faded. */
    coin(cx, cy, d, alpha = 1) {
      const i = S.coins.icon;
      batch.coin(cx, cy, d, {
        rim: c(i.rim, alpha), disc: c(i.disc, alpha), groove: c(i.groove, alpha), star: c(i.star, alpha),
        outline: [i.outline.width * scale, c(i.outline.color, alpha)],
      });
    },
  };
  return kit;
}

/** The game's name: « Grégoire2Tours », its « 2 » in the accent colour. */
function logo(kit, cy, size, alpha) {
  const text = M.logo.text, at = text.indexOf(M.logo.accent);
  const parts = [[text.slice(0, at)], [M.logo.accent, ACCENT], [text.slice(at + M.logo.accent.length)]];
  let x = kit.centreX - kit.measure(text, size) / 2;
  for (const [part, color] of parts) x += kit.line(part, x, cy, size, { color, alpha });
}

/**
 * The title screen (C13 decision 6): the name at the top, « Jouer » big,
 * « Crédits » small (under « Jouer » in portrait, in the bottom right
 * corner in landscape). `look`: { logo, buttons } presences; `held`: the
 * held button's id.
 */
export function drawTitle(kit, { logo: logoLook = SHOWN, buttons = SHOWN } = {}, held = null) {
  const { area, m, scale } = kit;
  const size = kit.fit(M.logo.text, M.logo.size * scale, area.right - area.left - 2 * m);
  logo(kit, area.top + m + M.logo.top * scale + size * 0.4 + logoLook.dy, size, logoLook.alpha);

  const play = kit.buttonSize("primary"), credits = kit.buttonSize("secondary"), gap = M.button.gap * scale;
  const out = [];
  if (kit.wide) {
    out.push(kit.button("play", kit.centreX - play.w / 2, area.bottom - m - play.h + buttons.dy, "primary", "Jouer",
      { held: held === "play", alpha: buttons.alpha }));
    out.push(kit.button("credits", area.right - m - credits.w, area.bottom - m - credits.h + buttons.dy, "secondary", "Crédits",
      { held: held === "credits", alpha: buttons.alpha }));
  } else {
    const creditsY = area.bottom - m - credits.h - 2 * gap;
    out.push(kit.button("play", kit.centreX - play.w / 2, creditsY - gap - play.h + buttons.dy, "primary", "Jouer",
      { held: held === "play", alpha: buttons.alpha }));
    out.push(kit.button("credits", kit.centreX - credits.w / 2, creditsY + buttons.dy, "secondary", "Crédits",
      { held: held === "credits", alpha: buttons.alpha }));
  }
  return out;
}

/** A panel centred in the safe area, its title at the top: { x, y, w, h, inner (top of the content) }. */
function panelFrame(kit, width, contentHeight, title, look) {
  const { area, m, scale } = kit;
  const pad = M.panel.padding * scale, titleSize = M.panel.title.size * scale;
  const pw = Math.min(width, area.right - area.left - 2 * m);
  const ph = pad + titleSize * 0.9 + M.button.gap * scale + contentHeight + pad;
  const x = kit.centreX - pw / 2, y = kit.centreY - ph / 2 + look.dy;
  kit.panel(x, y, pw, ph, look.alpha);
  kit.line(title, kit.centreX, y + pad + titleSize * 0.4, kit.fit(title, titleSize, pw - 2 * pad), { align: "centre", alpha: look.alpha });
  return { x, y, w: pw, h: ph, pad, inner: y + pad + titleSize * 0.9 + M.button.gap * scale };
}

/** A column of buttons centred under `top`: [[id, kind, label]] → their rectangles. */
function column(kit, top, entries, look, held) {
  const gap = M.button.gap * kit.scale;
  const out = [];
  let y = top;
  for (const [id, kind, label] of entries) {
    const size = kit.buttonSize(kind);
    out.push(kit.button(id, kit.centreX - size.w / 2, y, kind, label, { held: held === id, alpha: look.alpha }));
    y += size.h + gap;
  }
  return out;
}
const columnHeight = (kit, entries) =>
  entries.reduce((sum, [, kind]) => sum + kit.buttonSize(kind).h, 0) + (entries.length - 1) * M.button.gap * kit.scale;

/** The pause menu (C13 decision 7): the veil, a panel « Pause », « Reprendre » big, « Rejouer », « Menu ». */
export function drawPause(kit, look = SHOWN, held = null, veil = look.alpha) {
  kit.veil(veil);
  const entries = [["resume", "primary", "Reprendre"], ["replay", "secondary", "Rejouer"], ["menu", "secondary", "Menu"]];
  const width = kit.buttonSize("primary").w + 2 * M.panel.padding * kit.scale;
  const frame = panelFrame(kit, Math.max(width, M.panel.width * kit.scale * 0.8), columnHeight(kit, entries), "Pause", look);
  return column(kit, frame.inner, entries, look, held);
}

/**
 * The countdown after « Reprendre » (C13 decision 7): 3, 2, 1, « Go ! »,
 * each landing from a larger scale and fading at the end of its step. `t`:
 * seconds since it began. The veil lifts as it runs.
 */
export function drawCountdown(kit, t) {
  const C = M.countdown, total = 4 * C.step;
  if (t < 0 || t >= total) return [];
  kit.veil(1 - ease("sine-in-out", t / total));
  const k = Math.floor(t / C.step), u = t - k * C.step;
  const go = k === 3;
  const pop = C.pop.from + (1 - C.pop.from) * ease(C.pop.ease, u / C.pop.duration);
  const fade = 1 - ease(C.fade.ease, (u - (C.step - C.fade.duration)) / C.fade.duration);
  const alpha = Math.min(1, u / 0.06) * fade;
  const size = (go ? C.go.size : C.size) * kit.scale * pop;
  kit.line(go ? C.go.text : String(3 - k), kit.centreX, kit.centreY, size, { align: "centre", alpha, tabular: !go, color: go ? ACCENT : undefined });
  return [];
}

/** A distance for the end of the game: metres, kilometres from 10 km on. */
const distanceText = (metres) =>
  metres < 10000 ? `${Math.round(metres)} m` : `${(metres / 1000).toFixed(1).replace(".", ",")} km`;

/**
 * The end of the game (C13 decision 8): a panel with the score rolling up to
 * its value, the distance and the coins in a pill each, « Rejouer » big,
 * « Menu » small (side by side in landscape, where the height is short).
 * `t`: seconds since the panel began to arrive.
 */
export function drawOver(kit, t, { score, distance, coins }, look = SHOWN, held = null) {
  const { scale } = kit;
  kit.veil(look.alpha);
  const O = M.over, gap = M.button.gap * scale;
  const roll = ease(O.roll.ease, (t - M.transition.duration - O.roll.delay) / O.roll.duration);
  // When the roll ends, the score pulses once (the multiplier's bump of C12).
  const bumpAt = M.transition.duration + O.roll.delay + O.roll.duration, bump = S.score.multiplier.bump;
  const pulse = t > bumpAt && t < bumpAt + bump.duration ? 1 + bump.amount * Math.sin((Math.PI * (t - bumpAt)) / bump.duration) : 1;
  const labelSize = M.label.size * scale, scoreSize = O.score.size * scale, statH = O.stat.height * scale;
  const play = kit.buttonSize("primary"), menu = kit.buttonSize("secondary");
  const buttonsH = kit.wide ? play.h : play.h + gap + menu.h;
  const content = labelSize + gap * 0.5 + scoreSize * 0.75 + gap * 1.5 + statH + gap * 1.5 + buttonsH;
  const width = kit.wide ? play.w + gap + menu.w + 2 * M.panel.padding * scale : M.panel.width * scale;
  const frame = panelFrame(kit, width, content, "Partie terminée", look);
  const a = look.alpha;
  let y = frame.inner;
  kit.line("Score", kit.centreX, y + labelSize * 0.4, labelSize, { align: "centre", alpha: a, color: M.label.color });
  y += labelSize + gap * 0.5;
  kit.line(String(Math.round(score * roll)), kit.centreX, y + scoreSize * 0.36, scoreSize * pulse, { align: "centre", alpha: a, tabular: true });
  y += scoreSize * 0.75 + gap * 1.5;

  // Distance and coins: two pills side by side.
  const statSize = O.stat.size * scale, icon = S.coins.icon.size * scale, pad = S.coins.padding * scale;
  const pillW = (frame.w - 2 * frame.pad - gap) / 2;
  const left = frame.x + frame.pad, right = left + pillW + gap;
  kit.pill(left, y, pillW, statH, a);
  kit.line(distanceText(distance * roll), left + pillW / 2, y + statH / 2, kit.fit(distanceText(distance), statSize, pillW - 2 * pad), { align: "centre", alpha: a, tabular: true });
  kit.pill(right, y, pillW, statH, a);
  const coinText = `+${Math.round(coins * roll)}`;
  const coinW = icon + S.coins.gap * scale + kit.measure(`+${coins}`, statSize, true);
  kit.coin(right + pillW / 2 - coinW / 2 + icon / 2, y + statH / 2, icon, a);
  kit.line(coinText, right + pillW / 2 + coinW / 2, y + statH / 2, statSize, { align: "right", alpha: a, tabular: true });
  y += statH + gap * 1.5;

  if (kit.wide) {
    const x = kit.centreX - (play.w + gap + menu.w) / 2;
    return [
      kit.button("replay", x, y, "primary", "Rejouer", { held: held === "replay", alpha: a }),
      kit.button("menu", x + play.w + gap, y + (play.h - menu.h) / 2, "secondary", "Menu", { held: held === "menu", alpha: a }),
    ];
  }
  return column(kit, y, [["replay", "primary", "Rejouer"], ["menu", "secondary", "Menu"]], look, held);
}

/**
 * The credits' lines (C13 decision 9): [kind, text], kind "heading" (accent),
 * "body" or "label". The font's credit as the guide writes it; the model's,
 * web/index.html's; the libraries the game links (cmake/Dependencies.cmake,
 * doctest left out: tests only). The version will come from CMake (T5).
 */
export const CREDITS = (version) => [
  ["body", "Grégoire2Tours"],
  ["label", `Version ${version}`],
  ["heading", "Police"],
  ["body", "Titan One"],
  ["label", "Rodrigo Fuenzalida"],
  ["label", "SIL Open Font License 1.1"],
  ["heading", "Modèles 3D"],
  ["body", "« boeing 767 » par 1883"],
  ["label", "CC-BY 4.0 (modifié)"],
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
 * The credits: a panel as tall as the safe area allows, the lines centred,
 * scrolling by `scroll` points when they do not fit (fading at the edges),
 * « Retour » at the bottom. Returns the buttons and the scroll's range.
 */
export function drawCredits(kit, lines, scroll, look = SHOWN, held = null) {
  const { area, m, scale } = kit;
  const back = kit.buttonSize("secondary"), gap = M.button.gap * scale;
  const width = (kit.wide ? 1.3 : 1) * M.panel.width * scale;
  const available = area.bottom - area.top - 2 * m;
  const pad = M.panel.padding * scale, titleSize = M.panel.title.size * scale;
  const listMax = available - (pad + titleSize * 0.9 + gap + gap + back.h + pad);
  // The lines' heights, then the list's.
  const heights = lines.map(([kind], i) => {
    const size = (kind === "heading" ? M.heading.size : kind === "label" ? M.label.size : M.body.size) * scale;
    return size * M.body.lineHeight + (kind === "heading" && i > 0 ? M.heading.gap * scale : 0);
  });
  const total = heights.reduce((a, b) => a + b, 0);
  const listH = Math.min(total, listMax);
  const range = Math.max(0, total - listH);
  scroll = Math.min(range, Math.max(0, scroll));
  const frame = panelFrame(kit, width, listH + gap + back.h, "Crédits", look);
  const a = look.alpha, fade = M.credits.fade * scale;
  const top = frame.inner, bottom = top + listH;
  let y = top - scroll;
  lines.forEach(([kind, text], i) => {
    const size = (kind === "heading" ? M.heading.size : kind === "label" ? M.label.size : M.body.size) * scale;
    const cy = y + heights[i] - (size * M.body.lineHeight) / 2;
    y += heights[i];
    // Fading out near an edge with more lines beyond it, gone outside the list.
    const clamp01 = (v) => Math.max(0, Math.min(1, v));
    const shown = clamp01((cy - top) / Math.max(Math.min(fade, scroll), 1e-3)) * clamp01((bottom - cy) / Math.max(Math.min(fade, range - scroll), 1e-3));
    if (shown <= 0) return;
    const color = kind === "heading" ? ACCENT : kind === "label" ? M.label.color : undefined;
    const fitted = kit.fit(text, size, frame.w - 2 * frame.pad);
    kit.line(text, kit.centreX, cy, fitted, { align: "centre", alpha: a * shown, color });
  });
  const button = kit.button("back", kit.centreX - back.w / 2, bottom + gap, "secondary", "Retour", { held: held === "back", alpha: a });
  return { buttons: [button], range, list: { x: frame.x, y: top, w: frame.w, h: listH } };
}
