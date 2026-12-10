// Board of the segments (C07 T5, B7): every segment of
// assets/world/segments.json as the game's validator saw it
// (build/world/segments-report.json, written by `just segments`): a small
// top view of its lanes with the validator's path, its measures and alerts;
// a click opens it in 3D with the real models, the plane and the boxes. The
// « seeds » tab shows the first minute of a few seeds, assembled by the
// game's world.
import * as THREE from "three";
import { OrbitControls } from "three/examples/jsm/controls/OrbitControls.js";
import { LANES, laneX } from "../assets/lanes.mjs";
import { CIMES } from "../assets/cimes.mjs";
import { SKY, collisionBoxes, loadCatalog, loadModel, makeScene } from "./render.js";
import { addHeightFog, decor, heightFog } from "./peaks.js";

const $ = (selector) => document.querySelector(selector);
const state = { report: null, tab: "segments" };

/* ------------------------------------------------------------------ top view */

const COLORS = {
  roof: "#9fb3c6",
  ramp: "#c3d2df",
  step: "#b7c7d6",
  tower: "#3d4b58",
  mast: "#d23c3c",
  tank: "#c8412b",
  heli: "#e08a1e",
  load: "#b5651d",
  crane: "#e3b505",
  skybridge: "#1fa7b8",
  scaffoldLow: "#f08a1e",
  scaffoldHigh: "#8a4fc8",
  highJib: "#8f7a12",
  path: "#2563c9",
  segment: "#fffbe8",
};

const LEGEND = [
  ["roof", "toit (==)"],
  ["ramp", "rampe (//)"],
  ["step", "marches (1 2)"],
  ["tower", "tour (##)"],
  ["mast", "mât (A)"],
  ["tank", "château d'eau (W)"],
  ["heli", "hélico (H)"],
  ["load", "hélico porteur (h)"],
  ["crane", "flèche de grue (G)"],
  ["skybridge", "passerelle (P)"],
  ["scaffoldLow", "échafaudage bas (s), à sauter"],
  ["scaffoldHigh", "échafaudage haut (S), à passer dessous"],
  ["highJib", "flèche haute (J), passer dessous sans sauter"],
  ["path", "chemin du validateur (à 150 m/s ; plus foncé en l'air)"],
];

/** The column (0 left … 3 right edge) of a world x, seen from behind. */
const column = (x) => 1.5 - x / LANES.laneSpacing;

/**
 * Draws `blocks` (rows' z and cells) and `trail` ([x, y, z]) from z0 to z1
 * on `canvas`: z up (the plane comes from the bottom) or to the right.
 */
