import { pushResource } from "../load";
import { type GLTF, GLTFLoader } from "three/addons/loaders/GLTFLoader.js";

const loader = new GLTFLoader();

export function loadModel(url: string) {
  const prm = () => loader.loadAsync(url);

  return pushResource<GLTF>(prm);
}
