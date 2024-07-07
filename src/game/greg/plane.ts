import { BoxHelper, Object3D } from "three";
import { Entity3D } from "../entity";
import { loadModel } from "../model";

const plane = loadModel("assets/models/boeing767/scene.gltf");

const LANE_MOVE_DURATION = 400;
const LANE_MOVE_EASE = (x: number) => 1 - Math.pow(1 - x, 4);

const UP_MOVE_DURATION = 1000;
const UP_MOVE_EASE = (x: number) => 1 - Math.pow(1 - x, 4);
const UP_MOVE_ANIM = (x: number, object: Object3D) => {};

export class Plane extends Entity3D {
  public lane: number = 1; /** the current lane */
  public lastPositionAt: number = 1; /** the last time the plane moved, for animations */
  public lastPositionTime: number = 0; /** the last time the plane moved, for animations */
  public lastMove: number = 0; /** the last time the plane moved */
  public lastUpMove: number =
    -UP_MOVE_DURATION; /** the last time the plane moved up */
  public planeUpCorrection: number = 0;

  public speed: number = 0.0075;

  public lastDown: number = -UP_MOVE_DURATION;

  public _collision: number = 0;

  constructor() {
    super(null);

    plane.onLoad((object) => {
      this.setObject(object.scene.clone(true));
      //this.setObject(object.scene);
      this.normalize();
      //object.scene.rotation.y = Math.PI;
      this.group.scale.set(3, 3, 3);
    });
  }

  public tick(t: number): void {
    super.tick(t);

    this.speed = 0.0075 + t * 0.00000001;
    if (this._collision !== 0) return;
    this.group.position.z = t * this.speed;

    let moveDelta =
      Math.min(LANE_MOVE_DURATION, Math.max(0, t - this.lastPositionTime)) /
      LANE_MOVE_DURATION;
    moveDelta = LANE_MOVE_EASE(moveDelta);

    if (this.lastPositionAt !== this.lane) {
      if (this.lastPositionTime + LANE_MOVE_DURATION < t) {
        this.lastPositionAt = this.lane;
      } else {
        const dir = this.lane - this.lastPositionAt;

        this.group.position.x =
          2.5 * (this.lastPositionAt + moveDelta * dir - 1);
      }
    } else {
      this.group.position.x = 2.5 * (this.lane - 1);
    }

    if (
      this.world!.engine!.isKeyDown("BACKWARD") &&
      this.lastDown + UP_MOVE_DURATION < t
    ) {
      this.lastDown = t;
    }

    if (this.lastUpMove + UP_MOVE_DURATION > t) {
      // if BACKWARD key is down shorten the time

      let moveDelta =
        Math.min(UP_MOVE_DURATION, Math.max(0, t - this.lastUpMove)) /
        UP_MOVE_DURATION;

      // down pressed speedup
      if (this.lastDown + UP_MOVE_DURATION > t) {
        const d = Math.max(
          Math.min(1, (this.lastDown - this.lastUpMove) / UP_MOVE_DURATION),
          0
        );
        moveDelta = Math.min(1, 4 * (moveDelta - d) + d);
        //moveDelta = Math.min(1, d + 1 * moveDelta);
        if (moveDelta === 1) {
          this.lastUpMove -= UP_MOVE_DURATION;
          this.lastDown -= UP_MOVE_DURATION;
        }
      }

      moveDelta = Math.sin(moveDelta * Math.PI);
      //UP_MOVE_EASE(moveDelta);
      // moveDelta = UP_MOVE_EASE(moveDelta);
      this.planeUpCorrection = 1 * moveDelta;
      this.group.position.y = 1 * moveDelta;
    } else if (this.world!.engine!.isKeyDown("FORWARD")) {
      this.lastUpMove = t;
    } else {
      this.lastDown = -UP_MOVE_DURATION;
      this.planeUpCorrection = 0;
      this.group.position.y = 0;
    }

    if (this.lastMove + 200 < t) {
      let increment = 0;
      if (this.world!.engine!.isKeyDown("LEFT")) {
        increment = 1;
      } else if (this.world!.engine!.isKeyDown("RIGHT")) {
        increment = -1;
      }

      if (increment !== 0) {
        this.lastMove = t;
        this.lastPositionAt =
          this.group.position.x / 2.5 +
          1 /** not this.lane but "this.position" */;
        if (this.lastPositionTime + LANE_MOVE_DURATION * 0.2 < t)
          this.lastPositionTime = t;
        this.lane = Math.min(2, Math.max(0, this.lane + increment));
      }
    }
  }
}
