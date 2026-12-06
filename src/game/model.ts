import { pushResource } from "../load";
import { type GLTF, GLTFLoader } from "three/addons/loaders/GLTFLoader.js";
import { DRACOLoader } from "three/addons/loaders/DRACOLoader.js";
import { MeshoptDecoder } from "three/examples/jsm/libs/meshopt_decoder.module.js";

export const draco = new DRACOLoader();
draco.setDecoderPath("assets/draco/");

const loader = new GLTFLoader();
loader.setDRACOLoader(draco);
loader.setMeshoptDecoder(MeshoptDecoder);

export function loadModel(url: string, l = loader) {
	const prm = () => l.loadAsync(url);

	return pushResource<GLTF>(prm);
}
