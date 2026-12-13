// Lane view: the plane on the 3 lanes and its heights (ducked, riding, at a
// jump's top, on a roof: C05), a short run section of the world of peaks'
// obstacles (C07) placed where they will have to be dodged, the cells each
// one blocks (a lane at one of the plane's heights), decor towers on both
// sides, and the grid's dimensions on sliders. Defaults:
// tools/assets/lanes.mjs. On demand, the two chasing jets (C10, decision 2)
// flanking the plane, a little behind and above it, on their own sliders;
// and the coins (C11 T1): a line down the plane's lane, then an arc over the
// telecom mast along a jump's path, spinning together and bobbing a little
// (`?still` in the address stops them, facing the plane, `?still=70` turned
// by 70° to show their edge: for screenshots;
// `#coins` opens on them, like the button « Vue des pièces »; `?fold` folds
// the panel). And the five
// power-ups (C25 T1) around the plane at its riding height, each in the
// luminous ring they share, a coin beside the first for scale, spinning and
// bobbing like the coins (the ring only bobs, facing the camera; `?still`
// stops them too; `#powerups` opens on them, like « Vue des bonus »).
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
  coinSpacing: ["Pièces : écart", "d'une pièce à la suivante, le long du parcours (vue seulement)"],
  coinSpeed: ["Pièces : vitesse de l'avion", "donne la longueur de l'arc du saut (150 au départ, 275 au plus vite)"],
  coinSize: ["Pièces : diamètre", "le modèle (8 m) agrandi ou réduit (vue seulement)"],
};
const UNITS = { coinSpeed: "m/s" }; // the others are metres

// Settings of this view only (not of the game's grid).
// The chasers (C10, decision 2): close escorts, as the user tried them on
// the sliders (C10 T1 review): their wings over the airliner's wing tips,
// a little behind and above (about 5 m clear of its wing). To settle in the
// game in C10 T3.
// The coins (C11, decision 2): one every coinSpacing metres; the arc
// follows the plane's jump at coinSpeed (assets/world/difficulty.json: 150
// to 275 m/s); coinSize scales the model. 8 m every 40 m: chosen by the user
// on 2026-12-12 (20 m at first, halved in number after playing).
const VIEW = {
  obstacleSpacing: 150, chaserSide: 24, chaserBack: 15, chaserHeight: 6, coinSpacing: 40, coinSpeed: 200, coinSize: 8,
};
const RANGES = {
  ...LANE_RANGES, obstacleSpacing: [60, 400, 10],
  chaserSide: [20, 120, 2], chaserBack: [-40, 160, 5], chaserHeight: [-10, 60, 1],
  coinSpacing: [5, 80, 1], coinSpeed: [150, 275, 5], coinSize: [4, 12, 0.5],
};
const CHASERS_KEY = "g2t-lanes-chasers";
const COINS_KEY = "g2t-lanes-coins";
const POWERUPS_KEY = "g2t-lanes-powerups";
const HALO_KEY = "g2t-lanes-halo";
/**
 * The five power-ups (C25, decision 4): where they sit, lane (0 left, 1
 * middle, 2 right) and distance ahead of the plane, at its riding height,
 * before the first obstacle (150 m), the middle one between the middle
 * lane's coins (one every 40 m from 40 m), and their name on the panel.
 */
const POWERUPS = [
  { id: "pickup.afterburner", lane: 0, z: 70, label: "postcombustion" },
  { id: "pickup.magnet", lane: 2, z: 70, label: "aimant" },
  { id: "pickup.shield", lane: 1, z: 100, label: "bouclier" },
  { id: "pickup.double", lane: 0, z: 125, label: "score ×2" },
  { id: "pickup.super-jump", lane: 2, z: 125, label: "super-saut" },
];
// The coin set beside the first power-up for scale, towards the middle.
const POWERUP_COIN_GAP = 14;
// The jump's two halves (game/sim flight.hpp, FlightSettings: jump_rise_time,
// jump_fall_time): an abrupt rise, a softer fall, each a half parabola.
const JUMP_RISE = 0.34, JUMP_FALL = 0.5;
// The coins' animation (decision 7), view only, as the game's view::CoinLook:
// one turn a second, each coin COIN_WAVE of a turn further on per spacing
// along z (a wave down a line), bobbing by COIN_BOB metres.
const COIN_TURNS = 1, COIN_WAVE = 0.125, COIN_BOB = 0.6, COIN_BOB_PERIOD = 1.6;
const STILL = new URLSearchParams(window.location.search).get("still"); // null: spinning; degrees otherwise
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
const coins = []; // the coins laid out, animated by frame()
const powerups = []; // the power-ups and their comparison coin (spinning), their rings (not), animated by frame()

