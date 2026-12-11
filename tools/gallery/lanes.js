// Lane view: the plane on the 3 lanes and its heights (ducked, riding, at a
// jump's top, on a roof: C05), a short run section of the world of peaks'
// obstacles (C07) placed where they will have to be dodged, the cells each
// one blocks (a lane at one of the plane's heights), decor towers on both
// sides, and the grid's dimensions on sliders. Defaults:
// tools/assets/lanes.mjs. On demand, the two chasing jets (C10, decision 2)
// flanking the plane, a little behind and above it, on their own sliders.
import * as THREE from "three";
import { OrbitControls } from "three/examples/jsm/controls/OrbitControls.js";
import { LANES, LANE_RANGES, laneX, poses } from "../assets/lanes.mjs";
import { CIMES } from "../assets/cimes.mjs";
import { mastX } from "../assets/families/cimes-crane.mjs";
import { collision as skybridgeCollision } from "../assets/families/cimes-skybridge.mjs";
import { collision as scaffoldCollision } from "../assets/families/cimes-scaffold.mjs";
import { MODELS } from "../assets/models.mjs";
import { collisionBoxes, loadCatalog, loadModel, makeScene } from "./render.js";

const $ = (selector) => document.querySelector(selector);
const STATE_KEY = "g2t-lanes-c05";
// Half the airliner's height (15.5 m with its tail fin): a cell spans the
// plane at one of its heights.
const PLANE_HALF_HEIGHT = 7.75;
const POSE_NAMES = { duck: "baissé", ground: "roulage", jump: "sommet du saut", upper: "étage haut" };
const poseY = (g, name) => poses(g).find((p) => p.name === name).y;

const LABELS = {
  laneSpacing: ["Écart entre couloirs", "envergure de l'avion 46 m + marge"],
  groundHeight: ["Hauteur de roulage (centre de l'avion)", "au-dessus du sol porteur"],
  upperHeight: ["Étage haut", "sur un toit (+44 m au-dessus du plancher)"],
  jumpHeight: ["Hauteur du saut", "au-dessus du sol quitté"],
  duckDepth: ["Profondeur du baissé", "sous la hauteur de roulage"],
  obstacleSpacing: ["Distance entre obstacles", "le long du parcours (vue seulement)"],
  chaserSide: ["Jets : écart sur le côté", "de l'axe de l'avion au jet (vue seulement)"],
  chaserBack: ["Jets : retrait", "du centre de l'avion au centre du jet, vers l'arrière (vue seulement)"],
  chaserHeight: ["Jets : au-dessus de l'avion", "d'un centre à l'autre (vue seulement)"],
};

// Settings of this view only (not of the game's grid).
// The chasers (C10, decision 2): close escorts, as the user tried them on
// the sliders (C10 T1 review): their wings over the airliner's wing tips,
// a little behind and above (about 5 m clear of its wing). To settle in the
// game in C10 T3.
const VIEW = { obstacleSpacing: 150, chaserSide: 24, chaserBack: 15, chaserHeight: 6 };
const CHASER_LIVERIES = { a: "acier, touche ambre", b: "gris-bleu bicolore", c: "mat sombre, verrière dorée" };
const RANGES = {
  ...LANE_RANGES, obstacleSpacing: [60, 400, 10],
  chaserSide: [20, 120, 2], chaserBack: [-40, 160, 5], chaserHeight: [-10, 60, 1],
};
const CHASERS_KEY = "g2t-lanes-chasers";
const DEFAULTS = { ...LANES, ...VIEW };

/**
 * The run section, in order ahead of the plane. `place` gives the model's
 * position from the grid (its base centre; y = 0 on the flight floor, the
 * towers' base at the cut in the fog, CIMES.cut under it).
 */
