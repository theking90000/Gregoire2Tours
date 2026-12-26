import * as THREE from "three";
import { OrbitControls } from "three/addons/controls/OrbitControls.js";
import { decodeModel, meshObject } from "../render.js";
import { scenes } from "./scenes.js";

const $ = (selector) => document.querySelector(selector);
const dialog = $("dialog");
const areas = {
  views: "Ensemble", mons: "Mons", brussels: "Bruxelles", ixelles: "Ixelles",
  solbosch: "Solbosch · ULB", street: "Mobilier",
};
const models = new Map(JSON.parse($("#data").textContent).map((m) => [m.id, m]));
const entries = [...scenes(models), ...models.values()];
const angles = {
  "ixelles.flagey": [-39, 18], "mons.station": [39, 28], "brussels.flower-carpet": [12, 59],
  "mons.sign": [16, 11], "ixelles.tram": [44, 13], "mons.local-train": [48, 14],
  "mons.houzeau": [-33, 17], "mons.polytech": [15, 23], "brussels.street-plate": [8, 5],
  "solbosch.building-u": [169, 30], "solbosch.building-k": [28, 16],
  "solbosch.building-j": [141, 23], "solbosch.building-s": [-24, 17],
  "solbosch.building-nb": [34, 24], "solbosch.building-a": [-22, 13],
};
// Positions in metres in the centred GLB or the assembled scene.
const stationView = [[-3, 1.8, 128], [0, 10.1, 94]];
const streetViews = {
  "mons.station": stationView, "views.station": stationView,
  "mons.polytech": [[7, 2.65, 36], [0, 8.2, -15]],
  "mons.houzeau": [[-43, 2, 43], [-6, 16, 5]],
  "views.houzeau": [[-43, 2, 43], [-6, 16, 5]],
  "views.solbosch": [[-24, 2.4, 93], [0, 19, 16]],
  "solbosch.building-a": [[-24, 2.4, 93], [0, 19, 16]],
  "solbosch.building-j": [[9, 1.8, -62], [1, 8.5, -24]],
  "solbosch.building-u": [[-22, 1.75, 4], [-24, 5, 22.76]],
  "views.janson": [[9, 1.8, -62], [1, 8.5, -24]],
  "views.group-g": [[-6, 1.75, -16], [-7, 8, 24]],
  "views.mons": [[12, 2.4, 59], [-9, 17, -3]],
  "views.brussels": [[38, 2, 23], [-14, 26, -35]],
  "views.ixelles": [[-36, 2, 52], [5, 15, -12]],
};
const number = new Intl.NumberFormat("fr-BE", { maximumFractionDigits: 1 });
const details = (m) => m.parts ? `${m.parts.length} pièces à la même échelle` :
  `${m.size.map(number.format).join(" × ")} m · ${number.format(m.triangles)} triangles`;
let current, visible = entries;

function selectArea(area) {
  for (const button of $("nav").children) button.setAttribute("aria-pressed", button.value === area);
  for (const section of $("main").children) section.hidden = area && section.id !== area;
  visible = area ? entries.filter((entry) => entry.id.startsWith(area + ".")) : entries;
  window.scrollTo(0, 0);
}

function board() {
  for (const [area, label] of Object.entries({ "": "Tout", ...areas })) {
    const button = document.createElement("button");
    button.textContent = label;
    button.value = area;
    button.onclick = () => selectArea(area);
    $("nav").append(button);
    if (!area) continue;

    const section = document.createElement("section");
    section.id = area;
    const items = entries.filter((m) => m.id.startsWith(area + "."));
    const heading = document.createElement("h2");
    heading.innerHTML = label + '<span class="count">' + items.length + '</span>';
    const grid = document.createElement("div");
    grid.className = "grid";
    for (const item of items) {
      const tile = document.createElement("button");
      tile.className = "tile";
      tile.onclick = () => show(item);
      const img = document.createElement("img");
      img.alt = "";
      item.thumbnail = img;
      const info = document.createElement("small");
      info.textContent = details(item);
      tile.append(img, item.name, info);
      grid.append(tile);
    }
    section.append(heading, grid);
    $("main").append(section);
  }
  selectArea("");
}

// One WebGL context. Render the contact sheet once and redraw the enlarged
// model only when the camera or the available space changes.
const scene = new THREE.Scene();
const camera = new THREE.OrthographicCamera(-1, 1, 1, -1, 0.01, 12);
const light = new THREE.DirectionalLight(0xfff0d7, 2.3);
light.position.set(-3.2, 6, 4);
light.castShadow = true;
light.shadow.mapSize.set(1536, 1536);
light.shadow.normalBias = 0.0016;
light.shadow.bias = -0.00015;
Object.assign(light.shadow.camera, { left: -1.7, right: 1.7, bottom: -1.7, top: 1.7, near: 4, far: 12 });
const floor = new THREE.Mesh(new THREE.PlaneGeometry(60, 60), new THREE.ShadowMaterial({ opacity: 0.19 }));
floor.rotation.x = -Math.PI / 2;
floor.receiveShadow = true;
const subject = new THREE.Group();
scene.add(subject, light, floor, new THREE.HemisphereLight(0xe4f2ff, 0xffe6ce, 1.94));
scene.background = new THREE.Color(0xe6eceb);
let renderer, controls;

