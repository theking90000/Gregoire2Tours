import {
  AmbientLight, Box3, Color, DirectionalLight, GridHelper, Group, HemisphereLight,
  PerspectiveCamera, Scene, Vector3, WebGLRenderer,
} from "three";
import { GLTFLoader } from "three/addons/loaders/GLTFLoader.js";
import { MeshoptDecoder } from "three/addons/libs/meshopt_decoder.module.js";

const q = new URLSearchParams(location.search);
const ALIASES = {
  src: "/assets-src/models/boeing767/scene.gltf",
  new: "/assets/models/plane.glb",
};
const models = (q.get("models") ?? "src,new").split(",");
const views = (q.get("views") ?? "game,back,side,top,three").split(",");
const light = q.get("light") ?? "game";
const W = +(q.get("w") ?? 480), H = +(q.get("h") ?? 300);
const zoom = +(q.get("zoom") ?? 1);

const loader = new GLTFLoader().setMeshoptDecoder(MeshoptDecoder);

/** Same placement as Entity3D.normalize() followed by group.scale.set(3,3,3). */
function placeLikeGame(scene) {
  const group = new Group();
  group.add(scene);
  const size = new Vector3();
  new Box3().setFromObject(group).getSize(size);
  const len = size.length();
  scene.scale.setScalar(1 / len);
  const bb = new Box3().setFromObject(scene);
  scene.position.set((bb.min.x - bb.max.x) / 2, (bb.max.y - bb.min.y) / 2, (bb.max.z - bb.min.z) / 2);
  group.scale.set(3, 3, 3);
  return group;
}

// Cameras. "game" replicates Greg2TourWorld.tick (plane at origin, fov 75).
const CAMS = {
  game: { pos: [0, 1.8, -3], look: [0, 0, 0], fov: 75 },
  back: { pos: [0, 1.2, -9], look: [0, 0.9, 0], fov: 22 },
  side: { pos: [12, 0.9, 0], look: [0, 0.9, 0], fov: 18 },
  top: { pos: [0, 14, 0.001], look: [0, 0.9, 0], fov: 16 },
  front: { pos: [0, 1.2, 9], look: [0, 0.9, 0], fov: 22 },
  three: { pos: [7, 4, 7], look: [0, 0.9, 0], fov: 22 },
  // free camera: &cam=x,y,z&look=x,y,z&fov=n (game units, plane centred near y 0.9)
  custom: {
    pos: (q.get("cam") ?? "4,4,4").split(",").map(Number),
    look: (q.get("look") ?? "0,0.9,0").split(",").map(Number),
    fov: +(q.get("fov") ?? 20),
  },
};

const renderer = new WebGLRenderer({ antialias: true, preserveDrawingBuffer: true });
renderer.setPixelRatio(1);
renderer.setSize(W * models.length, H * views.length);
renderer.setScissorTest(true);
document.body.prepend(renderer.domElement);

const labels = document.getElementById("labels");
const results = await Promise.all(models.map((m) => loader.loadAsync(ALIASES[m] ?? m)));

const scenes = results.map((gltf) => {
  const scene = new Scene();
  scene.add(new AmbientLight(0xffffff, 1));
  if (light === "lit") {
    scene.add(new HemisphereLight(0xffffff, 0x444444, 0.6));
    const sun = new DirectionalLight(0xffffff, 2);
    sun.position.set(-3, 6, -4);
    scene.add(sun);
  }
  const plane = placeLikeGame(gltf.scene);
  plane.name = "plane";
  scene.add(plane);
  return scene;
});
const grid = new GridHelper(1000, 1000);

views.forEach((v, row) => {
  models.forEach((m, col) => {
    const c = CAMS[v];
    const cam = new PerspectiveCamera(v === "game" ? c.fov : c.fov / zoom, W / H, 0.01, 1000);
    cam.position.set(...c.pos);
    cam.lookAt(...c.look);
    const scene = scenes[col];
    if (v === "game") { scene.add(grid); scene.background = new Color(0x000000); }
    else { scene.remove(grid); scene.background = new Color(0x7f9db8); }
    const y = (views.length - 1 - row) * H;
    renderer.setViewport(col * W, y, W, H);
    renderer.setScissor(col * W, y, W, H);
    renderer.render(scene, cam);
    const d = document.createElement("div");
    d.textContent = `${m} · ${v}`;
    d.style.left = `${col * W}px`;
    d.style.top = `${row * H}px`;
    labels.append(d);
  });
});

// Triangle counts, for the record.
const info = results.map((g, i) => {
  let tris = 0;
  g.scene.traverse((o) => { if (o.isMesh) tris += (o.geometry.index?.count ?? o.geometry.attributes.position.count) / 3; });
  const bb = new Box3().setFromObject(scenes[i].getObjectByName("plane"));
  const f = (v) => v.toArray().map((x) => x.toFixed(4)).join(",");
  return `${models[i]}: ${tris} tris, in-game box min ${f(bb.min)} max ${f(bb.max)}`;
});
const pre = document.createElement("pre");
pre.id = "info";
pre.textContent = info.join("\n");
pre.style.cssText = "position:absolute;left:8px;bottom:8px;margin:0;background:#000c;padding:4px";
document.body.append(pre);
document.title = "READY " + info.join(" | ");