function drawTop(canvas, blocks, trail, z0, z1, { across = 60, scale, horizontal = false, mark } = {}) {
  const length = (z1 - z0) * scale;
  const w = horizontal ? length : across * 3;
  const h = horizontal ? across * 3 : length;
  const ratio = Math.min(window.devicePixelRatio || 1, 2);
  canvas.width = Math.ceil(w * ratio);
  canvas.height = Math.ceil(h * ratio);
  canvas.style.width = `${w}px`;
  canvas.style.height = `${h}px`;
  const g = canvas.getContext("2d");
  g.scale(ratio, ratio);
  // (lane position, z) → canvas; a rectangle over lanes [c0, c1] and z.
  const at = (col, z) =>
    horizontal ? [(z - z0) * scale, col * across] : [col * across, h - (z - z0) * scale];
  const rect = (c0, c1, za, zb, color) => {
    const [xa, ya] = at(c0, za);
    const [xb, yb] = at(c1, zb);
    g.fillStyle = color;
    g.fillRect(Math.min(xa, xb), Math.min(ya, yb), Math.abs(xb - xa), Math.abs(yb - ya));
  };
  if (mark) rect(0, 3, mark[0], mark[1], COLORS.segment);
  // Lane edges.
  g.strokeStyle = "#d5dee6";
  for (let c = 0; c <= 3; c++) {
    g.beginPath();
    g.moveTo(...at(c, z0));
    g.lineTo(...at(c, z1));
    g.stroke();
  }
  for (const block of blocks) {
    block.rows.forEach((z, i) => {
      const next = i + 1 < block.rows.length ? block.rows[i + 1] : block.end;
      if (next < z0 || z > z1) return;
      const cells = block.cells[i].split(" ");
      // A thin line at each row.
      g.strokeStyle = "#e3e9ee";
      g.beginPath();
      g.moveTo(...at(0, z));
      g.lineTo(...at(3, z));
      g.stroke();
      cells.forEach((cell, lane) => {
        const [surface, thing] = cell;
        const c0 = lane + 0.08, c1 = lane + 0.92;
        if (surface === "=") rect(c0, c1, z, next, COLORS.roof);
        else if (surface === "/") {
          rect(c0, c1, z, z + CIMES.rampLength, COLORS.ramp);
          rect(c0, c1, z + CIMES.rampLength, next, COLORS.roof);
        } else if ("123".includes(surface)) rect(c0, c1, z, next, COLORS.step);
        else if (surface === "#") rect(lane + 0.1, lane + 0.9, z, z + 37, COLORS.tower);
        const object = { A: "mast", W: "tank", H: "heli", h: "load", G: "crane" }[thing];
        if (object) rect(lane + 0.25, lane + 0.75, z, z + 20, COLORS[object]);
        // A skybridge spans its whole lane (C08).
        if (thing === "P") rect(lane, lane + 1, z, z + 14, COLORS.skybridge);
        // So does a scaffold (C08 T3).
        if (thing === "s") rect(lane, lane + 1, z, z + 10, COLORS.scaffoldLow);
        if (thing === "S") rect(lane, lane + 1, z, z + 10, COLORS.scaffoldHigh);
        // A high crane's jib too (C08 T4): a thin line across its lane.
        if (thing === "J") rect(lane, lane + 1, z, z + 6, COLORS.highJib);
      });
    });
  }
  // The path: the plane's centre, darker in the air.
  if (trail?.length) {
    g.lineWidth = 2;
    for (let i = 1; i < trail.length; i++) {
      const [xa, ya, za] = trail[i - 1];
      const [xb, , zb] = trail[i];
      if (zb < z0 || za > z1) continue;
      g.strokeStyle = ya > LANES.groundHeight + 3 && ya !== LANES.upperHeight ? "#0b3a8a" : COLORS.path;
      g.beginPath();
      g.moveTo(...at(column(xa), za));
      g.lineTo(...at(column(xb), zb));
      g.stroke();
    }
  }
}

/* ------------------------------------------------------------------ board */

const yesNo = (check) => (check.feasible ? "oui" : "<b style='color:#c8412b'>NON</b>");
const manoeuvres = (c) => `${c.laneChanges} couloir, ${c.jumps} saut, ${c.ducks} baissé`;
// The shortest window of a forced lane change (C07 T7): seconds at 150 and 275 m/s.
const LANE_LETTERS = "GCD";
function windows(segment) {
  const all = segment.windows ?? [];
  if (all.length === 0) return "aucun changement forcé";
  const w = all.reduce((a, b) => (b.times[0] < a.times[0] ? b : a));
  return `${w.times[0].toFixed(2)} / ${w.times[1].toFixed(2)} s (rangée ${w.row} → ${w.row + 1}, ` +
    `${LANE_LETTERS[w.from]} → ${LANE_LETTERS[w.to]}${w.follows ? ", juste après un autre" : ""})`;
}

function segmentCard(segment) {
  const card = document.createElement("div");
  card.className = "card";
  const slow = segment.checks["150"], fast = segment.checks["275"];
  if (!slow.feasible || !fast.feasible) card.classList.add("blocked");
  const block = segment.layout.blocks.find((b) => b.segment === segment.id);
  card.innerHTML = `
    <h2>${segment.id}</h2>
    <div class="idea">${segment.idea}</div>
    <div>${segment.motifs.map((m) => `<span class="tag">${m}</span>`).join("")}
      <span class="tag">${segment.variant}</span></div>`;
  const canvas = document.createElement("canvas");
  card.append(canvas);
  const z0 = block ? block.start - 150 : 0;
  const z1 = block ? block.end + 60 : slow.until;
  drawTop(canvas, segment.layout.blocks, slow.trail, z0, z1, { scale: 0.16, mark: block && [block.start, block.end] });
  const m = segment.measured;
  const table = document.createElement("table");
  table.innerHTML = `
    <tr><td>faisable</td><td>150 m/s : ${yesNo(slow)} · 275 m/s : ${yesNo(fast)}</td></tr>
    <tr><td>difficulté</td><td>déclarée ${segment.difficulty}, estimée ${m.difficulty}</td></tr>
    <tr><td>réaction</td><td>déclarée ${segment.reaction}, mesurée ${m.reaction ?? "—"}</td></tr>
    <tr><td>fenêtre</td><td>${windows(segment)}</td></tr>
    <tr><td>intensité</td><td>${segment.intensity} · ${segment.duration.toFixed(1)} s · ${m.obstaclesPerSecond} obst./s</td></tr>
    <tr><td>à 150 m/s</td><td>${manoeuvres(slow)} ; toits ${slow.roofTime} s ; ${slow.routes} routes</td></tr>
    <tr><td>à 275 m/s</td><td>${manoeuvres(fast)} ; toits ${fast.roofTime} s ; ${fast.routes} routes</td></tr>`;
  card.append(table);
  for (const alert of segment.alerts) {
    const div = document.createElement("div");
    div.className = "alert";
    div.textContent = `⚠ ${alert}`;
    card.append(div);
  }
  card.addEventListener("click", () =>
    open3D(segment.id, segment.idea, segment.layout, slow.trail, slow.path, [z0, Math.min(z1 + 300, slow.until)]));
  return card;
}

