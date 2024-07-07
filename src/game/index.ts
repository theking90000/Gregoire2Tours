import { FlyControls, OrbitControls } from "three/examples/jsm/Addons.js";
import { GameEngine } from "./engine";

import { world, newWorld } from "./greg";

const app = document.querySelector("#app")!;

/** load resources */

globalThis.startGame = () => {
  const h = document.querySelector("#home") as HTMLDivElement;

  h.style.zIndex = "0";
  // @ts-ignore
  if (globalThis.engine) {
    // @ts-ignore
    globalThis.engine.destroy();
  }

  // @ts-ignore
  let canvas = globalThis.canvas;
  if (!canvas) {
    canvas = document.createElement("canvas");
    canvas.classList.add("game-canvas");
    canvas.style.zIndex = "10";
    app.appendChild(canvas);
    // @ts-ignore
    globalThis.canvas = canvas;
  }

  const engine = new GameEngine(canvas);
  // @ts-ignore
  globalThis.engine = engine;

  const world = newWorld();
  engine.setWorld(world);
  world.onEnd = () => {
    h.style.zIndex = "100";
  };
  engine.start();
};
