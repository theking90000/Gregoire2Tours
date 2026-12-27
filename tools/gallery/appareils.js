// Board of the hangar's crafts: the airliner, the other crafts in their
// liveries, the imported characters, and sketches
// of the other candidates, on the grid over the world of peaks, as in the
// game: the craft looked at on the middle lane, the airliner on the left
// one, the two fighter jets behind (C10's places). Each one shows the
// airliner's collision box (the same for all, decision 2), its attachment
// points (trails, explosion, spinning parts' axes) and how it fills the
// box (craft-fit.mjs, the numbers of tests/crafts.test.mjs).
//
// ?craft=<id>&livery=<id> picks one, ?mode=all shows them all side by side,
// #rear, #quarter, #side or #top picks the camera (the game's by default).
import * as THREE from "three";
import { OrbitControls } from "three/examples/jsm/controls/OrbitControls.js";
import { LANES, laneX, poses } from "../assets/lanes.mjs";
import { galleryLooks } from "./collections.js";
import { resolveLivery } from "../assets/plane-model.mjs";
import { LIVERIES, TIERS } from "../assets/liveries.mjs";
import { AIRLINER_BOUNDS, CENTRE, CRAFTS, PLANE_BOX, SKETCHES, craftMeshes, craftModel, craftRig, partModel, sketchMesh } from "../assets/crafts.mjs";
import { FIT, boundsOf, fill, holds, swept, turnAbout } from "../assets/craft-fit.mjs";
import { SKY, collisionBoxes, liveryPlane, loadCatalog, loadModel, makeScene, meshObject } from "./render.js";
import { addHeightFog, decor, hash, heightFog } from "./peaks.js";

const $ = (selector) => document.querySelector(selector);

/* ------------------------------------------------------------------ the crafts */

/** One entry per craft of the board: the crafts of the hangar, then the sketches. */
const ENTRIES = [
  ...CRAFTS.map((craft) => {
    const looks = [...(craft.liveries ?? LIVERIES), ...galleryLooks(craft)];
    return {
      id: craft.id,
      name: craft.name,
      idea: craft.idea,
      price: craft.price,
      craft: craft.family ? { ...craft, liveries: looks } : craft,
      liveries: looks.map((look) => {
        if (look.livery) {
          const { colors } = resolveLivery(look.livery);
          return { ...look, name: look.livery.text, chips: [colors.stripe, colors.accent, colors.body] };
        }
        const { main, accent, body } = look.colors;
        return { ...look, chips: [main, accent, body] };
      }),
    };
  }),
  ...SKETCHES.map((sketch) => ({
    id: sketch.id,
    name: sketch.name,
    idea: sketch.idea,
    sketch,
    liveries: [{ id: "esquisse", name: "Esquisse", tier: "sketch", chips: [sketch.params.main, sketch.params.accent, sketch.params.body] }],
  })),
];

/** Measure before placement on the lane, including the glTF node transforms. */
function geometryTriangles(object) {
  const out = [];
  object.updateMatrixWorld(true);
  object.traverse((mesh) => {
    if (!mesh.isMesh) return;
    const { index, attributes: { position } } = mesh.geometry;
    const vertices = Array.from({ length: position.count }, (_, i) =>
      new THREE.Vector3().fromBufferAttribute(position, i).applyMatrix4(mesh.matrixWorld).toArray());
    const at = (i) => vertices[index ? index.getX(i) : i];
    for (let i = 0; i < (index?.count ?? vertices.length); i += 3) out.push([at(i), at(i + 1), at(i + 2)]);
  });
  return out;
}

/** Sample a swinging limb only between its two extremes, at the same resolution as a rotor. */
function partEnvelope(points, { at, axis, speed, swing }) {
  if (!speed) return points;
  if (!swing) return swept(points, at, axis);
  const steps = Math.max(1, Math.ceil(Math.abs(swing) / (Math.PI / 36)));
  const out = [];
  for (let i = -steps; i <= steps; i++)
    for (const point of points) out.push(turnAbout(point, at, axis, i * swing / steps));
  return out;
}

/** A small marker ball. */
function ball(at, color, radius = 0.9) {
  const mesh = new THREE.Mesh(new THREE.SphereGeometry(radius, 12, 8), new THREE.MeshBasicMaterial({ color, depthTest: false }));
  mesh.position.set(...at);
  mesh.renderOrder = 2;
  return mesh;
}

