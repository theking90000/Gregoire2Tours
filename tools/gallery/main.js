// The model gallery: every model and variant of the catalog, turning, with
// its numbers, the airliner beside it for scale, and the palette. Reloads
// when the models are regenerated (see vite.config.mjs).
import * as THREE from "three";
import { OrbitControls } from "three/examples/jsm/controls/OrbitControls.js";
import { MODELS } from "../assets/models.mjs";
import { LIMITS, resolveModels } from "../assets/model-list.mjs";
import { PALETTE } from "../assets/modeling/palette.mjs";
import { CIMES, fromFloor } from "../assets/cimes.mjs";
import { LANES } from "../assets/lanes.mjs";
import { GROUND, collisionBoxes, loadModel, makeScene } from "./render.js";

const REFERENCE = "plane.airliner"; // shown beside every other model
const TURN_SPEED = 0.35; // rad/s
const STATE_KEY = "g2t-gallery";

const $ = (selector) => document.querySelector(selector);
const status = $("#status");

function setStatus(text, failed = false) {
  status.textContent = text;
  status.classList.toggle("failed", failed);
}

/**
 * Models of the world of peaks (C07) that rise from the fog: their base is
 * the cut, CIMES.cut under the flight floor. Their card shows the grid on
 * the floor and the plane flying on it, where the game will put them.
 */
const FROM_THE_CUT = ["cimes-tower", "cimes-long", "cimes-crane", "cimes-skybridge", "cimes-scaffold", "cimes-runway"];
const floorOf = (listed) =>
  listed && (FROM_THE_CUT.includes(listed.family) || (listed.family === "cimes-mast" && listed.params.host !== false))
    ? CIMES.cut : 0;

/** Ground disc and 10 m grid under a scene whose content spans `radius`, at height `y` (see-through above the ground). */
function addGround(scene, radius, y = 0) {
  const size = Math.ceil((radius * 2.6) / 10) * 10;
  const ground = new THREE.Mesh(
    new THREE.CircleGeometry(size / 2, 48).rotateX(-Math.PI / 2),
    new THREE.MeshLambertMaterial({ color: new THREE.Color(GROUND) }),
  );
  ground.position.y = y - 0.02;
  if (y > 0) Object.assign(ground.material, { transparent: true, opacity: 0.35, depthWrite: false });
  scene.add(ground);
  const grid = new THREE.GridHelper(size, size / 10, 0xb9b2a4, 0xc9c2b4);
  grid.position.y = y - 0.01;
  scene.add(grid);
}

/** A camera that frames `box` from the front right, slightly above, in a view of `aspect` (width / height). */
function frameCamera(camera, box, aspect = 1) {
  const sphere = box.getBoundingSphere(new THREE.Sphere());
  const half = Math.atan(Math.tan(THREE.MathUtils.degToRad(camera.fov / 2)) * Math.min(aspect, 1));
  const distance = (sphere.radius / Math.sin(half)) * 1.02;
  const direction = new THREE.Vector3(0.85, 0.5, 1.2).normalize();
  camera.position.copy(sphere.center).addScaledVector(direction, distance);
  camera.near = distance / 100;
  camera.far = distance * 10;
  camera.lookAt(sphere.center);
  camera.updateProjectionMatrix();
  return sphere;
}

/**
 * A card's scene: the model on a turntable, the reference plane beside it
 * (nose towards the viewer), ground and grid; at the flight floor `floor`
 * metres up for the models of the peaks, the plane riding on it.
 */
function buildStage(model, reference, floor = 0, runway = false) {
  const scene = makeScene();
  const turntable = new THREE.Group();
  turntable.add(model);
  scene.add(turntable);
  const box = new THREE.Box3().setFromObject(model);
  const reach = Math.hypot(box.max.x - box.min.x, box.max.z - box.min.z) / 2;
  const all = box.clone();
  if (reference && runway) {
    // The runway (C13): the plane waits on it, wheels down, where every game starts.
    const plane = reference.clone();
    const planeBox = new THREE.Box3().setFromObject(plane);
    plane.position.set(0, fromFloor(CIMES.runway.top) - planeBox.min.y, -CIMES.runway.length / 2 + CIMES.runway.start);
    turntable.add(plane);
  } else if (reference) {
    const plane = reference.clone();
    const planeBox = new THREE.Box3().setFromObject(plane);
    plane.position.x = reach + 6 - planeBox.min.x;
    if (floor > 0) plane.position.y = floor + LANES.groundHeight - (planeBox.min.y + planeBox.max.y) / 2;
    scene.add(plane);
    all.union(new THREE.Box3().setFromObject(plane));
  }
  // Leave room for the corners swinging round.
  all.expandByPoint(new THREE.Vector3(-reach, 0, -reach)).expandByPoint(new THREE.Vector3(reach, 0, reach));
  addGround(scene, floor > 0 ? reach + 60 : all.getBoundingSphere(new THREE.Sphere()).radius, floor);
  const camera = new THREE.PerspectiveCamera(32, 1, 1, 1000);
  const sphere = frameCamera(camera, all);
  // The enlarged view frames the model alone when it is much smaller than the plane.
  const small = reference && box.getSize(new THREE.Vector3()).length() < 15;
  return { scene, camera, turntable, sphere, box: small ? box.clone().expandByScalar(2) : all };
}