function seedCard(sample, names) {
  const card = document.createElement("div");
  card.className = "card seed";
  const segments = sample.blocks.filter((b) => b.segment).map((b) => b.segment);
  card.innerHTML = `<h2>Seed ${sample.seed} — la première minute${sample.feasible ? "" : " — <span style='color:#c8412b'>INFRANCHISSABLE</span>"}</h2>
    <div class="idea">${segments.length} tronçons : ${segments.join(" → ")}</div>`;
  const strip = document.createElement("div");
  strip.className = "strip";
  const canvas = document.createElement("canvas");
  strip.append(canvas);
  card.append(strip);
  const end = sample.blocks.at(-1)?.end ?? 0;
  drawTop(canvas, sample.blocks, sample.trail, -200, end, { scale: 0.08, horizontal: true, across: 26 });
  const button = document.createElement("button");
  button.textContent = "Voir en 3D";
  button.addEventListener("click", () =>
    open3D(`Seed ${sample.seed}`, names, sample, sample.trail, sample.path, [-200, end]));
  card.append(button);
  return card;
}

function showBoard() {
  const board = $("#board");
  board.replaceChildren();
  const { report } = state;
  if (state.tab === "segments") for (const segment of report.segments) board.append(segmentCard(segment));
  else for (const sample of report.seeds.samples) board.append(seedCard(sample, "suite assemblée par le monde du jeu (60 s)"));
  for (const button of $("#tabs").children) button.classList.toggle("on", button.dataset.tab === state.tab);
}

function showSummary() {
  const { lot, seeds, segments } = state.report;
  const blocked = segments.filter((s) => !s.checks["150"].feasible || !s.checks["275"].feasible).length;
  const alerts = segments.reduce((n, s) => n + s.alerts.length, 0);
  const counts = (o) => Object.entries(o).map(([k, v]) => `${k} ${v}`).join(", ");
  $("#summary").innerHTML = `
    <b>${lot.segments} tronçons</b> (${lot.families} familles, variantes comprises) ·
    <b style="color:${blocked ? "#c8412b" : "inherit"}">${blocked} infranchissable(s)</b> · ${alerts} alerte(s)<br>
    motifs : ${counts(lot.motifs)}<br>
    intensités : ${counts(lot.intensities)} · réactions : ${counts(lot.reactions)} · difficultés : ${counts(lot.difficulties)}<br>
    seeds : ${seeds.count} × ${seeds.seconds} s de jeu sur la courbe de vitesse, ${seeds.failures.length} infranchissable(s)
    (${seeds.wallSeconds} s)${seeds.failures.map((f) => `<br>⚠ seed ${f.seed} : ${f.reason}`).join("")}`;
  $("#legend").innerHTML = LEGEND.map(([k, text]) => `<span><span class="swatch" style="background:${COLORS[k]}"></span>${text}</span>`).join("");
  $("#tabs").innerHTML = "";
  for (const [tab, text] of [["segments", "Tronçons"], ["seeds", "Seeds"]]) {
    const button = document.createElement("button");
    button.dataset.tab = tab;
    button.textContent = text;
    button.addEventListener("click", () => {
      state.tab = tab;
      showBoard();
    });
    $("#tabs").append(button);
  }
}

/* ------------------------------------------------------------------ 3D view */

const three = { renderer: null, scene: null, camera: null, controls: null, world: null, catalog: null, cache: new Map() };
const view = { trail: [], range: [0, 1], advance: 0, playing: false, plane: null };

async function model(id, variant) {
  const key = `${id}#${variant}`;
  if (!three.cache.has(key)) {
    const entry = three.catalog.assets.find((e) => e.id === id);
    const v = entry?.variants[Math.min(variant, entry.variants.length - 1)];
    three.cache.set(key, v ? loadModel(v.file).then(({ object }) => {
      object.add(collisionBoxes(v.collision));
      object.userData.bounds = v.bounds;
      return object;
    }) : Promise.resolve(null));
  }
  return three.cache.get(key);
}

