// View of the peaks (C07 T2): the models of the world of peaks in context,
// around the plane on its grid. A short run is written in the segments'
// notation (docs/chantiers/C07-monde.md, A3) and laid out as the world will
// do it (T3): rows in seconds turned into metres at the chosen speed, long
// buildings made of a ramp and sections end to end, objects on the surface
// of their cell, towers from the fog; decor under the grid and beside it.
// The flight floor is y = 0, as in the simulation; every tower's base is
// the cut, CIMES.cut under it.
import * as THREE from "three";
import { OrbitControls } from "three/examples/jsm/controls/OrbitControls.js";
import { LANES, laneX, poses } from "../assets/lanes.mjs";
import { CIMES } from "../assets/cimes.mjs";
import { mastX } from "../assets/families/cimes-crane.mjs";
import { MODELS } from "../assets/models.mjs";
import { SKY, collisionBoxes, loadCatalog, loadModel, makeScene } from "./render.js";
import { addHeightFog, decor, hash, heightFog } from "./peaks.js";

const $ = (selector) => document.querySelector(selector);

/**
 * The run, as a segment would be written (A3): the plane comes from the
 * bottom; each row is its gap after the row under it, in seconds, then the
 * three lanes (left, middle, right), two characters each: the surface
 * (. floor, = roof, / ramp, 1 2 3 steps, # tower) then the object (. none,
 * A mast, W water tank, H helicopter, h helicopter with a load, G crane jib,
 * P skybridge, s low scaffold, S high scaffold, J high crane jib).
 */
const RUN = `
  +1.5  .. == ..   ← le toit continue
  +0.5  .. 3. ..   ← escalier : troisième marche
  +0.5  .. 2. ..   ← escalier : deuxième marche
  +0.6  .. 1. ..   ← escalier : première marche
  +1.2  .G .G ..   ← grue : se baisser à gauche ou au centre, ou aller à droite
  +1.3  .A ## ##   ← plongeon : à gauche, sauter le mât
  +0.5  .. .. ..   ← fin des toits : chute de 44 m
  +1.0  == =A ==   ← mât sur le toit
  +1.0  =H == =W   ← hélico (se baisser) et château d'eau (sauter)
  +1.0  =h == ==   ← hélico porteur sur le toit
  +1.4  == == ==   ← les toits : changer de couloir librement
  +1.0  .. // ..   ← montée : la rampe au centre
  +1.2  .h .. ..   ← hélico porteur : sauter la charge
  +1.0  .A .A .A   ← barrière de mâts : sauter
  +1.4  .H .H ##   ← sous les hélicos : se baisser
  +1.4  .P .P .P   ← passerelle sur toute la largeur : se baisser
  +1.3  .. .. .P   ← passerelle à droite (ou enseigne, nacelle) : se baisser, ou à côté
  +1.5  .S .S .S   ← échafaudage haut sur toute la largeur : se baisser
  +1.5  .s .s ..   ← échafaudage bas sur deux couloirs : sauter, ou à droite
  +1.0  ## .. ##   ← la porte : aller au centre
  +1.4  .. .J .J   ← flèche haute à droite : passer dessous en roulant
  +0.35 .J .J ..   ← flèche haute au-dessus de la retombée
  +0.35 .A .A ..   ← deux mâts entre deux flèches hautes : aller à droite, sans sauter
  +1.2  .J .J ..   ← flèche haute avant les mâts
`;

const FLOORS = { ".": 0, "=": CIMES.roof, "/": 0, 1: CIMES.steps[0], 2: CIMES.steps[1], 3: CIMES.steps[2], "#": 0 };

/** Rows of the run from the plane on: { gap, cells: [[surface, object] × 3], note }. */
function parseRun(text) {
  return text.trim().split("\n").reverse().map((line) => {
    const [code, note = ""] = line.split("←").map((s) => s.trim());
    const [gap, ...cells] = code.split(/\s+/);
    if (cells.length !== 3 || cells.some((c) => c.length !== 2)) throw new Error(`bad row: ${line}`);
    return { gap: Number(gap), cells: cells.map((c) => [c[0], c[1]]), note };
  });
}

/* ------------------------------------------------------------------ state */

const view = { speed: 150, advance: 0 };
const renderer = new THREE.WebGLRenderer({ canvas: $("#view"), antialias: true });
renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
const scene = makeScene();
scene.fog = new THREE.Fog(SKY, 450, 1800); // the game's distance fog, a little longer
const camera = new THREE.PerspectiveCamera(50, 1, 1, 6000);
const controls = new OrbitControls(camera, renderer.domElement);
controls.enableDamping = true;
const world = new THREE.Group();
scene.add(world);
let plane = null;
let length = 0;
let rows = [];