/** The attachment points of a craft (craftRig): trails in magenta, the explosion in orange, the parts' axes in green. */
function rigMarkers(rig) {
  const group = new THREE.Group();
  group.userData.points = true;
  for (const q of rig.trails) group.add(ball(q, 0xd6249f));
  group.add(ball(rig.explosion, 0xff8a1e, 1.1));
  const points = [];
  for (const { at, axis } of rig.parts) {
    group.add(ball(at, 0x2fbf5b, 0.6));
    points.push(...at.map((v, a) => v - axis[a] * 6), ...at.map((v, a) => v + axis[a] * 6));
  }
  if (points.length) {
    const line = new THREE.LineSegments(new THREE.BufferGeometry().setAttribute("position", new THREE.Float32BufferAttribute(points, 3)),
      new THREE.LineBasicMaterial({ color: 0x2fbf5b, depthTest: false }));
    line.renderOrder = 2;
    group.add(line);
  }
  return group;
}

/**
 * The craft of `entry` in its livery `index`, base centred at the origin
 * (the model's final coordinates): { object, spinners, triangles, envelope }.
 */
function buildCraft(entry, index) {
  const object = new THREE.Group();
  const spinners = [];
  const rig = entry.sketch ? null : entry.rig ?? craftRig(entry.craft);
  let triangles, pieces = [];
  if (entry.sketch) {
    const mesh = sketchMesh(entry.sketch);
    object.add(meshObject(mesh));
    triangles = mesh.triangles.map((t) => t.p);
  } else if (!entry.craft.family) {
    const livery = entry.liveries[index];
    const body = entry.craft.source ? livery.model : liveryPlane(livery.livery);
    if (rig.body_at) body.position.add(new THREE.Vector3(...rig.body_at));
    object.add(body);
    pieces = livery.parts ?? [];
    triangles = geometryTriangles(object);
  } else {
    const { body, parts } = craftMeshes(entry.craft, index);
    object.add(meshObject(body));
    triangles = body.triangles.map((t) => t.p);
    pieces = parts.map((part) => meshObject(part.mesh));
  }
  let envelope = triangles.flat();
  for (const [i, piece] of pieces.entries()) {
    const part = rig.parts[i];
    const pivot = new THREE.Group();
    pivot.position.set(...part.at);
    piece.position.sub(new THREE.Vector3(...part.pivot));
    pivot.add(piece);
    object.add(pivot);
    spinners.push({ pivot, axis: new THREE.Vector3(...part.axis), speed: part.speed, swing: part.swing });
    const placed = geometryTriangles(pivot);
    triangles = triangles.concat(placed);
    // GLBs use assembly-space anchors. Keep the rest placement when
    // attaching a shin to its thigh and measure the parent's swing too.
    let extent = partEnvelope(placed.flat(), part);
    if (part.parent) {
      spinners[part.parent - 1].pivot.attach(pivot);
      extent = partEnvelope(extent, rig.parts[part.parent - 1]);
    }
    envelope = envelope.concat(extent);
  }
  object.add(collisionBoxes([PLANE_BOX]));
  if (rig) object.add(rigMarkers(rig));
  object.traverse((o) => {
    if (!o.isMesh || !o.material.isMeshLambertMaterial) return;
    addHeightFog(o.material);
  });
  return { object, spinners, triangles, envelope: boundsOf(envelope) };
}

const built = new Map(); // "<entry>/<livery>" → buildCraft()
function craftObject(entry, index) {
  const key = `${entry.id}/${index}`;
  if (!built.has(key)) built.set(key, buildCraft(entry, index));
  return built.get(key);
}

/** The fit of an entry, measured on its first livery: { rear, top, side, holds, triangles }. */
const fits = new Map();
function fitOf(entry) {
  if (!fits.has(entry.id)) {
    const { triangles, envelope } = craftObject(entry, 0);
    fits.set(entry.id, { ...fill(triangles, PLANE_BOX), holds: holds(AIRLINER_BOUNDS, envelope), triangles: triangles.length, envelope });
  }
  return fits.get(entry.id);
}

/* ------------------------------------------------------------------ state, scene */

const view = { entry: 1, livery: 0, all: false, shot: "game" };
const renderer = new THREE.WebGLRenderer({ canvas: $("#view"), antialias: true });
renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
const scene = makeScene();
scene.fog = new THREE.Fog(SKY, 450, 1800);
const camera = new THREE.PerspectiveCamera(50, 1, 1, 6000);
const controls = new OrbitControls(camera, renderer.domElement);
controls.enableDamping = true;
const flightY = LANES.groundHeight - CENTRE[1]; // every craft's base: its centre at the riding height
const holder = new THREE.Group(); // the craft looked at, middle lane
holder.position.set(laneX(LANES, 1), flightY, 0);
const beside = new THREE.Group(); // the airliner, left lane
beside.position.set(laneX(LANES, 0), flightY, 0);
const jets = new THREE.Group(); // the fighter jets, behind the craft
scene.add(holder, beside, jets);

