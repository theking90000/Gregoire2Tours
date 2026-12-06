import { Entity3D } from "../entity";
import { loadModel } from "../model";

const towerModel = loadModel("assets/models/tower.glb");

/**
 * Transform that Entity3D.normalize() used to compute for the original tower
 * model (whose bounding box included a plaza). The optimised model keeps the
 * same coordinates without the plaza, so normalize() would now give a
 * different result: apply the legacy values to keep placement and gameplay
 * unchanged until the engine rewrite.
 */
const LEGACY_SCALE = 0.000021701215278901274;
const LEGACY_OFFSET = [-0.06945010216743058, 0.4752719395721436, 0.13890020433486117] as const;

export class Tower extends Entity3D {
	constructor() {
		super(null);

		towerModel.onLoad((object) => {
			const o = object.scene.clone(true);
			o.scale.setScalar(LEGACY_SCALE);
			o.position.set(...LEGACY_OFFSET);
			this.setObject(o);
			this.group.scale.set(8, 8, 12);
			this.group.position.y = -4.3;
			this.group.position.x = 0.27;
		});
	}
}