/** The surface under lane `lane` at z (as the world's sim::Ground will say): floor, ramp, step or roof. */
function surfaceAt(lane, z) {
  const i = rows.findLastIndex((row) => row.z <= z);
  if (i < 0) return 0;
  const [surface] = rows[i].cells[lane];
  if (surface === "/") return Math.min(1, (z - rows[i].z) / CIMES.rampLength) * CIMES.roof;
  return FLOORS[surface];
}

/* ------------------------------------------------------------------ layout */

let models = {}; // silhouette → object
let variantsOf = {}; // id → silhouettes
let collisionOf = {}; // silhouette → collision boxes (the catalog's)

/** A copy of a model (a variant of `id` picked by `seed`), its base at `at`, turned by `yaw`. */
function place(id, at, { seed = 0, yaw = 0, scaleZ = 1, variant } = {}) {
  const names = variantsOf[id] ?? [];
  const name = variant ?? names[Math.floor(hash(seed, 17) * names.length)];
  const model = models[name];
  if (!model) return null;
  const object = model.clone();
  object.position.set(...at);
  object.rotation.y = yaw;
  object.scale.z = scaleZ;
  world.add(object);
  return object;
}

const depthOf = (name) => {
  const box = new THREE.Box3().setFromObject(models[name]);
  return box.max.z - box.min.z;
};

/**
 * Sections of a long building over [z0, z1] in lane x (B1): the longest that
 * fit, end to end; a rest shorter than 40 m stretches the last one.
 * `names`: the variants to use, longest first.
 */
function sections(names, x, z0, z1) {
  let z = z0;
  while (z1 - z > 1) {
    const left = z1 - z;
    const name = names.find((n) => depthOf(n) <= left) ?? names.at(-1);
    const fit = Math.min(depthOf(name), left);
    const depth = left - fit < 40 ? left : fit;
    place(null, [x, -CIMES.cut, z + depth / 2], { variant: name, scaleZ: depth / depthOf(name) });
    z += depth;
  }
}

const longest = (id) => [...variantsOf[id]].sort((a, b) => depthOf(b) - depthOf(a));