const CRANE_JIB = MODELS.find((m) => m.id === "obstacle.tower-crane").variants[0].params;
const SKYBRIDGE_EDGE = skybridgeCollision({ lanes: 2 })[0].max[0]; // the grid's edge in the model
const SCAFFOLD_EDGE = scaffoldCollision({ lanes: 1 })[0].max[0];
const SECTION = [
  { silhouette: "tower.obstacle.a", label: "tour : change de couloir", place: (g) => [laneX(g, 0), -CIMES.cut] },
  {
    silhouette: "obstacle.tower-crane.a", label: "grue : se baisser sous la flèche",
    // Mast just outside the grid on the right, jib pointing into it.
    place: (g) => [-(1.5 * g.laneSpacing + 10) - mastX(CRANE_JIB), -CIMES.cut],
  },
  { silhouette: "obstacle.mast.a", label: "tour télécom : sauter", place: (g) => [laneX(g, 1), -CIMES.cut] },
  { silhouette: "obstacle.helicopter-load", label: "hélico porteur : sauter", place: (g) => [laneX(g, 0), CIMES.loadBottom] },
  { silhouette: "tower.obstacle.b", label: "tour : change de couloir", place: (g) => [laneX(g, 2), -CIMES.cut] },
  { silhouette: "obstacle.helicopter.a", label: "hélico : se baisser", place: (g) => [laneX(g, 2), CIMES.duckBottom] },
  { silhouette: "tower.obstacle.c", label: "tour : change de couloir", place: (g) => [laneX(g, 1), -CIMES.cut] },
  {
    silhouette: "obstacle.skybridge.b", label: "passerelle : se baisser (C08)",
    // From its core outside the grid on the left, over two lanes.
    place: (g) => [1.5 * g.laneSpacing - SKYBRIDGE_EDGE, -CIMES.cut],
  },
  {
    silhouette: "obstacle.scaffold.a", label: "échafaudage bas : sauter (C08)",
    // From its tower outside the grid on the left, over the left lane.
    place: (g) => [1.5 * g.laneSpacing - SCAFFOLD_EDGE, -CIMES.cut],
  },
];

/** Decor on both sides, outside the grid, repeated along the run. */
const SCENERY = ["tower.decor.a", "tower.decor.b", "tower.skyline.a", "tower.decor.c", "tower.decor.d",
  "tower.decor.e", "tower.skyline.b", "tower.decor.f"];

/* ------------------------------------------------------------------ state */

const grid = { ...DEFAULTS, ...JSON.parse(sessionStorage.getItem(STATE_KEY) ?? "{}") };
for (const key of Object.keys(grid)) if (!(key in DEFAULTS)) delete grid[key];

const renderer = new THREE.WebGLRenderer({ canvas: $("#view"), antialias: true });
renderer.setPixelRatio(Math.min(window.devicePixelRatio, 2));
const scene = makeScene();
scene.fog = new THREE.Fog(scene.background, 700, 1600);
const camera = new THREE.PerspectiveCamera(50, 1, 1, 4000);
const controls = new OrbitControls(camera, renderer.domElement);
controls.enableDamping = true;

const world = new THREE.Group(); // rebuilt at every slider change
scene.add(world);

/* ------------------------------------------------------------------ helpers */

/** World-space triangles of an object, for the cell tests. */
function triangles(object) {
  const out = [];
  object.updateMatrixWorld(true);
  object.traverse((mesh) => {
    if (!mesh.isMesh) return;
    const position = mesh.geometry.attributes.position;
    const index = mesh.geometry.index;
    const count = index ? index.count : position.count;
    const v = (i) => new THREE.Vector3().fromBufferAttribute(position, index ? index.getX(i) : i).applyMatrix4(mesh.matrixWorld);
    for (let i = 0; i < count; i += 3) out.push(new THREE.Triangle(v(i), v(i + 1), v(i + 2)));
  });
  return out;
}

/**
 * The cells at depth [z0, z1], one per lane and height of the plane (they
 * overlap: the plane at a jump's top and on the upper floor are close):
 * { lane, pose, box }.
 */
function cells(z0, z1) {
  const out = [];
  for (let lane = 0; lane < 3; lane++)
    for (const { name, y } of poses(grid)) {
      const x = laneX(grid, lane);
      out.push({
        lane, pose: name,
        box: new THREE.Box3(
          new THREE.Vector3(x - grid.laneSpacing / 2, y - PLANE_HALF_HEIGHT, z0),
          new THREE.Vector3(x + grid.laneSpacing / 2, y + PLANE_HALF_HEIGHT, z1),
        ),
      });
    }
  return out;
}

const blockedMaterial = new THREE.MeshBasicMaterial({ color: 0xff5a3c, transparent: true, opacity: 0.28, depthWrite: false });
const planeMaterial = new THREE.MeshBasicMaterial({ color: 0x3c8cff, transparent: true, opacity: 0.12, depthWrite: false });
const lineMaterial = new THREE.LineBasicMaterial({ color: 0x5f7e9f, transparent: true, opacity: 0.45 });

function cellMesh(box, material) {
  const size = box.getSize(new THREE.Vector3()), centre = box.getCenter(new THREE.Vector3());
  const mesh = new THREE.Mesh(new THREE.BoxGeometry(size.x, size.y, Math.max(size.z, 1)), material);
  mesh.position.copy(centre);
  return mesh;
}