const decorGroup = new THREE.Group();
const lines = new THREE.Group();
scene.add(decorGroup, lines);

async function buildWorld(catalog) {
  const ids = ["tower.decor", "tower.skyline", "plane.chaser"];
  const entries = catalog.assets.filter((e) => ids.includes(e.id));
  if (entries.length !== ids.length) $("#status").textContent = "Décor ou jet absent du catalogue : lancer just assets.";
  const variantsOf = {}, models = {};
  for (const e of entries) {
    variantsOf[e.id] = e.variants.map((v) => v.silhouette);
    for (const v of e.variants) models[v.silhouette] = (await loadModel(v.file)).object;
  }
  decor([[], [], []], -600, 2600, (id, at, { seed = 0, yaw = 0 } = {}) => {
    const names = variantsOf[id] ?? [];
    const model = models[names[Math.floor(hash(seed, 17) * names.length)]];
    if (!model) return;
    const object = model.clone();
    object.position.set(...at);
    object.rotation.y = yaw;
    decorGroup.add(object);
  });

  // The jets at their places of C10 (jet_escort.hpp): 24 m to the side (17 on
  // a phone held upright), 15 m behind, 6 m above, centre to centre.
  const chaser = models["plane.chaser"];
  if (chaser) {
    const box = new THREE.Box3().setFromObject(chaser);
    for (const s of [-1, 1]) {
      const jet = chaser.clone();
      jet.userData.side = s;
      jet.position.set(0, LANES.groundHeight + 6 - (box.min.y + box.max.y) / 2, -15 - (box.min.z + box.max.z) / 2);
      jets.add(jet);
    }
  }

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
    if (object.isMesh && object.material.isMeshLambertMaterial) addHeightFog(object.material);
  });
  heightFog.amount.value = 1;
}

/* ------------------------------------------------------------------ cameras */

const portrait = () => window.innerWidth < window.innerHeight && !view.all;

function shoot(shot) {
  view.shot = shot;
  const y = LANES.groundHeight;
  camera.fov = 50;
  if (shot === "game") {
    // Behind the plane and a little above, as the game's camera (cimes.js).
    camera.fov = portrait() ? 64 : 50;
    camera.position.set(0, y + (portrait() ? 40 : 30), portrait() ? -170 : -120);
    controls.target.set(0, y, 160);
  } else if (shot === "rear") {
    camera.position.set(0, y + 6, -95);
    controls.target.set(0, y, 0);
  } else if (shot === "quarter") {
    camera.position.set(-52, y + 16, 66);
    controls.target.set(0, y - 2, 2);
  } else if (shot === "side") {
    camera.position.set(-88, y + 3, 2);
    controls.target.set(0, y, 2);
  } else {
    camera.position.set(-1, y + 110, 0);
    controls.target.set(0, y, 0);
  }
  camera.updateProjectionMatrix();
  controls.update();
  for (const id of ["game", "rear", "quarter", "side", "top"]) $(`#${id}`).classList.toggle("on", id === shot);
}

/* ------------------------------------------------------------------ panel */

const chips = (colors) => `<span class="chips">${colors.map((c) => `<span class="chip" style="background:${c}" title="${c}"></span>`).join("")}</span>`;
const pct = (v, min) => `<span class="${v < min ? "bad" : ""}">${Math.round(v * 100)} %</span>`;