function place(item) {
  subject.clear();
  subject.position.set(0, 0, 0);
  subject.scale.setScalar(1);
  if (item.ground) {
    item.base ??= meshObject(item.ground);
    item.base.receiveShadow = true;
    subject.add(item.base);
  }
  const parts = item.parts ?? [[item.id, 0, 0]];
  for (const [id, x, z, angle = 0, y = 0] of parts) {
    const part = models.get(id).mesh.clone();
    part.position.set(x, y, z);
    part.rotation.y = THREE.MathUtils.degToRad(angle);
    subject.add(part);
  }
  const bounds = new THREE.Box3().setFromObject(subject, true);
  const scale = 2 / bounds.getSize(new THREE.Vector3()).length();
  subject.scale.setScalar(scale);
  subject.position.copy(bounds.getCenter(new THREE.Vector3())).multiplyScalar(-scale);
  floor.position.y = subject.position.y + bounds.min.y * scale - 0.0002;
}

// Measure the projected vertices. A tower, a long train and a carpet do not
// fill the frame alike, even with identical bounding spheres.
function frame(item, width, height, angle = item.angle ?? angles[item.id] ?? [26, 19]) {
  controls.object = camera;
  controls.maxPolarAngle = Math.PI / 2;
  const [yaw, elevation] = angle.map(THREE.MathUtils.degToRad);
  camera.position.setFromSphericalCoords(4, Math.PI / 2 - elevation, yaw);
  camera.lookAt(0, 0, 0);
  camera.updateMatrixWorld();
  const view = new THREE.Group();
  view.quaternion.copy(camera.quaternion).invert();
  view.add(subject.clone());
  const bounds = new THREE.Box3().setFromObject(view, true);
  const centre = bounds.getCenter(new THREE.Vector3());
  centre.z = 0;
  centre.applyQuaternion(camera.quaternion);
  const size = bounds.getSize(new THREE.Vector3());
  const h = Math.max(size.y, size.x * height / width) * 0.565;
  const w = h * width / height;
  Object.assign(camera, { left: -w, right: w, bottom: -h, top: h, zoom: 1 });
  camera.position.add(centre);
  camera.updateProjectionMatrix();
  controls.target.copy(centre);
  controls.update();
  renderer.setSize(width, height, false);
  renderer.render(scene, camera);
}

function streetView() {
  const [eye, target] = streetViews[current.id];
  const point = (v) => subject.localToWorld(new THREE.Vector3(...v));
  const { width, height } = renderer.domElement;
  const perspective = new THREE.PerspectiveCamera(width > height ? 47 : 67, width / height, 0.001, 12);
  perspective.position.copy(point(eye));
  controls.object = perspective;
  controls.maxPolarAngle = Math.PI * 0.72;
  controls.target.copy(point(target));
  controls.update();
  renderer.render(scene, perspective);
}

function fit(angle) {
  const { clientWidth, clientHeight } = $("#stage");
  const ratio = Math.min(2, window.devicePixelRatio);
  if (dialog.open && clientWidth && clientHeight)
    frame(current, Math.round(clientWidth * ratio), Math.round(clientHeight * ratio), angle);
}

function show(item) {
  current = item;
  $("#name").textContent = item.name;
  $("#info").textContent = details(item) + (item.parts ? "" : ` · ${number.format(item.bytes / 1024)} Ko`);
  $("#download").hidden = !item.data;
  $("#street-view").hidden = !streetViews[item.id];
  if (item.data) {
    $("#download").href = "data:model/gltf-binary;base64," + item.data;
    $("#download").download = item.id + ".glb";
  }
  if (!dialog.open) dialog.showModal();
  place(item);
  fit();
  history.replaceState(null, "", "#" + item.id);
}

async function start() {
  renderer = new THREE.WebGLRenderer({ antialias: true });
  renderer.shadowMap.enabled = true;
  renderer.shadowMap.type = THREE.PCFShadowMap;
  $("#stage").append(renderer.domElement);
  controls = new OrbitControls(camera, renderer.domElement);
  controls.maxPolarAngle = Math.PI / 2;
  controls.minZoom = 0.33;
  controls.maxZoom = 40;
  controls.addEventListener("change", () => { if (dialog.open) renderer.render(scene, controls.object); });
  await Promise.all([...models.values()].map(async (m) => {
    const bytes = Uint8Array.from(atob(m.data), (c) => c.charCodeAt(0));
    m.mesh = await decodeModel(bytes.buffer);
    m.mesh.traverse((part) => { if (part.isMesh) part.castShadow = part.receiveShadow = true; });
  }));
  board();
  $("#status").textContent = `${models.size} modèles en 3D · Choisissez une vue pour l’explorer.`;
  $("#street-view").onclick = streetView;
  $("#front").onclick = () => fit([0, 1]);
  $("#top").onclick = () => fit([0, 89.99]);
  $("#reset").onclick = () => fit();
  $("#close").onclick = () => dialog.close();
  dialog.onclose = () => history.replaceState(null, "", location.href.split("#")[0]);
  const step = (d) => show(visible[(visible.indexOf(current) + d + visible.length) % visible.length]);
  $("#previous").onclick = () => step(-1);
  $("#next").onclick = () => step(1);
  dialog.onkeydown = (e) => {
    if (e.key === "ArrowRight") step(1);
    if (e.key === "ArrowLeft") step(-1);
  };
  window.addEventListener("resize", () => fit());
  const initial = entries.find((m) => m.id === location.hash.slice(1));
  if (initial) show(initial);

  // Yield between thumbnails so that the first screen is usable immediately.
  // While the dialog owns the canvas, leave its camera alone.
  const pending = new Set(entries);
  while (pending.size) {
    await new Promise(requestAnimationFrame);
    if (dialog.open) await new Promise((resume) => dialog.addEventListener("close", resume, { once: true }));
    const m = visible.find((entry) => pending.has(entry)) ?? pending.values().next().value;
    pending.delete(m);
    place(m);
    if (m.parts) frame(m, 1204, 700);
    else frame(m, 624, 480);
    m.thumbnail.src = renderer.domElement.toDataURL();
  }
}

start().catch((error) => { $("#status").textContent = "Erreur de rendu · " + error.message; });