/** Lines along the run at the plane's heights, and a frame at each given depth. */
function gridLines(z0, z1, frames) {
  const xs = [-1.5, -0.5, 0.5, 1.5].map((k) => k * grid.laneSpacing);
  const ys = poses(grid).map((p) => p.y);
  const top = Math.max(...ys) + PLANE_HALF_HEIGHT;
  const points = [];
  for (const x of xs) for (const y of ys) points.push(x, y, z0, x, y, z1);
  for (const z of frames) {
    for (const x of xs) points.push(x, 0, z, x, top, z);
    for (const y of ys) points.push(xs[0], y, z, xs[3], y, z);
  }
  const geometry = new THREE.BufferGeometry().setAttribute("position", new THREE.Float32BufferAttribute(points, 3));
  return new THREE.LineSegments(geometry, lineMaterial);
}

/* ------------------------------------------------------------------ layout */

let models = {}; // silhouette → loaded object

function layout() {
  world.clear();
  const spacing = grid.obstacleSpacing;
  const end = (SECTION.length + 1) * spacing;

  // No ground: the void, the towers rising from the fog (C07).

  // The plane, middle lane, riding over the flight floor, its centre on the cell's centre.
  const plane = models["plane.airliner"].clone();
  const planeBox = new THREE.Box3().setFromObject(models["plane.airliner"]);
  plane.position.set(laneX(grid, 1), poseY(grid, "ground") - (planeBox.min.y + planeBox.max.y) / 2, 0);
  world.add(plane);
  const [planeCell] = cells(planeBox.min.z, planeBox.max.z).filter((c) => c.lane === 1 && c.pose === "ground");
  world.add(cellMesh(planeCell.box, planeMaterial));

  // The two chasing jets (C10), mirrored about the plane's axis.
  const chaser = models[`plane.chaser.${$("#livery").value}`];
  if (chaser && $("#chasers").checked) {
    const box = new THREE.Box3().setFromObject(chaser);
    const y = poseY(grid, "ground") + grid.chaserHeight - (box.min.y + box.max.y) / 2;
    for (const side of [-1, 1]) {
      const jet = chaser.clone();
      jet.position.set(laneX(grid, 1) + side * grid.chaserSide, y, -grid.chaserBack);
      world.add(jet);
    }
  }

  // Obstacles every `spacing` metres, and the cells they block.
  const frames = [0];
  const report = [];
  const LANE_NAMES = ["gauche", "milieu", "droite"];
  SECTION.forEach((item, i) => {
    const model = models[item.silhouette];
    if (!model) return;
    const object = model.clone();
    const box = new THREE.Box3().setFromObject(model);
    const z = (i + 1) * spacing;
    const [x, y] = item.place(grid, box);
    object.position.set(x, y, z);
    world.add(object);
    const tris = triangles(object);
    const worldBox = new THREE.Box3().setFromObject(object);
    const blocked = cells(worldBox.min.z, worldBox.max.z).filter((cell) => tris.some((t) => cell.box.intersectsTriangle(t)));
    for (const cell of blocked) world.add(cellMesh(cell.box, blockedMaterial));
    report.push(`${i + 1}. ${item.label} — ${blocked.map((c) => `${LANE_NAMES[c.lane]}/${POSE_NAMES[c.pose]}`).join(", ") || "aucune case"}`);
    frames.push(z);
  });
  world.add(gridLines(-120, end, frames));

  // Decor towers: two rows on each side, outside the grid, from the cut.
  const scenery = new THREE.Group();
  scenery.visible = $("#scenery").checked;
  world.add(scenery);
  const edge = 1.5 * grid.laneSpacing + 30;
  let k = 0;
  for (let z = -200; z < end + 300; z += 55)
    for (const side of [-1, 1])
      for (const row of [0, 1]) {
        const name = SCENERY[(k++ * 7 + row * 3) % SCENERY.length];
        const model = models[name];
        if (!model) continue;
        const object = model.clone();
        const box = new THREE.Box3().setFromObject(model);
        const half = (box.max.x - box.min.x) / 2;
        object.position.set(side * (edge + half + row * 45), -CIMES.cut, z + row * 25);
        object.rotation.y = side > 0 ? -Math.PI / 2 : Math.PI / 2; // fronts face the run
        scenery.add(object);
      }

  // The collision boxes (C06), on every model that carries them.
  const showBoxes = $("#boxes").checked;
  world.traverse((object) => {
    if (object.userData.collision) object.visible = showBoxes;
  });

  $("#values").textContent = [
    `Couloirs : x = ${laneX(grid, 0)}, ${laneX(grid, 1)}, ${laneX(grid, 2)} m`,
    `Hauteurs (centre de l'avion, au-dessus de la rue) : ${poses(grid).map((p) => `${POSE_NAMES[p.name]} ${p.y}`).join(", ")} m`,
    "",
    "Cases bloquées (couloir/hauteur de l'avion) :",
    ...report,
  ].join("\n");
}