function card(entry, i) {
  const f = fitOf(entry);
  const price = entry.sketch ? `<span class="tier sketch">esquisse</span>` : `<span class="price">${entry.price ? `${entry.price} pièces` : "offert"}</span>`;
  const liveries = entry.sketch ? "" : `<div class="liveries">${entry.liveries.map((l, k) =>
    `<button type="button" data-entry="${i}" data-livery="${k}" class="${l.collection ? "exclusive" : ""}" title="${l.collection ? "Galerie uniquement" : l.idea ?? ""}">${chips(l.chips)}${l.name} · ${l.collection ?? (TIERS[l.tier].price || "offerte")}</button>`).join("")}</div>`;
  return `<div class="card ${entry.sketch ? "sketch" : ""}" data-entry="${i}">
    <div class="top"><span class="name">${entry.name}</span>${price}</div>
    <div class="idea">${entry.idea}</div>
    <div class="fit">remplit ${pct(f.rear, FIT.rear)} derrière · ${pct(f.top, FIT.top)} dessus · ${pct(f.side, FIT.side)} côté ·
      ${f.holds ? "dans l'avion de ligne" : `<span class="bad">dépasse l'avion de ligne</span>`} · ${f.triangles} triangles</div>
    ${liveries}
  </div>`;
}

function fillPanel() {
  $("#crafts").innerHTML = ENTRIES.map((e, i) => (e.sketch ? "" : card(e, i))).join("");
  $("#sketches").innerHTML = ENTRIES.map((e, i) => (e.sketch ? card(e, i) : "")).join("");
  for (const el of document.querySelectorAll(".card"))
    el.addEventListener("click", () => select(Number(el.dataset.entry), 0));
  for (const el of document.querySelectorAll(".liveries button"))
    el.addEventListener("click", (e) => {
      e.stopPropagation();
      select(Number(el.dataset.entry), Number(el.dataset.livery));
    });
  $("#legend").textContent = [
    "Le magenta indique les traînées, l’orange le centre de l’explosion et le vert les axes de rotation.",
    `Les avions restent dans les limites de l’avion de ligne, rotors compris. Le minimum est de ${FIT.rear * 100} % de dos, ${FIT.top * 100} % de dessus et ${FIT.side * 100} % de profil.`,
    `${Object.values(TIERS).map((t) => `${t.name} ${t.price}`).join(" · ")}.`,
  ].join("\n");
}

function select(entry, livery) {
  view.entry = (entry + ENTRIES.length) % ENTRIES.length;
  view.livery = Math.min(livery, ENTRIES[view.entry].liveries.length - 1);
  show();
  document.querySelectorAll(".card").forEach((el) => el.classList.toggle("on", Number(el.dataset.entry) === view.entry));
  document.querySelectorAll(".liveries button").forEach((el) =>
    el.classList.toggle("on", Number(el.dataset.entry) === view.entry && Number(el.dataset.livery) === view.livery));
  const url = new URL(window.location.href);
  url.searchParams.set("craft", ENTRIES[view.entry].id);
  url.searchParams.set("livery", ENTRIES[view.entry].liveries[view.livery].id);
  window.history.replaceState(null, "", url);
}

/** Puts the selected craft in the holder, the airliner beside it (when asked). */
function show(entry = view.entry, livery = view.livery) {
  holder.clear();
  holder.add(craftObject(ENTRIES[entry], livery).object);
  beside.clear();
  if (!view.all && $("#airliner").checked && entry !== 0) beside.add(craftObject(ENTRIES[0], 0).object.clone());
  applyToggles();
}

function applyToggles() {
  scene.traverse((o) => {
    if (o.userData.collision) o.visible = $("#boxes").checked;
    if (o.userData.points) o.visible = $("#points").checked;
  });
  jets.visible = $("#chasers").checked;
  decorGroup.visible = $("#decor").checked;
  lines.visible = $("#lines").checked;
}

function showAll(all) {
  view.all = all;
  $("#one").classList.toggle("on", !all);
  $("#all").classList.toggle("on", all);
  $("#labels").innerHTML = all ? ENTRIES.map((e) => `<div>${e.name}${e.sketch ? " (esquisse)" : ""}</div>`).join("") : "";
  if (all && !$("#panel").classList.contains("closed")) $("#toggle").click();
  const url = new URL(window.location.href);
  if (all) url.searchParams.set("mode", "all");
  else url.searchParams.delete("mode");
  window.history.replaceState(null, "", url);
  show();
  shoot(view.shot);
}

$("#toggle").addEventListener("click", () => {
  const panel = $("#panel");
  panel.classList.toggle("closed");
  $("#toggle").textContent = panel.classList.contains("closed") ? "Appareils" : "Réduire";
});
$("#one").addEventListener("click", () => showAll(false));
$("#all").addEventListener("click", () => showAll(true));
for (const shot of ["game", "rear", "quarter", "side", "top"]) $(`#${shot}`).addEventListener("click", () => {
  shoot(shot);
  window.history.replaceState(null, "", shot === "game" ? window.location.pathname + window.location.search : `#${shot}`);
});
for (const id of ["boxes", "points", "chasers", "decor", "lines"]) $(`#${id}`).addEventListener("change", applyToggles);
$("#airliner").addEventListener("change", () => show());
function navigate(e) {
  if (e.key === "ArrowRight") select(view.entry + 1, 0);
  else if (e.key === "ArrowLeft") select(view.entry - 1, 0);
  else if (e.key === "ArrowDown") select(view.entry, (view.livery + 1) % ENTRIES[view.entry].liveries.length);
  else if (e.key === "ArrowUp") select(view.entry, (view.livery + ENTRIES[view.entry].liveries.length - 1) % ENTRIES[view.entry].liveries.length);
  else return;
  e.preventDefault();
}

