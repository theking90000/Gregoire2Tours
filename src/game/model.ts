import { pushResource } from "../load";
import { type GLTF, GLTFLoader } from "three/addons/loaders/GLTFLoader.js";
import { MeshoptDecoder } from "three/addons/libs/meshopt_decoder.module.js";

/** All models are meshopt-compressed (see scripts/optimize-models.mjs). */
const loader = new GLTFLoader();
loader.setMeshoptDecoder(MeshoptDecoder);

export function loadModel(url: string, l = loader) {
	const prm = () => l.loadAsync(url);

	return pushResource<GLTF>(prm);
}