function layout() {
  world.clear();
  rows = parseRun(RUN);
  let z = 0;
  for (const row of rows) row.z = z += row.gap * view.speed;
  length = z + 1.5 * view.speed;
  const report = [`Vitesse ${view.speed} m/s : 1 s = ${view.speed} m`, ""];
  const occupied = [[], [], []]; // per lane: [z0, z1] where something stands in the lane

  // Long buildings and stairs, lane by lane: a run of non-floor surfaces.
  for (let lane = 0; lane < 3; lane++) {
    const x = laneX(LANES, lane);
    rows.forEach((row, i) => {
      const [surface] = row.cells[lane];
      const end = i + 1 < rows.length ? rows[i + 1].z : length;
      const seed = lane * 100 + i;
      if (surface === "/") {
        place("tower.ramp", [x, -CIMES.cut, row.z + CIMES.rampLength / 2], { seed });
        sections(longest("tower.roof"), x, row.z + CIMES.rampLength, end);
      } else if (surface === "=") sections(longest("tower.roof"), x, row.z, end);
      else if ("123".includes(surface))
        sections([variantsOf["tower.step"][Number(surface) - 1]], x, row.z, end); // a: +11 m, b: +22 m, c: +33 m
      if (surface !== "." && surface !== "#") occupied[lane].push([row.z, end]);
    });
  }

  // Objects on the surface of their cell.
  rows.forEach((row, i) => {
    const cranes = { G: [], J: [] };
    const spans = [];
    const scaffolds = { s: [], S: [] };
    row.cells.forEach(([surface, object], lane) => {
      const x = laneX(LANES, lane), y = FLOORS[surface], seed = i * 10 + lane;
      if (surface === "#") {
        const tower = place("tower.obstacle", [x, -CIMES.cut, 0], { seed });
        if (tower) tower.position.z = row.z + depthOf(tower.userData.name) / 2; // its front on the row
        occupied[lane].push([row.z - 20, row.z + 60]);
      } else if (object === "A") {
        if (y === 0) place("obstacle.mast", [x, -CIMES.cut, row.z], { seed });
        else place("obstacle.roof-mast", [x, y, row.z], { seed });
      } else if (object === "W") place("obstacle.water-tank", [x, y, row.z], { seed });
      else if (object === "H") place("obstacle.helicopter", [x, y + CIMES.duckBottom, row.z], { seed, yaw: Math.PI });
      else if (object === "h") place("obstacle.helicopter-load", [x, y + CIMES.loadBottom, row.z], { seed, yaw: Math.PI });
      else if (object === "G" || object === "J") cranes[object].push(lane);
      else if (object === "P") spans.push([lane, y]);
      else if (object === "s" || object === "S") scaffolds[object].push([lane, y]);
      if (object === "A" && y === 0) occupied[lane].push([row.z - 20, row.z + 20]);
    });
    for (const [letter, lanes] of Object.entries(cranes)) {
      if (!lanes.length) continue;
      // The mast outside the grid on the side of the jib's lanes, the jib
      // pointing in; J: the high crane (C08 T4), placed the same way.
      const id = letter === "G" ? "obstacle.tower-crane" : "obstacle.tower-crane-high";
      const listed = MODELS.find((m) => m.id === id);
      const left = lanes.includes(0), v = lanes.length > 1 ? 1 : 0;
      const name = variantsOf[id][v];
      const params = { ...listed.params, ...listed.variants[v].params };
      const mastWorld = (left ? 1 : -1) * (1.5 * LANES.laneSpacing + 10);
      const yaw = left ? Math.PI : 0; // the model's jib points towards +x
      const offset = (left ? -1 : 1) * mastX(params);
      const y = FLOORS[row.cells[lanes[0]][0]];
      place(id, [mastWorld - offset, -CIMES.cut + y, row.z], { variant: name, yaw });
    }
    if (spans.length) {
      // A skybridge (C08) from its core beside the grid: over one lane, the
      // bridge, the sign or the gondola; its box's +x face on the grid's
      // edge on the core's side (game/world, World::add_skybridge).
      const n = spans.length, left = spans[0][0] === 0, seed = i * 10;
      const pick = n === 1 ? Math.floor(hash(seed, 31) * 3) : 0;
      const id = ["obstacle.skybridge", "obstacle.skybridge-sign", "obstacle.skybridge-gondola"][pick];
      const name = pick === 0 ? variantsOf[id][n - 1] : variantsOf[id][0];
      const [span] = collisionOf[name];
      const x = 1.5 * LANES.laneSpacing - span.max[0];
      place(id, [left ? x : -x, -CIMES.cut + spans[0][1], row.z - span.min[2]], { variant: name, yaw: left ? 0 : Math.PI });
    }
    for (const [letter, lanes] of Object.entries(scaffolds)) {
      if (!lanes.length) continue;
      // A scaffold (C08 T3) from its tower beside the grid, like a
      // skybridge (game/world, World::add_scaffold).
      const id = letter === "s" ? "obstacle.scaffold" : "obstacle.scaffold-high";
      const left = lanes[0][0] === 0, name = variantsOf[id][lanes.length - 1];
      const [box] = collisionOf[name];
      const x = 1.5 * LANES.laneSpacing - box.max[0];
      place(id, [left ? x : -x, -CIMES.cut + lanes[0][1], row.z - box.min[2]], { variant: name, yaw: left ? 0 : Math.PI });
    }
    report.push(`${row.z.toFixed(0).padStart(5)} m  ${row.cells.map((c) => c.join("")).join(" ")}  ${row.note}`);
  });

  // Decor: under the grid where nothing stands, and beside it, by blocks of 60 m.
  const decorGroup = new THREE.Group();
  decorGroup.visible = $("#decor").checked;
  const before = world.children.length;
  decor(occupied, -360, length + 1500, (id, at, options) => place(id, at, options));
  for (const object of world.children.splice(before)) decorGroup.add(object);
  world.add(decorGroup);

  // The plane, in the middle lane, riding over the floor.
  const planeModel = models["plane.airliner"];
  plane = planeModel.clone();
  const planeBox = new THREE.Box3().setFromObject(planeModel);
  plane.userData.centre = (planeBox.min.y + planeBox.max.y) / 2;
  world.add(plane);

  // Lines along the run at the plane's heights (on the floor), lane edges.
  const lines = new THREE.Group();
  lines.visible = $("#lines").checked;
  const xs = [-1.5, -0.5, 0.5, 1.5].map((k) => k * LANES.laneSpacing);
  const points = [];
  for (const x of xs) {
    points.push(x, 0, -200, x, 0, length);
    for (const { y } of poses(LANES)) points.push(x, y, -200, x, y, length);
  }
  for (const row of rows) points.push(xs[0], 0, row.z, xs[3], 0, row.z);
  lines.add(new THREE.LineSegments(new THREE.BufferGeometry().setAttribute("position", new THREE.Float32BufferAttribute(points, 3)),
    new THREE.LineBasicMaterial({ color: 0x5f7e9f, transparent: true, opacity: 0.45 })));
  world.add(lines);

  world.traverse((object) => {
    if (object.userData.collision) object.visible = $("#boxes").checked;
    if (object.isMesh) addHeightFog(object.material);
  });
  heightFog.amount.value = $("#fog").checked ? 1 : 0;
  $("#values").textContent = report.join("\n");
  movePlane();
}

/* ------------------------------------------------------------------ camera, UI */