if (import.meta.hot) {
  import.meta.hot.on("g2t:build", ({ state, message }) => {
    if (state === "failed") $("#status").textContent = `La génération a échoué :\n${message}`;
    else if (state === "done") window.location.reload();
  });
}

/* ------------------------------------------------------------------ frame */

function cells(w, h) {
  const short = Math.ceil(Math.sqrt(ENTRIES.length / 2));
  const long = Math.ceil(ENTRIES.length / short);
  const [columns, rows] = w >= h ? [long, short] : [short, long];
  const cw = w / columns, ch = h / rows;
  return ENTRIES.map((_, i) => ({ x: (i % columns) * cw, y: Math.floor(i / columns) * ch, w: cw, h: ch }));
}

const start = performance.now();
let last = start;
function frame(now) {
  const dt = Math.min(0.1, (now - last) / 1000);
  last = now;
  const t = (now - start) / 1000;
  if ($("#turn").checked) holder.rotation.y += dt * 0.35;
  const spinTime = $("#spin").checked ? t : 0;
  for (const { spinners } of built.values())
    for (const { pivot, axis, speed, swing } of spinners) {
      const phase = speed * spinTime;
      pivot.quaternion.setFromAxisAngle(axis, swing ? swing * Math.sin(phase) : phase);
    }
  for (const jet of jets.children) jet.position.x = laneX(LANES, 1) + jet.userData.side * (portrait() ? 17 : 24);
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
      show(i, 0);
      const y = h - cell.y - cell.h;
      renderer.setViewport(cell.x, y, cell.w - 2, cell.h - 2);
      renderer.setScissor(cell.x, y, cell.w - 2, cell.h - 2);
      camera.aspect = cell.w / cell.h;
      camera.updateProjectionMatrix();
      renderer.render(scene, camera);
      Object.assign(labels[i].style, { left: `${cell.x + 8}px`, top: `${cell.y + cell.h - 30}px` });
    });
  }
  requestAnimationFrame(frame);
}

async function main() {
  const [catalog, { crafts }] = await Promise.all([
    loadCatalog(),
    fetch("/assets/crafts.json", { cache: "no-store" }).then((response) => response.json()),
  ]);
  async function loadPiece(id) {
    const variant = catalog.assets.find((asset) => asset.id === id)?.variants[0];
    if (!variant) throw new Error(`${id} absent du catalogue : lancer just assets.`);
    return (await loadModel(variant.file)).object;
  }
  await Promise.all(ENTRIES.filter((entry) => entry.craft?.source).map(async (entry) => {
    const { craft, liveries: [livery] } = entry;
    // The exported body and parts are each centred separately. Their offsets come from the build.
    entry.rig = crafts.find((rig) => rig.id === craft.id);
    if (!entry.rig) throw new Error(`${craft.id} absent de crafts.json : lancer just assets.`);
    const ids = [craftModel(craft, livery), ...craft.parts.map((part) => partModel(craft, livery, part))];
    [livery.model, ...livery.parts] = await Promise.all(ids.map(loadPiece));
  }));
  fillPanel();
  window.addEventListener("keydown", navigate);
  const params = new URLSearchParams(window.location.search);
  const id = params.get("craft");
  const sketch = params.get("livery") === "esquisse" && ["seaplane", "bizjet"].includes(id);
  const asked = ENTRIES.findIndex((e) => e.id === (sketch ? `sketch-${id}` : id));
  const entry = asked >= 0 ? asked : 1;
  const livery = Math.max(0, ENTRIES[entry].liveries.findIndex((l) => l.id === params.get("livery")));
  const hashShot = window.location.hash.slice(1);
  view.shot = ["rear", "quarter", "side", "top"].includes(hashShot) ? hashShot : "game";
  select(entry, livery);
  showAll(params.get("mode") === "all");
  requestAnimationFrame(frame);
  await buildWorld(catalog);
  applyToggles();
  document.body.dataset.ready = "1";
}

main().catch((error) => ($("#status").textContent = `La planche n'a pas pu démarrer : ${error.message}`));