function setup3D() {
  if (three.renderer) return;
  three.renderer = new THREE.WebGLRenderer({ canvas: $("#view"), antialias: true });
  three.renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
  three.scene = makeScene();
  three.scene.fog = new THREE.Fog(SKY, 450, 1800);
  three.camera = new THREE.PerspectiveCamera(50, 1, 1, 6000);
  three.controls = new OrbitControls(three.camera, three.renderer.domElement);
  three.controls.enableDamping = true;
  three.world = new THREE.Group();
  three.scene.add(three.world);
  const frame = () => {
    if ($("#three").classList.contains("open")) {
      const w = window.innerWidth, h = window.innerHeight;
      three.renderer.setSize(w, h, false);
      three.camera.aspect = w / h;
      three.camera.updateProjectionMatrix();
      if (view.playing) {
        view.advance = Math.min(1000, view.advance + 2);
        if (view.advance >= 1000) view.playing = false;
        movePlane(true);
      }
      three.controls.update();
      three.renderer.render(three.scene, three.camera);
    }
    requestAnimationFrame(frame);
  };
  requestAnimationFrame(frame);
}

/** The plane's centre at z along the trail (interpolated). */
function trailAt(z) {
  const t = view.trail;
  if (!t.length) return [0, LANES.groundHeight, z];
  let i = t.findIndex((p) => p[2] >= z);
  if (i <= 0) return i === 0 ? t[0] : t.at(-1);
  const [a, b] = [t[i - 1], t[i]];
  const k = (z - a[2]) / Math.max(1e-6, b[2] - a[2]);
  return [a[0] + (b[0] - a[0]) * k, a[1] + (b[1] - a[1]) * k, z];
}

function movePlane(follow) {
  const [z0, z1] = view.range;
  const z = z0 + (view.advance / 1000) * (z1 - z0);
  const before = view.plane.position.clone();
  const [x, y] = trailAt(z);
  view.plane.position.set(x, y - view.plane.userData.centre, z);
  $("#advance").value = view.advance;
  $("#advance-value").textContent = `${z.toFixed(0)} m`;
  if (follow) {
    const dz = view.plane.position.z - before.z, dy = view.plane.position.y - before.y;
    three.camera.position.z += dz;
    three.controls.target.z += dz;
    three.camera.position.y += dy;
    three.controls.target.y += dy;
  }
}

function gameCamera() {
  const p = view.plane.position, y = p.y + view.plane.userData.centre;
  const portrait = window.innerWidth < window.innerHeight;
  three.camera.fov = portrait ? 64 : 50;
  three.camera.position.set(p.x * 0.5, y + (portrait ? 40 : 30), p.z + (portrait ? -170 : -120));
  three.controls.target.set(p.x * 0.5, y, p.z + 160);
}
function sideCamera() {
  const z = view.plane.position.z + 600;
  three.camera.fov = 50;
  three.camera.position.set(-900, 60, z);
  three.controls.target.set(0, 20, z);
}
function aboveCamera() {
  const z = view.plane.position.z;
  three.camera.fov = 50;
  three.camera.position.set(160, 420, z - 380);
  three.controls.target.set(0, 0, z + 520);
}

