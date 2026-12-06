import { Box3, Group, Object3D, Vector3 } from "three";
import { World } from "./world";

export abstract class Entity {
  protected world: World | null = null;

  constructor() {}

  public _injectWorld(world: World | null): void {
    this.world = world;
  }

  public tick(_t: number): void {}

  public abstract render(): void;
}

export abstract class Entity3D extends Entity {
  public group: Group = new Group();

  constructor(object: Object3D | null) {
    super();
    if (object) {
      this.setObject(object);
    }
  }

  public _injectWorld(world: World): void {
    if (world) {
      world.add(this.group);
    } else {
      this.world!.remove(this.group);
    }
    super._injectWorld(world);
  }

  protected setObject(object: Object3D): void {
    this.group.add(object);
  }

  public normalize(): void {
    for (const child of this.group.children) {
      this.normalizeObjectScale(child);
      this.centerObject(child);
    }
  }

  public centerObject(object: Object3D): void {
    const bb = new Box3();
    bb.setFromObject(object);

    object.position.x = (bb.min.x - bb.max.x) / 2;
    object.position.y = (bb.max.y - bb.min.y) / 2;
    object.position.z = (bb.max.z - bb.min.z) / 2;
  }

  public normalizeObjectScale(object: Object3D) {
    const bb = new Box3();
    const size = new Vector3();
    bb.setFromObject(this.group);
    bb.getSize(size);
    const length = size.length();

    object.scale.x = 1 / length;
    object.scale.y = 1 / length;
    object.scale.z = 1 / length;
  }

  public render(): void {}
}
