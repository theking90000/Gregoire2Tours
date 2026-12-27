// What the gallery's pages share: loading a model like the game sees it and
// lighting a scene close to the game's planned look (C01).
import * as THREE from "three";
import { GLTFLoader } from "three/examples/jsm/loaders/GLTFLoader.js";
import { MeshoptDecoder } from "three/examples/jsm/libs/meshopt_decoder.module.js";
import { PALETTE } from "../assets/modeling/palette.mjs";
import { buildPlaneMesh } from "../assets/plane-model.mjs";
import { MODELS } from "../assets/models.mjs";
import { CRAFT_CREASE } from "../assets/families/craft-paint.mjs";
import { toArrays } from "../assets/modeling/mesh.mjs";

export const SKY = 0xdde8f0;
export const GROUND = PALETTE.ground.hex;

const loader = new GLTFLoader().setMeshoptDecoder(MeshoptDecoder);

/** Lambert, exported normals, vertex colours: close to the game's planned look (C01). */
export function gameMaterials(root) {
  root.traverse((object) => {
    if (!object.isMesh) return;
    const old = object.material;
    object.material = new THREE.MeshLambertMaterial({
      color: 0xffffff,
      map: old.map ?? null,
      vertexColors: Boolean(object.geometry.attributes.color),
      flatShading: !object.geometry.attributes.normal,
    });
    old.dispose();
  });
  return root;
}

/** A model of assets/ (path relative to it), uncached: { object, bytes }. */
export async function loadModel(file) {
  const response = await fetch(`/assets/${file}`, { cache: "no-store" });
  if (!response.ok) throw new Error(`${file}: HTTP ${response.status}`);
  const bytes = await response.arrayBuffer();
  return { object: await decodeModel(bytes), bytes: bytes.byteLength };
}

/** Decode the same way for fetched files and the offline gallery. */
export async function decodeModel(bytes) {
  const gltf = await loader.parseAsync(bytes, "");
  return gameMaterials(gltf.scene);
}

/**
 * The collision boxes of a catalog variant (`variant.collision`, in the
 * model's coordinates) as red wireframes, to add to the model so that they
 * follow it. Tagged `userData.collision` to show or hide them.
 */
export function collisionBoxes(boxes) {
  const group = new THREE.Group();
  group.userData.collision = true;
  const material = new THREE.LineBasicMaterial({ color: 0xd23c3c, depthTest: false, transparent: true, opacity: 0.85 });
  for (const { min, max } of boxes ?? []) {
    const size = max.map((v, a) => v - min[a]);
    const edges = new THREE.LineSegments(new THREE.EdgesGeometry(new THREE.BoxGeometry(...size)), material);
    edges.position.set(...min.map((v, a) => v + size[a] / 2));
    edges.renderOrder = 1;
    group.add(edges);
  }
  return group;
}

/**
 * The plane in a livery of liveries.mjs (C15), built in the page by the
 * plane's script, as the game will see its .glb: metres, base centred at
 * the origin, nose towards +z (the common scale, scale.mjs: fitModel).
 */
export function liveryPlane(livery) {
  const mesh = buildPlaneMesh(livery);
  const geometry = new THREE.BufferGeometry()
    .setAttribute("position", new THREE.BufferAttribute(mesh.positions, 3))
    .setAttribute("normal", new THREE.BufferAttribute(mesh.normals, 3))
    .setAttribute("color", new THREE.BufferAttribute(mesh.colors, 3)) // linear, like the .glb's COLOR_0
    .setIndex(new THREE.BufferAttribute(mesh.indices, 1));
  geometry.computeBoundingBox();
  const { min, max } = geometry.boundingBox;
  const { size } = MODELS.find((model) => model.id === "plane.airliner");
  const k = size.length / (max.z - min.z);
  geometry.translate(-(min.x + max.x) / 2, -min.y, -(min.z + max.z) / 2).scale(k, k, k);
  geometry.computeBoundingBox();
  return gameMaterials(new THREE.Mesh(geometry, new THREE.MeshBasicMaterial()));
}

/**
 * A Mesh of the modeling library (tools/assets/modeling/), built in the
 * page, as the game will see its .glb (crease normals, linear vertex colours),
 * in the coordinates it was given (no recentring): the crafts of C33.
 */
export function meshObject(mesh) {
  const { positions, normals, colors, indices } = toArrays(mesh, CRAFT_CREASE);
  const geometry = new THREE.BufferGeometry()
    .setAttribute("position", new THREE.BufferAttribute(positions, 3))
    .setAttribute("normal", new THREE.BufferAttribute(normals, 3))
    .setAttribute("color", new THREE.BufferAttribute(colors, 3))
    .setIndex(new THREE.BufferAttribute(indices, 1));
  geometry.computeBoundingBox();
  return gameMaterials(new THREE.Mesh(geometry, new THREE.MeshBasicMaterial()));
}

/** The catalog of assets/catalog.json. */
export async function loadCatalog() {
  return (await fetch("/assets/catalog.json", { cache: "no-store" })).json();
}

export function makeScene() {
  const scene = new THREE.Scene();
  scene.background = new THREE.Color(SKY);
  // Directional sun + ambient, as the game will light its world. Intensities
  // so that a face lit head-on shows its palette colour (three.js divides
  // diffuse light by π).
  scene.add(new THREE.AmbientLight(0xffffff, Math.PI * 0.45));
  const sun = new THREE.DirectionalLight(0xffffff, Math.PI * 0.6);
  sun.position.set(0.55, 1, 0.4);
  scene.add(sun);
  return scene;
}