/* ------------------------------------------------------------------ page */

const nf = (x, digits = 1) => x.toLocaleString("fr-FR", { minimumFractionDigits: digits, maximumFractionDigits: digits });

/** "la boîte englobante", or how many boxes were set by hand. */
function collisionText(variant) {
  const boxes = variant.collision ?? [];
  if (!boxes.length) return "la boîte englobante (par défaut)";
  const same = (a, b) => a.every((v, i) => Math.abs(v - b[i]) < 1e-3);
  if (boxes.length === 1 && same(boxes[0].min, variant.bounds.min) && same(boxes[0].max, variant.bounds.max))
    return "la boîte englobante";
  return `${boxes.length} boîte${boxes.length > 1 ? "s" : ""} réglée${boxes.length > 1 ? "s" : ""}`;
}

function cardInfo(item) {
  const { entry, variant, listed, bytes } = item;
  const size = variant.bounds.max.map((v, a) => v - variant.bounds.min[a]);
  const budget = LIMITS[entry.category]?.triangles;
  const over = budget && variant.triangles > budget;
  const name = variant.silhouette === entry.id ? "" : ` <small>${variant.silhouette.slice(entry.id.length + 1)}</small>`;
  const params = listed?.params && Object.keys(listed.params).length
    ? `<details><summary class="muted">réglages${listed.family ? ` (${listed.family})` : ""}</summary><pre>${JSON.stringify(listed.params, null, 1)}</pre></details>`
    : listed?.family ? `<div class="muted">${listed.family}, réglages par défaut</div>`
    : listed?.source ? `<div class="muted">importé de ${listed.source}</div>` : "";
  return `
    <div class="name">${entry.id}${name}
      <span class="badge">${entry.category}</span>${entry.essential ? '<span class="badge essential">indispensable</span>' : ""}
    </div>
    <div><span class="${over ? "over" : ""}">${variant.triangles} triangles</span>
      <span class="muted">/ ${budget ?? "?"} conseillés</span>${over ? ' <span class="over">au-dessus du plafond</span>' : ""} · ${nf(bytes / 1024)} Ko</div>
    <div>${size.map((v) => nf(v)).join(" × ")} m <span class="muted">(largeur × hauteur × longueur)</span></div>
    <div class="muted">collision : ${collisionText(variant)} <span style="color:#d23c3c">(en rouge)</span></div>
    ${params}`;
}

function showPalette() {
  const groups = { buildings: "Immeubles", obstacles: "Obstacles", scenery: "Décor", planes: "Avions", pickups: "À ramasser" };
  $("#palette").innerHTML = Object.entries(PALETTE)
    .sort(([, a], [, b]) => Object.keys(groups).indexOf(a.group) - Object.keys(groups).indexOf(b.group))
    .map(([role, { hex, group, note }]) => `
      <div class="swatch"><div class="chip" style="background:${hex}"></div>
        <div class="text"><b>${role}</b><br>${hex} · ${groups[group]}<br><span class="muted">${note}</span></div></div>`)
    .join("");
}

/* ------------------------------------------------------------------ rendering */

const renderer = new THREE.WebGLRenderer({ canvas: $("#view"), antialias: true, alpha: true });
renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));

const focus = { element: $("#focus"), item: null, renderer: null, camera: null, controls: null };
const cards = [];

function openFocus(item) {
  focus.item = item;
  focus.element.classList.add("open");
  const stage = focus.element.querySelector(".stage");
  if (!focus.renderer) {
    focus.renderer = new THREE.WebGLRenderer({ antialias: true });
    focus.renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
    stage.appendChild(focus.renderer.domElement);
  }
  focus.camera = item.stage.camera.clone();
  frameCamera(focus.camera, item.stage.box, stage.clientWidth / stage.clientHeight);
  focus.controls?.dispose();
  focus.controls = new OrbitControls(focus.camera, focus.renderer.domElement);
  focus.controls.target.copy(item.stage.box.getCenter(new THREE.Vector3()));
  focus.controls.enableDamping = true;
  focus.controls.update();
  focus.element.querySelector(".label").innerHTML = cardInfo(item);
  saveState();
}

function closeFocus() {
  focus.item = null;
  focus.element.classList.remove("open");
  saveState();
}
focus.element.querySelector("button").addEventListener("click", closeFocus);
window.addEventListener("keydown", (e) => e.key === "Escape" && closeFocus());

