// What the gallery's pages share: loading a model like the game sees it and
// lighting a scene close to the game's planned look (C01).
import * as THREE from "three";
import { GLTFLoader } from "three/examples/jsm/loaders/GLTFLoader.js";
import { MeshoptDecoder } from "three/examples/jsm/libs/meshopt_decoder.module.js";
import { PALETTE } from "../assets/modeling/palette.mjs";

export const SKY = 0xdde8f0;
export const GROUND = PALETTE.ground.hex;

const loader = new GLTFLoader().setMeshoptDecoder(MeshoptDecoder);

/** Lambert, flat faces, vertex colours: close to the game's planned look (C01). */
export function gameMaterials(root) {
  root.traverse((object) => {
    if (!object.isMesh) return;
    const old = object.material;
    object.material = new THREE.MeshLambertMaterial({
      color: 0xffffff,
      map: old.map ?? null,
      vertexColors: Boolean(object.geometry.attributes.color),
      flatShading: true,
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
  const gltf = await loader.parseAsync(bytes, "");
  return { object: gameMaterials(gltf.scene), bytes: bytes.byteLength };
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
