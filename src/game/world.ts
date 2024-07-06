import { Camera, Object3D, PerspectiveCamera, Renderer, Scene } from "three";
import { Entity } from "./entity";
import { GameEngine } from "./engine";

export class World<T extends Camera = PerspectiveCamera> {
  protected _entities: Entity[] = [];

  protected camera: T;
  protected scene: Scene;

  public engine: GameEngine | null = null;

  constructor(camera: T, scene: Scene) {
    this.camera = camera;
    this.scene = scene;
  }

  public _injectEngine(engine: GameEngine): void {
    this.engine = engine;
  }

  public addEntity(entity: Entity): void {
    entity._injectWorld(this as World<any>);
    this._entities.push(entity);
  }

  public removeEntity(entity: Entity): void {
    entity._injectWorld(null);
    this._entities = this._entities.filter((e) => e !== entity);
  }

  public add(object: Object3D) {
    this.scene.add(object);
  }
  public remove(object: Object3D) {
    this.scene.remove(object);
  }

  public resize(width: number, height: number) {}

  public render(renderer: Renderer) {
    //  console.log("rendering", this.scene);
    renderer.render(this.scene, this.camera);
  }

  public tick(t: number): void {
    for (const entity of this._entities) {
      entity.tick(t);
    }
  }
}
