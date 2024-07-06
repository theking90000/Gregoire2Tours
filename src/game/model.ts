import { pushResource } from "../load";
import { type GLTF, GLTFLoader } from "three/addons/loaders/GLTFLoader.js";
import { MeshoptDecoder } from "three/examples/jsm/libs/meshopt_decoder.module.js";

const loader = new GLTFLoader();
loader.setMeshoptDecoder(MeshoptDecoder);

export function loadModel(url: string) {
	const prm = () => loader.loadAsync(url);

	return pushResource<GLTF>(prm);
}
