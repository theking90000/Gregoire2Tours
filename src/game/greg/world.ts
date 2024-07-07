import {
  AmbientLight,
  AxesHelper,
  Box3,
  GridHelper,
  PerspectiveCamera,
  Scene,
  Vector3,
} from "three";
import { World } from "../world";
import { Plane } from "./plane";
import { Tower } from "./tower";
import { ProceduralGeneration, Tile } from "./generation";
import {
  type AnimateFn,
  AnimateGif,
  type HudCanvasElement,
  HudElement,
} from "../hud";

const SPANW_DISTANCE = 10;

export class Greg2TourWorld extends World<PerspectiveCamera> {
  private plane = new Plane();
  private lastSpawn = SPANW_DISTANCE;

  private generation: ProceduralGeneration = new ProceduralGeneration();

  private _collision: number | undefined = undefined;
  private _score = 0;
  private _scoreElement: HudElement | undefined = undefined;
  private _explosionGif: AnimateFn | undefined = undefined;
  private _explosionHud: HudCanvasElement | undefined = undefined;

  public onEnd: (score: number) => void = () => {};

  constructor() {
    super(new PerspectiveCamera(75, 1, 0.01, 1000), new Scene());

    /** add light */
    this.scene.add(new AxesHelper(10000).setColors("red", "green", "blue"));
    this.scene.add(new GridHelper(1000, 1000));
    this.scene.add(new AmbientLight(0xffffff, 1));

    this.addEntity(this.plane);

    /** get model */
    // for (let i = 0; i < 3; i++) this.spawnTower();
  }

  public resize(width: number, height: number): void {
    this.camera.aspect = width / height;
    this.camera.updateProjectionMatrix();
  }

  public tick(t: number): void {
    super.tick(t);

    // camera follow plane
    this.camera.position.z = this.plane.group.position.z - 3;
    this.camera.position.y =
      this.plane.group.position.y + 1.8 - this.plane.planeUpCorrection;
    this.camera.position.x = this.plane.group.position.x;
    this.camera.lookAt(
      this.plane.group.position.x,
      this.plane.group.position.y - this.plane.planeUpCorrection,
      this.plane.group.position.z
    );
    this._score = Math.floor(
      (this.plane.speed * (this._collision ? this._collision : t)) / 10
    );
    this.updateScore();

    if (this._collision) {
      // handle game over
      this._explosionHud?.render(this._explosionGif?.(t - this._collision));

      if (t - this._collision > 1000) {
        this.onEnd(this._score);
        this.onEnd = () => {};
      }

      return;
    }

    // Spawn tower
    if (this.lastSpawn - this.plane.group.position.z <= SPANW_DISTANCE) {
      this.removeTower();
      this.spawnTower();

      // const twr = new Tower();
      // twr.group.position.z = this.plane.group.position.z + 10;
      // this.addEntity(twr);
      //this.lastSpawn = t;

      console.log("entity count:", this._entities.length);
    }

    if (this.collision()) {
      this._collision = t;
      this.plane._collision = t;

      this._explosionGif = AnimateGif(
        "assets/animations/explosion/frame%d.png",
        17,
        7
      );
      this._explosionHud = this.engine!.hud.createCanvas();
      this._explosionHud.setSize(400, 400);
      this._explosionHud.setPosition(
        (window.innerWidth - 400) / 2,
        (window.innerHeight -
          400 +
          -80 * (1 + this.plane.group.position.z / 8)) /
          2
      );
    }

    // this.camera.position.x = -200;
    // this.camera.position.z = 50;
    // this.camera.position.y = 20;
    // this.camera.rotation.set(0, 0, 0);
    //this.camera.lookAt(0, 0, 0);
  }

  private spawnTower() {
    const row = this.generation.step();
    this.lastSpawn += SPANW_DISTANCE;
    console.log("spawn tower", row);
    for (let i = 0; i < 3; i++) {
      if (row[i] === Tile.EMPTY) continue;
      console.log("spawn tower", i, this.lastSpawn, -(2.5 * (i - 1)) + 0.27);
      const twr = new Tower();
      twr.group.position.z = this.lastSpawn;
      twr.group.position.x = -(2.5 * (i - 1)) + 0.47;
      twr.group.position.y = row[i] === Tile.TOWER_HIGH ? -4.4 * 2 : -5.2 * 2;
      this.addEntity(twr);
    }
  }

  private removeTower() {
    for (const entity of this._entities) {
      if (
        entity instanceof Tower &&
        this.plane.group.position.z - entity.group.position.z > SPANW_DISTANCE
      ) {
        console.log("remove tower", entity.group.position.z);
        this.removeEntity(entity);
      }
    }
  }

  private collision(): boolean {
    const planeBB = new Box3();
    const bb = new Box3();
    planeBB.setFromObject(this.plane.group);
    planeBB.translate(new Vector3(0, 0.5, 0));
    planeBB.max.x -= 1;
    planeBB.min.x += 1;
    for (const entity of this._entities) {
      if (
        entity instanceof Tower &&
        Math.abs(entity.group.position.z - this.plane.group.position.z) < 3 &&
        entity.group.position.z - 2 < this.plane.group.position.z
      ) {
        // filter

        bb.setFromObject(entity.group);
        if (planeBB.intersectsBox(bb)) {
          return true;
        }
      }
    }
    return false;
  }

  private updateScore() {
    if (!this._scoreElement) {
      this._scoreElement = this.engine!.hud.createChild();
      this._scoreElement.style({ color: "white", fontSize: "40px" });
    }
    this._scoreElement.setPosition(-10, 10);
    this._scoreElement.setSize(200, 50);
    this._scoreElement.setText(`Score: ${this._score}`);
  }
}
