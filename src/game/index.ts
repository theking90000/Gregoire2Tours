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
  world.onEnd = (score) => {
    h.style.zIndex = "100";
    h.style.color = "white";
    let txt = document.querySelector("#score");
    if (!txt) {
      txt = document.createElement("div");
      txt.id = "score";
      h.appendChild(txt);
    }
    txt.textContent = `Score: ${score}`;
  };
  engine.start();
};
