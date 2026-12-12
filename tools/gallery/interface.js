// Page « Interface » (C12 T1): the HUD mocked up on a view of the game, the
// plane on its lanes over the roofs of the peaks, in the fog. The HUD is
// drawn like the engine will draw it (ui-batch.js: SDF text from the atlases
// of `just font-atlas`, shapes in the shader, one batch per screen), laid
// out from the charter (tools/ui/style.mjs): anchored on the safe area, at a
// scale taken from the screen's short side (decision 6). Each font of
// tools/ui/fonts.mjs, alone or the three side by side; phone in portrait
// and landscape with a simulated notch; ambiances of the peaks and a very
// pale one, to judge the HUD's readability.
import * as THREE from "three";
import { LANES, laneX } from "../assets/lanes.mjs";
import { CIMES } from "../assets/cimes.mjs";
import { FONTS } from "../ui/fonts.mjs";
import { UI_STYLE } from "../ui/style.mjs";
import { loadCatalog, loadModel, makeScene } from "./render.js";
import { addHeightFog, decor, hash, heightFog } from "./peaks.js";
import { Font, UiBatch, rgba } from "./ui-batch.js";

const $ = (selector) => document.querySelector(selector);
const STATE_KEY = "g2t-interface";

/**
 * Screens, in points, with their safe area (the margins of G2T_SAFE_AREA,
 * engine/platform/src/display.cpp, for the phones).
 */
const DEVICES = {
  portrait: { label: "Téléphone portrait", w: 393, h: 852, safe: { top: 59, right: 0, bottom: 34, left: 0 }, phone: true },
  landscape: { label: "Téléphone paysage", w: 852, h: 393, safe: { top: 0, right: 59, bottom: 21, left: 59 }, phone: true },
  small: { label: "Petit téléphone", w: 320, h: 568, safe: { top: 20, right: 0, bottom: 0, left: 0 }, phone: true },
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

const state = {
  font: "all", device: "portrait", ambiance: "cimes-original",
  score: 48210, multiplier: 3, coins: 127, safe: true, slots: true,
  ...JSON.parse(localStorage.getItem(STATE_KEY) ?? "{}"),
  roll: false, paused: false,
};
// A link to a view: ?font=fredoka&device=landscape&ambiance=pale&paused
const query = new URLSearchParams(window.location.search);
for (const key of ["font", "device", "ambiance"]) if (query.has(key)) state[key] = query.get(key);
if (query.has("paused")) state.paused = true;
const save = () => {
  const { font, device, ambiance, safe, slots } = state;
  localStorage.setItem(STATE_KEY, JSON.stringify({ font, device, ambiance, safe, slots }));
};
const anim = { coin: -1, bump: -1 }; // when the last coin, the last multiplier change happened (s)

/* ------------------------------------------------------------------ HUD */

/** A colour of the charter: rgba of { color, opacity } or of a code and an opacity. */
const c = (hex, opacity = 1) => rgba(hex, opacity);
/** A short bump from 0 to 1 and back over `duration` seconds after `start`. */
const bump = (now, start, duration) => (start < 0 || now - start > duration ? 0 : Math.sin((Math.PI * (now - start)) / duration));

/**
 * The HUD of a screen of w × h points with its safe area, into `batch`.
 * The anchoring and the scale that T3 will write in the engine. Returns the
 * pause button's rectangle (points), for the page's touches.
 */
function drawHud(batch, font, { w, h, safe }, now) {
  const S = UI_STYLE;
  const scale = Math.min(S.scale.max, Math.max(S.scale.min, Math.min(w, h) / S.scale.reference));
  const area = { left: safe.left, top: safe.top, right: w - safe.right, bottom: h - safe.bottom };
  const m = S.margin * scale;
  const capHeight = font.data.metrics.capHeight;
  const textStyle = (size, color = S.text.color) => ({
    color: c(color),
    outline: [S.text.outline.width, c(S.text.outline.color)],
    shadow: [S.text.shadow.offset[0], S.text.shadow.offset[1], S.text.shadow.softness, c(S.text.shadow.color, S.text.shadow.opacity)],
  });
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
  const scoreText = String(Math.floor(state.score));
  const multText = `×${state.multiplier}`;
  const pulse = 1 + 0.25 * bump(now, anim.bump, 0.3);
  const scoreSize = sc.size * scale, multSize = sc.multiplier.size * scale, starSize = sc.star.size * scale;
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
  line(scoreText, px + pw - pad, cy, scoreSize, { right: true, tabular: sc.tabularDigits });

  // Coin pill under it, right-aligned: the coin's icon, the count.
  const co = S.coins;
  const coinText = String(state.coins);
  const pop = 1 + 0.3 * bump(now, anim.coin, 0.25);
  const iconSize = co.icon.size * scale, coinSize = co.size * scale;
  const cpad = co.padding * scale, ch = co.height * scale;
  const cw = Math.max(co.minWidth * scale, iconSize + co.gap * scale + batch.measure(coinText, coinSize, true) + 2 * cpad);
  const cx = area.right - m - cw, cyTop = py + ph + S.gap * scale, ccy = cyTop + ch / 2;
  pill(cx, cyTop, cw, ch);
  batch.coin(cx + cpad + iconSize / 2 - 2 * scale, ccy, iconSize * pop, {
    rim: c(co.icon.rim), disc: c(co.icon.disc), groove: c(co.icon.groove), star: c(co.icon.star),
    outline: [co.icon.outline.width * scale, c(co.icon.outline.color)],
  });
  line(coinText, cx + cw - cpad, ccy, coinSize * pop, { right: true, tabular: true });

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
      top: c(pa.bars.color), radius: pa.bars.radius * scale, outline: [1 * scale, c(pa.outline.color, 0.5)],
    });

  // The power-ups' place (C25), under the pause button: faint outlines only.
  if (state.slots) {
    const pu = S.powerUps, size = pu.size * scale;
    for (let i = 0; i < pu.slots; i++)
      batch.box(bx + (bs - size) / 2, by + bs + S.gap * scale * 1.5 + i * (size + pu.gap * scale), size, size, {
        top: c("#000000", 0), radius: size / 2,
        border: [pu.outline.width * scale, c(pu.outline.color, pu.outline.opacity)],
      });
  }

  // The simple pause: the game dims, « Touchez pour reprendre » pulses.
  if (state.paused) {
    const re = S.resume;
    batch.box(0, 0, w, h, { top: c(re.dim.color, re.dim.opacity) });
    const size = re.size * scale * (1 + re.pulse.amount * Math.sin((2 * Math.PI * now) / re.pulse.period));
    const width = batch.measure(re.text, size);
    const fit = Math.min(1, (area.right - area.left - 2 * m) / width);
    line(re.text, (area.left + area.right) / 2 - (width * fit) / 2, (area.top + area.bottom) / 2, size * fit);
  }
  return { scale, pause: { x: bx, y: by, w: bs, h: bs } };
}

