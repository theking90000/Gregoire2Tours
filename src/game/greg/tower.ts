import { Entity3D } from "../entity";
import { loadModel } from "../model";

const towerModel = loadModel(
  "assets/models/worldtradecenter/worldtradecenter.gltf"
);

export class Tower extends Entity3D {
  constructor() {
    super(null);

    towerModel.onLoad((object) => {
      const o = object.scene.clone(true);
      this.setObject(o);
      this.normalize();
      this.group.scale.set(8, 8, 12);
      this.group.position.y = -4.3;
      this.group.position.x = 0.27;
    });
  }
}
