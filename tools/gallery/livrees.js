// Board of the liveries (C15 T1): the eight proposed liveries on the plane,
// on its grid over the world of peaks, as in the game. The planes are built
// in the page by the plane's script (buildPlaneMesh), no .glb needed; the
// decor comes from the catalog, like the view of the peaks (cimes.js).
//
// ?livery=<id> picks one, ?mode=all shows the eight side by side,
// #quarter, #side or #top picks the camera (the game's by default).
import * as THREE from "three";
import { OrbitControls } from "three/examples/jsm/controls/OrbitControls.js";
import { LANES, laneX, poses } from "../assets/lanes.mjs";
import { buildPlaneMesh, resolveLivery } from "../assets/plane-model.mjs";
import { LIVERIES, TIERS, priceOf } from "../assets/liveries.mjs";
import { MODELS } from "../assets/models.mjs";
import { SKY, gameMaterials, loadCatalog, loadModel, makeScene } from "./render.js";
import { addHeightFog, decor, hash, heightFog } from "./peaks.js";

const $ = (selector) => document.querySelector(selector);

/* ------------------------------------------------------------------ the planes */

/** The plane of `livery` as the game sees it: metres, base centred at the origin, nose towards +z. */
function planeObject(livery) {
  const mesh = buildPlaneMesh(livery);
  const geometry = new THREE.BufferGeometry()
    .setAttribute("position", new THREE.BufferAttribute(mesh.positions, 3))
    .setAttribute("normal", new THREE.BufferAttribute(mesh.normals, 3))
    .setAttribute("color", new THREE.BufferAttribute(mesh.colors, 3)) // linear, like the .glb's COLOR_0
    .setIndex(new THREE.BufferAttribute(mesh.indices, 1));
  // The common scale (scale.mjs, fitModel): the catalog's length, base centred.
  geometry.computeBoundingBox();
  const { min, max } = geometry.boundingBox;
  const { size } = MODELS.find((model) => model.id === "plane.airliner");
  const k = size.length / (max.z - min.z);
  geometry.translate(-(min.x + max.x) / 2, -min.y, -(min.z + max.z) / 2).scale(k, k, k);
  geometry.computeBoundingBox();
  return gameMaterials(new THREE.Mesh(geometry, new THREE.MeshBasicMaterial()));
}

/* ------------------------------------------------------------------ state */

const view = { selected: 0, all: false, shot: "game" };
const renderer = new THREE.WebGLRenderer({ canvas: $("#view"), antialias: true });
renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
const scene = makeScene();
scene.fog = new THREE.Fog(SKY, 450, 1800); // the game's distance fog, a little longer (as cimes.js)
const camera = new THREE.PerspectiveCamera(50, 1, 1, 6000);
const controls = new OrbitControls(camera, renderer.domElement);
controls.enableDamping = true;
const holder = new THREE.Group(); // the plane, turned by "Tourner"
scene.add(holder);
const planes = LIVERIES.map(({ livery }) => planeObject(livery));
let planeY = 0; // the plane's base: its centre at the riding height, as in cimes.js

/* ------------------------------------------------------------------ the world */

const decorGroup = new THREE.Group();
const lines = new THREE.Group();
scene.add(decorGroup, lines);

async function buildWorld() {
  const catalog = await loadCatalog();
  const ids = ["tower.decor", "tower.skyline"];
  const entries = catalog.assets.filter((e) => ids.includes(e.id));
  if (entries.length !== ids.length) $("#status").textContent = "Décor absent du catalogue : lancer just assets.";
  const variantsOf = {}, models = {};
  for (const e of entries) {
    variantsOf[e.id] = e.variants.map((v) => v.silhouette);
    for (const v of e.variants) models[v.silhouette] = (await loadModel(v.file)).object;
  }
  // The decor towers under the grid and beside it (nothing stands in the lanes).
  decor([[], [], []], -600, 2600, (id, at, { seed = 0, yaw = 0 } = {}) => {
    const names = variantsOf[id] ?? [];
    const model = models[names[Math.floor(hash(seed, 17) * names.length)]];
    if (!model) return;
    const object = model.clone();
    object.position.set(...at);
    object.rotation.y = yaw;
    decorGroup.add(object);
  });

  // Lines along the lanes' edges at the plane's heights, and across every 60 m.
  const xs = [-1.5, -0.5, 0.5, 1.5].map((k) => k * LANES.laneSpacing);
  const points = [];
  for (const x of xs) {
    points.push(x, 0, -400, x, 0, 2400);
    for (const { y } of poses(LANES)) points.push(x, y, -400, x, y, 2400);
  }
  for (let z = -360; z < 2400; z += 60) points.push(xs[0], 0, z, xs[3], 0, z);
  lines.add(new THREE.LineSegments(new THREE.BufferGeometry().setAttribute("position", new THREE.Float32BufferAttribute(points, 3)),
    new THREE.LineBasicMaterial({ color: 0x5f7e9f, transparent: true, opacity: 0.45 })));

  scene.traverse((object) => {
    if (object.isMesh) addHeightFog(object.material);
  });
  heightFog.amount.value = 1;
}