/**
 * Height of the plane's centre over its riding height, `dz` metres after
 * take-off, at `speed`: up to jumpHeight in JUMP_RISE seconds, back down in
 * JUMP_FALL; null once landed.
 */
function jumpLift(dz, speed) {
  const rise = speed * JUMP_RISE, fall = speed * JUMP_FALL;
  if (dz < 0 || dz > rise + fall) return null;
  const u = dz < rise ? 1 - dz / rise : (dz - rise) / fall;
  return grid.jumpHeight * (1 - u * u);
}

/**
 * The coins in the middle lane: a line from just ahead of the plane, an arc
 * over the telecom mast (its top over the mast) along the jump, then the
 * line again after the landing. Returns what the panel says about them.
 */
function layoutCoins(mastZ) {
  const coin = models["pickup.coin"];
  if (!coin || !$("#coins").checked) return [];
  const box = new THREE.Box3().setFromObject(coin);
  const scale = grid.coinSize / (box.max.y - box.min.y);
  const centre = ((box.min.y + box.max.y) / 2) * scale;
  const ride = poseY(grid, "ground");
  const takeOff = mastZ - grid.coinSpeed * JUMP_RISE;
  const landing = mastZ + grid.coinSpeed * JUMP_FALL;
  const end = mastZ + grid.obstacleSpacing * 1.5;
  let line = 0, arc = 0;
  for (let z = 40; z <= end; z += grid.coinSpacing) {
    const lift = jumpLift(z - takeOff, grid.coinSpeed);
    if (lift === null) line++;
    else arc++;
    const object = coin.clone();
    object.scale.setScalar(scale);
    object.userData.y = ride + (lift ?? 0) - centre;
    object.position.set(laneX(grid, 1), object.userData.y, z);
    world.add(object);
    coins.push(object);
  }
  return [
    `Pièces : ${line} en ligne, ${arc} dans l'arc (une tous les ${grid.coinSpacing} m)`,
    `Arc : saut à ${grid.coinSpeed} m/s, décollage ${Math.round(mastZ - takeOff)} m avant le pylône, ` +
      `atterrissage ${Math.round(landing - mastZ)} m après, sommet ${grid.jumpHeight} m plus haut`,
  ];
}

/** An object placed with its centre at [x, y, z]; its bob is about userData.y. */
function placeCentred(model, [x, y, z], spins) {
  const box = new THREE.Box3().setFromObject(model);
  const object = model.clone();
  object.userData.y = y - (box.min.y + box.max.y) / 2;
  object.userData.spins = spins;
  object.position.set(x, object.userData.y, z);
  world.add(object);
  powerups.push(object);
  return object;
}

/**
 * The five power-ups (C25 T1) at the plane's riding height, each in its
 * ring, and a coin beside the first. Returns what the panel says about them.
 */
function layoutPowerUps() {
  if (!$("#powerups").checked) return [];
  const ride = poseY(grid, "ground");
  const ring = $("#halo").checked ? models["pickup.halo"] : null;
  const lines = [];
  for (const { id, lane, z, label } of POWERUPS) {
    const model = models[id];
    if (!model) continue;
    const at = [laneX(grid, lane), ride, z];
    placeCentred(model, at, true);
    if (ring) placeCentred(ring, at, false);
    const size = new THREE.Box3().setFromObject(model).getSize(new THREE.Vector3());
    lines.push(`${label} : ${["gauche", "milieu", "droite"][lane]}, à ${z} m, ${size.x.toFixed(1)} × ${size.y.toFixed(1)} m`);
  }
  const first = POWERUPS[0];
  if (models["pickup.coin"])
    placeCentred(models["pickup.coin"], [laneX(grid, first.lane) - POWERUP_COIN_GAP, ride, first.z], true);
  return ["Bonus (à la hauteur de roulage, pièce de 8 m à côté du premier) :", ...lines];
}