let last = performance.now();
function frame(now) {
  const dt = Math.min((now - last) / 1000, 0.1);
  last = now;
  for (const { stage } of cards) stage.turntable.rotation.y += TURN_SPEED * dt;

  const width = window.innerWidth, height = window.innerHeight;
  renderer.setSize(width, height, false);
  renderer.setScissorTest(false);
  renderer.setClearColor(0x000000, 0); // a scene background leaves its colour as the clear colour
  renderer.clear();
  renderer.setScissorTest(true);
  for (const card of cards) {
    const r = card.element.getBoundingClientRect();
    if (r.bottom < 0 || r.top > height || r.right < 0 || r.left > width) continue;
    const y = height - r.bottom;
    renderer.setViewport(r.left, y, r.width, r.height);
    renderer.setScissor(r.left, y, r.width, r.height);
    card.stage.camera.aspect = r.width / r.height;
    card.stage.camera.updateProjectionMatrix();
    renderer.render(card.stage.scene, card.stage.camera);
  }

  if (focus.item) {
    const stage = focus.element.querySelector(".stage");
    const w = stage.clientWidth, h = stage.clientHeight;
    focus.renderer.setSize(w, h);
    focus.camera.aspect = w / h;
    focus.camera.updateProjectionMatrix();
    focus.controls.update();
    focus.renderer.render(focus.item.stage.scene, focus.camera);
  }
  requestAnimationFrame(frame);
}

/* ------------------------------------------------------------------ state, reload */

function saveState() {
  sessionStorage.setItem(STATE_KEY, JSON.stringify({ scroll: window.scrollY, focus: focus.item?.variant.silhouette ?? null }));
}

/** Scroll and enlarged model survive a reload; `#building.mid.b` in the URL opens that model. */
function restoreState() {
  const state = JSON.parse(sessionStorage.getItem(STATE_KEY) ?? "null");
  if (state) window.scrollTo(0, state.scroll);
  const wanted = decodeURIComponent(window.location.hash.slice(1)) || state?.focus;
  const item = cards.find((c) => c.variant.silhouette === wanted);
  if (item) openFocus(item);
}

if (import.meta.hot) {
  import.meta.hot.on("g2t:build", ({ state, message, seconds }) => {
    if (state === "running") setStatus("Génération des modèles…");
    else if (state === "failed") setStatus(`La génération a échoué, les modèles affichés sont les précédents :\n${message}`, true);
    else {
      if (seconds) setStatus(`Modèles régénérés en ${seconds} s, rechargement…`);
      saveState();
      window.location.reload();
    }
  });
}

/* ------------------------------------------------------------------ start */

async function main() {
  if (window.location.hash === "#lanes") return window.location.replace("./lanes.html");
  showPalette();
  let listed = [];
  try {
    listed = resolveModels(MODELS);
  } catch (error) {
    setStatus(error.message, true);
  }
  const catalog = await (await fetch("/assets/catalog.json", { cache: "no-store" })).json();
  const items = catalog.assets.flatMap((entry) => entry.variants.map((variant) => ({
    entry, variant, listed: listed.find((l) => l.silhouette === variant.silhouette),
  })));
  const missing = listed.filter((l) => !items.some((i) => i.variant.silhouette === l.silhouette));
  if (missing.length && !status.textContent)
    setStatus(`Pas encore dans le catalogue (lancer just assets) : ${missing.map((l) => l.silhouette).join(", ")}`);

  const loaded = await Promise.all(items.map((item) => loadModel(item.variant.file).catch((error) => ({ error }))));
  // Each model carries its collision boxes (C06), the reference plane's included.
  loaded.forEach((model, i) => model.object?.add(collisionBoxes(items[i].variant.collision)));
  const referenceIndex = items.findIndex((i) => i.entry.id === REFERENCE);
  const reference = loaded[referenceIndex]?.object ?? null;

  const grid = $("#models");
  items.forEach((item, i) => {
    const element = document.createElement("article");
    element.className = "card";
    if (loaded[i].error) {
      element.innerHTML = `<div class="info"><div class="name">${item.variant.silhouette}</div><div class="error">${loaded[i].error.message}</div></div>`;
      grid.appendChild(element);
      return;
    }
    item.bytes = loaded[i].bytes;
    const model = i === referenceIndex ? loaded[i].object.clone() : loaded[i].object;
    item.stage = buildStage(model, item.entry.id === REFERENCE ? null : reference, floorOf(item.listed),
      item.listed?.family === "cimes-runway");
    element.innerHTML = `<div class="stage"></div><div class="info">${cardInfo(item)}</div>`;
    element.addEventListener("click", (e) => {
      if (!e.target.closest("details")) openFocus(item);
    });
    grid.appendChild(element);
    cards.push({ ...item, element: element.querySelector(".stage") });
  });
  restoreState();
  window.addEventListener("scroll", saveState, { passive: true });
  requestAnimationFrame(frame);
}

main().catch((error) => setStatus(`La galerie n'a pas pu démarrer : ${error.message}`, true));