function movePlane() {
  const z = (view.advance / 1000) * length;
  $("#advance").value = view.advance;
  plane.position.set(laneX(LANES, 1), surfaceAt(1, z) + LANES.groundHeight - plane.userData.centre, z);
  $("#advance-value").textContent = `${z.toFixed(0)} m (${(z / view.speed).toFixed(1)} s)`;
}

/** Behind the plane and a little above, as the game's camera; wider in portrait. */
function gameCamera() {
  const portrait = window.innerWidth < window.innerHeight;
  const z = plane.position.z, y = surfaceAt(1, z) + LANES.groundHeight;
  camera.fov = portrait ? 64 : 50;
  camera.position.set(0, y + (portrait ? 40 : 30), z + (portrait ? -170 : -120));
  controls.target.set(0, y, z + 160);
  controls.update();
}

function sideCamera() {
  const z = plane.position.z + 600;
  camera.fov = 50;
  camera.position.set(-900, 60, z);
  controls.target.set(0, 20, z);
  controls.update();
}

function aboveCamera() {
  const z = plane.position.z;
  camera.fov = 50;
  camera.position.set(160, 420, z - 380);
  controls.target.set(0, 0, z + 520);
  controls.update();
}

$("#toggle").addEventListener("click", () => {
  const panel = $("#panel");
  panel.classList.toggle("closed");
  $("#toggle").textContent = panel.classList.contains("closed") ? "Réglages" : "Réduire";
});
for (const id of ["#decor", "#lines", "#boxes", "#fog"]) $(id).addEventListener("change", layout);
for (const speed of [150, 275])
  $(`#speed${speed}`).addEventListener("click", () => {
    view.speed = speed;
    layout();
    gameCamera();
  });
$("#advance").addEventListener("input", (e) => {
  const before = plane.position.clone();
  view.advance = Number(e.target.value);
  movePlane();
  // The camera follows the plane.
  const dz = plane.position.z - before.z, dy = plane.position.y - before.y;
  camera.position.z += dz;
  controls.target.z += dz;
  camera.position.y += dy;
  controls.target.y += dy;
  controls.update();
});
$("#camera").addEventListener("click", gameCamera);
$("#side").addEventListener("click", sideCamera);
$("#above").addEventListener("click", aboveCamera);

if (import.meta.hot) {
  import.meta.hot.on("g2t:build", ({ state, message }) => {
    if (state === "failed") $("#status").textContent = `La génération a échoué :\n${message}`;
    else if (state === "done") window.location.reload();
  });
}

function frame() {
  const w = window.innerWidth, h = window.innerHeight;
  renderer.setSize(w, h, false);
  camera.aspect = w / h;
  camera.updateProjectionMatrix();
  controls.update();
  renderer.render(scene, camera);
  requestAnimationFrame(frame);
}

const IDS = ["plane.airliner", "tower.obstacle", "tower.ramp", "tower.roof", "tower.step", "tower.decor", "tower.skyline",
  "obstacle.mast", "obstacle.roof-mast", "obstacle.water-tank", "obstacle.tower-crane", "obstacle.helicopter",
  "obstacle.helicopter-load", "obstacle.skybridge", "obstacle.skybridge-sign", "obstacle.skybridge-gondola",
  "obstacle.scaffold", "obstacle.scaffold-high", "obstacle.tower-crane-high"];

async function main() {
  const catalog = await loadCatalog();
  const entries = catalog.assets.filter((e) => IDS.includes(e.id));
  const missing = IDS.filter((id) => !entries.some((e) => e.id === id));
  if (missing.length) $("#status").textContent = `Absents du catalogue (lancer just assets) : ${missing.join(", ")}`;
  variantsOf = Object.fromEntries(entries.map((e) => [e.id, e.variants.map((v) => v.silhouette)]));
  collisionOf = Object.fromEntries(entries.flatMap((e) => e.variants.map((v) => [v.silhouette, v.collision])));
  const loaded = await Promise.all(entries.flatMap((e) => e.variants.map(async (v) => {
    const { object } = await loadModel(v.file);
    object.add(collisionBoxes(v.collision));
    object.userData.name = v.silhouette;
    return [v.silhouette, object];
  })));
  models = Object.fromEntries(loaded);
  if (window.innerWidth < 600) $("#toggle").click();
  // ?z=metres puts the plane there: a link to a moment of the run.
  const at = Number(new URLSearchParams(window.location.search).get("z"));
  layout();
  if (at > 0) {
    view.advance = Math.min(1000, (at / length) * 1000);
    movePlane();
  }
  if (window.location.hash === "#side") sideCamera();
  else if (window.location.hash === "#above") aboveCamera();
  else gameCamera();
  requestAnimationFrame(frame);
}

main().catch((error) => ($("#status").textContent = `La vue n'a pas pu démarrer : ${error.message}`));