function layout() {
  world.clear();
  coins.length = 0;
  powerups.length = 0;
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
  const chaser = models["plane.chaser"];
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

  // The coins (C11): the arc over the telecom mast, in the middle lane.
  const mastZ = (SECTION.findIndex((s) => s.silhouette === "obstacle.mast.a") + 1) * spacing;
  const coinReport = layoutCoins(mastZ);
  const powerUpReport = layoutPowerUps();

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
    ...(coinReport.length ? ["", ...coinReport] : []),
    ...(powerUpReport.length ? ["", ...powerUpReport] : []),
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

/** Close, from the right, a little above: the first coins of the line up close, the arc beyond. */
function coinsCamera() {
  const ride = poseY(grid, "ground");
  setScenery(true);
  camera.fov = window.innerWidth < window.innerHeight ? 64 : 50;
  camera.position.set(laneX(grid, 1) - 13, ride + 3, 22);
  controls.target.set(laneX(grid, 1), ride, 52);
  controls.update();
}

/**
 * From over the middle lane, ahead of the plane: the five power-ups and
 * their coin up close. The middle lane's line of coins is hidden (it would
 * stand in front of the shield); the box turns it back on.
 */
function powerUpsCamera() {
  const ride = poseY(grid, "ground");
  const portrait = window.innerWidth < window.innerHeight;
  $("#coins").checked = false;
  setScenery(true);
  camera.fov = portrait ? 75 : 58;
  // In portrait, further back to keep the side lanes in.
  camera.position.set(laneX(grid, 1), ride + (portrait ? 22 : 12), portrait ? -80 : 5);
  controls.target.set(laneX(grid, 1), ride, 100);
  controls.update();
}

function sliders() {
  $("#sliders").innerHTML = Object.entries(RANGES).map(([key, [min, max, step]]) => `
    <div class="row">
      <label for="${key}">${LABELS[key][0]} <span id="${key}-value"></span></label>
      <input type="range" id="${key}" min="${min}" max="${max}" step="${step}" value="${grid[key]}" />
      <div class="why">${LABELS[key][1]} · proposé : ${DEFAULTS[key]} ${UNITS[key] ?? "m"}</div>
    </div>`).join("");
  const show = () => {
    for (const key of Object.keys(RANGES)) $(`#${key}-value`).textContent = `${grid[key]} ${UNITS[key] ?? "m"}`;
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
$("#coins").checked = sessionStorage.getItem(COINS_KEY) !== "off";
$("#coins").addEventListener("change", () => {
  sessionStorage.setItem(COINS_KEY, $("#coins").checked ? "on" : "off");
  layout();
});
for (const [id, key] of [["powerups", POWERUPS_KEY], ["halo", HALO_KEY]]) {
  $(`#${id}`).checked = sessionStorage.getItem(key) !== "off";
  $(`#${id}`).addEventListener("change", () => {
    sessionStorage.setItem(key, $(`#${id}`).checked ? "on" : "off");
    layout();
  });
}
$("#boxes").addEventListener("change", layout);
$("#camera").addEventListener("click", () => {
  setScenery(true);
  gameCamera();
});
$("#side").addEventListener("click", sideCamera);
$("#coins-view").addEventListener("click", coinsCamera);
$("#powerups-view").addEventListener("click", powerUpsCamera);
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

/** The coins spin in a wave and bob together (decision 7); still, they face the plane. */
function animateCoins(seconds) {
  const still = STILL !== null;
  const turn = still ? (Number(STILL) || 0) * (Math.PI / 180) : 2 * Math.PI * COIN_TURNS * seconds;
  const bob = still ? 0 : COIN_BOB * Math.sin((2 * Math.PI * seconds) / COIN_BOB_PERIOD);
  const wave = still ? 0 : (2 * Math.PI * COIN_WAVE) / grid.coinSpacing;
  for (const coin of coins) {
    coin.rotation.y = turn + wave * coin.position.z;
    coin.position.y = coin.userData.y + bob;
  }
  // The power-ups spin together, without a wave; their rings face the camera.
  for (const object of powerups) {
    object.rotation.y = object.userData.spins ? turn : 0;
    object.position.y = object.userData.y + bob;
  }
}

function frame(milliseconds) {
  animateCoins(milliseconds / 1000);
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
  const wanted = new Set(["plane.airliner", "plane.chaser", "pickup.coin", ...POWERUPS.map((p) => p.id), "pickup.halo", ...SECTION.map((s) => s.silhouette), ...SCENERY]);
  const missing = [...wanted].filter((name) => !files.has(name));
  if (missing.length) $("#status").textContent = `Absents du catalogue : ${missing.join(", ")}`;
  const loaded = await Promise.all([...wanted].filter((n) => files.has(n)).map(async (name) => {
    const { object } = await loadModel(files.get(name));
    object.add(collisionBoxes(variants.get(name).collision));
    return [name, object];
  }));
  models = Object.fromEntries(loaded);
  // A small screen in portrait starts with the panel folded, and so does
  // `?fold` in the address (for screenshots).
  if (window.innerWidth < 600 || new URLSearchParams(window.location.search).has("fold")) $("#toggle").click();
  sliders();
  layout();
  if (window.location.hash === "#side") sideCamera();
  else if (window.location.hash === "#coins") coinsCamera();
  else if (window.location.hash === "#powerups") powerUpsCamera();
  else gameCamera();
  requestAnimationFrame(frame);
}

main().catch((error) => ($("#status").textContent = `La vue n'a pas pu démarrer : ${error.message}`));