async function open3D(title, idea, layout, trail, path, range) {
  setup3D();
  $("#three").classList.add("open");
  $("#three-title").textContent = title;
  $("#three-idea").textContent = idea;
  $("#three-values").textContent = "Chargement des modèles…";
  view.trail = trail ?? [];
  view.range = range;
  view.advance = 0;
  view.playing = false;
  const world = three.world;
  world.clear();

  // The pieces the game's world placed: [model, variant, x, y, z, turn, stretch].
  const occupied = [[], [], []];
  const objects = await Promise.all(layout.pieces.map(async ([id, variant, x, y, z, turn, stretch]) => {
    const source = await model(id, variant);
    if (!source) return null;
    const object = source.clone();
    object.position.set(x, y, z);
    object.rotation.y = turn * (Math.PI / 2);
    object.scale.z = stretch;
    const lane = Math.round(1 - x / LANES.laneSpacing);
    const b = source.userData.bounds;
    if (lane >= 0 && lane < 3 && b && id.startsWith("tower."))
      occupied[lane].push([z + b.min[2] * stretch - 20, z + b.max[2] * stretch + 20]);
    return object;
  }));
  for (const object of objects) if (object) world.add(object);

  // Decor: the shared towers of the peaks (as cimes.html).
  const decorGroup = new THREE.Group();
  decorGroup.visible = $("#decor").checked;
  decorGroup.userData.decor = true;
  const puts = [];
  decor(occupied, range[0] - 400, range[1] + 1500, (id, at, { seed = 0, yaw = 0 } = {}) => puts.push({ id, at, seed, yaw }));
  const decorEntries = (id) => three.catalog.assets.find((e) => e.id === id)?.variants.length ?? 1;
  for (const { id, at, seed, yaw } of puts) {
    const source = await model(id, Math.abs(seed) % decorEntries(id));
    if (!source) continue;
    const object = source.clone();
    object.position.set(...at);
    object.rotation.y = yaw;
    decorGroup.add(object);
  }
  world.add(decorGroup);

  // The plane, and the validator's path as a line.
  const planeSource = await model("plane.airliner", 0);
  view.plane = planeSource.clone();
  const box = new THREE.Box3().setFromObject(planeSource);
  view.plane.userData.centre = (box.min.y + box.max.y) / 2;
  world.add(view.plane);
  if (view.trail.length) {
    const line = new THREE.Line(
      new THREE.BufferGeometry().setFromPoints(view.trail.map(([x, y, z]) => new THREE.Vector3(x, y, z))),
      new THREE.LineBasicMaterial({ color: 0x2563c9 }));
    line.userData.trail = true;
    world.add(line);
  }
  // Lane edges on the flight floor.
  const points = [];
  for (const k of [-1.5, -0.5, 0.5, 1.5]) points.push(k * LANES.laneSpacing, 0, range[0], k * LANES.laneSpacing, 0, range[1]);
  world.add(new THREE.LineSegments(new THREE.BufferGeometry().setAttribute("position", new THREE.Float32BufferAttribute(points, 3)),
    new THREE.LineBasicMaterial({ color: 0x5f7e9f, transparent: true, opacity: 0.45 })));

  world.traverse((object) => {
    if (object.userData.collision) object.visible = $("#boxes").checked;
    if (object.userData.trail) object.visible = $("#trail").checked;
    if (object.isMesh) addHeightFog(object.material);
  });
  heightFog.amount.value = 1;
  const moves = (path ?? []).map((d) => `${(d.z ?? 0).toFixed(0).padStart(6)} m  ${d.move}`);
  $("#three-values").textContent = moves.length
    ? `Gestes du validateur (à la vitesse de la trace) :\n${moves.join("\n")}`
    : "Aucun geste nécessaire.";
  movePlane(false);
  gameCamera();
}

function toggle(selector, test) {
  $(selector).addEventListener("change", (e) =>
    three.world?.traverse((o) => {
      if (test(o)) o.visible = e.target.checked;
    }));
}
toggle("#boxes", (o) => o.userData.collision);
toggle("#trail", (o) => o.userData.trail);
toggle("#decor", (o) => o.userData.decor);
$("#close").addEventListener("click", () => $("#three").classList.remove("open"));
$("#advance").addEventListener("input", (e) => {
  view.advance = Number(e.target.value);
  movePlane(true);
});
$("#play").addEventListener("click", () => {
  if (view.advance >= 1000) view.advance = 0;
  view.playing = !view.playing;
});
$("#camera").addEventListener("click", gameCamera);
$("#side").addEventListener("click", sideCamera);
$("#above").addEventListener("click", aboveCamera);

/* ------------------------------------------------------------------ start */

if (import.meta.hot) {
  import.meta.hot.on("g2t:segments", ({ state: s, message }) => {
    if (s === "failed") $("#status").textContent = `just segments a échoué :\n${message}`;
    else if (s === "running") $("#status").textContent = "";
    else if (s === "done") window.location.reload();
  });
}

async function main() {
  const response = await fetch("/world/segments-report.json", { cache: "no-store" });
  if (!response.ok) {
    $("#status").textContent = "Pas de rapport : lancer « just segments » (il écrit build/world/segments-report.json).";
    return;
  }
  state.report = await response.json();
  three.catalog = await loadCatalog();
  const tab = new URLSearchParams(window.location.search).get("tab");
  if (tab === "seeds") state.tab = "seeds";
  showSummary();
  showBoard();
  const id = new URLSearchParams(window.location.search).get("segment");
  const segment = state.report.segments.find((s) => s.id === id);
  if (segment) $("#board").children[state.report.segments.indexOf(segment)].click();
}

main().catch((error) => ($("#status").textContent = `La planche n'a pas pu démarrer : ${error.message}`));