/* ------------------------------------------------------------------ camera, UI */

/**
 * Behind the plane and a little above, as the game's camera will be; a
 * phone in portrait gets a wider angle and a step back to keep the lanes in.
 */
function gameCamera() {
  const cruise = poseY(grid, "ground");
  const portrait = window.innerWidth < window.innerHeight;
  camera.fov = portrait ? 64 : 50;
  camera.position.set(0, cruise + (portrait ? 40 : 30), portrait ? -170 : -120);
  controls.target.set(0, cruise, 160);
  controls.update();
}

/** From the right side, level with the grid, scenery hidden, on the first obstacles: heights read best. */
function sideCamera() {
  const cruise = poseY(grid, "jump");
  const z = 2.5 * grid.obstacleSpacing; // the first obstacles; drag to see the others
  setScenery(false);
  camera.fov = 50;
  camera.position.set(-1.6 * grid.obstacleSpacing - 150, cruise + 15, z);
  controls.target.set(0, cruise, z);
  controls.update();
}

function sliders() {
  $("#sliders").innerHTML = Object.entries(RANGES).map(([key, [min, max, step]]) => `
    <div class="row">
      <label for="${key}">${LABELS[key][0]} <span id="${key}-value"></span></label>
      <input type="range" id="${key}" min="${min}" max="${max}" step="${step}" value="${grid[key]}" />
      <div class="why">${LABELS[key][1]} · proposé : ${DEFAULTS[key]} m</div>
    </div>`).join("");
  const show = () => {
    for (const key of Object.keys(RANGES)) $(`#${key}-value`).textContent = `${grid[key]} m`;
  };
  show();
  for (const key of Object.keys(RANGES))
    $(`#${key}`).addEventListener("input", (e) => {
      grid[key] = Number(e.target.value);
      sessionStorage.setItem(STATE_KEY, JSON.stringify(grid));
      show();
      layout();
    });
}

$("#toggle").addEventListener("click", () => {
  const panel = $("#panel");
  panel.classList.toggle("closed");
  $("#toggle").textContent = panel.classList.contains("closed") ? "Réglages" : "Réduire";
});
function setScenery(visible) {
  $("#scenery").checked = visible;
  layout();
}
$("#scenery").addEventListener("change", layout);
$("#chasers").checked = sessionStorage.getItem(CHASERS_KEY) !== "off";
$("#chasers").addEventListener("change", () => {
  sessionStorage.setItem(CHASERS_KEY, $("#chasers").checked ? "on" : "off");
  layout();
});
$("#livery").innerHTML = Object.entries(CHASER_LIVERIES).map(([name, label]) => `<option value="${name}">${name} — ${label}</option>`).join("");
$("#livery").value = sessionStorage.getItem(`${CHASERS_KEY}-livery`) ?? "a";
$("#livery").addEventListener("change", () => {
  sessionStorage.setItem(`${CHASERS_KEY}-livery`, $("#livery").value);
  layout();
});
$("#boxes").addEventListener("change", layout);
$("#camera").addEventListener("click", () => {
  setScenery(true);
  gameCamera();
});
$("#side").addEventListener("click", sideCamera);
$("#reset").addEventListener("click", () => {
  Object.assign(grid, DEFAULTS);
  sessionStorage.removeItem(STATE_KEY);
  sliders();
  layout();
});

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

async function main() {
  const catalog = await loadCatalog();
  const variants = new Map(catalog.assets.flatMap((entry) => entry.variants.map((v) => [v.silhouette, v])));
  const files = new Map([...variants].map(([name, v]) => [name, v.file]));
  const wanted = new Set(["plane.airliner", ...Object.keys(CHASER_LIVERIES).map((n) => `plane.chaser.${n}`), ...SECTION.map((s) => s.silhouette), ...SCENERY]);
  const missing = [...wanted].filter((name) => !files.has(name));
  if (missing.length) $("#status").textContent = `Absents du catalogue : ${missing.join(", ")}`;
  const loaded = await Promise.all([...wanted].filter((n) => files.has(n)).map(async (name) => {
    const { object } = await loadModel(files.get(name));
    object.add(collisionBoxes(variants.get(name).collision));
    return [name, object];
  }));
  models = Object.fromEntries(loaded);
  // A small screen in portrait starts with the panel folded.
  if (window.innerWidth < 600) $("#toggle").click();
  sliders();
  layout();
  if (window.location.hash === "#side") sideCamera();
  else gameCamera();
  requestAnimationFrame(frame);
}

main().catch((error) => ($("#status").textContent = `La vue n'a pas pu démarrer : ${error.message}`));