/* ------------------------------------------------------------------ cameras */

/** Where each camera looks from, around the plane on the middle lane. */
function shoot(shot) {
  view.shot = shot;
  const y = LANES.groundHeight;
  const portrait = window.innerWidth < window.innerHeight && !view.all;
  camera.fov = 50;
  if (shot === "game") {
    // Behind the plane and a little above, as the game's camera (cimes.js).
    camera.fov = portrait ? 64 : 50;
    camera.position.set(0, y + (portrait ? 40 : 30), portrait ? -170 : -120);
    controls.target.set(0, y, 160);
  } else if (shot === "quarter") {
    // Three-quarter front, as the title screen presents the plane.
    camera.position.set(-48, y + 14, 62);
    controls.target.set(0, y - 2, 2);
  } else if (shot === "side") {
    camera.position.set(-82, y + 3, 4);
    controls.target.set(0, y, 4);
  } else {
    camera.position.set(-20, y + 95, -40);
    controls.target.set(0, y, 8);
  }
  camera.updateProjectionMatrix();
  controls.update();
  for (const id of ["game", "quarter", "side", "top"]) $(`#${id}`).classList.toggle("on", id === shot);
}

/* ------------------------------------------------------------------ panel */

const chips = (colors) =>
  `<span class="chips">${[colors.stripe, colors.accent, colors.body].map((c) => `<span class="chip" style="background:${c}" title="${c}"></span>`).join("")}</span>`;

const priceText = (entry) => (priceOf(entry) ? `${priceOf(entry)} pièces` : "offerte");

function fillPanel() {
  $("#cards").innerHTML = LIVERIES.map((entry, i) => {
    const { title, monogram, colors } = resolveLivery(entry.livery);
    return `<div class="card" data-i="${i}">
      <div class="top">${chips(colors)}<span class="name">${entry.livery.text} <span class="muted">· ${monogram}</span></span>
        <span class="tier ${entry.tier}">${TIERS[entry.tier].name}</span><span class="price">${priceText(entry)}</span></div>
      <div class="idea">${entry.idea} <span class="muted">(${entry.id}, « ${title} »)</span></div>
    </div>`;
  }).join("");
  for (const card of document.querySelectorAll(".card"))
    card.addEventListener("click", () => select(Number(card.dataset.i)));
  $("#tiers").textContent = Object.values(TIERS)
    .map((t) => `${t.name.padEnd(8)} ${String(t.price).padStart(5)} pièces · ${LIVERIES.filter((l) => TIERS[l.tier] === t).map((l) => l.livery.text).join(", ")}`)
    .join("\n");
}

function select(i) {
  view.selected = (i + LIVERIES.length) % LIVERIES.length;
  holder.clear();
  holder.add(planes[view.selected]);
  document.querySelectorAll(".card").forEach((card, k) => card.classList.toggle("on", k === view.selected));
  const url = new URL(window.location.href);
  url.searchParams.set("livery", LIVERIES[view.selected].id);
  window.history.replaceState(null, "", url);
}