/* ------------------------------------------------------------------ the game's view */

const renderer = new THREE.WebGLRenderer({ canvas: $("#view"), antialias: true });
renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
renderer.autoClear = false;
const scene = makeScene();
scene.fog = new THREE.Fog(0xdde8f0, 450, 1400);
const camera = new THREE.PerspectiveCamera(50, 1, 1, 6000);
const world = new THREE.Group();
scene.add(world);
const [ambient, sun] = scene.children.filter((o) => o.isLight);
let models = {}; // silhouette → object
let variantsOf = {}; // id → silhouettes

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

/** A short stretch of the peaks: roofs on the left, a tower on the right, coins ahead of the plane, the decor. */
function layoutWorld() {
  world.clear();
  const occupied = [[[100, 760]], [[640, 720]], [[380, 460]]];
  // Roofs on the left lane, sections end to end.
  const roof = variantsOf["tower.roof"]?.[0];
  if (roof) {
    const depth = new THREE.Box3().setFromObject(models[roof]).getSize(new THREE.Vector3()).z;
    for (let z = 100; z < 760; z += depth) place(null, [laneX(LANES, 0), -CIMES.cut, z + depth / 2], { variant: roof });
  }
  const tower = place("tower.obstacle", [laneX(LANES, 2), -CIMES.cut, 0], { seed: 3 });
  if (tower) tower.position.z = 380 + new THREE.Box3().setFromObject(tower).getSize(new THREE.Vector3()).z / 2;
  place("obstacle.mast", [laneX(LANES, 1), -CIMES.cut, 680], { seed: 1 });
  decor(occupied, -360, 2400, (id, at, options) => place(id, at, options));

  // Coins down the middle lane, at the plane's height, turning as a wave (C11).
  const coin = models[variantsOf["pickup.coin"]?.[0]];
  if (coin) {
    const box = new THREE.Box3().setFromObject(coin);
    for (let z = 80; z <= 560; z += 40) {
      const object = place(null, [laneX(LANES, 1), LANES.groundHeight - (box.min.y + box.max.y) / 2, z], { variant: variantsOf["pickup.coin"][0] });
      object.rotation.y = z * 0.02;
    }
  }
  // The plane, in the middle lane, riding over the floor.
  const plane = place("plane.airliner", [laneX(LANES, 1), 0, 0]);
  if (plane) {
    const box = new THREE.Box3().setFromObject(plane);
    plane.position.y = LANES.groundHeight - (box.min.y + box.max.y) / 2;
  }
  world.traverse((object) => object.isMesh && addHeightFog(object.material));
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

/** Behind the plane and a little above, as the game's camera (cimes.js); wider in portrait. */
function gameCamera(aspect) {
  const portrait = aspect < 1;
  const y = LANES.groundHeight;
  camera.fov = portrait ? 64 : 50;
  camera.aspect = aspect;
  camera.position.set(0, y + (portrait ? 40 : 30), portrait ? -170 : -120);
  // Looking over the plane, which sits low on the screen as in the game.
  camera.lookAt(0, y + (portrait ? 36 : 18), 160);
  camera.updateProjectionMatrix();
}

/* ------------------------------------------------------------------ screens */

let fonts = {}; // id → Font
let frames = []; // { font, device, x, y, k, el, batch, hit }

/** Lays the screens out in the window, as large as they fit. */
function layoutFrames() {
  const ids = state.font === "all" ? FONTS.map((f) => f.id) : [state.font];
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
    const frame = { font: id, device, x, y, k, el, batch: new UiBatch(), hit: null };
    el.addEventListener("pointerdown", (event) => {
      const r = el.getBoundingClientRect(), border = device.phone ? 9 : 0;
      const px = (event.clientX - r.left - border) / k, py = (event.clientY - r.top - border) / k;
      const b = frame.hit?.pause;
      if (state.paused) setPaused(false);
      else if (b && px >= b.x && px <= b.x + b.w && py >= b.y && py <= b.y + b.h) setPaused(true);
    });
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

function choices(container, entries, key, onChange) {
  const el = $(container);
  el.replaceChildren();
  for (const [value, label] of entries) {
    const button = Object.assign(document.createElement("button"), { type: "button", textContent: label });
    button.classList.toggle("on", state[key] === value);
    button.addEventListener("click", () => {
      state[key] = value;
      save();
      for (const b of el.children) b.classList.toggle("on", b === button);
      onChange?.(value);
    });
    el.append(button);
  }
}

function setupPanel() {
  choices("#fonts", [["all", "Les trois"], ...FONTS.map((f) => [f.id, f.name])], "font", layoutFrames);
  choices("#devices", Object.entries(DEVICES).map(([id, d]) => [id, d.label]), "device", layoutFrames);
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
  $("#pause").addEventListener("click", () => setPaused(!state.paused));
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
  window.addEventListener("keydown", (e) => {
    if (e.target.tagName === "INPUT") return;
    if (e.key === "p" || e.key === "P" || e.key === "Escape") setPaused(!state.paused);
    else if (state.paused) setPaused(false);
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
  const W = window.innerWidth, H = window.innerHeight;
  renderer.setSize(W, H, false);
  renderer.setScissorTest(false);
  renderer.setClearColor(0xc9d3db, 1);
  renderer.clear();
  renderer.setScissorTest(true);
  const info = [];
  for (const f of frames) {
    const w = f.device.w * f.k, h = f.device.h * f.k, y = H - f.y - h;
    renderer.setViewport(f.x, y, w, h);
    renderer.setScissor(f.x, y, w, h);
    gameCamera(f.device.w / f.device.h);
    renderer.render(scene, camera);
    const font = fonts[f.font];
    f.batch.begin(f.device.w, f.device.h, font);
    f.hit = drawHud(f.batch, font, f.device, now);
    f.batch.end();
    renderer.render(f.batch.scene, f.batch.camera);
    if (!info.length) {
      const s = f.device.safe;
      info.push(`${f.device.label} : ${f.device.w} × ${f.device.h} points, zone sûre haut ${s.top}, droite ${s.right}, ` +
        `bas ${s.bottom}, gauche ${s.left} ; échelle de l'interface ${f.hit.scale.toFixed(2)} ` +
        `(petit côté / ${UI_STYLE.scale.reference}, entre ${UI_STYLE.scale.min} et ${UI_STYLE.scale.max}) ; ` +
        `${f.batch.count} quads, un seul appel de dessin par écran.`);
    }
  }
  $("#info").textContent = info.join("\n");
  requestAnimationFrame(frame);
}

const IDS = ["plane.airliner", "tower.obstacle", "tower.roof", "tower.decor", "tower.skyline", "obstacle.mast", "pickup.coin"];

async function main() {
  setupPanel();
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
  await applyAmbiance(state.ambiance);
  layoutFrames();
  requestAnimationFrame(frame);
}

main().catch((error) => ($("#status").textContent = `La page n'a pas pu démarrer : ${error.message}`));
