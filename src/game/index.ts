import { FlyControls, OrbitControls } from "three/examples/jsm/Addons.js";
import { GameEngine } from "./engine";

import { world } from "./greg";
import { Entity } from "./entity";

const app = document.querySelector("#app")!;

/** load resources */

globalThis.startGame = () => {
  const canvas = document.createElement("canvas");
  canvas.classList.add("game-canvas");
  app.appendChild(canvas);

  const engine = new GameEngine(canvas);

  engine.setWorld(world);
  engine.start();

  /** debgug */
  console.log("world", world);
  console.log("engine", engine.renderer.domElement);
  const controls = new OrbitControls(
    (world as any).camera,
    (engine as any).renderer.domElement
  );
  world.addEntity({
    tick() {
      controls.target.set(0, 0, 0);
      controls.update();
    },
    _injectWorld() {},
    render() {},
  });
};