function showAll(all) {
  view.all = all;
  $("#one").classList.toggle("on", !all);
  $("#all").classList.toggle("on", all);
  $("#labels").innerHTML = "";
  if (all) {
    $("#labels").innerHTML = LIVERIES.map((entry) => {
      const { colors } = resolveLivery(entry.livery);
      return `<div>${chips(colors)}${entry.livery.text} · ${priceText(entry)}</div>`;
    }).join("");
    if (!$("#panel").classList.contains("closed")) $("#toggle").click(); // the first column needs the room
  } else select(view.selected);
  const url = new URL(window.location.href);
  if (all) url.searchParams.set("mode", "all");
  else url.searchParams.delete("mode");
  window.history.replaceState(null, "", url);
  shoot(view.shot);
}

$("#toggle").addEventListener("click", () => {
  const panel = $("#panel");
  panel.classList.toggle("closed");
  $("#toggle").textContent = panel.classList.contains("closed") ? "Livrées" : "Réduire";
});
$("#one").addEventListener("click", () => showAll(false));
$("#all").addEventListener("click", () => showAll(true));
for (const shot of ["game", "quarter", "side", "top"]) $(`#${shot}`).addEventListener("click", () => shoot(shot));
$("#decor").addEventListener("change", (e) => (decorGroup.visible = e.target.checked));
$("#lines").addEventListener("change", (e) => (lines.visible = e.target.checked));
window.addEventListener("keydown", (e) => {
  if (e.key === "ArrowRight" || e.key === "ArrowDown") select(view.selected + 1);
  else if (e.key === "ArrowLeft" || e.key === "ArrowUp") select(view.selected - 1);
  else return;
  e.preventDefault();
});

if (import.meta.hot) {
  import.meta.hot.on("g2t:build", ({ state, message }) => {
    if (state === "failed") $("#status").textContent = `La génération a échoué :\n${message}`;
    else if (state === "done") window.location.reload();
  });
}

/* ------------------------------------------------------------------ frame */

/** The cells of the side-by-side view: 4 × 2, or 2 × 4 in portrait. */
function cells(w, h) {
  const [columns, rows] = w >= h ? [4, 2] : [2, 4];
  const cw = w / columns, ch = h / rows;
  return LIVERIES.map((_, i) => ({ x: (i % columns) * cw, y: Math.floor(i / columns) * ch, w: cw, h: ch }));
}

let last = performance.now();
function frame(now) {
  const dt = Math.min(0.1, (now - last) / 1000);
  last = now;
  if ($("#turn").checked) holder.rotation.y += dt * 0.35;
  holder.position.y = planeY;
  const w = window.innerWidth, h = window.innerHeight;
  renderer.setSize(w, h, false);
  controls.update();
  if (!view.all) {
    renderer.setScissorTest(false);
    renderer.setViewport(0, 0, w, h);
    camera.aspect = w / h;
    camera.updateProjectionMatrix();
    renderer.render(scene, camera);
  } else {
    renderer.setScissorTest(true);
    const labels = $("#labels").children;
    cells(w, h).forEach((cell, i) => {
      holder.clear();
      holder.add(planes[i]);
      const y = h - cell.y - cell.h; // WebGL counts from the bottom
      renderer.setViewport(cell.x, y, cell.w - 2, cell.h - 2);
      renderer.setScissor(cell.x, y, cell.w - 2, cell.h - 2);
      camera.aspect = cell.w / cell.h;
      camera.updateProjectionMatrix();
      renderer.render(scene, camera);
      Object.assign(labels[i].style, { left: `${cell.x + 8}px`, top: `${cell.y + cell.h - 34}px` });
    });
  }
  requestAnimationFrame(frame);
}

async function main() {
  const centre = planes[0].geometry.boundingBox.max.y / 2;
  planeY = LANES.groundHeight - centre; // its centre at the riding height
  holder.position.x = laneX(LANES, 1); // the middle lane
  for (const plane of planes) addHeightFog(plane.material);
  fillPanel();
  const params = new URLSearchParams(window.location.search);
  const asked = LIVERIES.findIndex((l) => l.id === params.get("livery"));
  view.selected = Math.max(0, asked);
  const hashShot = window.location.hash.slice(1);
  view.shot = ["quarter", "side", "top"].includes(hashShot) ? hashShot : "game";
  showAll(params.get("mode") === "all");
  requestAnimationFrame(frame);
  await buildWorld();
}

main().catch((error) => ($("#status").textContent = `La planche n'a pas pu démarrer : ${error.message}`));
